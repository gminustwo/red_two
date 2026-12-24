#pragma once

#include "types.h"

// For the C library's float functions (Sdk/MathAtan and the files behind it), which work on the bits of a float.
#define BITS(x) (*reinterpret_cast<s32*>(&(x)))
#define UBITS(x) (*reinterpret_cast<u32*>(&(x)))

enum {
    kSignBit = int(0x80000000),
    kExponentBits = 0x7F800000,
    kFractionBits = 0x7FFFFF,
    kOneBits = 0x3F800000               // 1.0
};

extern const u32 kNotANumber[];         // 80067900, bits of a float
extern const u32 kInfinity[];           // 80067904
#define NOT_A_NUMBER (*reinterpret_cast<const f32*>(kNotANumber))
#define INFINITE (*reinterpret_cast<const f32*>(kInfinity))

// For i / 128 from 0 to 1:
extern const f32 kLogs[129];            // 80067918, the logarithm of 1 + i / 128
extern const f32 kInverses[129];        // 80067B1C, 1 / (1 + i / 128)
