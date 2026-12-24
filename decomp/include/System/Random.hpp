#pragma once

#include "types.h"

// Random numbers: x = 16807 * x mod (2^31 - 1), after Park and Miller.
extern s32 gRandom;

void RandomSeed(s32 seed);                                  // 0 for the usual one
s32 Random();                                               // 1 to 0x7FFFFFFE
s32 RandomUpTo(s32 last);                                   // 0 to last
s32 RandomRange(s32 first, s32 last);                       // both included
f32 RandomFloat();                                          // 0 to 1
f32 RandomFloatUpTo(f32 last);
f32 RandomFloatRange(f32 first, f32 last);
f32 RandomFloatAround(f32 size);                            // -size to size

void PseudoDes(u32* left, u32* right);
