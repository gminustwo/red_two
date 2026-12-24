#include "Sdk/String.hpp"

// Keeps the low byte of each character. Returns the length without the 0.
static inline int PutByte(char* out, u16 c) {
    const s8 byte = static_cast<s8>(c);
    *out = byte;
    return byte;
}

int fn_80051030(char* out, const u16* text, u32 size) {
    int length = 0;
    for (u32 i = 0; i < size; i++) {
        if (!PutByte(out++, *text++)) break;
        length++;
    }
    return length;
}
