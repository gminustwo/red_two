#include "Sdk/Printf.hpp"

#include "Sdk/Decimal.hpp"
#include "Sdk/Mem.hpp"
#include "Sdk/Stdio.hpp"
#include "Sdk/String.hpp"
#include "System/Runtime.hpp"

typedef unsigned long ulong;

extern const u8 kCharKinds[256];                                // 80061BD8, bits; 0x10: a digit

#ifdef __MWERKS__
#define MODULO(a, b) ((a) % (b))
#define DIVIDE(a, b) ((a) / (b))
#else
#define MODULO(a, b) fn_8004F85C(a, b)
#define DIVIDE(a, b) fn_8004F638(a, b)
#endif

// How one conversion ("%-08.3lf") is to be done
struct Conversion {
    u8 mAlign;
    u8 mSign;
    u8 mHasPrecision;               // 0 or 1, the next too
    u8 mAlternate;                  // '#'
    u8 mSize;
    u8 mKind;                       // the letter
    int mWidth;                     // +0x08
    int mPrecision;                 // +0x0C
};
CHECK_SIZEOF(Conversion, 0x10);

enum { kLeft, kRight, kZeros };                                             // mAlign
enum { kMinusOnly, kPlus, kSpace };                                         // mSign
enum { kPlain, kByte, kShort, kLong, kLongLong, kLongDouble, kWide };       // mSize
enum { kGeneral = 'g', kOctal = 'o', kHex = 'x', kUnknown = 0xFF };                         // mKind

enum { kMostText = 512, kMostDigits = 509 };

// Where the text goes: returns null when it couldn't be written
typedef void* (*TextWriter)(void* to, const char* text, u32 size);

struct TextBuffer {
    char* mText;
    u32 mRoom;
    u32 mLength;
};

#define IS_DIGIT(c) (kCharKinds[u8(c)] & 0x10)

// Reads a conversion from its '%' on and returns what stands behind it.
const char* ParseConversion(const char* format, va_list* arguments, Conversion* out) {
    const char* at = format;
    int flag;
    Conversion how;
    how.mAlign = kRight;
    how.mSign = kMinusOnly;
    how.mHasPrecision = 0;
    how.mAlternate = 0;
    how.mSize = kPlain;
    how.mWidth = 0;
    how.mPrecision = 0;

    int c = *++at;
    if (c == '%') {
        how.mKind = c;
        *out = how;
        return at + 1;
    }

    for (;;) {
        flag = 1;
        switch (c) {
        case '-':
            how.mAlign = kLeft;
            break;
        case '+':
            how.mSign = kPlus;
            break;
        case ' ':
            if (how.mSign != kPlus) how.mSign = kSpace;
            break;
        case '#':
            how.mAlternate = 1;
            break;
        case '0':
            if (how.mAlign != kLeft) how.mAlign = kZeros;
            break;
        default:
            flag = 0;
            break;
        }
        if (!flag) break;
        c = *++at;
    }

    if (c == '*') {
        if ((how.mWidth = VA_WORD(*arguments, int)) < 0) {
            how.mAlign = kLeft;
            how.mWidth = -how.mWidth;
        }
        c = *++at;
    } else {
        while (IS_DIGIT(c)) {
            how.mWidth = how.mWidth * 10 + (c - '0');
            c = *++at;
        }
    }
    if (how.mWidth > kMostDigits) {
        how.mKind = kUnknown;
        *out = how;
        return at + 1;
    }

    if (c == '.') {
        how.mHasPrecision = 1;
        if ((c = *++at) == '*') {
            if ((how.mPrecision = VA_WORD(*arguments, int)) < 0) how.mHasPrecision = 0;
            c = *++at;
        } else {
            while (IS_DIGIT(c)) {
                how.mPrecision = how.mPrecision * 10 + (c - '0');
                c = *++at;
            }
        }
    }

    flag = 1;
    switch (c) {
    case 'h':
        how.mSize = kShort;
        if (at[1] == 'h') {
            how.mSize = kByte;
            c = *++at;
        }
        break;
    case 'l':
        how.mSize = kLong;
        if (at[1] == 'l') {
            how.mSize = kLongLong;
            c = *++at;
        }
        break;
    case 'L':
        how.mSize = kLongDouble;
        break;
    default:
        flag = 0;
        break;
    }
    if (flag) c = *++at;

    how.mKind = c;
    switch (c) {
    case 'd':
    case 'i':
    case 'u':
    case 'o':
    case 'x':
    case 'X':
        if (how.mSize == kLongDouble) {
            how.mKind = kUnknown;
            break;
        }
        if (!how.mHasPrecision)
            how.mPrecision = 1;
        else if (how.mAlign == kZeros)
            how.mAlign = kRight;
        break;
    case 'f':
        if (how.mSize == kShort || how.mSize == kLongLong) {
            how.mKind = kUnknown;
            break;
        }
        if (!how.mHasPrecision) how.mPrecision = 6;
        break;
    case 'g':
    case 'G':
        if (!how.mPrecision) how.mPrecision = 1;
    case 'e':
    case 'E':
        if (how.mSize == kShort || how.mSize == kLongLong || how.mSize == kByte) {
            how.mKind = kUnknown;
            break;
        }
        if (!how.mHasPrecision) how.mPrecision = 6;
        break;
    case 'p':
        how.mKind = 'x';
        how.mAlternate = 1;
        how.mSize = kLong;
        how.mPrecision = 8;
        break;
    case 'c':
        if (how.mSize == kLong) {
            how.mSize = kWide;
            break;
        }
        if (how.mHasPrecision || how.mSize != kPlain) how.mKind = kUnknown;
        break;
    case 's':
        if (how.mSize == kLong) {
            how.mSize = kWide;
            break;
        }
        if (how.mSize != kPlain) how.mKind = kUnknown;
        break;
    case 'n':
        if (how.mSize == kLongDouble) how.mKind = kUnknown;
        break;
    default:
        how.mKind = kUnknown;
        break;
    }
    *out = how;
    return at + 1;
}

