#include "Sdk/GXCommand.hpp"
#include "Sdk/GXFifo.hpp"

#include "Sdk/Hardware.hpp"
#include "Sdk/OS.hpp"
#include "Sdk/OSTime.hpp"
#include "Sdk/PPCArch.hpp"

// Starts the graphics library: puts all of the chip's state where a program expects it.

volatile u32* gGxPi;
volatile u16* gGxCp;
volatile u16* gGxPe;
volatile u16* gGxMi;

GXData gGxDataMemory;
GXData* gGx = &gGxDataMemory;
GXFifoObj gGxFirstFifo;

#ifdef __MWERKS__
#pragma peephole off                    // the game's code shows that it was, as behind an assembly function
#endif

// Textures take turns in eight places, those with palettes in four
GXTexRegion* GXDefaultTexRegion(GXTexObj* texture, s32 map) {
    const s32 format = fn_800350A0(texture);
    if (format != 8 && format != 9 && format != 10) {
        return &gGx->mTexRegions[gGx->mNextTexRegion++ & 7];
    }
    return &gGx->mTexRegionsIndexed[gGx->mNextTexRegionIndexed++ & 3];
}

GXTlutRegion* GXDefaultTlutRegion(u32 palette) {
    if (palette >= 20) return nullptr;
    return &gGx->mTlutRegions[palette];
}

