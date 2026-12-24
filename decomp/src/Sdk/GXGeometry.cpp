#include "Sdk/GXCommand.hpp"

#ifdef __MWERKS__
#pragma bool off                         // it was C
#endif

// Starting to draw, and how lines, points and triangles become pixels.

void fn_800330A4() {
    if (gGx->mDirty & 1) GXSendTexSizes();
    if (gGx->mDirty & 2) GXSendIndirectMask();
    if (gGx->mDirty & 4) GXSendGenMode();
    if (gGx->mDirty & 8) GXSendVertexParts();
    if (gGx->mDirty & 0x10) GXSendVertexFormats();
    gGx->mDirty = 0;
}

void GXSendEmptyVertices();

void fn_80033130(s32 primitive, s32 format, u16 count) {
    if (gGx->mDirty != 0) fn_800330A4();
    // mFlushVertices and mNoFlush in one
    if (*reinterpret_cast<u32*>(&gGx->mFlushVertices) != 0) GXSendEmptyVertices();
    Put8(format | primitive);
    gGxFifo.mU16 = count;
}

// Triangles without a size: the chip's way to finish what came before
void GXSendEmptyVertices() {
    const u32 size = gGx->mFlushVertices * gGx->mVertexSize;
    Put8(0x98);
    gGxFifo.mU16 = gGx->mFlushVertices;
    for (u32 i = 0; i < size; i += 4) Put32(0);
    gGx->mNoFlush = 0;
}

void fn_80033294(u8 width, s32 texOffset) {
    SetBits(gGx->mLineSize, 0xFF, width);
    SetBits(gGx->mLineSize, 0x70000, texOffset << 16);
    SendBp(gGx->mLineSize);
    gGx->mNoFlush = 1;
}

void fn_800332EC(u8 size, s32 texOffset) {
    SetBits(gGx->mLineSize, 0xFF00, size << 8);
    SetBits(gGx->mLineSize, 0x380000, texOffset << 19);
    SendBp(gGx->mLineSize);
    gGx->mNoFlush = 1;
}

void fn_80033340(s32 coord, u8 lines, u8 points) {
    SetBits(gGx->mTexSizeS[coord], 0x40000, lines << 18);
    SetBits(gGx->mTexSizeS[coord], 0x80000, points << 19);
    SendBp(gGx->mTexSizeS[coord]);
    gGx->mNoFlush = 1;
}

void fn_800333A4(s32 mode) {
    // the chip has front and back the other way around
    switch (mode) {
    case 1: mode = 2; break;
    case 2: mode = 1; break;
    }
    SetBits(gGx->mGenMode, 0xC000, mode << 14);
    gGx->mDirty |= 4;
}

void fn_800333F4(u8 on) {
    SetBits(gGx->mGenMode, 0x80000, on << 19);
    SendBp(0xFE080000);                 // of the next command only this bit counts
    SendBp(gGx->mGenMode);
}

void GXSendGenMode() {
    SendBp(gGx->mGenMode);
    gGx->mNoFlush = 1;
}
