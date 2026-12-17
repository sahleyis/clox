#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "headers/common.h"
#include "headers/chunk.h"
#include "headers/debug.h"
#include "headers/vm.h"


static void repl() {
    char line[1024];
    for (;;) {
        printf("> ");

        if (!fgets(line, sizeof(line), stdin)) {
            printf("\n");
            break;
        }

        interpret(line);
    }
}

static char* readFile(const char* path) {

    // opening up the file
    FILE* file = fopen(path, "rb");
    
    // if we fail to open the file
    if (file == NULL) {
        fprintf(stderr, "Could not open file \"%s\".\n", path);
        exit(74);
    }

    // seaking to the very end of the file and using ftell to see how many bytes away we are from the start and rewind to the beginning
    // this is to get the file size and allocate a big enough string to read the whole file
    fseek(file, 0L, SEEK_END);
    size_t fileSize = ftell(file);
    rewind(file);

    // allocate a string of that size ( size + 1 due to the null byte ) and read the whole file in a single batch
    char* buffer  = (char*)malloc(fileSize + 1);
    // incase the buffer fails 
    if (buffer == NULL) {
        fprintf(stderr, "Not enough memory to read \%s\".\n", path);
        exit(74);
    }
    size_t bytesRead = fread(buffer, sizeof(char), fileSize, file);
    // incase the read itself fails
    if (bytesRead < fileSize) {
        fprintf(stderr, "Could not read file \"%s\".\n", path);
        exit(74);
    }
    buffer[bytesRead] = '\0';

    fclose(file);
    return buffer;
}

static void runFile(const char* path) {
    char* source = readFile(path);
    InterpretResult result = interpret(source);
    free(source);

    if (result == INTERPRET_COMPILE_ERROR) {
        exit(65);
    }

    if (result == INTERPRET_RUNTIME_ERROR) {
        exit(70);
    }
}

int main(int argc, const char* argv[]) {

    initVM();

    if (argc == 1) {
        repl();
    } else if (argc == 2) {
        runFile(argv[1]);
    } else {
        fprintf(stderr, "Usage: clox [path]\n");
        exit(64);
    }

    freeVM();

    return 0;
}