#pragma once

#include "types.h"

// The processor's own registers, one function each.

u32 PPCMfmsr();
void PPCMtmsr(u32 value);
u32 PPCMfhid0();
u32 PPCMfl2cr();
void PPCMtl2cr(u32 value);
void PPCMtdec(u32 value);
void PPCSync();                             // an `sc` instruction, whose handler waits for all writes
void PPCHalt();                             // never returns
u32 PPCMfhid2();
void PPCMthid2(u32 value);
u32 PPCMfwpar();
void PPCMtwpar(u32 value);

// Waits until everything before it is done.
#ifdef __MWERKS__
#define PPC_SYNC() asm { sync }
#else
#define PPC_SYNC() __builtin_ppc_sync()
#endif