// The numbers are written from the end of their buffer back to the front; null when one gets too long.
char* FormatLong(long number, char* end, Conversion* how) {
    ulong rest = number;
    ulong base;
    char* at = end;
    int digits;
    int negative;
    *--at = '\0';
    negative = 0;
    digits = 0;
    if (!number && !how->mPrecision && !(how->mAlternate && how->mKind == kOctal)) return at;

    switch (how->mKind) {
    case 'd':
    case 'i':
        base = 10;
        if (number < 0) {
            rest = -rest;
            negative = 1;
        }
        break;
    case 'o':
        how->mSign = kMinusOnly;
        base = 8;
        break;
    case 'u':
        how->mSign = kMinusOnly;
        base = 10;
        break;
    case 'x':
    case 'X':
        how->mSign = kMinusOnly;
        base = 16;
        break;
    }

    do {
        int digit = rest % base;
        rest /= base;
        if (digit < 10)
            digit += '0';
        else if (how->mKind == kHex)
            digit += 'a' - 10;
        else
            digit += 'A' - 10;
        *--at = digit;
        digits++;
    } while (rest);

    if (base == 8 && how->mAlternate && *at != '0') {
        *--at = '0';
        digits++;
    }
    if (how->mAlign == kZeros) {
        how->mPrecision = how->mWidth;
        if (negative || how->mSign) how->mPrecision--;
        if (base == 16 && how->mAlternate) how->mPrecision -= 2;
    }
    if (how->mPrecision + (end - at) > kMostDigits) return nullptr;
    while (digits < how->mPrecision) {
        *--at = '0';
        digits++;
    }
    if (base == 16 && how->mAlternate) {
        *--at = how->mKind;
        *--at = '0';
    }
    if (negative)
        *--at = '-';
    else if (how->mSign == kPlus)
        *--at = '+';
    else if (how->mSign == kSpace)
        *--at = ' ';
    return at;
}

