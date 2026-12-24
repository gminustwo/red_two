#include "Sdk/Decimal.hpp"

#include "Sdk/MathF.hpp"

extern const double gBinaryPowers[9];       // 80061B50: 10 to the power 1, 2, 4 ... 256
extern const double gPowersOfTen[8];        // 80061B98: 10 to the power 1 ... 8

enum { kNotANumber = 1, kInfinite, kZero, kNormal, kSmall };

#define HIGH(x) (*reinterpret_cast<int*>(&(x)))
#define LOW(x) (*(reinterpret_cast<int*>(&(x)) + 1))

static inline int Classify(double x) {
    switch (HIGH(x) & 0x7FF00000) {
    case 0x7FF00000:
        if (HIGH(x) & 0xFFFFF || LOW(x)) return kNotANumber;
        return kInfinite;
    case 0:
        if (HIGH(x) & 0xFFFFF || LOW(x)) return kSmall;
        return kZero;
    }
    return kNormal;
}

void fn_80050874(const DecimalForm* form, double number, Decimal* out) {
    int digits = form->mDigits;
    if (digits > 16) digits = 16;
    out->mSign = 0;
    out->mExponent = 0;
    out->mLength = 1;
    if (0.0 == number) {
        out->mDigits[0] = '0';
        return;
    }
    if (Classify(number) <= kInfinite) {
        out->mDigits[0] = Classify(number) == kNotANumber ? 'N' : 'I';
        return;
    }
    out->mLength = 0;
    if (number < 0.0) {
        out->mSign = 1;
        number = -number;
    }

    // Brought between 0.1 and 1
    int binary;
    fn_800533E8(number, &binary);
    int power = binary * 301029 / 1000000;
    int exponent = power;
    const double* factor = gBinaryPowers;
    if (power < 0) {
        power = -power;
        while (power) {
            if (power & 1) number *= *factor;
            power >>= 1;
            factor++;
        }
    } else if (power > 0) {
        double divisor = 1.0;
        while (power) {
            if (power & 1) divisor *= *factor;
            power >>= 1;
            factor++;
        }
        number /= divisor;
    }
    while (number >= 1.0) {
        number *= 0.1;
        exponent++;
    }
    while (number < 0.1) {
        number *= 10.0;
        exponent--;
    }

    // Eight digits at a time
    u8* text = out->mDigits;
    while (digits) {
        int i;
        int count = digits;
        if (count > 8) count = 8;
        out->mLength += count;
        digits -= count;
        exponent -= count;
        number *= gPowersOfTen[count - 1];
        int whole = static_cast<int>(number);
        number -= static_cast<int>(number);
        text += count;
        for (i = count + 1; --i;) {
            *--text = whole % 10 + '0';
            whole /= 10;
        }
        text += count;
    }

    int wanted = form->mDigits > 36 ? 36 : form->mDigits;
    wanted -= out->mLength;
    if (wanted > 0) {
        for (int i = wanted + 1; --i;) *text++ = '0';
        exponent -= wanted;
        out->mLength += wanted;
    }
    out->mExponent = exponent;
}
