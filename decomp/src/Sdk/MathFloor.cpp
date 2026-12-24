#include "Sdk/FloatBits.hpp"
#include "Sdk/MathF.hpp"

f32 floorf(f32 x) {
    int whole = x;
    f32 part = f32(int(x)) - x;
    if (!BITS(part) || (BITS(x) & kExponentBits) >= 0x4B800000) return x;      // whole, or too large for a fraction
    if (BITS(x) & kSignBit) return f32(--whole);
    return f32(whole);
}
