#include "common.h"
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int write_result(const char *filename, const char *result) {
    FILE *file = fopen(filename, "w");
    if (file == NULL) {
        perror("fopen");
        return 1;
    }

    if (fprintf(file, "Sum: %s\n", result) < 0) {
        perror("fprintf");
        fclose(file);
        return 1;
    }
    if (fclose(file) != 0) {
        perror("fclose");
        return 1;
    }
    return 0;
}

int main(int argc, char *argv[]) {
    HANDLE mapping;
    SharedData *data;
    char *position;
    char *end;
    float sum = 0.0f;
    int numbers_count = 0;

    if (argc != 3) {
        fprintf(stderr, "Usage: child.exe <mapping name> <output file>\n");
        return 1;
    }

    mapping = OpenFileMappingA(FILE_MAP_ALL_ACCESS, FALSE, argv[1]);
    if (mapping == NULL) {
        fprintf(stderr, "OpenFileMapping failed (Windows error %lu)\n",
                (unsigned long)GetLastError());
        return 1;
    }

    data = (SharedData *)MapViewOfFile(mapping, FILE_MAP_ALL_ACCESS, 0, 0,
                                       sizeof(SharedData));
    if (data == NULL) {
        fprintf(stderr, "MapViewOfFile failed (Windows error %lu)\n",
                (unsigned long)GetLastError());
        CloseHandle(mapping);
        return 1;
    }

    position = data->numbers;
    while (*position != '\0') {
        while (*position == ' ' || *position == '\t' ||
               *position == '\r' || *position == '\n') {
            position++;
        }
        if (*position == '\0') {
            break;
        }

        errno = 0;
        sum += strtof(position, &end);
        if (end == position || errno == ERANGE) {
            fprintf(stderr, "Input contains an invalid number.\n");
            UnmapViewOfFile(data);
            CloseHandle(mapping);
            return 1;
        }
        position = end;
        numbers_count++;
    }

    if (numbers_count == 0) {
        fprintf(stderr, "No numbers were entered.\n");
        UnmapViewOfFile(data);
        CloseHandle(mapping);
        return 1;
    }

    snprintf(data->result, RESULT_SIZE, "%.2f", sum);
    if (write_result(argv[2], data->result) != 0) {
        UnmapViewOfFile(data);
        CloseHandle(mapping);
        return 1;
    }

    UnmapViewOfFile(data);
    CloseHandle(mapping);
    return 0;
}
