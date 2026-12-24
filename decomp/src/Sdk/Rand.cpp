#include "Sdk/Random.hpp"

u32 gRandomSeed = 1;

void fn_80052E9C(u32 seed) { gRandomSeed = seed; }

s32 fn_80052EA4() {
    gRandomSeed = gRandomSeed * 1103515245 + 12345;
    return gRandomSeed >> 16 & 0x7FFF;
}
