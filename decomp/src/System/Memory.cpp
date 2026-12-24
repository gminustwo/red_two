#include "System/Memory.hpp"

void* MemCopy(void* to, const void* from, u32 size) {
    u8* out = static_cast<u8*>(to);
    const u8* in = static_cast<const u8*>(from);
    while (size--) *out++ = *in++;
    return to;
}

void* MemSet(void* to, u8 value, u32 size) {
    u8* out = static_cast<u8*>(to);
    while (size--) *out++ = value;
    return to;
}

void* MemClear(void* to, u32 size) {
    u8* out = static_cast<u8*>(to);
    while (size--) *out++ = 0;
    return to;
}

s32 MemCompare(const void* a, const void* b, u32 size) {
    const u8* p = static_cast<const u8*>(a);
    const u8* q = static_cast<const u8*>(b);
    while (size--) {
        if (*p < *q) return -1;
        if (*p > *q) return 1;
        p++;
        q++;
    }
    return 0;
}

// Told of memory trouble: (nothing, 3) when there is none left, (nothing, 1) or (nothing, 3) when a leak was found.
// Does nothing in the released game.
BOOL fn_800074F8(void*, s32) { return 1; }
