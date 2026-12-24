#pragma once

#include "types.h"

// The console's hardware registers, as arrays of the width they are read and written in. An index is an offset divided by
// that width. CodeWarrior can put a variable at an address.
#ifdef __MWERKS__
volatile u16 gViRegs[59] : 0xCC002000;      // the picture's timing
volatile u32 gPiRegs[12] : 0xCC003000;      // interrupts and resets
volatile u16 gMiRegs[64] : 0xCC004000;      // main memory's protection
volatile u16 gDspRegs[32] : 0xCC005000;     // the sound chip and its memory
volatile u32 gDiRegs[16] : 0xCC006000;      // the disc drive
volatile u32 gSiRegs[64] : 0xCC006400;      // the controllers
volatile u32 gExiRegs[16] : 0xCC006800;     // memory cards, clock and network
volatile u32 gAiRegs[8] : 0xCC006C00;       // sound streamed from the disc
#else
#define gViRegs reinterpret_cast<volatile u16*>(0xCC002000)
#define gPiRegs reinterpret_cast<volatile u32*>(0xCC003000)
#define gMiRegs reinterpret_cast<volatile u16*>(0xCC004000)
#define gDspRegs reinterpret_cast<volatile u16*>(0xCC005000)
#define gDiRegs reinterpret_cast<volatile u32*>(0xCC006000)
#define gSiRegs reinterpret_cast<volatile u32*>(0xCC006400)
#define gExiRegs reinterpret_cast<volatile u32*>(0xCC006800)
#define gAiRegs reinterpret_cast<volatile u32*>(0xCC006C00)
#endif
