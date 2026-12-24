#include "Sdk/VaList.hpp"

enum { kByAddress = 0, kWord = 1, kLongWord = 2, kDouble = 3, kVector = 4 };

// The first eight words and the first eight doubles lie where the registers were kept, the rest where the caller put it.
void* fn_8004D520(VaList* list, u8 kind) {
    char* used = &list->mGeneral;
    s32 number = list->mGeneral;
    s32 last = 8;
    s32 size = 4;
    s32 taken = 1;
    s32 skip = 0;
    s32 floats = 0;
    s32 each = 4;
    char* at;
    if (kind == kVector) {
        at = reinterpret_cast<char*>((u32(list->mOverflow) + 15) & ~15);
        list->mOverflow = at + 16;
        return at;
    }
    if (kind == kDouble) {
        used = &list->mFloat;
        number = list->mFloat;
        size = 8;
        floats = 8 * sizeof(u32);
        each = 8;
    }
    if (kind == kLongWord) {
        size = 8;
        last = 7;
        if (number & 1) skip = 1;
        taken = 2;
    }
    if (number < last) {
        number += skip;
        at = list->mRegisters + floats + number * each;
        *used = number + taken;
    } else {
        *used = 8;
        at = reinterpret_cast<char*>((size - 1 + u32(list->mOverflow)) & ~(size - 1));
        list->mOverflow = at + size;
    }
    if (kind == kByAddress) at = *reinterpret_cast<char**>(at);
    return at;
}
