#include <stdarg.h>
#include <stdio.h>
#include <string.h>

#include "headers/chunk.h"
#include "headers/common.h"
#include "headers/debug.h"
#include "headers/object.h"
#include "headers/memory.h"
#include "headers/vm.h"
#include "headers/compiler.h"
#include "headers/memory.h"
#include "headers/object.h"
#include "headers/value.h"

// declaraing a global VM object in order to avoid passing around a pointer to the VM to all of them
VM vm;

// resets the stack and sets the stackTop pointer to point at 0
static void resetStack() {
    vm.stackTop = vm.stack;
}

// this is a variadic function that takes an arbitrary number of fucntions and passes it to vfprintf() so that the print can be formatted
// the caller can passa format string followed by a number of arguuents just like printf(), the function then formats and prints those arguments
// after reporting the error, we tell the user which line of the code was being executed and when the error occured, we get that via the chunks debug line array
static void runtimeError(const char* format, ...) {
    va_list args;
    va_start(args, format);
    vfprintf(stderr, format, args);
    va_end(args);
    fputs("\n", stderr);

    size_t instruction = vm.ip - vm.chunk->code - 1;
    int line = vm.chunk->lines[instruction];
    fprintf(stderr, "[line %d] in script\n", line);
    resetStack();
}


void initVM() {
    resetStack();
    vm.objects = NULL; // everytime we allocate an Obj we insert it in the list
}

void freeVM() {
    freeObjects();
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

// returns a vlaue from the stack but doesnt pop it, the distance is how far down from the top of the stack to look
// zero is the top, one is one slot down
static Value peek(int distance) {
    return vm.stackTop[-1 - distance];
}

static bool isFalsey(Value value) {
    return IS_NIL(value) || (IS_BOOL(value) && !AS_BOOL(value));
}

static void concatenate() {
    ObjString* b = AS_STRING(pop());
    ObjString* a = AS_STRING(pop());

    int length = a->length + b->length;
    char* chars = ALLOCATE(char, length + 1);
    memcpy(chars, a->chars, a->length);
    memcpy(chars + a->length, b->chars, b->length);
    chars[length] = '\0';

    ObjString* result = takeString(chars, length);
    push(OBJ_VAL(result));
}

static InterpretResult run() {

// reads the byte currently pointed at by ip and then advances the instruction pointer
#define READ_BYTE() (*vm.ip++)
#define READ_CONSTANT() (vm.chunk->constants.values[READ_BYTE()])

// it takes the wrapping macro as an argument then the operator
// first the BINARY_OP micro checks if the 2 operands are numbers, if not it throws a runtime error and returns, then it boxes the 2 operands into the NUMBER type and pushes the valueType of the result of the operation
#define BINARY_OP(valueType, op) \
    do { \
        if (!IS_NUMBER(peek(0)) || !IS_NUMBER(peek(1))) { \
            runtimeError("Operands must be numbers."); \
            return INTERPRET_RUNTIME_ERROR; \
        } \
        double b = AS_NUMBER(pop()); \
        double a = AS_NUMBER(pop()); \
        push(valueType(a op b)); \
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
            // each instruction summons the appropriate value and pushes it onto the stack
            case OP_NIL: push(NIL_VAL); break;
            case OP_TRUE: push(BOOL_VAL(true)); break;
            case OP_FALSE: push(BOOL_VAL(false)); break;
            case OP_EQUAL: {
                Value b = pop();
                Value a = pop();
                push(BOOL_VAL(valuesEqual(a, b)));
                break;
            }
            case OP_NEGATE: {
                // checks if the operand is a number, if not it throws a runtime error, then it unboxes the value we get, then we negate it and box that value then push it onto the stack
                if (!IS_NUMBER(peek(0))) {
                    runtimeError("Operand must be a number");
                    return INTERPRET_RUNTIME_ERROR;
                }
                push(NUMBER_VAL(-AS_NUMBER(pop())));
                break;
            }
            case OP_GREATER: BINARY_OP(BOOL_VAL, >); break;
            case OP_LESS: BINARY_OP(BOOL_VAL, <); break;
            // if both characters are strings they concatenate, if they are numbers it adds them
            case OP_ADD: {
                if (IS_STRING(peek(0)) && IS_NUMBER(peek(1))) {
                    concatenate();
                } else if (IS_NUMBER(peek(0)) && IS_NUMBER(peek(1))) {
                    double b = AS_NUMBER(pop());
                    double a = AS_NUMBER(pop());
                    push(NUMBER_VAL(a + b));
                } else {
                    runtimeError("Operands must be two numbers or two strings");
                    return INTERPRET_RUNTIME_ERROR;
                }
                break;
            }
            case OP_SUBTRACT: {
                BINARY_OP(NUMBER_VAL, -);
                break;
            }
            case OP_MULTIPLY: {
                BINARY_OP(NUMBER_VAL, *);
                break;
            }
            case OP_DIVIDE: {
                BINARY_OP(NUMBER_VAL, /);
                break;
            }
            case OP_NOT:
                // pops the one operand, perofmrs the operation and pushes the result
                push(BOOL_VAL(isFalsey(pop())));
                break;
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