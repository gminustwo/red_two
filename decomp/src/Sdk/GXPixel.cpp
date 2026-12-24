#include "Sdk/GXCommand.hpp"
#include "System/Runtime.hpp"

#ifdef __MWERKS__
#pragma bool off                         // it was C
#endif

// What becomes of a pixel at last: fog, mixing, depth, and how it is stored.

// A float as the chip has them for fog: 11 bits of the fraction, the exponent, the sign
#define SetFogFloat(word, value)                                                \
    do {                                                                        \
        const u32 bits_ = *reinterpret_cast<u32*>(&(value));                    \
        SetBits(word, 0x7FF, bits_ << 9 >> 21);                                 \
        SetBits(word, 0x7F800, (bits_ & 0x7F800000) >> 12);                     \
        SetBits(word, 0x80000, bits_ >> 31 << 19);                              \
    } while (0)

void fn_80036CC0(s32 type, f32 start, f32 end, f32 nearZ, f32 farZ, GXColor color) {
    f32 scale, middle, offset;
    if (farZ == nearZ || end == start) {
        scale = 0.0f;
        middle = 0.5f;
        offset = 0.0f;
    } else {
        scale = farZ * nearZ / ((farZ - nearZ) * (end - start));
        middle = farZ / (farZ - nearZ);
        offset = start / (end - start);
    }
    s32 exponent = 0;
    while (middle > 1.0) {
        middle *= 0.5f;
        exponent++;
    }
    while (middle > 0.0f && middle < 0.5) {
        middle *= 2.0f;
        exponent--;
    }
    f32 a, c;
    u32 first, second, third, fourth, fifth;
    c = offset;
    const s32 shift = exponent + 1;
    const f32 divisor = 1 << shift;
    a = scale / divisor;
    const u32 fraction = WHOLE(8388638.0f * middle);
    second = 0;
    SetBits(second, 0xFFFFFF, fraction);
    SetNumber(second, 0xEF);
    third = 0;
    SetBits(third, 0xFFFFFF, shift);
    SetNumber(third, 0xF0);
    first = 0;
    SetFogFloat(first, a);
    SetNumber(first, 0xEE);
    fourth = 0;
    SetFogFloat(fourth, c);
    SetBits(fourth, 0x100000, 0);
    SetBits(fourth, 0xE00000, type << 21);
    SetNumber(fourth, 0xF1);
    fifth = 0;
    SetBits(fifth, 0xFF, color.b);
    SetBits(fifth, 0xFF00, color.g << 8);
    SetBits(fifth, 0xFF0000, color.r << 16);
    SetNumber(fifth, 0xF2);
    SendBp(first);
    SendBp(second);
    SendBp(third);
    SendBp(fourth);
    SendBp(fifth);
    gGx->mNoFlush = 1;
}

void fn_80036E74(u8 on, u16 center, const void* table) {
    if (on) {
        const u16* const factors = static_cast<const u16*>(table);
        for (u32 i = 0; i < 10; i += 2) {
            u32 pair = 0;
            SetBits(pair, 0xFFF, factors[i]);
            SetBits(pair, 0xFFF000, factors[i + 1] << 12);
            SetNumber(pair, 0xE9 + i / 2);
            SendBp(pair);
        }
    }
    u32 word = 0;
    SetBits(word, 0x3FF, center + 340);
    SetBits(word, 0x400, on << 10);
    SetNumber(word, 0xE8);
    SendBp(word);
    gGx->mNoFlush = 1;
}

void fn_80036F74(s32 type, s32 source, s32 destination, s32 op) {
    SetBits(gGx->mBlend, 1, type == 1 || type == 3);
    SetBits(gGx->mBlend, 0x800, (type == 3) << 11);
    SetBits(gGx->mBlend, 2, (type == 2) << 1);
    SetBits(gGx->mBlend, 0xF000, op << 12);
    SetBits(gGx->mBlend, 0x700, source << 8);
    SetBits(gGx->mBlend, 0xE0, destination << 5);
    SetNumber(gGx->mBlend, 0x41);
    SendBp(gGx->mBlend);
    gGx->mNoFlush = 1;
}

void fn_80037078(u8 on) {
    SetBits(gGx->mBlend, 8, on << 3);
    SendBp(gGx->mBlend);
    gGx->mNoFlush = 1;
}

void fn_800370B8(u8 on) {
    SetBits(gGx->mBlend, 0x10, on << 4);
    SendBp(gGx->mBlend);
    gGx->mNoFlush = 1;
}

void fn_800370F8(u8 test, s32 function, u8 write) {
    SetBits(gGx->mDepth, 1, test);
    SetBits(gGx->mDepth, 0xE, function << 1);
    SetBits(gGx->mDepth, 0x10, write << 4);
    SendBp(gGx->mDepth);
    gGx->mNoFlush = 1;
}

void fn_80037170(u8 beforeTexture) {
    SetBits(gGx->mPixel, 0x40, beforeTexture << 6);
    SendBp(gGx->mPixel);
    gGx->mNoFlush = 1;
}

void fn_800371B0(s32 pixels, s32 depth) {
    // what the chip calls the formats: 4 to 6 are parts of one
    static const u32 sPixelKinds[8] = {0, 1, 2, 3, 4, 4, 4, 5};
    const u32 before = gGx->mPixel;
    SetBits(gGx->mPixel, 7, sPixelKinds[pixels]);
    SetBits(gGx->mPixel, 0x38, depth << 3);
    if (before != gGx->mPixel) {
        SendBp(gGx->mPixel);
        const u8 antialias = pixels == 2 ? 1 : 0;
        SetBits(gGx->mGenMode, 0x200, antialias << 9);
        gGx->mDirty |= 4;
    }
    if (sPixelKinds[pixels] == 4) {
        SetBits(gGx->mDstAlpha, 0x600, (pixels - 4 & 3) << 9);
        SetNumber(gGx->mDstAlpha, 0x42);
        SendBp(gGx->mDstAlpha);
    }
    gGx->mNoFlush = 1;
}

void fn_800372C0(u8 on) {
    SetBits(gGx->mBlend, 4, on << 2);
    SendBp(gGx->mBlend);
    gGx->mNoFlush = 1;
}

void fn_80037300(u8 on, u8 alpha) {
    SetBits(gGx->mDstAlpha, 0xFF, alpha);
    SetBits(gGx->mDstAlpha, 0x100, on << 8);
    SendBp(gGx->mDstAlpha);
    gGx->mNoFlush = 1;
}

void fn_80037354(u8 odd, u8 even) {
    u32 word = 0;
    SetBits(word, 1, even);
    SetBits(word, 2, odd << 1);
    SetNumber(word, 0x44);
    SendBp(word);
    gGx->mNoFlush = 1;
}

void fn_8003738C(u8 field, u8 halfAspect) {
    SetBits(gGx->mLineSize, 0x400000, halfAspect << 22);
    SendBp(gGx->mLineSize);
    fn_800362A0();
    SendBp(field | 0x68000000);
    fn_800362A0();
}

// Called with every viewport while the fog is adjusted, and does nothing
void fn_8003740C(f32, f32) {}
