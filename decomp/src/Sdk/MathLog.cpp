#include "Sdk/FloatBits.hpp"
#include "Sdk/MathF.hpp"

f32 fn_80054368(f32 x) {
    switch (BITS(x) & kExponentBits) {
    default: {
        f32 near, all;
        const f32 series[2] = {-0.500002861f, 0.333329856f};
        f32 sum;
        const u32 bits = UBITS(x);
        const int power = int(bits >> 23) - 127;
        const u32 fraction = bits & kFractionBits;
        u32 i = fraction >> 16;
        if (bits & 0xFFFF) {
            UBITS(near) = (bits & 0x7F0000) | kOneBits;
            UBITS(all) = fraction | kOneBits;
            if (bits & 0x8000) {
                UBITS(near) += 0x10000;
                i++;
            }
            f32 rest = all - near;
            rest *= kInverses[i];
            sum = rest * rest * (rest * series[1] + series[0]);
            return (f32(power) * 0.693147182f + kLogs[i]) + (rest + sum);
        }
        return f32(power) * 0.693147182f + kLogs[i];
    }
    case kExponentBits:
        if (BITS(x) & kFractionBits) return x;
        if (UBITS(x) & kSignBit) return NOT_A_NUMBER;
        return INFINITE;
    case 0:
        return -INFINITE;
    }
    return x;
}
