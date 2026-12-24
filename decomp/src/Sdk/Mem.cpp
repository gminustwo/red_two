#include "Sdk/Mem.hpp"

void* fn_80005298(void* data, int value, u32 size) {
    fn_800052C8(data, value, size);
    return data;
}

// Bytes up to an address that divides by 4, then 32 bytes at a time, then 4, then bytes again.
void fn_800052C8(void* data, int value, u32 size) {
    u8* to = static_cast<u8*>(data) - 1;
    u32 all = u8(value);
    u32 count;
    if (size >= 32) {
        count = ~u32(to) & 3;
        if (count) {
            size -= count;
            do *++to = all; while (--count);
        }
        if (all) all |= all << 24 | all << 16 | all << 8;
        u32* words = reinterpret_cast<u32*>(to - 3);
        if ((count = size >> 5) != 0) {
            do {
                words[1] = all;
                words[2] = all;
                words[3] = all;
                words[4] = all;
                words[5] = all;
                words[6] = all;
                words[7] = all;
                *(words += 8) = all;
            } while (--count);
        }
        if ((count = size >> 2 & 7) != 0) {
            do *++words = all; while (--count);
        }
        to = reinterpret_cast<u8*>(words) + 3;
        size &= 3;
    }
    if (size) {
        do *++to = all; while (--size);
    }
}

void* fn_8000538C(void* to, const void* from, u32 size) {
    if (from >= to) {
        const u8* in = static_cast<const u8*>(from) - 1;
        u8* out = static_cast<u8*>(to) - 1;
        for (size++; --size;) *++out = *++in;
    } else {
        const u8* in = static_cast<const u8*>(from) + size;
        u8* out = static_cast<u8*>(to) + size;
        for (size++; --size;) *--out = *--in;
    }
    return to;
}
