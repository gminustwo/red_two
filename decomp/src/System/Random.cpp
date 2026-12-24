#include "System/Random.hpp"

s32 gRandom;

// Four rounds that mix two words like the cipher DES does, only simpler; from Numerical Recipes in C, "psdes".
const u32 kDesXor[4] = {0xBAA96887, 0x1E17D32C, 0x03BCDC3C, 0x0F33D1B2};
const u32 kDesXor2[4] = {0x4B0F3B58, 0xE874F0C3, 0x6955C5A6, 0x55A7CA46};

static inline s32 Next() {
    const s32 high = gRandom / 127773;
    const s32 low = gRandom - high * 127773;
    if ((gRandom = low * 16807 - high * 2836) < 0) gRandom += 0x7FFFFFFF;
    return gRandom;
}

void RandomSeed(s32 seed) {
    if (seed)
        gRandom = seed;
    else
        gRandom = 0x75BD924;
}

s32 Random() { return Next(); }

s32 RandomUpTo(s32 last) { return Next() % (last + 1); }

s32 RandomRange(s32 first, s32 last) { return first + Next() % (last - first + 1); }

static inline f32 NextFloat() { return Next() * (1.0f / 2147483647.0f); }

f32 RandomFloat() { return NextFloat(); }

f32 RandomFloatUpTo(f32 last) { return last * NextFloat(); }

f32 RandomFloatRange(f32 first, f32 last) { return first + (last - first) * NextFloat(); }

f32 RandomFloatAround(f32 size) { return -size + 2.0f * size * NextFloat(); }

void PseudoDes(u32* left, u32* right) {
    u32 mixed, sum, old, high = 0, low = 0;                 // set to 0 in the book as well
    for (u32 i = 0; i < 4; i++) {
        mixed = (old = *right) ^ kDesXor[i];
        low = mixed & 0xFFFF;
        high = mixed >> 16;
        sum = low * low + ~(high * high);
        *right = *left ^ (((mixed = sum >> 16 | (sum & 0xFFFF) << 16) ^ kDesXor2[i]) + low * high);
        *left = old;
    }
}
