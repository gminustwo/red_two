#include "Sdk/FloatBits.hpp"
#include "Sdk/MathF.hpp"

// 4 / pi - 1 in four parts: the turns are taken off in units of pi / 4 without losing digits
static const f32 kParts[4] = {0.25f, 0.0232393742f, 1.70555722e-07f, 1.86736494e-11f};
#ifdef __MWERKS__
f32 gParts[4] = {kParts[0], kParts[1], kParts[2], kParts[3]};
#else
extern f32 gParts[4];
#endif

// Sine and cosine at the four quarters of a turn
extern const f32 kQuarters[8];          // 80067D20
// The series of both, in turn: cosine, sine, from the highest power on; in units of pi / 4
extern const f32 kSineSeries[10];       // 80067D40

const f32 kTwoOverPi = 0.636619747f;
const f32 kTiny = 0.000345266977f;

f32 fn_80053800(f32 x) {
    const f32 cosine = fn_80053844(x);
    return fn_80053864(x) / cosine;
}

f32 fn_80053844(f32 x) { return fn_80053884(x); }

f32 fn_80053864(f32 x) { return fn_80053A18(x); }

f32 fn_80053884(f32 x) {
    f32 rest = kTwoOverPi * x;
    int quarter = (BITS(x) & kSignBit) ? int(rest - 0.5f) : int(rest + 0.5f);
    rest = ((((x - (quarter << 1)) + gParts[0] * x) + gParts[1] * x) + gParts[2] * x) + gParts[3] * x;
    quarter &= 3;
    if (fn_80053484(rest) < kTiny) {
        quarter <<= 1;
        return kQuarters[quarter + 1] - rest * kQuarters[quarter];
    }
    const f32 square = rest * rest;
    if (quarter & 1) {
        quarter <<= 1;
        const f32 odd = -((((kSineSeries[1] * square + kSineSeries[3]) * square + kSineSeries[5]) * square + kSineSeries[7]) *
                          square + kSineSeries[9]) * rest;
        return odd * kQuarters[quarter];
    }
    quarter <<= 1;
    rest = (((kSineSeries[0] * square + kSineSeries[2]) * square + kSineSeries[4]) * square + kSineSeries[6]) * square +
                    kSineSeries[8];
    return rest * kQuarters[quarter + 1];
}

f32 fn_80053A18(f32 x) {
    f32 rest = kTwoOverPi * x;
    int quarter = (BITS(x) & kSignBit) ? int(rest - 0.5f) : int(rest + 0.5f);
    rest = ((((x - (quarter << 1)) + gParts[0] * x) + gParts[1] * x) + gParts[2] * x) + gParts[3] * x;
    quarter &= 3;
    if (fn_80053484(rest) < kTiny) {
        quarter <<= 1;
        return kQuarters[quarter] + kSineSeries[9] * (kQuarters[quarter + 1] * rest);
    }
    const f32 square = rest * rest;
    if (quarter & 1) {
        quarter <<= 1;
        rest = (((kSineSeries[0] * square + kSineSeries[2]) * square + kSineSeries[4]) * square + kSineSeries[6]) * square +
                        kSineSeries[8];
        return rest * kQuarters[quarter];
    }
    quarter <<= 1;
    const f32 odd = ((((kSineSeries[1] * square + kSineSeries[3]) * square + kSineSeries[5]) * square + kSineSeries[7]) * square +
                     kSineSeries[9]) * rest;
    return odd * kQuarters[quarter + 1];
}

#ifndef __MWERKS__
void fn_80053BBC() {        // the game fills it when it starts
    for (s32 i = 0; i < 4; i++) gParts[i] = kParts[i];
}
#endif
