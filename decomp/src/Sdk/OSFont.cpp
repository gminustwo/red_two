#include "Sdk/Hardware.hpp"
#include "Sdk/OS.hpp"

enum { kFontAnsi = 0, kFontJapanese = 1, kFontUnknown = 0xFFFF };

extern u16 gFontEncode;

u16 OSGetFontEncode() {
    if (gFontEncode <= kFontJapanese) return gFontEncode;
    switch (*reinterpret_cast<s32*>(0x800000CC)) {      // the television's format
    case 0:
        gFontEncode = gViRegs[55] & 2 ? kFontJapanese : kFontAnsi;
        break;
    case 1:
    case 2:
    default:
        gFontEncode = kFontAnsi;
    }
    return gFontEncode;
}
