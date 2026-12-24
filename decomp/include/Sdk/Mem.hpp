#pragma once

#include "types.h"

// The C library's memory functions: src/Sdk/Mem.cpp, 0x80005298 up to 0x800053DC. They lie with the start-up code.
void* fn_80005298(void* data, int value, u32 size);             // memset
void fn_800052C8(void* data, int value, u32 size);              // what memset does, without its result
void* fn_8000538C(void* to, const void* from, u32 size);        // memcpy, but the two may overlap