char* FormatLongLong(s64 number, char* end, Conversion* how) {
    u64 rest = number;
    u64 base;
    char* at = end;
    int digits;
    int negative;
    *--at = '\0';
    negative = 0;
    digits = 0;
    if (!number && !how->mPrecision && !(how->mAlternate && how->mKind == kOctal)) return at;

    switch (how->mKind) {
    case 'd':
    case 'i':
        base = 10;
        if (number < 0) {
            rest = -rest;
            negative = 1;
        }
        break;
    case 'o':
        how->mSign = kMinusOnly;
        base = 8;
        break;
    case 'u':
        how->mSign = kMinusOnly;
        base = 10;
        break;
    case 'x':
    case 'X':
        how->mSign = kMinusOnly;
        base = 16;
        break;
    }

    do {
        int digit = MODULO(rest, base);
        rest = DIVIDE(rest, base);
        if (digit < 10)
            digit += '0';
        else if (how->mKind == kHex)
            digit += 'a' - 10;
        else
            digit += 'A' - 10;
        *--at = digit;
        digits++;
    } while (rest != 0);

    if (base == 8 && how->mAlternate && *at != '0') {
        *--at = '0';
        digits++;
    }
    if (how->mAlign == kZeros) {
        how->mPrecision = how->mWidth;
        if (negative || how->mSign) how->mPrecision--;
        if (base == 16 && how->mAlternate) how->mPrecision -= 2;
    }
    if (how->mPrecision + (end - at) > kMostDigits) return nullptr;
    while (digits < how->mPrecision) {
        *--at = '0';
        digits++;
    }
    if (base == 16 && how->mAlternate) {
        *--at = how->mKind;
        *--at = '0';
    }
    if (negative)
        *--at = '-';
    else if (how->mSign == kPlus)
        *--at = '+';
    else if (how->mSign == kSpace)
        *--at = ' ';
    return at;
}

// Keeps the first `digits` digits. A 5 with nothing behind it goes to the even digit.
void RoundDecimal(Decimal* decimal, int digits) {
    if (digits < 0) {
    zero:
        decimal->mSign = 0;
        decimal->mExponent = 0;
        decimal->mLength = 1;
        decimal->mDigits[0] = '0';
        return;
    }
    if (digits >= decimal->mLength) return;

    int carry;
    u8* at = decimal->Text() + digits + 1;
    char digit = *--at - '0';
    if (digit == 5) {
        const u8* last = decimal->Text() + decimal->mLength;
        while (--last > at && *last == '0') {}
        carry = last == at ? at[-1] & 1 : 1;
    } else {
        carry = digit > 5;
    }
    while (digits) {
        digit = *--at - '0' + carry;
        if ((carry = digit > 9) != 0 || digit == 0) {
            digits--;
        } else {
            *at = digit + '0';
            break;
        }
    }
    if (carry) {
        decimal->mExponent++;
        decimal->mLength = 1;
        decimal->mDigits[0] = '1';
        return;
    }
    if (!digits) goto zero;
    decimal->mLength = digits;
}

