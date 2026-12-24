#include "Sdk/MathF.hpp"

#define HIGH(x) (*reinterpret_cast<int*>(&(x)))
#define LOW(x) (*(reinterpret_cast<int*>(&(x)) + 1))

double fn_800533E8(double x, int* exponent) {
    int high = HIGH(x);
    int size = high & 0x7FFFFFFF;
    const int low = LOW(x);
    *exponent = 0;
    if (size >= 0x7FF00000 || !(size | low)) return x;              // infinity, not a number, or 0
    if (size < 0x100000) {                                          // too small for a leading 1
        x *= 18014398509481984.0;                                   // 2 to the power 54
        high = HIGH(x);
        size = high & 0x7FFFFFFF;
        *exponent = -54;
    }
    *exponent += (size >> 20) - 1022;
    HIGH(x) = (high & 0x800FFFFF) | 0x3FE00000;
    return x;
}
