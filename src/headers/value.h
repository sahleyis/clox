#ifndef clox_value_h
#define clox_value_h

#include "common.h"

// forward declared structs for Objects
typedef struct Obj Obj;
typedef struct ObjString ObjString;

// enuum of value types
typedef enum {
    VAL_BOOL,
    VAL_NIL,
    VAL_NUMBER,
    VAL_OBJ, // this is for all values whose state lives on the heap
} ValueType;

// stores a type and uses a union to save memory, a union is the size of its largest field, it looks like a struct except all of its fields overlap in memory
typedef struct {
    ValueType type;
    union {
        bool boolean;
        double number;
        Obj* obj;
    } as;
} Value;


// checks the type of a variable
#define IS_BOOL(value) ((value).type == VAL_BOOL)
#define IS_NIL(value)  ((value).type == VAL_NIL)
#define IS_NUMBER(value) ((value).type == VAL_NUMBER)
#define IS_OBJ(value)   ((value).type == VAL_OBJ) // evaluates true if the given value is an Obj

// unboxes the raw C value out of the Value rapper to perform native C operations ( math or if checks ). they dont check type so we have to be sure it is the correct type
#define AS_BOOL(value)  ((value).as.boolean)
#define AS_NUMBER(value) ((value).as.number)
#define AS_OBJ(value)   ((value).as.obj) // extracts the Obj pointer from the value 

// box a raw C value into a proper tagged Value struct
#define BOOL_VAL(value)  ((Value){VAL_BOOL, {.boolean = value}})
#define NIL_VAL          ((Value){VAL_NIL, {.number = 0}})
#define NUMBER_VAL(value) ((Value){VAL_NUMBER, {.number = value}})
#define OBJ_VAL(object)   ((Value){VAL_OBJ, {.obj = (Obj*)object}})  // takes a bare Obj pointer and wrapes it in a full Value


// defines a dynamic array structure that holds a list/array of values/constants
// the instruction to load a constant looks up the value by index in this array, it needs to be dynamic since the compiler wont know how big the array is
typedef struct {
    int capacity;
    int count;
    Value* values;
} ValueArray;


bool valuesEqual(Value a, Value b);
void initValueArray(ValueArray* array);
void writeValueArray(ValueArray* array, Value value);
void freeValueArray(ValueArray* array);
void printValue(Value value);
#endif