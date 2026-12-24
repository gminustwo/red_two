#pragma once

#include "Sdk/OS.hpp"
#include "types.h"

// Plain byte loops; copies run upwards. The first three return `to`.
void* MemCopy(void* to, const void* from, u32 size);
void* MemSet(void* to, u8 value, u32 size);
void* MemClear(void* to, u32 size);
s32 MemCompare(const void* a, const void* b, u32 size);     // -1, 0 or 1

BOOL fn_800074F8(void*, s32);
