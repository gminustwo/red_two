#pragma once

#include "types.h"

// The program's side of the debugger on the development hardware ("Metrowerks Target Resident Kernel"), the part that
// lies with the start-up code: src/Sdk/TrkVectors.cpp, 0x80003320 up to 0x80005298. The rest starts at 0x80048F8C.

void* fn_80003320(void* to, const void* from, u32 size);        // memcpy
void fn_80005278();                                             // the vector of a reset: starts all of it again
