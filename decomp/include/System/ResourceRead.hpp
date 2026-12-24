#pragma once

#include "types.h"

// Resources by name, loaded and unloaded in one go.

u32 ResourceSize(const char* name);                                     // 0 if there is no such file
void* ResourceRead(const char* name, u32 heapFlags, u32 skip);          // all but the first bytes, in memory of its own
bool ResourceReadPart(const char* name, void* to, u32 start, s32 length);