GXFifoObj* fn_800300AC(void* fifo, u32 size) {
    GXRenderModeObj* mode;
    u32 i;
    Mtx34 identity;
    GXColor clear = {64, 64, 64, 255};
    GXColor black = {0, 0, 0, 0};
    GXColor white = {255, 255, 255, 255};

    gGx->mInDisplayList = 0;
    gGx->mSaveDisplayList = 1;
    gGx->mTexCoordsByHand = 0;
    gGx->mFlushVertices = 0;
    gGxPi = reinterpret_cast<volatile u32*>(0xCC003000);
    gGxCp = reinterpret_cast<volatile u16*>(0xCC000000);
    gGxPe = reinterpret_cast<volatile u16*>(0xCC001000);
    gGxMi = reinterpret_cast<volatile u16*>(0xCC004000);

    GXFifoInit();
    fn_80031128(&gGxFirstFifo, fifo, size);
    fn_80031210(&gGxFirstFifo);
    fn_80031320(&gGxFirstFifo);
    fn_80033024();

    // The processor collects what is written to the chip
    const u32 hid2 = PPCMfhid2();
    PPCMtwpar(0x0C008000);
    PPCMthid2(hid2 | 0x40000000);

    gGx->mGenMode = 0;
    SetNumber(gGx->mGenMode, 0x00);
    gGx->mMask = 0xFF;
    SetNumber(gGx->mMask, 0x0F);
    gGx->mLineSize = 0;
    SetNumber(gGx->mLineSize, 0x22);
    for (i = 0; i < 16; i++) {
        gGx->mTevColor[i] = 0;
        gGx->mTevAlpha[i] = 0;
        gGx->mTevOrder[i / 2] = 0;
        gGx->mTexMaps[i] = 0xFF;
        SetNumber(gGx->mTevColor[i], 0xC0 + i * 2);
        SetNumber(gGx->mTevAlpha[i], 0xC1 + i * 2);
        SetNumber(gGx->mTevKonst[i / 2], 0xF6 + i / 2);
        SetNumber(gGx->mTevOrder[i / 2], 0x28 + i / 2);
    }
    gGx->mIndirectOrder = 0;
    SetNumber(gGx->mIndirectOrder, 0x27);
    for (i = 0; i < 8; i++) {
        gGx->mTexSizeS[i] = 0;
        gGx->mTexSizeT[i] = 0;
        SetNumber(gGx->mTexSizeS[i], 0x30 + i * 2);
        SetNumber(gGx->mTexSizeT[i], 0x31 + i * 2);
    }
    SetNumber(gGx->mScissorLow, 0x20);
    SetNumber(gGx->mScissorHigh, 0x21);
    SetNumber(gGx->mBlend, 0x41);
    SetNumber(gGx->mDstAlpha, 0x42);
    SetNumber(gGx->mDepth, 0x40);
    SetNumber(gGx->mPixel, 0x43);
    SetBits(gGx->mCopyControl, 0x180, 0);
    gGx->mDirty = 0;
    gGx->mVatDirty = 0;

    // How often the memory and the picture's copy are served, from the clock
    const u32 rate = gBusClock / 500;
    fn_800362A0();
    SendNewBp(rate / 2048 | 0x69000400);
    fn_800362A0();
    SendNewBp(rate / 4224 | 0x46000200);

    for (i = 0; i < 8; i++) {
        SetBits(gGx->mVatA[i], 0x40000000, 0x40000000);
        SetBits(gGx->mVatB[i], 0x80000000, 0x80000000);
        SendCp(i | 0x80, gGx->mVatB[i]);
    }
    SendXf(0x1000, 0x3F);
    SendXf(0x1012, 1);
    SendNewBp(0x5800000F);

    switch (fn_8003D268()) {
    case 0:
        mode = &lbl_8006663C;
        break;
    case 1:
        mode = &lbl_800667E0;
        break;
    case 2:
        mode = &lbl_8006672C;
        break;
    default:
        mode = &lbl_8006663C;
        break;
    }

    fn_800338F4(clear, 0xFFFFFF);
    fn_800327D4(0, 1, 4, 60, 0, 125);
    fn_800327D4(1, 1, 5, 60, 0, 125);
    fn_800327D4(2, 1, 6, 60, 0, 125);
    fn_800327D4(3, 1, 7, 60, 0, 125);
    fn_800327D4(4, 1, 8, 60, 0, 125);
    fn_800327D4(5, 1, 9, 60, 0, 125);
    fn_800327D4(6, 1, 10, 60, 0, 125);
    fn_800327D4(7, 1, 11, 60, 0, 125);
    fn_80032AA4(1);
    fn_800322F4();
    fn_800327C4();
    fn_80033294(6, 0);
    fn_800332EC(6, 0);
    fn_80033340(0, 0, 0);
    fn_80033340(1, 0, 0);
    fn_80033340(2, 0, 0);
    fn_80033340(3, 0, 0);
    fn_80033340(4, 0, 0);
    fn_80033340(5, 0, 0);
    fn_80033340(6, 0, 0);
    fn_80033340(7, 0, 0);

    identity.m[0][0] = 1.0f;
    identity.m[0][1] = 0.0f;
    identity.m[0][2] = 0.0f;
    identity.m[0][3] = 0.0f;
    identity.m[1][0] = 0.0f;
    identity.m[1][1] = 1.0f;
    identity.m[1][2] = 0.0f;
    identity.m[1][3] = 0.0f;
    identity.m[2][0] = 0.0f;
    identity.m[2][1] = 0.0f;
    identity.m[2][2] = 1.0f;
    identity.m[2][3] = 0.0f;
    fn_8003777C(&identity, 0);
    fn_800377E8(&identity, 0);
    fn_8003785C(0);
    fn_80037898(&identity, 60, 0);
    fn_80037898(&identity, 125, 0);
    fn_80037A9C(0.0f, 0.0f, mode->mWidth, mode->mCopiedHeight, 0.0f, 1.0f);

    fn_800333F4(0);
    fn_800333A4(2);
    fn_80037BB4(0);
    fn_80037AC0(0, 0, mode->mWidth, mode->mHeight);
    fn_80037B70(0, 0);
    fn_8003477C(0);
    fn_800347C8(4, 0, 0, 1, 0, 0, 2);
    fn_800344AC(4, black);
    fn_80034614(4, white);
    fn_800347C8(5, 0, 0, 1, 0, 0, 2);
    fn_800344AC(5, black);
    fn_80034614(5, white);

    fn_800356C0();
    gGx->mNextTexRegion = 0;
    for (i = 0; i < 8; i++) fn_800353BC(&gGx->mTexRegions[i], 0, i * 0x8000, 0, 0x80000 + i * 0x8000, 0);
    gGx->mNextTexRegionIndexed = 0;
    for (i = 0; i < 4; i++) {
        fn_800353BC(&gGx->mTexRegionsIndexed[i], 0, (i * 2 + 8) * 0x8000, 0, (i * 2 + 9) * 0x8000, 0);
    }
    for (i = 0; i < 16; i++) fn_8003556C(&gGx->mTlutRegions[i], 0xC0000 + i * 0x2000, 16);
    for (i = 0; i < 4; i++) fn_8003556C(&gGx->mTlutRegions[16 + i], 0xE0000 + i * 0x8000, 64);
    fn_80035708(GXDefaultTexRegion);
    fn_8003571C(GXDefaultTlutRegion);

    fn_80036AEC(0, 0, 0, 4);
    fn_80036AEC(1, 1, 1, 4);
    fn_80036AEC(2, 2, 2, 4);
    fn_80036AEC(3, 3, 3, 4);
    fn_80036AEC(4, 4, 4, 4);
    fn_80036AEC(5, 5, 5, 4);
    fn_80036AEC(6, 6, 6, 4);
    fn_80036AEC(7, 7, 7, 4);
    fn_80036AEC(8, 255, 255, 255);
    fn_80036AEC(9, 255, 255, 255);
    fn_80036AEC(10, 255, 255, 255);
    fn_80036AEC(11, 255, 255, 255);
    fn_80036AEC(12, 255, 255, 255);
    fn_80036AEC(13, 255, 255, 255);
    fn_80036AEC(14, 255, 255, 255);
    fn_80036AEC(15, 255, 255, 255);
    fn_80036C8C(1);
    fn_800362C4(0, 3);
    fn_80036A18(7, 0, 0, 7, 0);
    fn_80036A68(0, 17, 0);
    for (i = 0; i < 16; i++) {
        fn_80036848(i, 6);
        fn_800368B4(i, 0);
        fn_80036920(i, 0, 0);
    }
    fn_80036978(0, 0, 1, 2, 3);
    fn_80036978(1, 0, 0, 0, 3);
    fn_80036978(2, 1, 1, 1, 3);
    fn_80036978(3, 2, 2, 2, 3);
    for (i = 0; i < 16; i++) fn_800360E0(i);
    fn_800360B4(0);
    fn_80035DA8(0, 0, 0);
    fn_80035DA8(1, 0, 0);
    fn_80035DA8(2, 0, 0);
    fn_80035DA8(3, 0, 0);

    fn_80036CC0(0, 0.0f, 1.0f, 0.1f, 1.0f, black);
    fn_80036E74(0, 0, nullptr);
    fn_80036F74(0, 4, 5, 0);
    fn_80037078(1);
    fn_800370B8(1);
    fn_800370F8(1, 3, 1);
    fn_80037170(1);
    fn_800372C0(1);
    fn_80037300(0, 0);
    fn_800371B0(0, 0);
    fn_80037354(1, 1);
    u8 halfAspect;
    if (mode->mShownHeight == 2 * mode->mCopiedHeight) halfAspect = 1;
    else halfAspect = 0;
    fn_8003738C(mode->mFieldRendering, halfAspect);

    fn_8003345C(0, 0, mode->mWidth, mode->mHeight);
    fn_800335DC(mode->mWidth, mode->mHeight);
    fn_80033838(f32(mode->mCopiedHeight) / f32(mode->mHeight));
    fn_800337BC(3);
    fn_8003395C(mode->mAntialias, mode->mPattern, 1, mode->mFilter);
    fn_80033B84(0);
    fn_80033790(0);
    fn_80033EA0();

    fn_80032E60(1);
    fn_80032DBC(1);
    fn_80032E90(0);
    fn_80032DD8(0, 0, 1, 15);
    fn_80032D94(7, 0);
    fn_80032DA8(1);
    fn_80032E7C(0, 0);
    fn_80032EAC(1, 7, 1);
    return &gGxFirstFifo;
}
