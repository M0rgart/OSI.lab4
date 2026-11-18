#ifndef COMMON_H
#define COMMON_H

#include <windows.h>

#define NUMBERS_SIZE 2048
#define RESULT_SIZE 128

typedef struct {
    char numbers[NUMBERS_SIZE];
    char result[RESULT_SIZE];
} SharedData;

#endif
