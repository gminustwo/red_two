#include "Sdk/String.hpp"

// Four bytes at a time: one of them is 0 (or above 0x80) if (word + sLess) & sTop isn't 0.
u32 gStringTop = 0x80808080;
u32 gStringLess = 0xFEFEFEFF;

u32 fn_800531C8(const char* text) {
    u32 length = 0xFFFFFFFF;
    const u8* at = reinterpret_cast<const u8*>(text) - 1;
    do length++; while (*++at);
    return length;
}

char* fn_80053114(char* to, const char* from) {
    u8* out = reinterpret_cast<u8*>(to);
    const u8* in = reinterpret_cast<const u8*>(from);
    u32 word;
    u32 less, top, sum;
    u32 odd;
    if ((u32(out) & 3) != (odd = u32(in) & 3)) goto bytes;
    if (odd) {
        if (!(*out = *in)) return to;
        for (odd = 3 - odd; odd; odd--) {
            if (!(*++out = *++in)) return to;
        }
        out++;
        in++;
    }
    word = *reinterpret_cast<const u32*>(in);
    less = gStringLess;
    top = gStringTop;
    sum = word + less;
    sum &= top;
    if (!sum) {
        out -= 4;
        do {
            *reinterpret_cast<u32*>(out += 4) = word;
            word = *reinterpret_cast<const u32*>(in += 4);
            sum = word + less;
            sum &= top;
        } while (!sum);
        out += 4;
    }
bytes:
    if (!(*out = *in)) return to;
    while ((*++out = *++in) != 0) {}
    return to;
}

char* fn_800530D0(char* to, const char* from, u32 size) {
    const u8* in = reinterpret_cast<const u8*>(from) - 1;
    u8* out = reinterpret_cast<u8*>(to) - 1;
    size++;
    while (--size) {
        if (!(*++out = *++in)) {
            while (--size) *++out = 0;
            break;
        }
    }
    return to;
}

int fn_80052FAC(const char* a, const char* b) {
    const u8* left = reinterpret_cast<const u8*>(a);
    const u8* right = reinterpret_cast<const u8*>(b);
    u32 x = *left, y = *right;
    u32 odd;
    u32 less, top, sum;
    int way;
    if (x - y) return x - y;
    if ((odd = u32(left) & 3) != (u32(right) & 3)) goto bytes;
    if (odd) {
        if (!x) return 0;
        for (odd = 3 - odd; odd; odd--) {
            x = *++left;
            y = *++right;
            if ((way = x - y) != 0) return way;
            if (!x) return 0;
        }
        left++;
        right++;
    }
    x = *reinterpret_cast<const u32*>(left);
    less = gStringLess;
    top = gStringTop;
    y = *reinterpret_cast<const u32*>(right);
    sum = x + less;
    if (!(sum & top)) {
        while (x == y) {
            x = *reinterpret_cast<const u32*>(left += 4);
            y = *reinterpret_cast<const u32*>(right += 4);
            sum = x + less;
            if (sum & top) goto last;
        }
        return x > y ? 1 : -1;
    }
last:
    x = *left;
    y = *right;
    if (x - y) return x - y;
bytes:
    if (!x) return 0;
    for (;;) {
        x = *++left;
        y = *++right;
        if (x - y) return x - y;
        if (!x) return 0;
    }
}

const char* fn_80052F7C(const char* text, int c) {
    const u8* at = reinterpret_cast<const u8*>(text) - 1;
    const u32 wanted = u8(c);
    u32 one;
    while ((one = *++at) != 0) {
        if (one == wanted) return reinterpret_cast<const char*>(at);
    }
    return wanted ? nullptr : reinterpret_cast<const char*>(at);
}
