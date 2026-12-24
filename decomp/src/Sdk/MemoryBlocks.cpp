#include "Sdk/String.hpp"

// Copies a block that may overlap itself
void* fn_800510DC(void* to, const void* from, u32 size) {
    const int backward = reinterpret_cast<u32>(from) < reinterpret_cast<u32>(to);
    if (size >= 32) {
        if ((reinterpret_cast<u32>(to) ^ reinterpret_cast<u32>(from)) & 3) {
            if (!backward)
                fn_80051268(to, from, size);
            else
                fn_800511B8(to, from, size);
        } else {
            if (!backward)
                fn_800513D8(to, from, size);
            else
                fn_8005132C(to, from, size);
        }
        return to;
    }
    if (!backward) {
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

const void* fn_800510B0(const void* data, int value, u32 size) {
    const u32 wanted = static_cast<u8>(value);
    const u8* at = static_cast<const u8*>(data) - 1;
    for (size++; --size;)
        if (*++at == wanted) return at;
    return nullptr;
}

s32 fn_8005106C(const void* a, const void* b, u32 size) {
    const u8* one = static_cast<const u8*>(a) - 1;
    const u8* two = static_cast<const u8*>(b) - 1;
    for (size++; --size;)
        if (*++one != *++two) return *one < *two ? -1 : 1;
    return 0;
}
