#pragma once

#include "Sdk/GX.hpp"
#include "types.h"

// (0x7FD2B934 to 0x7FD2BC68) The memory through which the graphics commands go to the chip: a level has its own, larger one.
// Parts of it can be lent out, since not every scene fills it.

void fn_7FD2B934(u32 size);                 // makes the level's, and uses it
void fn_7FD2B9D8();                         // frees it: the game's first one again
u8* fn_7FD2BA18(u32* size);                 // lends the whole of it, null when it cannot
void fn_7FD2BAA4();                         // and gives it back
void* fn_7FD2BAE0(u32 size);                // lends the end of it: the commands go through the rest
void fn_7FD2BB6C(void* memory);             // and gives it back
void DrawFifoUse(GXFifoObj* fifo);          // once the chip has done everything in the old one
