#ifndef clox_vm_h
#define clox_vm_h

#include "chunk.h"
#include "value.h"

// the Stack_MAX macro, our vm fixed stack size
#define STACK_MAX 256

// takes in a chunk of code and runs it
typedef struct {
    Chunk* chunk;
    uint8_t* ip;

    // a raw C array
    Value stack[STACK_MAX];

    // a direct pointer to the top of the stack since its faster to dereference the pointer then calculate the offset from the index
    Value* stackTop;
    Obj* objects;
} VM;

typedef enum {
    INTERPRET_OK,
    INTERPRET_COMPILE_ERROR,
    INTERPRET_RUNTIME_ERROR,
} InterpretResult;

extern VM vm;

// function declarations for its init function and freeing the mmeory from the VM
void initVM();
void freeVM();
InterpretResult interpret(const char* source);

void push(Value value);
Value pop();

#endif