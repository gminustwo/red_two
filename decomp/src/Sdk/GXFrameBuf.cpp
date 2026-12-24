#include "Sdk/GXCommand.hpp"

#include "System/Runtime.hpp"

#ifdef __MWERKS__
#pragma bool off                         // it was C
#endif

// Copies of the finished picture: for the screen (Disp) and into textures.

#define SetRect(source, size, left, top, width, height)     \
    do {                                                    \
        (source) = 0;                                       \
        SetBits(source, 0x3FF, left);                       \
        SetBits(source, 0xFFC00, (top) << 10);              \
        SetNumber(source, 0x49);                            \
        (size) = 0;                                         \
        SetBits(size, 0x3FF, (width) - 1);                  \
        SetBits(size, 0xFFC00, ((height) - 1) << 10);       \
        SetNumber(size, 0x4A);                              \
    } while (0)

void fn_8003345C(u16 left, u16 top, u16 width, u16 height) {
    SetRect(gGx->mDispSource, gGx->mDispSize, left, top, width, height);
}

void fn_8003351C(u16 left, u16 top, u16 width, u16 height) {
    SetRect(gGx->mCopySource, gGx->mCopySize, left, top, width, height);
}

void fn_800335DC(u16 width, u16 height) {
    const u16 stride = width * 2;
    gGx->mDispStride = 0;
    SetBits(gGx->mDispStride, 0x3FF, stride >> 5);
    SetNumber(gGx->mDispStride, 0x4D);
}

void fn_80033620(u16 width, u16 height, s32 format, u8 mipmap) {
    u32 across, down, planes;
    gGx->mCopyIsDepth = 0;
    u32 kind = format & 0xF;
    if (format == 0x13) kind = 11;
    switch (format) {
    case 0:                             // gray
    case 1:
    case 2:
    case 3:
    case 0x26:
        SetBits(gGx->mCopyControl, 0x18000, 3 << 15);
        break;
    default:
        SetBits(gGx->mCopyControl, 0x18000, 2 << 15);
        break;
    }
    gGx->mCopyIsDepth = (format & 0x10) == 0x10;
    SetBits(gGx->mCopyControl, 8, (kind & 0xF) >> 3 << 3);
    kind = kind & 7;
    GXCountTiles(format, width, height, &across, &down, &planes);
    gGx->mCopyStride = 0;
    const u32 stride = across * planes;
    SetBits(gGx->mCopyStride, 0x3FF, stride);
    SetNumber(gGx->mCopyStride, 0x4D);
    SetBits(gGx->mCopyControl, 0x200, mipmap << 9);
    SetBits(gGx->mCopyControl, 0x70, kind << 4);
}

void fn_80033790(s32 fields) {
    SetBits(gGx->mDispControl, 0x3000, fields << 12);
    SetBits(gGx->mCopyControl, 0x3000, 0);
}

void fn_800337BC(s32 clamp) {
    const u8 top = (clamp & 1) == 1;
    const u8 bottom = (clamp & 2) == 2;
    SetBits(gGx->mDispControl, 1, top);
    SetBits(gGx->mDispControl, 2, bottom << 1);
    SetBits(gGx->mCopyControl, 1, top);
    SetBits(gGx->mCopyControl, 2, bottom << 1);
}

u32 fn_80033838(f32 scale) {
    const u32 step = WHOLE(256.0f / scale) & 0x1FF;
    const u8 scaled = step != 256;
    u32 word = 0;
    SetBits(word, 0x1FF, step);
    SendBp(word = (word & 0xFFFFFF) | 0x4E << 24);
    gGx->mNoFlush = 1;
    SetBits(gGx->mDispControl, 0x400, scaled << 10);
    const u32 lines = (gGx->mDispSize >> 10 & 0x3FF) + 1;
    return WHOLE(f32(lines) * (256.0f / f32(step)));
}

void fn_800338F4(GXColor color, u32 depth) {
    u32 word = 0;
    SetBits(word, 0xFF, color.r);
    SetBits(word, 0xFF00, color.a << 8);
    SetNumber(word, 0x4F);
    SendBp(word);
    word = 0;
    SetBits(word, 0xFF, color.b);
    SetBits(word, 0xFF00, color.g << 8);
    SetNumber(word, 0x50);
    SendBp(word);
    word = 0;
    SetBits(word, 0xFFFFFF, depth);
    SendBp(word = (word & 0xFFFFFF) | 0x51 << 24);
    gGx->mNoFlush = 1;
}

#define PatternWord(word, at, number)       \
    do {                                    \
        word = 0;                           \
        SetBits(word, 0xF, (at)[0]);        \
        SetBits(word, 0xF0, (at)[1] << 4);  \
        SetBits(word, 0xF00, (at)[2] << 8);             \
        SetBits(word, 0xF000, (at)[3] << 12);           \
        SetBits(word, 0xF0000, (at)[4] << 16);          \
        SetBits(word, 0xF00000, (at)[5] << 20);         \
        SetNumber(word, number);            \
    } while (0)

