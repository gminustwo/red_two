#pragma once

#include "types.h"

// What the compiler and linker wrote about all functions for exceptions, and the fragments of code that are known. Here
// there is one: the game itself. src/Sdk/ThrowException.cpp

struct FunctionEntry {
    u32 mStart;
    u32 mSize;                                  // the top bit: the record itself is in mRecord
    u32 mRecord;                                // else where it is
};

struct ExceptionTable {
    const FunctionEntry* mFirst;
    const FunctionEntry* mEnd;
    char* mCode;
    u32 mCodeSize;                              // 0 ends the list
};

struct Fragment {
    ExceptionTable* mTables;
    void* mToc;                                 // r2
    s32 mUsed;
};

struct FragmentInfo {
    const FunctionEntry* mFirst;
    const FunctionEntry* mEnd;
    char* mCodeBase;                            // both are 0: nothing is moved when the program is loaded
    u32 x0C_;
    char* mDataBase;
    u32 x14_;
    void* mToc;
    s32 mUsed;
};

s32 fn_8004F594(ExceptionTable* tables, void* toc);     // adds a fragment; the answer is its number, -1 if there's no room
void fn_8004F560(s32 id);                       // and takes it out
void fn_8004FC44();                             // the game's own, at the end (src/Sdk/InitExceptions.cpp)
void fn_8004FC78();                             // and at the start
void* fn_8004FC3C();                            // r2
