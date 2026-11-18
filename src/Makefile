CC = gcc
CFLAGS = -Wall -Wextra -std=c11 -Iinc
BUILD_DIR = build

.PHONY: all clean

all: $(BUILD_DIR)/lab4.exe $(BUILD_DIR)/child.exe

$(BUILD_DIR):
	mkdir -p $(BUILD_DIR)

$(BUILD_DIR)/lab4.exe: src/parent.c inc/common.h | $(BUILD_DIR)
	$(CC) $(CFLAGS) -o $@ src/parent.c

$(BUILD_DIR)/child.exe: src/child.c inc/common.h | $(BUILD_DIR)
	$(CC) $(CFLAGS) -o $@ src/child.c

clean:
	del /Q $(BUILD_DIR)\lab4.exe $(BUILD_DIR)\child.exe 2>NUL
