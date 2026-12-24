#pragma once

#include "types.h"

// What runs before main: src/Sdk/Start.cpp, 0x80003100 up to 0x80003320.

struct StartCopy {                              // a part of the program that may have to move
    void* mFrom;
    void* mTo;
    u32 mSize;                                  // 0: the end of the table
};

struct StartClear {                             // variables that start as 0
    void* mData;
    u32 mSize;
};

extern const StartCopy gStartCopies[];          // made by the linker: every part lies where it should be
extern const StartClear gStartClears[];
extern u8 lbl_800AC1D8[];                       // the top of the main stack, where it begins,
extern u8 lbl_8009C1D4[];                       // and its far end
extern u8 lbl_8009EA20[];                       // what r2 points to: small constants
extern u8 lbl_8009ADA0[];                       // what r13 points to: small variables

void __start();                                 // the program's first instruction
void InitRegisters();
void InitData();
void InitHardware();
void CodeFlush(void* code, u32 size);           // new instructions: to memory, and out of the instruction cache