char* FormatDouble(va_list arguments, char* end, Conversion* how, int) {
    Decimal decimal;
    DecimalForm form;
    double number;
    char* at;
    const u8* digit;
    int n, inFront, behind;

    if (how->mSize == kLongDouble)
        number = VA_DOUBLE(arguments);
    else
        number = VA_DOUBLE(arguments);
    if (how->mPrecision > kMostDigits) return nullptr;

    form.mStyle = 0;
    form.mDigits = 32;
    fn_80050874(&form, number, &decimal);
    digit = decimal.Text() + decimal.mLength;
    while (decimal.mLength > 1 && *--digit == '0') {
        decimal.mLength--;
        decimal.mExponent++;
    }

    switch (decimal.mDigits[0]) {
    case '0':
        decimal.mExponent = 0;
        break;
    case 'I':
        if (number < 0) {
            at = end - 5;
            fn_80053114(at, "-Inf");
        } else {
            at = end - 4;
            fn_80053114(at, "Inf");
        }
        return at;
    case 'N':
        at = end - 4;
        fn_80053114(at, "NaN");
        return at;
    }

    decimal.mExponent += decimal.mLength - 1;
    at = end;
    *--at = '\0';
    switch (how->mKind) {
    case 'g':
    case 'G':
        if (decimal.mLength > how->mPrecision) RoundDecimal(&decimal, how->mPrecision);
        if (decimal.mExponent < -4 || decimal.mExponent >= how->mPrecision) {
            if (how->mAlternate)
                how->mPrecision--;
            else
                how->mPrecision = decimal.mLength - 1;
            if (how->mKind == kGeneral)
                how->mKind = 'e';
            else
                how->mKind = 'E';
            goto exponent;
        }
        if (how->mAlternate)
            how->mPrecision -= decimal.mExponent + 1;
        else if ((how->mPrecision = decimal.mLength - (decimal.mExponent + 1)) < 0)
            how->mPrecision = 0;
        goto fixed;

    case 'e':
    case 'E':
    exponent: {
        if (decimal.mLength > how->mPrecision + 1) RoundDecimal(&decimal, how->mPrecision + 1);
        int exponent = decimal.mExponent;
        int sign = '+';
        if (exponent < 0) {
            exponent = -exponent;
            sign = '-';
        }
        for (n = 0; exponent || n < 2; n++) {
            *--at = exponent % 10 + '0';
            exponent /= 10;
        }
        *--at = sign;
        *--at = how->mKind;
        if (how->mPrecision + (end - at) > kMostDigits) return nullptr;
        if (decimal.mLength < how->mPrecision + 1) {
            for (n = how->mPrecision + 1 - decimal.mLength + 1; --n;) *--at = '0';
        }
        n = decimal.mLength;
        const u8* from = decimal.Text() + decimal.mLength;
        while (--n) *--at = *--from;
        if (how->mPrecision || how->mAlternate) *--at = '.';
        *--at = decimal.mDigits[0];
        if (decimal.mSign)
            *--at = '-';
        else if (how->mSign == kPlus)
            *--at = '+';
        else if (how->mSign == kSpace)
            *--at = ' ';
        break;
    }

    case 'f':
    fixed:
        if ((behind = decimal.mLength - decimal.mExponent - 1) < 0) behind = 0;
        if (behind > how->mPrecision) {
            RoundDecimal(&decimal, decimal.mLength - (behind - how->mPrecision));
            if ((behind = decimal.mLength - decimal.mExponent - 1) < 0) behind = 0;
        }
        if ((inFront = decimal.mExponent + 1) < 0) inFront = 0;
        if (inFront + behind > kMostDigits) return nullptr;
        digit = decimal.Text() + decimal.mLength;
        for (n = 0; n < how->mPrecision - behind; n++) *--at = '0';
        for (n = 0; n < behind && n < decimal.mLength; n++) *--at = *--digit;
        for (; n < behind; n++) *--at = '0';
        if (how->mPrecision || how->mAlternate) *--at = '.';
        if (inFront) {
            for (n = 0; n < inFront - decimal.mLength; n++) *--at = '0';
            for (; n < inFront; n++) *--at = *--digit;
        } else {
            *--at = '0';
        }
        if (decimal.mSign)
            *--at = '-';
        else if (how->mSign == kPlus)
            *--at = '+';
        else if (how->mSign == kSpace)
            *--at = ' ';
        break;
    }
    return at;
}

