#include "common.h"
#include <stdio.h>
#include <string.h>

static void print_windows_error(const char *message) {
    fprintf(stderr, "%s failed (Windows error %lu)\n",
            message, (unsigned long)GetLastError());
}

int main(void) {
    char filename[256];
    char input[NUMBERS_SIZE];
    char mapping_name[64];
    char mapping_file_name[MAX_PATH];
    char temp_path[MAX_PATH];
    char command[512];
    HANDLE file;
    HANDLE mapping;
    HANDLE child_process;
    HANDLE child_thread;
    SharedData *data;
    STARTUPINFOA startup_info;
    PROCESS_INFORMATION process_info;
    DWORD exit_code;

    printf("Enter output filename: ");
    if (fgets(filename, sizeof(filename), stdin) == NULL) {
        fprintf(stderr, "Could not read filename.\n");
        return 1;
    }
    filename[strcspn(filename, "\r\n")] = '\0';
    if (filename[0] == '\0' || strchr(filename, '"') != NULL) {
        fprintf(stderr, "Filename is empty or contains a quote.\n");
        return 1;
    }

    printf("Enter numbers (space-separated): ");
    if (fgets(input, sizeof(input), stdin) == NULL) {
        fprintf(stderr, "Could not read numbers.\n");
        return 1;
    }
    if (strchr(input, '\n') == NULL && !feof(stdin)) {
        fprintf(stderr, "Input is too long (maximum %d characters).\n", NUMBERS_SIZE - 1);
        return 1;
    }

    snprintf(mapping_name, sizeof(mapping_name), "Local\\Lab4Mapping%lu",
             (unsigned long)GetCurrentProcessId());

    if (GetTempPathA(sizeof(temp_path), temp_path) == 0 ||
        GetTempFileNameA(temp_path, "l4", 0, mapping_file_name) == 0) {
        print_windows_error("Create temporary file name");
        return 1;
    }

    file = CreateFileA(mapping_file_name, GENERIC_READ | GENERIC_WRITE,
                       FILE_SHARE_READ | FILE_SHARE_WRITE, NULL, OPEN_EXISTING,
                       FILE_ATTRIBUTE_TEMPORARY, NULL);
    if (file == INVALID_HANDLE_VALUE) {
        print_windows_error("CreateFile");
        DeleteFileA(mapping_file_name);
        return 1;
    }

    LARGE_INTEGER file_size;
    file_size.QuadPart = sizeof(SharedData);
    if (!SetFilePointerEx(file, file_size, NULL, FILE_BEGIN) || !SetEndOfFile(file)) {
        print_windows_error("Set file size");
        CloseHandle(file);
        DeleteFileA(mapping_file_name);
        return 1;
    }

    mapping = CreateFileMappingA(file, NULL, PAGE_READWRITE,
                                 0, (DWORD)sizeof(SharedData), mapping_name);
    if (mapping == NULL) {
        print_windows_error("CreateFileMapping");
        CloseHandle(file);
        DeleteFileA(mapping_file_name);
        return 1;
    }

    data = (SharedData *)MapViewOfFile(mapping, FILE_MAP_ALL_ACCESS, 0, 0,
                                       sizeof(SharedData));
    if (data == NULL) {
        print_windows_error("MapViewOfFile");
        CloseHandle(mapping);
        CloseHandle(file);
        DeleteFileA(mapping_file_name);
        return 1;
    }

    memset(data, 0, sizeof(SharedData));
    strcpy(data->numbers, input);

    snprintf(command, sizeof(command), "build\\child.exe \"%s\" \"%s\"",
             mapping_name, filename);
    ZeroMemory(&startup_info, sizeof(startup_info));
    startup_info.cb = sizeof(startup_info);
    ZeroMemory(&process_info, sizeof(process_info));

    if (!CreateProcessA(NULL, command, NULL, NULL, FALSE, 0, NULL, NULL,
                        &startup_info, &process_info)) {
        print_windows_error("CreateProcess");
        UnmapViewOfFile(data);
        CloseHandle(mapping);
        CloseHandle(file);
        DeleteFileA(mapping_file_name);
        return 1;
    }

    child_process = process_info.hProcess;
    child_thread = process_info.hThread;
    if (WaitForSingleObject(child_process, INFINITE) == WAIT_FAILED) {
        print_windows_error("WaitForSingleObject");
        CloseHandle(child_thread);
        CloseHandle(child_process);
        UnmapViewOfFile(data);
        CloseHandle(mapping);
        CloseHandle(file);
        DeleteFileA(mapping_file_name);
        return 1;
    }

    if (!GetExitCodeProcess(child_process, &exit_code)) {
        print_windows_error("GetExitCodeProcess");
        CloseHandle(child_thread);
        CloseHandle(child_process);
        UnmapViewOfFile(data);
        CloseHandle(mapping);
        CloseHandle(file);
        DeleteFileA(mapping_file_name);
        return 1;
    }

    if (exit_code == 0) {
        printf("Sum: %s\n", data->result);
        printf("Result was written to %s.\n", filename);
    } else {
        fprintf(stderr, "Child process failed (exit code %lu).\n",
                (unsigned long)exit_code);
    }


    // пауза для демонстрации
    printf("\n[TEMP FILE CREATED AT: %s]\n", mapping_file_name);
    system("pause"); 

    CloseHandle(child_thread);
    CloseHandle(child_process);
    UnmapViewOfFile(data);
    CloseHandle(mapping);
    CloseHandle(file);
    DeleteFileA(mapping_file_name);
    return exit_code == 0 ? 0 : 1;
}
