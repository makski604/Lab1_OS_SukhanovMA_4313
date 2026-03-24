#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <signal.h>
#include <aio.h>
#include <fcntl.h>
#include <unistd.h>
#include <string.h>
#include <errno.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <time.h>
#include <pthread.h>

typedef struct aio_operation {
    struct aiocb aio;
    char *buffer; // В  этот буфер записываются данные, и они же читаются из него
    int write_operation; // 0 - читаю, 1 - записываю данные
    void* next_operation;
} aiop;

int fin, fout; // Дескрипторы файлов

// Использую тип off_t вместо int, так как последний может оказаться
// маленьким для современных файлов размером более 2 ГБ, которыми 
// ограничен int. int - 16/32 бит, off_t - 64 битное число
off_t next_read_offset = 0; // "Курсор" в читаемом файле

off_t file_size = 0;
int block_size = 8192;
int active_ops = 0;
// Из-за асинхоронности счётчик active_ops может быть одновременно увеличен основным потоком и
// уменьшен callback-функцией. Чтобы избежать одновременного изменения счётчика я использую 
// "замОк" для данных:
pthread_mutex_t mutex = PTHREAD_MUTEX_INITIALIZER; // Делаю "замок" для данных "открытым" по умолч.


void aio_completion_handler(sigval_t sigval);

int main() {
    const char* src_file = "input.dat";
    const char* dst_file = "output.dat";

    /* O_NONBLOCK - открывает файл в неблокирующем режиме, 
    чтобы системные вызовы возвращали управление немедленно */
    fin = open(src_file, O_RDONLY | O_NONBLOCK); 

    if (fin < 0) perror("\nError opening the source file");
    else {

        /* TRUNC - очищает содержимое файла, если оно есть
        0666 - разрешить всем читать и редактировать этот файл */
        fout = open(dst_file, O_CREAT | O_WRONLY | O_TRUNC | O_NONBLOCK, 0666);

        if (fout < 0) perror("\nError creating a copy file");
        else {
            struct stat st; // Структура данных о файле: размер, дата создания, владелец и тд
            fstat(fin, &st); // ОС заполняет данные о файле в структуру st
            file_size = st.st_size; // Получаю от туда размер файла
            
            int n;
            long total_blocks = (file_size + block_size - 1) / block_size;
            printf("\nblock_size = %d", block_size);
            printf("\nn := "); scanf("%d", &n);
            while(n <= 0) {
                printf("\nError! The value of 'n' cannot be negative.");
                fflush(stdout); sleep(1);
                printf("\nn := "); scanf("%d", &n);
            }
            if (n > total_blocks) {
                printf("\nWarning! The value of 'n' (%d) is greater than the number of blocks in the file (%ld).", n, total_blocks);
                printf("\nOperations will be used: %ld\n", total_blocks); 
                fflush(stdout); sleep(2);
                n = (int)total_blocks;
            }
        
            aiop* ops = (aiop*)malloc(sizeof(aiop)*n);
            
            struct timespec start_time, end_time;
            clock_gettime(CLOCK_MONOTONIC, &start_time);
        
            for (int i=0; i<n; i++) {
                ops[i].buffer = (char*)malloc(block_size);
                memset(&ops[i].aio, 0, sizeof(struct aiocb)); // Очищаю структуру от возможного "мусора" 
                
                ops[i].write_operation = 0; // Чтение
                ops[i].aio.aio_fildes = fin; // Передаю дескриптор читаемого файла
                ops[i].aio.aio_buf = ops[i].buffer; // Передаю указатель на буфер, в который пойдёт записть
                ops[i].aio.aio_nbytes = block_size;
                
                // Настройка системы оповещения
                ops[i].aio.aio_sigevent.sigev_notify = SIGEV_THREAD; /* Этот флаг говорит системе: 
                "Когда закончишь операцию, создай новый поток и выполни в нём функцию"*/
                
                ops[i].aio.aio_sigevent.sigev_notify_function = aio_completion_handler; /* Имя функции,
                которую нужно запустить */

                ops[i].aio.aio_sigevent.sigev_value.sival_ptr = &ops[i]; /* Передаю указатель
                на текущую операцию для идентификации (чтобы функция поняла, какая из параллельных
                операций сейчас завершилась)*/
        
                pthread_mutex_lock(&mutex);
                if (next_read_offset < file_size) {
                    ops[i].aio.aio_offset = next_read_offset;
                    next_read_offset += block_size;
                    if (aio_read(&ops[i].aio) == -1) perror("Error of the first aio_read");
                    else active_ops++;
                }
                pthread_mutex_unlock(&mutex);
            }
        
            while (1) {
                pthread_mutex_lock(&mutex);
                if (active_ops <= 0) {
                    pthread_mutex_unlock(&mutex);
                    break;
                }
                pthread_mutex_unlock(&mutex);
                usleep(1000);
            }
        
            clock_gettime(CLOCK_MONOTONIC, &end_time);
            
            double diff = 
            (end_time.tv_sec - start_time.tv_sec) + (end_time.tv_nsec - start_time.tv_nsec) / 1.0e9;
            
            printf("\nFile copying completed successfully!"); fflush(stdout); sleep(2);
            printf("\n\n\tResults:"); fflush(stdout); sleep(1);
            printf("\n- Lead time: %.4f sec", diff); fflush(stdout); usleep(500000);
            printf("\n- File Size: %ld byte", file_size); fflush(stdout); usleep(500000);
            printf("\n- Speed: %.2f MB/s", (file_size / diff) / (1024 * 1024)); fflush(stdout); usleep(500000);
            
            pthread_mutex_destroy(&mutex);
            for(int i=0; i<n; i++) free(ops[i].buffer);
            free(ops);
            close(fout);
        }
        close(fin);
    }

    printf("\n\nPress ENTER to end the program..."); 
    getchar(); getchar();
    return 0;
}

void aio_completion_handler(sigval_t sigval) {
    aiop *op = (aiop *)sigval.sival_ptr;

    if (aio_error(&op->aio) == 0) {
        ssize_t nbytes = aio_return(&op->aio); // Узнаю, сколько байт удалось прочитать/записать
    
        if (op->write_operation == 0) {
            if (nbytes > 0) { // Если прочитали данные,
                op->write_operation = 1; // то записываем их
                op->aio.aio_fildes = fout; // в этот файл.
                op->aio.aio_nbytes = nbytes; // Обновляю значение
    
                if (aio_write(&op->aio) == -1) perror("\naio_write error");
            }
        } 
        else {
            pthread_mutex_lock(&mutex); // Другие потоки не смогут обновить общие переменные
            if (next_read_offset < file_size) {
                op->write_operation = 0;
                op->aio.aio_fildes = fin;
                op->aio.aio_offset = next_read_offset;
                op->aio.aio_nbytes = block_size;
                next_read_offset += block_size;
                pthread_mutex_unlock(&mutex); /* Снимаю "замок" перед aio_read,
                так как aio_read может долго выполняться, в то время как другим 
                потокам нужно будет обновить offset, но они не смогут, если
                не снять замок */
    
                if (aio_read(&op->aio) == -1) perror("\naio_read error");
            } else {
                active_ops--;
                pthread_mutex_unlock(&mutex);
            }
        }
    }
}