void fn_8003395C(u8 antialias, const u8 (*pattern)[2], u8 vertical, const u8* filter) {
    u32 words[4];
    u32 low, high;
    if (antialias) {
        PatternWord(words[0], pattern[0], 1);
        PatternWord(words[1], pattern[3], 2);
        PatternWord(words[2], pattern[6], 3);
        PatternWord(words[3], pattern[9], 4);
    } else {                            // all in the middle
        words[0] = 0x01666666;
        words[1] = 0x02666666;
        words[2] = 0x03666666;
        words[3] = 0x04666666;
    }
    SendBp(words[0]);
    SendBp(words[1]);
    SendBp(words[2]);
    SendBp(words[3]);
    if (vertical) {
        low = 0;
        SetNumber(low, 0x53);
        SetBits(low, 0x3F, filter[0]);
        SetBits(low, 0xFC0, filter[1] << 6);
        SetBits(low, 0x3F000, filter[2] << 12);
        SetBits(low, 0xFC0000, filter[3] << 18);
        high = 0;
        SetNumber(high, 0x54);
        SetBits(high, 0x3F, filter[4]);
        SetBits(high, 0xFC0, filter[5] << 6);
        SetBits(high, 0x3F000, filter[6] << 12);
    } else {                            // the line itself only
        low = 0x53595000;
        high = 0x54000015;
    }
    SendBp(low);
    SendBp(high);
    gGx->mNoFlush = 1;
}

void fn_80033B84(s32 gamma) { SetBits(gGx->mDispControl, 0x180, gamma << 7); }

// The chip clears what it copied, but only what it may write to
#define AllowClear()                                    \
    do {                                                \
        u32 depth = gGx->mDepth;                        \
        SetBits(depth, 1, 1);                           \
        SetBits(depth, 0xE, 7 << 1);                    \
        SendBp(depth);                                  \
        u32 blend = gGx->mBlend;                        \
        SendBp(blend & ~3);                             \
    } while (0)

void fn_80033BA0(void* pixels, u8 clear) {
    if (clear) AllowClear();
    u8 changed = 0;
    if ((clear || (gGx->mPixel & 7) == 3) && (gGx->mPixel >> 6 & 1) == 1) {
        changed = 1;
        const u32 mode = gGx->mPixel;
        SendBp(mode & ~0x40);
    }
    SendBp(gGx->mDispSource);
    SendBp(gGx->mDispSize);
    SendBp(gGx->mDispStride);
    const u32 at = reinterpret_cast<u32>(pixels) & 0x3FFFFFFF;
    u32 to = 0;
    SetBits(to, 0x1FFFFF, at >> 5);
    SetNumber(to, 0x4B);
    SendBp(to);
    SetBits(gGx->mDispControl, 0x800, clear << 11);
    SetBits(gGx->mDispControl, 0x4000, 0x4000);
    SetNumber(gGx->mDispControl, 0x52);
    SendBp(gGx->mDispControl);
    if (clear) {
        SendBp(gGx->mDepth);
        SendBp(gGx->mBlend);
    }
    if (changed) SendBp(gGx->mPixel);
    gGx->mNoFlush = 1;
}

void fn_80033D10(void* pixels, u8 clear) {
    if (clear) AllowClear();
    u8 changed = 0;
    u32 mode = gGx->mPixel;
    if (gGx->mCopyIsDepth && (mode & 7) != 3) {
        changed = 1;
        SetBits(mode, 7, 3);
    }
    if ((clear || (mode & 7) == 3) && (mode >> 6 & 1) == 1) {
        changed = 1;
        SetBits(mode, 0x40, 0);
    }
    if (changed) SendBp(mode);
    SendBp(gGx->mCopySource);
    SendBp(gGx->mCopySize);
    SendBp(gGx->mCopyStride);
    const u32 at = reinterpret_cast<u32>(pixels) & 0x3FFFFFFF;
    u32 to = 0;
    SetBits(to, 0x1FFFFF, at >> 5);
    SetNumber(to, 0x4B);
    SendBp(to);
    SetBits(gGx->mCopyControl, 0x800, clear << 11);
    SetBits(gGx->mCopyControl, 0x4000, 0);
    SetNumber(gGx->mCopyControl, 0x52);
    SendBp(gGx->mCopyControl);
    if (clear) {
        SendBp(gGx->mDepth);
        SendBp(gGx->mBlend);
    }
    if (changed) SendBp(gGx->mPixel);
    gGx->mNoFlush = 1;
}

void fn_80033EA0() {
    SendBp(0x550003FF);
    SendBp(0x560003FF);
    gGx->mNoFlush = 1;
}
