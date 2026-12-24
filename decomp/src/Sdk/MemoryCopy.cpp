#include "Sdk/String.hpp"

// The copies behind memmove, for 32 bytes and more. "Aligned": both blocks are off a word by the same amount.

#define NEXT_WORD(at) (*reinterpret_cast<u32*>((at) += 4))
#define NEXT_WORD_OF(at) (*reinterpret_cast<const u32*>((at) += 4))
#define LAST_WORD(at) (*reinterpret_cast<u32*>((at) -= 4))
#define LAST_WORD_OF(at) (*reinterpret_cast<const u32*>((at) -= 4))

void fn_800513D8(void* to, const void* from, u32 size) {
    const u8* in = static_cast<const u8*>(from);
    u8* out = static_cast<u8*>(to);
    u32 count = -reinterpret_cast<u32>(out) & 3;
    in--;
    out--;
    if (count) {
        size -= count;
        do {
            *++out = *++in;
        } while (--count);
    }
    in -= 3;
    out -= 3;
    count = size >> 5;
    if (count) {
        do {
            NEXT_WORD(out) = NEXT_WORD_OF(in);
            NEXT_WORD(out) = NEXT_WORD_OF(in);
            NEXT_WORD(out) = NEXT_WORD_OF(in);
            NEXT_WORD(out) = NEXT_WORD_OF(in);
            NEXT_WORD(out) = NEXT_WORD_OF(in);
            NEXT_WORD(out) = NEXT_WORD_OF(in);
            NEXT_WORD(out) = NEXT_WORD_OF(in);
            NEXT_WORD(out) = NEXT_WORD_OF(in);
        } while (--count);
    }
    count = size >> 2 & 7;
    if (count) {
        do {
            NEXT_WORD(out) = NEXT_WORD_OF(in);
        } while (--count);
    }
    in += 3;
    out += 3;
    size &= 3;
    if (size) {
        do {
            *++out = *++in;
        } while (--size);
    }
}

void fn_8005132C(void* to, const void* from, u32 size) {
    const u8* in = static_cast<const u8*>(from);
    u8* out = static_cast<u8*>(to);
    in += size;
    out += size;
    u32 count = reinterpret_cast<u32>(out) & 3;
    if (count) {
        size -= count;
        do {
            *--out = *--in;
        } while (--count);
    }
    count = size >> 5;
    if (count) {
        do {
            LAST_WORD(out) = LAST_WORD_OF(in);
            LAST_WORD(out) = LAST_WORD_OF(in);
            LAST_WORD(out) = LAST_WORD_OF(in);
            LAST_WORD(out) = LAST_WORD_OF(in);
            LAST_WORD(out) = LAST_WORD_OF(in);
            LAST_WORD(out) = LAST_WORD_OF(in);
            LAST_WORD(out) = LAST_WORD_OF(in);
            LAST_WORD(out) = LAST_WORD_OF(in);
        } while (--count);
    }
    count = size >> 2 & 7;
    if (count) {
        do {
            LAST_WORD(out) = LAST_WORD_OF(in);
        } while (--count);
    }
    size &= 3;
    if (size) {
        do {
            *--out = *--in;
        } while (--size);
    }
}

// Not aligned to each other: words put together from two
void fn_80051268(void* to, const void* from, u32 size) {
    const u8* in = static_cast<const u8*>(from);
    u8* out = static_cast<u8*>(to);
    u32 count = -reinterpret_cast<u32>(out) & 3;
    in--;
    out--;
    if (count) {
        size -= count;
        do {
            *++out = *++in;
        } while (--count);
    }
    const u32 off = reinterpret_cast<u32>(in + 1) & 3;
    const u32 left = reinterpret_cast<u32>(in + 1) << 3 & 0x18;
    const u32 right = 32 - left;
    in = in - off - 3;
    out -= 3;
    count = size >> 3;
    u32 one = NEXT_WORD_OF(in);
    u32 two;
    do {
        two = NEXT_WORD_OF(in);
        NEXT_WORD(out) = one << left | two >> right;
        one = NEXT_WORD_OF(in);
        NEXT_WORD(out) = two << left | one >> right;
    } while (--count);
    if (size & 4) {
        two = NEXT_WORD_OF(in);
        NEXT_WORD(out) = one << left | two >> right;
    }
    in += 3;
    out += 3;
    size &= 3;
    if (size) {
        in -= 4 - off;
        do {
            *++out = *++in;
        } while (--size);
    }
}

void fn_800511B8(void* to, const void* from, u32 size) {
    const u8* in = static_cast<const u8*>(from);
    u8* out = static_cast<u8*>(to);
    in += size;
    out += size;
    u32 count = reinterpret_cast<u32>(out) & 3;
    if (count) {
        size -= count;
        do {
            *--out = *--in;
        } while (--count);
    }
    const u32 left = reinterpret_cast<u32>(in) << 3 & 0x18;
    const u32 off = reinterpret_cast<u32>(in) & 3;
    const u32 right = 32 - left;
    in += 4 - off;
    u32 two = LAST_WORD_OF(in);
    count = size >> 3;
    u32 one;
    do {
        one = LAST_WORD_OF(in);
        LAST_WORD(out) = one << left | two >> right;
        two = LAST_WORD_OF(in);
        LAST_WORD(out) = two << left | one >> right;
    } while (--count);
    if (size & 4) {
        one = LAST_WORD_OF(in);
        LAST_WORD(out) = one << left | two >> right;
    }
    size &= 3;
    if (size) {
        in += off;
        do {
            *--out = *--in;
        } while (--size);
    }
}
