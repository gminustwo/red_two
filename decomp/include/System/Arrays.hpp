#pragma once

#include "types.h"

// Arrays of objects made with new[]: their number stands in front of them.
typedef void* (*ConstructFn)(void* one);
typedef void* (*DestructFn)(void* one, s16 how);

void* fn_8004D998(void* memory, ConstructFn construct, DestructFn destruct, u32 size, u32 count);
void fn_8004D6EC(void* array, DestructFn destruct);        // destroys them and frees the memory
// The same for an array inside of something else, that has no number in front
void fn_8004D7E0(void* array, ConstructFn construct, DestructFn destruct, u32 size, u32 count);
void fn_8004D768(void* array, DestructFn destruct, u32 size, u32 count);
