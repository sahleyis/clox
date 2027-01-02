#include <stdio.h>
#include <string.h>

#include "headers/memory.h"
#include "headers/object.h"
#include "headers/value.h"
#include "headers/vm.h"

#define ALLOCATE_OBJ(type, objectType) \
    (type*)allocateObject(sizeof(type), objectType)



// alllocates an object of the given size on the heap
static Obj* allocateObject(size_t size, ObjType type) {
    Obj* object = (Obj*)reallocate(NULL, 0, size);
    // initialises the objects state, right now its only the type tag
    object->type = type;
    object->next = vm.objects;
    vm.objects = object;
    return object;
}

// creates a new ObjString on the heap then initializes its fields
static ObjString* allocateString(char* chars, int length) {
    ObjString* string = ALLOCATE_OBJ(ObjString, OBJ_STRING);
    string->length = length;
    string->chars = chars;
    return string;
}

// takes ownership of its given string instead of creating a copy of the characters on the heap that the ObjStirng can own
ObjString* takeString(char* chars, int length) {
    return allocateString(chars, length);
}

ObjString* copyString(const char* chars, int length) {
    // allocate the new array on the heap, big enough for the strings characters and the trailing terminator using the ALLOCATE macro
    char* heapChars = ALLOCATE(char, length + 1);
    // copy over the characters from the lexeme and terminate it
    memcpy(heapChars, chars, length);
    heapChars[length] = '\0';
    return allocateString(heapChars, length);
}

// prints object but right now we only have a case for strings
void printObject(Value value) {
    switch (OBJ_TYPE(value)) {
        case OBJ_STRING: 
            printf("%s", AS_CSTRING(value));
            break;
    }
}