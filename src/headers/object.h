#ifndef clox_object_h
#define clox_object_h

#include "common.h"
#include "value.h"

#define OBJ_TYPE(value)     (AS_OBJ(value)->type)

// checks if the provided value is a string
#define IS_STRING(value)    isObjType(value, OBJ_STRING)

// take a value that is expected to contain a pointer to a valid ObjString on the heap
#define AS_STRING(value)    ((ObjString*)AS_OBJ(value)) // returns ObjString* pointer
#define AS_CSTRING(value)   (((ObjString*)AS_OBJ(value))->chars) // returns the character array itself

// all heap-allocated types/ Objects
typedef enum {
    OBJ_STRING,
} ObjType;

// struct definitions for Objects
struct Obj {
    ObjType type; // tag field that identifies what kind of object it is
    struct Obj* next; // stores a pointer to the head of the linked list ( the one that tracks every referenced object)
};

struct ObjString {
    Obj obj;
    int length;
    char* chars;
};

ObjString* takeString(char* chars, int length);
ObjString* copyString(const char* chars, int lenth);
void printObject(Value value);

static inline bool isObjType(Value value, ObjType type) {
    return IS_OBJ(value) && AS_OBJ(value)->type == type;
}

#endif