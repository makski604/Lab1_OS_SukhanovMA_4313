#include <windows.h>
#include <iostream>
#include <vector>
#include <string>
#include <limits>

void Error(int type);

void MenuOutput();

void CompressFile(LPCTSTR lpFileName);

void SparseFile(LPCTSTR filePath);

int main()
{
    setlocale(LC_ALL, "");

    char choise;
    size_t choise2, choise3, i, len;

    std::vector<WCHAR*> drives2, directories;
    std::vector<std::wstring> files, fileNames;

    std::wstring userPath, fileName, tmp;
    WCHAR* buffer = nullptr;
    WCHAR volumeName[100];

    HANDLE hFile = INVALID_HANDLE_VALUE;
    DWORD serial, maxComp, flags;
    UINT type;

    DWORD attr, targetAttr, newAttr;
    BY_HANDLE_FILE_INFORMATION info;
    unsigned long long fileSize;

    FILETIME ftCreate, ftAccess, ftWrite;
    SYSTEMTIME st;
    ULARGE_INTEGER freeBytes = { 0 }, totalBytes = { 0 };

    DWORD drives = GetLogicalDrives();
    for (i = 0; i < 26; i++) {
        if (((drives >> i) & 1)) {
            buffer = new WCHAR[4]{ L"A:\\" };
            buffer[0] = static_cast<WCHAR>(L'A' + i);
            drives2.push_back(buffer);
        }
    }

    do {
        MenuOutput();
        std::cin >> choise;
        switch (choise) {
        case '1':
            std::wcout << L"\nA list of disks:\n";
            for (auto d : drives2) std::wcout << "- " << d << "\n";
            system("pause");
            break;

        case '2':
            std::wcout << L"\nSelect a disk:\n";
            len = drives2.size();
            for (i = 0; i < len; i++) std::wcout << i + 1 << " - " << drives2[i] << "\n";
            std::wcout << L"0 - Exit\n\n";
            std::wcout << L"Your choice "; std::cin >> choise2;
            if (std::wcin.fail()) { 
                std::wcin.clear();
                std::wcin.ignore((std::numeric_limits<std::streamsize>::max)(), L'\n');
                choise2 = 0;    
                std::wcout << L"\nError: Enter A NUMBER!";
                Sleep(1000);
            }
            else if (choise2 != 0) {
                type = GetDriveType(drives2[choise2 - 1]);
                switch (type) {
                    case 0:                 std::wcout << L"\nThe device type cannot be determined"; break;
                    case 1:                 std::wcout << L"\nThe root directory does not exist"; break;
                    case DRIVE_REMOVABLE:   std::wcout << L"\nFloppy disk"; break;
                    case DRIVE_FIXED:       std::wcout << L"\nHard drive"; break;
                    case DRIVE_REMOTE:      std::wcout << L"\nNetwork drive"; break;
                    case DRIVE_CDROM:       std::wcout << L"\nCD-ROM"; break;
                    case DRIVE_RAMDISK:       std::wcout << L"\nRAM disk"; break;
                }

                if (!GetVolumeInformation(drives2[choise2 - 1], volumeName, 100, &serial, &maxComp, &flags, NULL, 0)) Error(0);
                else {
                    if (wcslen(volumeName) > 0) std::wcout << L"\nVolume Label: " << volumeName;
                    else std::wcout << L"\nVolume Label: [Empty]";
                    std::wcout << L"\nSerial number: " << std::hex << std::uppercase << serial << std::dec;
                    std::wcout << L"\nMax. file name length: " << maxComp << L" characters";
                    std::wcout << L"\nThe file system supports:";
                    if (flags & FILE_PERSISTENT_ACLS)      std::wcout << L"\n - Access Control Lists (ACL)";
                    if (flags & FILE_SUPPORTS_ENCRYPTION)  std::wcout << L"\n - Encryption (EFS)";
                    if (flags & FILE_FILE_COMPRESSION)     std::wcout << L"\n - File compression";
                    if (flags & FILE_UNICODE_ON_DISK)      std::wcout << L"\n - Unicode in file names";
                }

                if (GetDiskFreeSpaceEx(drives2[choise2 - 1], &freeBytes, &totalBytes, NULL)) {
                    std::wcout << L"\nTotal: " << (double)totalBytes.QuadPart / (1024 * 1024 * 1024) << L" GB";
                    std::wcout << L"\nFree: " << (double)freeBytes.QuadPart / (1024 * 1024 * 1024) << L" GB\n\n";
                }
                else Error(0);
                system("pause");
            }
            break;

        case '3':
            std::wcout << L"\nEnter the full path to create the directory (for example, C:\\MyTestDir ): ";
            std::wcin.ignore((std::numeric_limits<std::streamsize>::max)(), L'\n');
            std::getline(std::wcin, userPath);
            if (userPath.empty()) {
                std::wcout << L"\nThe path cannot be empty!\nCancellation of the operation.";
                Sleep(1000); std::wcout << L".";
                Sleep(1000); std::wcout << L".";
            }
            else {
                if (CreateDirectory(userPath.c_str(), NULL)) {
                    std::wcout << L"\nThe catalog has been created successfully!";
                    len = userPath.length();
                    buffer = new WCHAR[len + 1];
                    wcscpy_s(buffer, len + 1, userPath.c_str());
                    directories.push_back(buffer);
                }
                else Error(1);
            }
            Sleep(1000);
            break;

        case '4':
            len = directories.size();
            if (len == 0) {
                std::wcout << L"\nThere are no directories to delete!";
                Sleep(1000);
            }
            else {
                std::wcout << L"\nChoose which folder to delete: ";
                for (i = 0; i < len; i++) std::wcout << "\n" << i + 1 << " - " << directories[i];
                std::wcout << L"\nYour choise: ";
                std::wcin >> choise2;
                if (std::wcin.fail()) {
                    std::wcin.clear();
                    std::wcin.ignore((std::numeric_limits<std::streamsize>::max)(), L'\n');
                    choise2 = 0;
                    std::wcout << L"\nError: Enter A NUMBER!";
                    Sleep(1000);
                }
                else if (choise2 >= 1 && choise2 <= len) {
                    if (RemoveDirectory(directories[choise2 - 1])) {
                        std::wcout << L"\nThe folder was successfully deleted.";
                        delete[] directories[choise2 - 1];
                        directories.erase(directories.begin() + choise2 - 1);
                    }
                    else Error(2);
                    Sleep(1000);
                }
            }
            break;

        case '5':
            len = directories.size();
            if (len == 0) {
                std::wcout << L"\nThere are no directories to create files in them.";
                Sleep(1000);
            }
            else {
                std::wcout << L"\nSelect the directory where the file will be created.:";
                for (i = 0; i < len; i++) std::wcout << "\n" << i + 1 << " - " << directories[i];
                std::wcout << L"\n\nYour choise: ";
                std::wcin >> choise2;
                if (std::wcin.fail()) {
                    std::wcin.clear();
                    std::wcin.ignore((std::numeric_limits<std::streamsize>::max)(), L'\n');
                    choise2 = 0;
                    std::wcout << L"\nError: Enter A NUMBER!";
                    Sleep(1000);
                }
                else if (choise2 >= 1 && choise2 <= len) {
                    std::wcout << L"\nEnter the file name: ";
                    std::wcin.ignore((std::numeric_limits<std::streamsize>::max)(), L'\n');
                    std::getline(std::wcin, fileName);
                    if (fileName.empty()) {
                        std::wcout << L"\nThe file name cannot be empty!\nCancellation of the operation.";
                        Sleep(1000); std::wcout << L".";
                        Sleep(1000); std::wcout << L".";
                    }
                    else {
                        tmp = fileName;
                        fileName = std::wstring(directories[choise2 - 1]) + L"\\" + fileName;
                        hFile = CreateFile(
                            fileName.c_str(), 
                            GENERIC_WRITE, 
                            FILE_SHARE_READ, 
                            NULL, 
                            CREATE_NEW, 
                            FILE_ATTRIBUTE_NORMAL, 
                            NULL
                        );
                        if (hFile == INVALID_HANDLE_VALUE) Error(3);
                        else {
                            std::wcout << L"\nThe file\n\t''"<< fileName << "''\nhas been successfully created!";
                            CloseHandle(hFile);
                            files.push_back(fileName);
                            fileNames.push_back(tmp);
                            Sleep(1500);
                        }
                    }
                }
            }
            break;

        case '6':
            len = files.size();
            if (len == 0) {
                std::wcout << L"\nThere are no files to copy :/\nCancellation of the operation.";
                Sleep(1000); std::wcout << L".";
                Sleep(1000); std::wcout << L".";
            }
            else {
                std::wcout << L"\nWhich file do you want to copy?";
                for (i = 0; i < len; i++) std::wcout << "\n" << i + 1 << " - " << files[i];
                std::wcout << L"\n\nYour choise: "; std::wcin >> choise2;
                if (std::wcin.fail()) {
                    std::wcin.clear();
                    std::wcin.ignore((std::numeric_limits<std::streamsize>::max)(), L'\n');
                    choise2 = 0;
                    std::wcout << L"\nError: Enter A NUMBER!";
                    Sleep(1000);
                }
                else if (choise2 >= 1 && choise2 <= len) {
                    std::wcout << L"\n\nWhere do you want to copy the file?";
                    len = directories.size();
                    for (i = 0; i < len; i++) std::wcout << "\n" << i + 1 << " - " << directories[i];
                    std::wcout << L"\n\nYour choise: "; std::wcin >> choise3;
                    if (choise3 >= 1 && choise3 <= len) {
                        fileName = std::wstring(directories[choise3 - 1]) + L"\\" + fileNames[choise2 - 1];
                        if (CopyFile((files[choise2 - 1]).c_str(), fileName.c_str(), TRUE)) {
                            std::wcout << L"\nThe file has been copied successfully!";
                            files.push_back(fileName);
                        }
                        else Error(4);
                        Sleep(1250);
                    }
                }
            }
            break;

        case '7':
            len = files.size();
            if (len == 0) {
                std::wcout << L"\nThere are no files to move :/\nCancellation of the operation.";
                Sleep(1000); std::wcout << L".";
                Sleep(1000); std::wcout << L".";
            }
            else {
                std::wcout << L"\nWhich file do you want to move?";
                for (i = 0; i < len; i++) std::wcout << "\n" << i + 1 << " - " << files[i];
                std::wcout << L"\n\nYour choise: "; std::wcin >> choise2;
                if (std::wcin.fail()) {
                    std::wcin.clear();
                    std::wcin.ignore((std::numeric_limits<std::streamsize>::max)(), L'\n');
                    choise2 = 0;
                    std::wcout << L"\nError: Enter A NUMBER!";
                    Sleep(1000);
                }
                else if (choise2 >= 1 && choise2 <= len) {
                    std::wcout << L"\n\nWhere do you want to move the file?";
                    len = directories.size();
                    for (i = 0; i < len; i++) std::wcout << "\n" << i + 1 << " - " << directories[i];
                    std::wcout << L"\n\nYour choise: "; std::wcin >> choise3;
                    if (std::wcin.fail()) {
                        std::wcin.clear();
                        std::wcin.ignore((std::numeric_limits<std::streamsize>::max)(), L'\n');
                        choise3 = 0;
                        std::wcout << L"\nError: Enter A NUMBER!";
                        Sleep(1000);
                    }
                    else if (choise3 >= 1 && choise3 <= len) {
                        fileName = std::wstring(directories[choise3 - 1]) + L"\\" + fileNames[choise2 - 1];
                        if (files[choise2 - 1] == fileName) std::wcout << L"\nThe file is already there!";
                        else {
                            if (MoveFile((files[choise2 - 1]).c_str(), fileName.c_str())) {
                                std::wcout << L"\nThe file has been moved successfully!";
                                files.push_back(fileName);
                                files.erase(files.begin() + choise2 - 1);
                            }
                            else Error(5);
                        }
                        Sleep(1250);
                    }
                }
            }
            break;

        case '8':
            len = files.size();
            if (len == 0) {
                std::wcout << L"\nNo files found :/\nCancellation of the operation.";
                Sleep(1000); std::wcout << L".";
                Sleep(1000); std::wcout << L".";
            }
            else {
                std::wcout << L"\nWhich file do you want to receive information about?";
                for (i = 0; i < len; i++) std::wcout << "\n" << i + 1 << " - " << files[i];
                std::wcout << L"\n\nYour choise: "; std::wcin >> choise2;
                if (std::wcin.fail()) {
                    std::wcin.clear();
                    std::wcin.ignore((std::numeric_limits<std::streamsize>::max)(), L'\n');
                    choise2 = 0;
                    std::wcout << L"\nError: Enter A NUMBER!";
                    Sleep(1000);
                }
                else if (choise2 >= 1 && choise2 <= len) {
                    std::wcout << L"\n\nName: " << files[choise2 - 1];
                    attr = GetFileAttributes((files[choise2 - 1]).c_str());
                    if (attr == INVALID_FILE_ATTRIBUTES) Error(8);
                    else {
                        std::wcout << L"\nType: " << ((attr & FILE_ATTRIBUTE_DIRECTORY) ? L"FOLDER" : L"FILE");
                        if (attr & FILE_ATTRIBUTE_ARCHIVE)  std::wcout << L"\n[*] Archive";
                        if (attr & FILE_ATTRIBUTE_NORMAL)  std::wcout << L"\n[*] Normal";
                        if (attr & FILE_ATTRIBUTE_SYSTEM)   std::wcout << L"\n[*] System";
                        if (attr & FILE_ATTRIBUTE_HIDDEN)   std::wcout << L"\n[*] Hidden";
                        if (attr & FILE_ATTRIBUTE_READONLY) std::wcout << L"\n[*] ReadOnly";
                        if (attr & FILE_ATTRIBUTE_TEMPORARY) std::wcout << L"\n[*] Temporary";
                        if (attr & FILE_ATTRIBUTE_COMPRESSED) std::wcout << L"\n[*] Compressed";
                        if (attr & FILE_ATTRIBUTE_ENCRYPTED) std::wcout << L"\n[*] Encrypted";
                        if (attr & FILE_ATTRIBUTE_SPARSE_FILE) std::wcout << L"\n[*] Sparse file";
                    }

                    hFile = CreateFile(
                        (files[choise2 - 1]).c_str(), 
                        GENERIC_READ, 
                        FILE_SHARE_READ, 
                        NULL, 
                        OPEN_EXISTING, 
                        0, 
                        NULL
                    );
                    if (hFile == INVALID_HANDLE_VALUE) Error(3);
                    else {
                        if (GetFileTime(hFile, &ftCreate, &ftAccess, &ftWrite)) {
                            FileTimeToSystemTime(&ftCreate, &st);
                            std::wcout << L"\n\nCreated:  " << st.wDay << L"/" << st.wMonth << L"/" << st.wYear;
                                
                            FileTimeToSystemTime(&ftAccess, &st);
                            std::wcout << L"\nAccess:  " << st.wDay << L"/" << st.wMonth << L"/" << st.wYear;
                                
                            FileTimeToSystemTime(&ftWrite, &st);
                            std::wcout << L"\nModified:  " << st.wDay << L"/" << st.wMonth << L"/" << st.wYear;
                        }

                        if (GetFileInformationByHandle(hFile, &info)) {
                            fileSize = ((unsigned long long)info.nFileSizeHigh << 32) | info.nFileSizeLow;
                            std::wcout << L"\n\nFile Size: " << fileSize << L" bytes";
                            std::wcout << L"\nVolume serial number: " << std::hex << info.dwVolumeSerialNumber << std::dec;
                            std::wcout << L"\nNumber of links to the file: " << info.nNumberOfLinks;
                        }

                        CloseHandle(hFile);
                    }
                    std::wcout << "\n\n";
                    system("pause");
                }
            }
            break;

        case '9':
            len = files.size();
            if (len == 0) {
                std::wcout << L"\nNo files found :/\nCancellation of the operation.";
                Sleep(1000); std::wcout << L".";
                Sleep(1000); std::wcout << L".";
            }
            else {
                std::wcout << L"\nWhich file attributes do you want to change?";
                for (i = 0; i < len; i++) std::wcout << "\n" << i + 1 << " - " << files[i];
                std::wcout << L"\n\nYour choise: "; std::wcin >> choise2;
                if (std::wcin.fail()) {
                    std::wcin.clear();
                    std::wcin.ignore((std::numeric_limits<std::streamsize>::max)(), L'\n');
                    choise2 = 0;
                    std::wcout << L"\nError: Enter A NUMBER!";
                    Sleep(1000);
                }
                else if (choise2 >= 1 && choise2 <= len) {
                    attr = GetFileAttributes(files[choise2 - 1].c_str());
                    if (attr == INVALID_FILE_ATTRIBUTES) Error(8);
                    else {
                        std::wcout << L"\nCurrent file attributes " << files[choise2 - 1] << L" :";
                        std::wcout << L"\n1. Archive: " << ((attr & FILE_ATTRIBUTE_ARCHIVE) ? L"ON" : L"OFF");
                        std::wcout << L"\n2. Normal: " << ((attr & FILE_ATTRIBUTE_NORMAL) ? L"ON" : L"OFF");
                        std::wcout << L"\n3. System: " << ((attr & FILE_ATTRIBUTE_SYSTEM) ? L"ON" : L"OFF");
                        std::wcout << L"\n4. Hidden: " << ((attr & FILE_ATTRIBUTE_HIDDEN) ? L"ON" : L"OFF");
                        std::wcout << L"\n5. ReadOnly: " << ((attr & FILE_ATTRIBUTE_READONLY) ? L"ON" : L"OFF");
                        std::wcout << L"\n6. Temporary: " << ((attr & FILE_ATTRIBUTE_TEMPORARY) ? L"ON" : L"OFF");
                        std::wcout << L"\n7. Compressed: " << ((attr & FILE_ATTRIBUTE_COMPRESSED) ? L"ON" : L"OFF");
                        std::wcout << L"\n8. Encrypted: " << ((attr & FILE_ATTRIBUTE_ENCRYPTED) ? L"ON" : L"OFF");
                        std::wcout << L"\n9. Sparse file: " << ((attr & FILE_ATTRIBUTE_SPARSE_FILE) ? L"ON" : L"OFF");
                        std::wcout << L"\n\nWhich attribute do you want to change? (0 - cancel)";
                        std::wcout << L"\nYour choise: "; std::wcin >> choise3;
                        while (std::wcin.fail()) {
                            std::wcin.clear();
                            std::wcin.ignore((std::numeric_limits<std::streamsize>::max)(), L'\n');
                            choise3 = 0;
                            std::wcout << L"\nError: Enter A NUMBER!";
                            Sleep(1000);
                            std::wcout << L"\n\nYour choise: "; std::wcin >> choise3;
                        }
                        if (choise3 >= 1 && choise3 <= 9) {
                            switch (choise3) {
                                case 1: targetAttr = FILE_ATTRIBUTE_ARCHIVE; break;
                                case 2: targetAttr = FILE_ATTRIBUTE_NORMAL; break;
                                case 3: targetAttr = FILE_ATTRIBUTE_SYSTEM; break;
                                case 4: targetAttr = FILE_ATTRIBUTE_HIDDEN; break;
                                case 5: targetAttr = FILE_ATTRIBUTE_READONLY; break;
                                case 6: targetAttr = FILE_ATTRIBUTE_TEMPORARY; break;
                                case 7: CompressFile(files[choise2 - 1].c_str()); break;
                                case 8:
                                    if (EncryptFile(files[choise2 - 1].c_str())) std::wcout << L"\nThe file has been successfully encrypted!";
                                    else Error(11);
                                    std::wcout << "\n\n"; system("pause");
                                    break;
                                case 9: SparseFile(files[choise2 - 1].c_str()); break;
                            }

                            if (choise3 >= 1 && choise3 <= 6) {
                                if (attr & targetAttr) newAttr = attr & ~targetAttr;
                                else newAttr = attr | targetAttr; 
                                if (SetFileAttributes(files[choise2 - 1].c_str(), newAttr)) std::wcout << L"\nAttributes have been updated successfully!";
                                else Error(9);
                                Sleep(1500);
                            }
                        }
                    }
                }
            }
            break;
        }
    } while (choise != '0');

    for (auto d : drives2) delete[] d;
    drives2.clear();
    for (auto d : directories) delete[] d;
    directories.clear();
    return 0;
}

