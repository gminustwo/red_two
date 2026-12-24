#include "Sdk/GXCommand.hpp"

#ifdef __MWERKS__
#pragma bool off                         // it was C
#endif

// Textures that move the coordinates of others.

void fn_80035BAC(s32 stage, s32 indirect, s32 format, s32 bias, s32 matrix, s32 wrapS, s32 wrapT, u8 add, u8 lod,
                 s32 alpha) {
    u32 word = 0;
    SetBits(word, 3, indirect);
    SetBits(word, 0xC, format << 2);
    SetBits(word, 0x70, bias << 4);
    SetBits(word, 0x180, alpha << 7);
    SetBits(word, 0x1E00, matrix << 9);
    SetBits(word, 0xE000, wrapS << 13);
    SetBits(word, 0x70000, wrapT << 16);
    SetBits(word, 0x80000, lod << 19);
    SetBits(word, 0x100000, add << 20);
    SetNumber(word, stage + 16);
    SendBp(word);
    gGx->mNoFlush = 1;
}

// The numbers have 10 bits after the point; two bits of the exponent go with each column
static inline void SendMatrixColumn(u32 number, f32 first, f32 second, u32 exponent) {
    const s32 upper = s32(1024.0f * first) & 0x7FF;
    const s32 lower = s32(1024.0f * second) & 0x7FF;
    u32 word = 0;
    SetBits(word, 0x7FF, upper);
    SetBits(word, 0x3FF800, lower << 11);
    SetBits(word, 0xC00000, exponent << 22);
    SetNumber(word, number);
    SendBp(word);
}

void fn_80035C48(s32 matrix, const f32 offset[2][3], s8 exponent) {
    u32 number;
    switch (matrix) {
    case 1:
    case 2:
    case 3:
        number = matrix - 1;
        break;
    case 5:
    case 6:
    case 7:
        number = matrix - 5;
        break;
    case 9:
    case 10:
    case 11:
        number = matrix - 9;
        break;
    default:
        number = 0;
        break;
    }
    exponent += 17;
    SendMatrixColumn(number * 3 + 6, offset[0][0], offset[1][0], exponent & 3);
    SendMatrixColumn(number * 3 + 7, offset[0][1], offset[1][1], exponent >> 2 & 3);
    SendMatrixColumn(number * 3 + 8, offset[0][2], offset[1][2], exponent >> 4 & 3);
    gGx->mNoFlush = 1;
}

void fn_80035DA8(s32 stage, s32 scaleS, s32 scaleT) {
    switch (stage) {
    case 0:
        SetBits(gGx->mIndirectScale[0], 0xF, scaleS);
        SetBits(gGx->mIndirectScale[0], 0xF0, scaleT << 4);
        SetNumber(gGx->mIndirectScale[0], 0x25);
        SendBp(gGx->mIndirectScale[0]);
        break;
    case 1:
        SetBits(gGx->mIndirectScale[0], 0xF00, scaleS << 8);
        SetBits(gGx->mIndirectScale[0], 0xF000, scaleT << 12);
        SetNumber(gGx->mIndirectScale[0], 0x25);
        SendBp(gGx->mIndirectScale[0]);
        break;
    case 2:
        SetBits(gGx->mIndirectScale[1], 0xF, scaleS);
        SetBits(gGx->mIndirectScale[1], 0xF0, scaleT << 4);
        SetNumber(gGx->mIndirectScale[1], 0x26);
        SendBp(gGx->mIndirectScale[1]);
        break;
    case 3:
        SetBits(gGx->mIndirectScale[1], 0xF00, scaleS << 8);
        SetBits(gGx->mIndirectScale[1], 0xF000, scaleT << 12);
        SetNumber(gGx->mIndirectScale[1], 0x26);
        SendBp(gGx->mIndirectScale[1]);
        break;
    }
    gGx->mNoFlush = 1;
}

void fn_80035F7C(s32 stage, s32 coord, s32 map) {
    switch (stage) {
    case 0:
        SetBits(gGx->mIndirectOrder, 7, map);
        SetBits(gGx->mIndirectOrder, 0x38, coord << 3);
        break;
    case 1:
        SetBits(gGx->mIndirectOrder, 0x1C0, map << 6);
        SetBits(gGx->mIndirectOrder, 0xE00, coord << 9);
        break;
    case 2:
        SetBits(gGx->mIndirectOrder, 0x7000, map << 12);
        SetBits(gGx->mIndirectOrder, 0x38000, coord << 15);
        break;
    case 3:
        SetBits(gGx->mIndirectOrder, 0x1C0000, map << 18);
        SetBits(gGx->mIndirectOrder, 0xE00000, coord << 21);
        break;
    }
    SendBp(gGx->mIndirectOrder);
    gGx->mDirty |= 3;
    gGx->mNoFlush = 1;
}

void fn_800360B4(u8 count) {
    SetBits(gGx->mGenMode, 0x70000, count << 16);
    gGx->mDirty |= 6;
}

void fn_800360E0(s32 stage) { fn_80035BAC(stage, 0, 0, 0, 0, 0, 0, 0, 0, 0); }

void fn_80036128(s32 stage, s32 indirect, u8 isSigned, u8 replace, s32 matrix) {
    const s32 wrap = replace ? 6 : 0;
    fn_80035BAC(stage, indirect, 0, isSigned ? 7 : 0, matrix, wrap, wrap, 0, 0, 0);
}

void fn_8003618C(s32 stage) { fn_80035BAC(stage, 0, 0, 0, 0, 6, 6, 1, 0, 0); }

void GXSendIndirectMask() {
    const u32 count = gGx->mGenMode >> 16 & 7;
    u32 i, map;
    u32 mask = 0;
    for (i = 0; i < count; i++) {
        switch (i) {
        case 0: map = gGx->mIndirectOrder & 7; break;
        case 1: map = gGx->mIndirectOrder >> 6 & 7; break;
        case 2: map = gGx->mIndirectOrder >> 12 & 7; break;
        case 3: map = gGx->mIndirectOrder >> 18 & 7; break;
        }
        mask |= 1 << map;
    }
    if ((gGx->mMask & 0xFF) != mask) {
        SetBits(gGx->mMask, 0xFF, mask);
        SendBp(gGx->mMask);
        gGx->mNoFlush = 1;
    }
}

void fn_800362A0() {
    SendBp(gGx->mMask);
    gGx->mNoFlush = 1;
}
