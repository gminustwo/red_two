#pragma once

#include "types.h"

// A number in decimal digits, as the C library's formatted output works with it.
struct DecimalForm {
    char mStyle;
    char x1_;
    s16 mDigits;                    // how many are wanted
};
CHECK_SIZEOF(DecimalForm, 4);

struct Decimal {                    // the digits as a whole number, times 10 to the power mExponent
    char mSign;                     // 1: negative
    char x1_;
    s16 mExponent;
    u8 mLength;
    u8 mDigits[36];                 // characters; "I" for infinity, "N" for what is not a number

    u8* Text() { return mDigits; }
};
CHECK_OFFSETOF(Decimal, mDigits, 5);
CHECK_SIZEOF(Decimal, 0x2A);

void fn_80050874(const DecimalForm* form, double number, Decimal* out);