void MenuOutput() {
    std::wcout << L"\n\n1 - A list of disks\n";
    std::wcout << L"2 - Information about the disk\n";
    std::wcout << L"3 - Create a catalog\n";
    std::wcout << L"4 - Remove a catalog\n";
    std::wcout << L"5 - Create a file\n";
    std::wcout << L"6 - Copy the file\n";
    std::wcout << L"7 - Move the file\n";
    std::wcout << L"8 - Information about file attributes\n";
    std::wcout << L"9 - Change File attributes\n";
    std::wcout << L"0 - Exit\n";
    std::wcout << L"\nSelect an item: ";
}

void CompressFile(LPCTSTR lpFileName) {
    HANDLE hFile = CreateFile(
        lpFileName,
        GENERIC_READ | GENERIC_WRITE,
        0,
        NULL,
        OPEN_EXISTING,
        FILE_FLAG_BACKUP_SEMANTICS,
        NULL
    );
    if (hFile == INVALID_HANDLE_VALUE) Error(3);
    else {
        USHORT compressionFormat = COMPRESSION_FORMAT_DEFAULT;
        DWORD bytesReturned;
        BOOL result = DeviceIoControl(
            hFile,
            FSCTL_SET_COMPRESSION,
            &compressionFormat,
            sizeof(compressionFormat),
            NULL, 0,
            &bytesReturned,
            NULL
        );
        CloseHandle(hFile);
        if (result) std::wcout << L"\nThe file has been compressed successfully!";
        else Error(10);
        std::wcout << "\n\n"; system("pause");
    }
}

