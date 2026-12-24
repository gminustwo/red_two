#include "Sdk/GXCommand.hpp"

#ifdef __MWERKS__
#pragma bool off                         // it was C
#endif

// The stages that put textures and colors together.

// The common modes, the first stage from the vertices' color, later ones from the stage before
void fn_800362C4(s32 stage, s32 mode) {
    s32 color = 10;
    s32 alpha = 5;
    if (stage != 0) {
        color = 0;
        alpha = 0;
    }
    switch (mode) {
    case 0:                                             // multiply
        fn_80036468(stage, 15, 8, color, 15);
        fn_800364E8(stage, 7, 4, alpha, 7);
        break;
    case 1:                                             // by the texture's alpha
        fn_80036468(stage, color, 8, 9, 15);
        fn_800364E8(stage, 7, 7, 7, alpha);
        break;
    case 2:                                             // toward white
        fn_80036468(stage, color, 12, 8, 15);
        fn_800364E8(stage, 7, 4, alpha, 7);
        break;
    case 3:                                             // the texture alone
        fn_80036468(stage, 15, 15, 15, 8);
        fn_800364E8(stage, 7, 7, 7, 4);
        break;
    case 4:                                             // the color alone
        fn_80036468(stage, 15, 15, 15, color);
        fn_800364E8(stage, 7, 7, 7, alpha);
        break;
    }
    fn_8003656C(stage, 0, 0, 0, 1, 0);
    fn_8003662C(stage, 0, 0, 0, 1, 0);
}

void fn_80036468(s32 stage, s32 a, s32 b, s32 c, s32 d) {
    u32* const word = &gGx->mTevColor[stage];
    SetBits(*word, 0xF000, a << 12);
    SetBits(*word, 0xF00, b << 8);
    SetBits(*word, 0xF0, c << 4);
    SetBits(*word, 0xF, d);
    SendBp(*word);
    gGx->mNoFlush = 1;
}

void fn_800364E8(s32 stage, s32 a, s32 b, s32 c, s32 d) {
    u32* const word = &gGx->mTevAlpha[stage];
    SetBits(*word, 0xE000, a << 13);
    SetBits(*word, 0x1C00, b << 10);
    SetBits(*word, 0x380, c << 7);
    SetBits(*word, 0x70, d << 4);
    SendBp(*word);
    gGx->mNoFlush = 1;
}

// Operations 0 and 1 calculate, the others compare
#define SetOperation(words, stage, op, bias, scale, clamp, out)     \
    do {                                                            \
        u32* const word = &gGx->words[stage];                       \
        SetBits(*word, 0x40000, ((op) & 1) << 18);                  \
        if ((op) <= 1) {                                            \
            SetBits(*word, 0x300000, (scale) << 20);                \
            SetBits(*word, 0x30000, (bias) << 16);                  \
        } else {                                                    \
            SetBits(*word, 0x300000, ((op) >> 1 & 3) << 20);        \
            SetBits(*word, 0x30000, 3 << 16);                       \
        }                                                           \
        SetBits(*word, 0x80000, (clamp) << 19);                     \
        SetBits(*word, 0xC00000, (out) << 22);                      \
        SendBp(*word);                                              \
        gGx->mNoFlush = 1;                                          \
    } while (0)

void fn_8003656C(s32 stage, s32 op, s32 bias, s32 scale, u8 clamp, s32 out) {
    SetOperation(mTevColor, stage, op, bias, scale, clamp, out);
}

void fn_8003662C(s32 stage, s32 op, s32 bias, s32 scale, u8 clamp, s32 out) {
    SetOperation(mTevAlpha, stage, op, bias, scale, clamp, out);
}

void fn_800366EC(s32 reg, GXColor color) {
    u32 redAlpha = 0;
    SetBits(redAlpha, 0x7FF, color.r);
    SetBits(redAlpha, 0x7FF000, color.a << 12);
    SetNumber(redAlpha, 0xE0 + reg * 2);
    u32 blueGreen = 0;
    SetBits(blueGreen, 0x7FF, color.b);
    SetBits(blueGreen, 0x7FF000, color.g << 12);
    SetNumber(blueGreen, 0xE1 + reg * 2);
    SendBp(redAlpha);
    SendBp(blueGreen);                  // three times, perhaps because the chip takes a while
    SendBp(blueGreen);
    SendBp(blueGreen);
    gGx->mNoFlush = 1;
}

void fn_80036760(s32 reg, GXColorS10 color) {
    u32 redAlpha = 0;
    SetBits(redAlpha, 0x7FF, color.r & 0x7FF);
    SetBits(redAlpha, 0x7FF000, (color.a & 0x7FF) << 12);
    SetNumber(redAlpha, 0xE0 + reg * 2);
    u32 blueGreen = 0;
    SetBits(blueGreen, 0x7FF, color.b & 0x7FF);
    SetBits(blueGreen, 0x7FF000, (color.g & 0x7FF) << 12);
    SetNumber(blueGreen, 0xE1 + reg * 2);
    SendBp(redAlpha);
    SendBp(blueGreen);
    SendBp(blueGreen);
    SendBp(blueGreen);
    gGx->mNoFlush = 1;
}

