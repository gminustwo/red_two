#pragma once

#include "types.h"

// The C library's random numbers, 0x80052E9C up to 0x80052EC8.
s32 fn_80052EA4();                                              // rand: 0 to 32767
void fn_80052E9C(u32 seed);                                     // srand