void SparseFile(LPCTSTR filePath) {
    HANDLE hFile = CreateFile(
        filePath,
        GENERIC_WRITE,
        FILE_SHARE_READ | FILE_SHARE_WRITE,
        NULL,
        OPEN_EXISTING,
        FILE_ATTRIBUTE_NORMAL,
        NULL
    );

    if (hFile == INVALID_HANDLE_VALUE) Error(3);
    else {
        DWORD bytesReturned;
        BOOL result = DeviceIoControl(
            hFile,
            FSCTL_SET_SPARSE, 
            NULL, 0,        
            NULL, 0,         
            &bytesReturned,
            NULL
        );
        CloseHandle(hFile);
        if (result) std::wcout << L"\nThe file has been successfully set as sparse!";
        else Error(12);
        std::wcout << "\n\n"; system("pause");
    }
}

void Error(int type) {
    DWORD error;

    error = GetLastError();
    switch (type) {
    case 0:
        if (error == ERROR_ACCESS_DENIED) std::wcout << L"\nError: You do not have administrator rights!" << std::endl;
        else if (error == ERROR_ALREADY_EXISTS) std::wcout << L"\nError: There is already such a folder." << std::endl;
        else std::wcout << L"\nError code: " << error << std::endl;
        break;

    case 1:
        if (error == ERROR_ALREADY_EXISTS) std::wcout << L"\nError: such a directory already exists." << std::endl;
        else if (error == ERROR_PATH_NOT_FOUND) std::wcout << L"\nError: no intermediate path found (create folders one at a time)." << std::endl;
        else std::wcout << L"\nAn error has occurred. Code: " << error << std::endl;
        break;

    case 2:
        if (error == ERROR_DIR_NOT_EMPTY) std::wcout << L"\nError: The folder is not empty!" << std::endl;
        else if (error == ERROR_ACCESS_DENIED) std::wcout << L"\nError: Access is denied (check the folder's rights or occupancy)." << std::endl;
        else if (error == ERROR_PATH_NOT_FOUND) std::wcout << L"\nError: The path was not found." << std::endl;
        else std::wcout << L"\nAn error occurred during deletion. Code: " << error << std::endl;
        break;

    case 3:
        std::wcout << L"\nFile creation/opening error: " << error << std::endl;
        break;

    case 4:
        if (error == ERROR_FILE_EXISTS) std::wcout << L"\nError: A file with that name already exists in the destination folder." << std::endl;
        else if (error == ERROR_FILE_NOT_FOUND) std::wcout << L"\nError: The source file was not found." << std::endl;
        else std::wcout << L"\nA copy error. Code:" << error << std::endl;
        break;

    case 5:
        if (error == ERROR_ACCESS_DENIED) std::wcout << L"\nError: The file is occupied or access is denied." << std::endl;
        else if (error == ERROR_ALREADY_EXISTS) std::wcout << L"\nError: The file already exists (and has not been replaced)." << std::endl;
        else if (error == ERROR_NOT_SAME_DEVICE) std::wcout << L"\nError: Cannot be moved to another disk without a special flag." << std::endl;
        else std::wcout << L"\nMovement error! Code: " << error << std::endl;
        break;

    case 8:
        std::wcout << L"\nError: The object was not found or unavailable. Code: " << error << std::endl;
        break;

    case 9:
        std::wcout << L"\nModification error. Code: " << error << std::endl;
        break;

    case 10:
        std::wcout << L"\nCompression error. Code: " << error << std::endl;
        break;

    case 11:
        std::wcout << L"\nEncryption error. Code: " << error << std::endl;
        break;

    case 12:
        std::wcout << L"\Sparse error. Code: " << error << std::endl;
        break;

    default:
        std::wcout << L"\nError code: " << error << std::endl;
        break;
    }
}