void fn_800367D4(s32 reg, GXColor color) {
    u32 redAlpha = 0;
    SetBits(redAlpha, 0xFF, color.r);
    SetBits(redAlpha, 0xFF000, color.a << 12);
    SetBits(redAlpha, 0xF00000, 8 << 20);
    SetNumber(redAlpha, 0xE0 + reg * 2);
    u32 blueGreen = 0;
    SetBits(blueGreen, 0xFF, color.b);
    SetBits(blueGreen, 0xFF000, color.g << 12);
    SetBits(blueGreen, 0xF00000, 8 << 20);
    SetNumber(blueGreen, 0xE1 + reg * 2);
    SendBp(redAlpha);
    SendBp(blueGreen);
    gGx->mNoFlush = 1;
}

void fn_80036848(s32 stage, s32 color) {
    u32* const word = &gGx->mTevKonst[stage >> 1];
    if (stage & 1) SetBits(*word, 0x7C000, color << 14);
    else SetBits(*word, 0x1F0, color << 4);
    SendBp(*word);
    gGx->mNoFlush = 1;
}

void fn_800368B4(s32 stage, s32 alpha) {
    u32* const word = &gGx->mTevKonst[stage >> 1];
    if (stage & 1) SetBits(*word, 0xF80000, alpha << 19);
    else SetBits(*word, 0x3E00, alpha << 9);
    SendBp(*word);
    gGx->mNoFlush = 1;
}

void fn_80036920(s32 stage, s32 rasters, s32 textures) {
    u32* const word = &gGx->mTevAlpha[stage];
    SetBits(*word, 3, rasters);
    SetBits(*word, 0xC, textures << 2);
    SendBp(*word);
    gGx->mNoFlush = 1;
}

void fn_80036978(s32 table, s32 red, s32 green, s32 blue, s32 alpha) {
    const s32 first = table * 2;
    u32* word = &gGx->mTevKonst[first];
    SetBits(*word, 3, red);
    SetBits(*word, 0xC, green << 2);
    SendBp(*word);
    word = &gGx->mTevKonst[first + 1];
    SetBits(*word, 3, blue);
    SetBits(*word, 0xC, alpha << 2);
    SendBp(*word);
    gGx->mNoFlush = 1;
}

void fn_80036A18(s32 comp0, u8 ref0, s32 op, s32 comp1, u8 ref1) {
    u32 word = 0;
    SetBits(word, 0xFF, ref0);
    SetBits(word, 0xFF00, ref1 << 8);
    SetBits(word, 0x70000, comp0 << 16);
    SetBits(word, 0x380000, comp1 << 19);
    SetBits(word, 0xC00000, op << 22);
    SetNumber(word, 0xF3);
    SendBp(word);
    gGx->mNoFlush = 1;
}

void fn_80036A68(s32 op, s32 format, u32 bias) {
    u32 first = 0;
    SetBits(first, 0xFFFFFF, bias);
    SetNumber(first, 0xF4);
    u32 kind;
    switch (format) {
    case 0x11: kind = 0; break;         // 8 bits
    case 0x13: kind = 1; break;         // 16
    case 0x16: kind = 2; break;         // 24
    default: kind = 2; break;
    }
    u32 second = 0;
    SetBits(second, 3, kind);
    SetBits(second, 0xC, op << 2);
    SetNumber(second, 0xF5);
    SendBp(first);
    SendBp(second);
    gGx->mNoFlush = 1;
}

void fn_80036AEC(s32 stage, s32 coord, s32 map, s32 channel) {
    // what the chip calls the channels
    static const s32 sColorSource[9] = {0, 1, 0, 1, 0, 1, 7, 5, 6};
    u32* const word = &gGx->mTevOrder[stage / 2];
    gGx->mTexMaps[stage] = map;
    u32 number = map & ~0x100;
    number = number >= 8 ? 0 : number;
    if (coord >= 8) coord = 0;
    if (stage & 1) {
        SetBits(*word, 0x7000, number << 12);
        SetBits(*word, 0x38000, coord << 15);
        SetBits(*word, 0x380000, (channel == 255 ? 7 : sColorSource[channel]) << 19);
        SetBits(*word, 0x40000, (map != 255 && !(map & 0x100)) << 18);
    } else {
        SetBits(*word, 7, number);
        SetBits(*word, 0x38, coord << 3);
        SetBits(*word, 0x380, (channel == 255 ? 7 : sColorSource[channel]) << 7);
        SetBits(*word, 0x40, (map != 255 && !(map & 0x100)) << 6);
    }
    SendBp(*word);
    gGx->mNoFlush = 1;
    gGx->mDirty |= 1;
}

void fn_80036C8C(u8 count) {
    SetBits(gGx->mGenMode, 0x3C00, (count - 1) << 10);
    gGx->mDirty |= 4;
}
