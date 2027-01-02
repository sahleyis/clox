#ifndef clox_memory_h
#define clox_memory_h

#include "common.h"
#include "object.h"

#define ALLOCATE(type, count) \
    (type*)reallocate(NULL, 0, sizeof(type) * (count))

#define FREE(type, pointer) reallocate(pointer, sizeof(type), 0); // resiszes an allocation down to zero btes

// a macro that pastes the code after the end of the parameter wherever it sees GROW_CAPACITY
// it replaces the capacity with the value that capacity was passed into
#define GROW_CAPACITY(capacity) \
 ((capacity) < 8 ? 8 : (capacity) * 2)

// grows an array and reallocates the memory using the reallocate function
#define GROW_ARRAY(type, pointer, oldCount, newCount) \
(type*)reallocate(pointer, sizeof(type) * (oldCount), \
sizeof(type) * (newCount))

// frees memory by passing in zero for the new size
#define FREE_ARRAY(type, pointer, oldCount) \
reallocate(pointer, sizeof(type) * (oldCount), 0);

// declaration for the reallocate function
void* reallocate(void* pointer, size_t oldSize, size_t newSize);
void freeObjects();

#endif