#include <stdio.h>
#include "headers/chunk.h"
#include "headers/common.h"
#include "headers/debug.h"
#include "headers/vm.h"
#include "headers/compiler.h"

// declaraing a global VM object in order to avoid passing around a pointer to the VM to all of them
VM vm;

// resets the stack and sets the stackTop pointer to point at 0
static void resetStack() {
    vm.stackTop = vm.stack;
}


void initVM() {
    resetStack();
}

void freeVM() {

} 

void push(Value value) {
    // stores value in the array element at top of the stack, then we increment the pointer itself to point to the next unusd slot in the array now that the previous slot is occupied
    *vm.stackTop = value;
    vm.stackTop++;
}

Value pop() {
    // move the stack pointer back to get the most rescently used slot in the array, then we look up the value at that index and return it
    // no need to "remove" it from the arrray, moving stackTop down is enough to mark that slot as no longer in use
    vm.stackTop--;
    return *vm.stackTop;
}

static InterpretResult run() {

// reads the byte currently pointed at by ip and then advances the instruction pointer
#define READ_BYTE() (*vm.ip++)
#define READ_CONSTANT() (vm.chunk->constants.values[READ_BYTE()])

// it defines b first befroe a as we are looking backwards since the left gets pushed before the right so the right will be at the top of the stack
#define BINARY_OP(op) \
    do { \
        double b = pop(); \
        double a = pop(); \
        push(a op b); \
    } while (false)

    for (;;) {
        #ifdef DEBUG_TRACE_EXECUTION

            // we loop printing each value into the array, starting at the frist and ending when we reach the top
            printf("        ");
            for (Value* slot = vm.stack; slot < vm.stackTop; slot++) {
                printf("[ ");
                printValue(*slot);
                printf(" ]");
            }

            // since this function takes an integer byte offset, we store the current instruction reference as a direct pointer
            // we first do a little math to convert ip back to a relative offset from the beginning of the bytecode then we disassemble the instruction at that byte
            disassembleInstruction(vm.chunk, (int)(vm.ip - vm.chunk->code));
        #endif
        uint8_t instruction;
        switch (instruction = READ_BYTE()) {;
            case OP_CONSTANT: {
                Value constant = READ_CONSTANT();
                push(constant);
                break;
            }
            case OP_NEGATE: {
                // push the negative value which we get by popping from the stack
                push(-pop());
                break;
            }
            case OP_ADD: {
                BINARY_OP(+);
                break;
            }
            case OP_SUBTRACT: {
                BINARY_OP(-);
                break;
            }
            case OP_MULTIPLY: {
                BINARY_OP(*);
                break;
            }
            case OP_DIVIDE: {
                BINARY_OP(/);
                break;
            }
            case OP_RETURN: {
                printValue(pop());
                printf("\n");
                return INTERPRET_OK;
            }
        }
    }

#undef READ_BYTE
#undef READ_CONSTANT
#undef BINARY_OP
}

InterpretResult interpret(const char* source) {
    // create a new chunk and pass it over to the compiler
    Chunk chunk;
    initChunk(&chunk);

    // if it doenst compile it frees the chunk and returns an error
    if (!compile(source, &chunk)) {
        freeChunk(&chunk);
        return INTERPRET_COMPILE_ERROR;
    }

    // sends the completed chunk to the vm for it to be executed
    vm.chunk = &chunk;
    vm.ip = vm.chunk->code;

    InterpretResult result = run();

    freeChunk(&chunk);
    return result;
}