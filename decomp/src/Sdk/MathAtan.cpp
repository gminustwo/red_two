#include "Sdk/FloatBits.hpp"
#include "Sdk/MathF.hpp"

// Pi / 8 to 7 pi / 16: the angle that is nearest to the result is taken off first, so that the series gets a small number.
static const f32 kSeries[7] = {1.0f, -0.333333313f, 0.19999887f, -0.142816499f, 0.1104118f, -0.0845975578f, 0.0471424349f};
static const f32 kSquareHigh[6] = {6.82842016f, 3.23982811f, 2.0f, 1.44646204f, 1.17157292f, 1.03956616f};
static const f32 kSquareLow[6] = {7.13500003e-06f, 8.20000025e-07f, 0.0f, 6.29999988e-07f, 0.0f, 0.0f};
static const f32 kAngleHigh[7] = {0.0f, 0.392690003f, 0.589048624f, 0.785398126f, 0.981746972f, 1.17809701f, 1.37444603f};
static const f32 kAngleLow[7] = {0.0f, 9.08169841e-06f, 2.30000001e-08f, 6.30000017e-08f, 7.04000001e-07f, 2.49999999e-07f,
                                 7.90000001e-07f};
static const f32 kCotangentHigh[6] = {2.41421294f, 1.49660575f, 1.0f, 0.668178618f, 0.414213568f, 0.198912367f};
static const f32 kCotangentLow[6] = {5.62000025e-07f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f};

#ifdef __MWERKS__
f32 fn_80053484(f32 x) { return __fabsf(x); }
#else
f32 fn_80053484(f32 x) { return __builtin_fabsf(x); }
#endif

f32 fn_8005348C(f32 x) {
    f32 rest;
    int near = -1;
    int inverted = 0;
    const s32 sign = BITS(x) & kSignBit;
    BITS(x) &= 0x7FFFFFFF;

    if (x >= 2.41421366f) {
        inverted = 1;
        rest = 1.0f / x;
    } else if (0.414213568f < x) {
        near = 0;
        switch (BITS(x) & kExponentBits) {
        case 0x3F000000:                            // 0.5 to 1
            if (BITS(x) >= 0x3F08D5B9) near = 1;
            if (BITS(x) >= 0x3F521801) near++;
            break;
        case 0x3F800000:                            // 1 to 2
            near = 2;
            if (BITS(x) >= 0x3F9BF7EC) near = 3;
            if (BITS(x) >= 0x3FEF789E) near++;
            break;
        case 0x40000000:
            near = 4;
            break;
        }
        rest = 1.0f / (kCotangentHigh[near] + (x + kCotangentLow[near]));
        rest = (kCotangentHigh[near] - rest * kSquareHigh[near]) + (kCotangentLow[near] - rest * kSquareLow[near]);
    } else {
        rest = x;
    }

    const f32 square = rest * rest;
    rest = rest + rest * square * (kSeries[1] + square * (kSeries[2] + square * (kSeries[3] + square * (kSeries[4] +
           square * (kSeries[5] + square * kSeries[6])))));
    rest += kAngleLow[near + 1];
    rest += kAngleHigh[near + 1];
    if (inverted) {
        rest -= 1.57079637f;
        if (sign) return rest;
        return -rest;
    }
    BITS(rest) |= sign;
    return rest;
}

f32 fn_80053680(f32 y, f32 x) {
    const s32 signX = BITS(x) & kSignBit;
    const s32 signY = BITS(y) & kSignBit;
    if (signX == signY) {
        if (signX) return fn_8005348C(y / x) - 3.14159274f;
        if (x) return fn_8005348C(y / x);
        return 1.57079637f;
    }
    if (x < 0.0f) return 3.14159274f + fn_8005348C(y / x);
    if (x) return fn_8005348C(y / x);
    BITS(y) = signY + 0x3FC90FDB;                   // half of pi with y's sign
    return y;
}