// Returns how many characters it wrote, or -1.
int Format(TextWriter write, void* to, const char* format, va_list arguments) {
    long number;
    const char* from;
    const char* at = format;
    int written = 0;
    int count;
    s64 longNumber;
    const char* text;
    int length;
    Conversion how;
    char buffer[kMostText];
    char fill = ' ';

    while (*at) {
        if (!(from = fn_80052F7C(at, '%'))) {
            count = fn_800531C8(at);
            written += count;
            if (count && !write(to, at, count)) return -1;
            break;
        }
        count = from - at;
        written += count;
        if (count && !write(to, at, count)) return -1;
        at = from;
        at = ParseConversion(at, reinterpret_cast<va_list*>(arguments), &how);

        switch (how.mKind) {
        case 'd':
        case 'i':
            if (how.mSize == kLong)
                number = VA_WORD(arguments, long);
            else if (how.mSize == kLongLong)
                longNumber = VA_LONG_LONG(arguments);
            else
                number = VA_WORD(arguments, int);
            if (how.mSize == kShort) number = short(number);
            if (how.mSize == kByte) number = s8(number);
            if (how.mSize == kLongLong) {
                if (!(text = FormatLongLong(longNumber, buffer + kMostText, &how))) goto unknown;
            } else {
                if (!(text = FormatLong(number, buffer + kMostText, &how))) goto unknown;
            }
            count = buffer + kMostText - 1 - text;
            break;
        case 'o':
        case 'u':
        case 'x':
        case 'X':
            if (how.mSize == kLong)
                number = VA_WORD(arguments, ulong);
            else if (how.mSize == kLongLong)
                longNumber = VA_LONG_LONG(arguments);
            else
                number = VA_WORD(arguments, uint);
            if (how.mSize == kShort) number = u16(number);
            if (how.mSize == kByte) number = u8(number);
            if (how.mSize == kLongLong) {
                if (!(text = FormatLongLong(longNumber, buffer + kMostText, &how))) goto unknown;
            } else {
                if (!(text = FormatLong(number, buffer + kMostText, &how))) goto unknown;
            }
            count = buffer + kMostText - 1 - text;
            break;
        case 'f':
        case 'e':
        case 'E':
        case 'g':
        case 'G':
            if (!(text = FormatDouble(arguments, buffer + kMostText, &how, 0))) goto unknown;
            count = buffer + kMostText - 1 - text;
            break;
        case 's':
            if (how.mSize == kWide) {
                const u16* wide = VA_WORD(arguments, const u16*);
                if (!wide) wide = reinterpret_cast<const u16*>(L"");
                if (fn_80051030(buffer, wide, kMostText) < 0) goto unknown;
                text = buffer;
            } else {
                text = VA_WORD(arguments, const char*);
            }
            if (!text) text = "";
            if (how.mAlternate) {           // a string that begins with its length
                count = u8(*text++);
                if (how.mHasPrecision && count > how.mPrecision) count = how.mPrecision;
            } else if (how.mHasPrecision) {
                count = how.mPrecision;
                const char* const end = static_cast<const char*>(fn_800510B0(text, 0, count));
                if (end) count = end - text;
            } else {
                count = fn_800531C8(text);
            }
            break;
        case 'n': {
            void* const place = VA_WORD(arguments, void*);
            switch (how.mSize) {
            case kPlain:
                *static_cast<int*>(place) = written;
                break;
            case kShort:
                *static_cast<short*>(place) = written;
                break;
            case kLong:
                *static_cast<long*>(place) = written;
                break;
            case kLongLong:
                *static_cast<s64*>(place) = written;
                break;
            }
            continue;
        }
        case 'c':
            text = buffer;
            *buffer = VA_WORD(arguments, int);
            count = 1;
            break;
        case '%':
            buffer[0] = '%';
            text = buffer;
            count = 1;
            break;
        case kUnknown:
        default:
        unknown:
            count = fn_800531C8(from);
            written += count;
            if (count && !write(to, from, count)) return -1;
            return written;
        }

        length = count;
        if (how.mAlign != kLeft) {
            fill = how.mAlign == kZeros ? int('0') : int(' ');
            if ((*text == '+' || *text == '-') && fill == '0') {
                if (!write(to, text, 1)) return -1;
                text++;
                count--;
            }
            while (length < how.mWidth) {
                if (!write(to, &fill, 1)) return -1;
                length++;
            }
        }
        if (count && !write(to, text, count)) return -1;
        if (how.mAlign == kLeft) {
            while (length < how.mWidth) {
                char blank = ' ';
                if (!write(to, &blank, 1)) return -1;
                length++;
            }
        }
        written += length;
    }
    return written;
}

void* WriteToFile(void* file, const char* text, u32 size) {
    return size == fn_80050D54(text, 1, size, static_cast<CFile*>(file)) ? file : nullptr;
}

void* WriteToBuffer(void* to, const char* text, u32 size) {
    TextBuffer* const buffer = static_cast<TextBuffer*>(to);
    const u32 count = buffer->mLength + size <= buffer->mRoom ? size : buffer->mRoom - buffer->mLength;
    void* const result = fn_8000538C(buffer->mText + buffer->mLength, text, count);
    buffer->mLength += count;
    return result;
}

int fn_800515E4(const char* format, va_list arguments) {
    if (fn_80053368(&gStdFiles[1], -1) >= 0) return -1;
    return Format(WriteToFile, &gStdFiles[1], format, arguments);
}

static inline int PrintTo(char* out, u32 room, const char* format, va_list arguments) {
    TextBuffer buffer;
    buffer.mText = out;
    buffer.mRoom = room;
    buffer.mLength = 0;
    const int end = Format(WriteToBuffer, &buffer, format, arguments);
    out[u32(end) < room ? end : room - 1] = '\0';
    return end;
}

int fn_8005156C(char* out, const char* format, va_list arguments) { return PrintTo(out, 0xFFFFFFFF, format, arguments); }

int fn_80051498(char* out, const char* format, ...) {
    va_list arguments;
    va_start(arguments, format);
    return PrintTo(out, 0xFFFFFFFF, format, arguments);
}
