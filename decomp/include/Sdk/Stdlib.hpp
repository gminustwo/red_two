#pragma once

#include "types.h"

// The C library's memory and the end of the program: src/Sdk/Alloc.cpp, Abort.cpp and AbortExit.cpp. The game has its own memory
// (System/Heap.hpp); only the unpacker's leftovers ask here.
void* fn_8004FFA4(u32 items, u32 size);         // calloc
void fn_80050054(void* memory);                 // free

void fn_8004FE44();                             // abort
void fn_8004FD38(int status);                   // exit
void fn_8004FCB8(int status);                   // the second half of it: no destructors
void fn_80050D28();                             // would close all files
void ExitProcess();
