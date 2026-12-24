#pragma once

#include "Engine/Vec.hpp"
#include "Sdk/MTX.hpp"
#include "types.h"

// The SDK's graphics library. The names in the comments are guesses from the arguments and the order of the functions.

// Where the graphics chip takes its commands
union GXFifo {
    u8 mU8;
    s8 mS8;
    u16 mU16;
    s16 mS16;
    u32 mU32;
    f32 mF32;
};
#ifdef __MWERKS__
volatile GXFifo gGxFifo : 0xCC008000;       // CodeWarrior's way to put a variable at an address
#else
#define gGxFifo (*reinterpret_cast<volatile GXFifo*>(0xCC008000))
#endif

struct GXColor {
    u8 r, g, b, a;
};

struct GXColorS10 {
    s16 r, g, b, a;
};

// A texture: what the chip gets for it, and what the library notes
struct GXTexObj {
    u32 mMode0;                 // bits 0 wrapS, 2 wrapT, 4 linear when large, 5 the filter when small, 8 edgeLod off, 9 bias,
                                // 19 anisotropy, 21 clampBias
    u32 mMode1;                 // the nearest and the farthest level, in sixteenths
    u32 mImage0;                // +0x08: bits 0 width - 1, 10 height - 1, 20 format
    u32 mImage3;                // +0x0C: its address / 32
    u32 mUserData;              // +0x10
    s32 mFormat;                // +0x14
    u32 mPalette;               // +0x18
    u16 mTiles;                 // +0x1C: of the largest level
    u8 mTileKind;               // +0x1E: how fn_80035730 has to load it
    u8 mFlags;                  // +0x1F: 1 has smaller levels, 2 without a palette
};
CHECK_SIZEOF(GXTexObj, 0x20);

struct GXTlutObj {
    u32 mFormat;                // bits 0 where it was loaded to, 10 the format
    u32 mAddress;               // / 32
    u16 mCount;
};
CHECK_SIZEOF(GXTlutObj, 0xC);

// Parts of the chip's memory that textures and palettes are read into.
struct GXTexRegion {
    u32 mEven;                  // bits 0 address / 32, 15 and 18 width and height, 21 loaded by hand
    u32 mOdd;
    u16 mEvenSize;              // +0x08: / 32, of one that is loaded by hand
    u16 mOddSize;
    u8 mIs32Bit;                // +0x0C
    u8 mIsCache;                // +0x0D
};
CHECK_SIZEOF(GXTexRegion, 0x10);
struct GXTlutRegion {
    u32 mPlace;                 // bits 0 address / 512, 10 size
    GXTlutObj mPalette;         // the one that is there
};
CHECK_SIZEOF(GXTlutRegion, 0x10);
typedef GXTexRegion* (*GXTexRegionCallback)(GXTexObj* texture, s32 map);
typedef GXTlutRegion* (*GXTlutRegionCallback)(u32 palette);

struct GXLightObj {
    u32 x00_[3];
    u32 mColor;                 // +0x0C
    f32 mAngle[3];              // +0x10: the factors by the angle: 1, x, x * x
    f32 mDistance[3];           // +0x1C: and by the distance
    f32 mPosition[3];           // +0x28
    f32 mWay[3];                // +0x34
};
CHECK_SIZEOF(GXLightObj, 0x40);

// How the picture is drawn, copied out and shown.
struct GXRenderModeObj {
    u32 mTvMode;
    u16 mWidth;                 // +0x04: of what is drawn
    u16 mHeight;
    u16 mCopiedHeight;          // +0x08: after fn_80033838's stretching
    u16 mLeft;                  // +0x0A: on the screen
    u16 mTop;
    u16 mShownWidth;            // +0x0E
    u16 mShownHeight;
    u32 mFields;                // +0x14: whether each half picture comes from its own memory
    u8 mFieldRendering;         // +0x18
    u8 mAntialias;              // +0x19
    u8 mPattern[12][2];         // +0x1A: where the samples of a pixel lie
    u8 mFilter[7];              // +0x32: over the lines
};
CHECK_OFFSETOF(GXRenderModeObj, mFields, 0x14);
CHECK_OFFSETOF(GXRenderModeObj, mFilter, 0x32);
CHECK_SIZEOF(GXRenderModeObj, 0x3C);
// Modes of the SDK
extern "C" GXRenderModeObj lbl_8006663C;    // 480 lines, interlaced
extern "C" GXRenderModeObj lbl_8006672C;    // the same for Brazil
extern "C" GXRenderModeObj lbl_800667A4;    // 640 by 264
extern "C" GXRenderModeObj lbl_800667E0;    // 528 lines, interlaced, for Europe


// The library's copy of what the chip was told. The registers named after their number in the chip hold it in the top byte.
struct GXData {
    u16 mFlushVertices;         // fn_80032AEC: how many empty vertices have to follow a change
    u16 mNoFlush;               // 0 after a command to the transform unit, 1 after one to the rasterizer
    u32 mVertexSize;            // +0x004: in bytes, as fn_80031E54 described it
    u32 mCpEnable;              // +0x008: bits 0 reading, 1 breakpoint, 2 and 3 interrupts for too much and too little, 4 linked,
                                // 5 interrupt at the breakpoint
    u32 mCpStatus;              // +0x00C: bits 0 too much, 1 too little, 2 read idle, 3 commands idle, 4 breakpoint
    u32 mCpClear;               // +0x010
    u32 mVertexLow;             // +0x014: how each part of a vertex is sent
    u32 mVertexHigh;
    u32 mVatA[8];               // +0x01C
    u32 mVatB[8];
    u32 mVatC[8];
    u32 mLineSize;              // +0x07C
    u32 mMatrixLow;             // +0x080: which matrices are in use
    u32 mMatrixHigh;
    u32 mArrays[4];             // +0x088: of the last four attributes
    u32 mStrides[4];            // +0x098
    u32 mAmbient[2];            // +0x0A8
    u32 mMaterial[2];           // +0x0B0
    u32 mTexSizeS[8];           // +0x0B8
    u32 mTexSizeT[8];
    u32 mScissorLow;            // +0x0F8
    u32 mScissorHigh;
    u32 mTevOrder[8];           // +0x100
    u32 mIndirectOrder;         // +0x120
    u32 mMask;                  // +0x124
    u32 mIndirectScale[2];      // +0x128
    u32 mTevColor[16];          // +0x130
    u32 mTevAlpha[16];          // +0x170
    u32 mTevKonst[8];           // +0x1B0
    u32 mBlend;                 // +0x1D0
    u32 mDstAlpha;
    u32 mDepth;                 // +0x1D8
    u32 mPixel;
    u32 mDispSource;            // +0x1E0: what fn_80033BA0 copies
    u32 mDispSize;
    u32 mDispStride;            // +0x1E8
    u32 mDispControl;
    u32 mCopySource;            // +0x1F0: what fn_80033D10 copies
    u32 mCopySize;
    u32 mCopyStride;            // +0x1F8
    u32 mCopyControl;           // +0x1FC
    u8 mCopyIsDepth;            // +0x200
    u32 mGenMode;               // +0x204
    GXTexRegion mTexRegions[8];         // +0x208
    GXTexRegion mTexRegionsIndexed[4];  // +0x288
    u32 mNextTexRegion;         // +0x2C8
    u32 mNextTexRegionIndexed;
    GXTlutRegion mTlutRegions[20];      // +0x2D0
    GXTexRegionCallback mTexRegionCallback;     // +0x410
    GXTlutRegionCallback mTlutRegionCallback;
    s32 mNormalType;            // +0x418
    u8 mHasNormal;              // +0x41C
    u8 mHasNormals;             // +0x41D: three of them
    s32 mProjectionType;        // +0x420
    f32 mProjection[6];         // the parts of the matrix that aren't 0 or 1
    f32 mViewport[6];           // +0x43C: left, top, width, height, near, far
    u8 mFogAdjusted;            // +0x454: fn_80036E74 is on
    f32 mFogWidth;
    u32 mTexImages[8];          // +0x45C: mImage0 of the textures in use
    u32 mTexModes[8];           // +0x47C: their mMode0
    u32 mTexMaps[16];           // +0x49C: of the TEV's stages
    u32 mTexCoordsByHand;       // +0x4DC
    u8 x4e0_[0xC];
    u8 mInDisplayList;          // +0x4EC
    u8 mSaveDisplayList;
    u8 mVatDirty;               // +0x4EE: a bit for each format
    u8 x4ef_;
    u32 mDirty;                 // what isn't sent yet: bits 0 texture sizes, 1 mMask, 2 mGenMode, 3 the vertices' parts, 4 formats
};
CHECK_OFFSETOF(GXData, mVertexLow, 0x14);
CHECK_OFFSETOF(GXData, mTexSizeS, 0xB8);
CHECK_OFFSETOF(GXData, mTevColor, 0x130);
CHECK_OFFSETOF(GXData, mBlend, 0x1D0);
CHECK_OFFSETOF(GXData, mCopyControl, 0x1FC);
CHECK_OFFSETOF(GXData, mTexRegionCallback, 0x410);
CHECK_OFFSETOF(GXData, mTexImages, 0x45C);
CHECK_OFFSETOF(GXData, mTexMaps, 0x49C);
CHECK_OFFSETOF(GXData, mInDisplayList, 0x4EC);
CHECK_SIZEOF(GXData, 0x4F4);
extern GXData* gGx;

// The hardware's registers that the library reaches through pointers
extern volatile u32* gGxPi;     // the processor's end of the commands
extern volatile u16* gGxCp;     // the chip's end
extern volatile u16* gGxPe;     // the pixels
extern volatile u16* gGxMi;     // counters of the memory

struct GXFifoObj {
    u8* mBase;
    u8* mTop;                   // its last word
    u32 mSize;
    u32 mHigh;                  // +0x0C: interrupts beyond these
    u32 mLow;
    u8* mRead;                  // +0x14
    u8* mWrite;
    s32 mDistance;              // +0x1C
    u32 x20_[24];
};
CHECK_SIZEOF(GXFifoObj, 0x80);
GXFifoObj* fn_800300AC(void* fifo, u32 size);               // GXInit
void fn_80031128(GXFifoObj* fifo, void* memory, u32 size);  // GXInitFifoBase
void fn_80031204(GXFifoObj* fifo, u32 high, u32 low);       // GXInitFifoLimits
void fn_80031210(GXFifoObj* fifo);                          // GXSetCPUFifo
void fn_80031320(GXFifoObj* fifo);                          // GXSetGPFifo
void fn_80031498(GXFifoObj* fifo);                          // GXSaveCPUFifo
void fn_80031594(GXFifoObj* fifo);                          // GXSaveGPFifo
void fn_800315C4(u8* overHigh, u8* underLow, u8* readIdle, u8* commandIdle, u8* breakpoint);    // GXGetGPStatus
void fn_80031628(GXFifoObj* fifo, void** read, void** write);         // GXGetFifoPtrs
void fn_800316D0(void* place);                              // GXEnableBreakPt: the chip waits there
void fn_80031768();                                         // GXDisableBreakPt
void* fn_800316C0(const GXFifoObj* fifo);                   // GXGetFifoBase
u32 fn_800316C8(const GXFifoObj* fifo);                     // GXGetFifoSize
GXFifoObj* fn_80031A34();                                   // GXGetCPUFifo
GXFifoObj* fn_80031A3C();                                   // GXGetGPFifo
void fn_80032B44();                                         // GXFlush
volatile void* fn_80031A44(void* buffer);                         // GXRedirectWriteGatherPipe: gGxFifo's data goes to memory
void fn_80031B48();                                         // GXRestoreWriteGatherPipe
void fn_800330A4();                                         // __GXSetDirtyState
void fn_80031E54(s32 attribute, s32 type);                  // GXSetVtxDesc
void fn_800322F4();                                         // GXClearVtxDesc
void fn_80032340(s32 format, s32 attribute, s32 count, s32 type, u8 fraction);                  // GXSetVtxAttrFmt
void fn_80032738(s32 attribute, const void* data, u8 stride);      // GXSetArray
void fn_800327C4();                                         // GXInvalidateVtxCache
void fn_800327D4(s32 coord, s32 function, s32 source, u32 matrix, u8 normalize, u32 postMatrix);    // GXSetTexCoordGen2
void fn_80032AA4(u8 count);                                 // GXSetNumTexGens
void fn_80032AEC(s32 what, u32 value);                      // GXSetMisc
void fn_80032BAC();                                         // GXResetWriteGatherPipe
void fn_80032BE0();                                         // GXAbortFrame
void fn_80032CAC();                                         // GXSetDrawDone
typedef void (*GXDrawDoneCallback)();
GXDrawDoneCallback fn_80032F5C(GXDrawDoneCallback function);        // GXSetDrawDoneCallback: gives back the one before
void fn_80032D4C();                                         // GXPixModeSync
void fn_80032D70();                                         // GXTexModeSync
void fn_80032D94(s32 function, u8 threshold);               // GXPokeAlphaMode
void fn_80032DA8(s32 mode);                                 // GXPokeAlphaRead
void fn_80032DBC(u8 on);                                    // GXPokeAlphaUpdate
void fn_80032DD8(s32 type, s32 source, s32 destination, s32 op);        // GXPokeBlendMode
void fn_80032E60(u8 on);                                    // GXPokeColorUpdate
void fn_80032E7C(u8 on, u8 alpha);                          // GXPokeDstAlpha
void fn_80032E90(u8 on);                                    // GXPokeDither
void fn_80032EAC(u8 test, s32 function, u8 write);          // GXPokeZMode
void fn_80033130(s32 primitive, s32 format, u16 count);     // GXBegin
void fn_80033294(u8 width, s32 texOffset);                  // GXSetLineWidth
void fn_800332EC(u8 size, s32 texOffset);                   // GXSetPointSize
void fn_80033340(s32 coord, u8 lines, u8 points);           // GXEnableTexOffsets
void fn_800333A4(s32 mode);                                 // GXSetCullMode
void fn_800333F4(u8 on);                                    // GXSetCoPlanar
void fn_8003345C(u16 left, u16 top, u16 width, u16 height); // GXSetDispCopySrc
void fn_800335DC(u16 width, u16 height);                    // GXSetDispCopyDst
void fn_80033790(s32 fields);                               // GXSetDispCopyFrame2Field
void fn_800337BC(s32 clamp);                                // GXSetCopyClamp
u32 fn_80033838(f32 scale);                                 // GXSetDispCopyYScale: the lines there will be
void fn_800338F4(GXColor color, u32 depth);                 // GXSetCopyClear
void fn_80033B84(s32 gamma);                                // GXSetDispCopyGamma
void fn_80033BA0(void* pixels, u8 clear);                   // GXCopyDisp
void fn_8003351C(u16 left, u16 top, u16 width, u16 height); // GXSetTexCopySrc
void fn_80033620(u16 width, u16 height, s32 format, u8 mipmap);     // GXSetTexCopyDst
void fn_8003395C(u8 antialias, const u8 (*pattern)[2], u8 vertical, const u8* filter);      // GXSetCopyFilter
void fn_80033D10(void* pixels, u8 clear);                   // GXCopyTex
void fn_80033EA0();                                         // GXClearBoundingBox
void fn_80033ED8(GXLightObj* light, f32 a0, f32 a1, f32 a2, f32 k0, f32 k1, f32 k2);        // GXInitLightAttn
void fn_80033EF4(GXLightObj* light, f32 a0, f32 a1, f32 a2);      // GXInitLightAttnA, by the angle
void fn_80033F04(GXLightObj* light, f32 k0, f32 k1, f32 k2);      // GXInitLightAttnK, by the distance
void fn_80033F14(GXLightObj* light, f32 cutoff, s32 function);      // GXInitLightSpot
void fn_80034094(GXLightObj* light, f32 distance, f32 brightness, s32 function);                // GXInitLightDistAttn
void fn_80034164(GXLightObj* light, f32 x, f32 y, f32 z);   // GXInitLightPos
void fn_80034174(GXLightObj* light, f32 x, f32 y, f32 z);   // GXInitLightDir
void fn_80034190(GXLightObj* light, f32 x, f32 y, f32 z);   // GXInitSpecularDir
void fn_80034264(GXLightObj* light, GXColor color);         // GXInitLightColor
void fn_8003428C(const GXLightObj* light, u32 id);          // GXLoadLightObjImm
void fn_800343D0(u32 index, u32 id);                        // GXLoadLightObjIndx
void fn_800344AC(s32 channel, GXColor color);               // GXSetChanAmbColor
void fn_80034614(s32 channel, GXColor color);               // GXSetChanMatColor
void fn_8003477C(u8 count);                                 // GXSetNumChans
void fn_800347C8(s32 channel, u8 on, s32 ambient, s32 material, u32 lights, s32 diffuse,        // GXSetChanCtrl
                 s32 attenuation);
u32 fn_80034A10(u16 width, u16 height, s32 format, u8 mipmap, u8 maxLod);         // GXGetTexBufferSize
void fn_80034C34(void* texture, void* pixels, u16 width, u16 height, s32 format, s32 wrapS,     // GXInitTexObj
                 s32 wrapT, u8 mipmap);
void fn_80034E88(void* texture, void* pixels, u16 width, u16 height, s32 format, s32 wrapS,     // GXInitTexObjCI
                 s32 wrapT, u8 mipmap, u32 palette);
void fn_80034ED0(void* texture, s32 minFilter, s32 magFilter, f32 minLod, f32 maxLod, f32 bias,   // GXInitTexObjLOD
                 u8 clampBias, u8 edgeLod, s32 anisotropy);
u16 fn_80035080(const GXTexObj* texture);                   // GXGetTexObjWidth
void fn_80035064(GXTexObj* texture, u32 data);              // GXInitTexObjUserData
u32 fn_8003506C(const GXTexObj* texture);                   // GXGetTexObjUserData
void* fn_80035074(const GXTexObj* texture);                 // GXGetTexObjData: a physical address
u16 fn_80035090(const GXTexObj* texture);                   // GXGetTexObjHeight
f32 fn_800350A8(const GXTexObj* texture);                   // GXGetTexObjMaxLOD
s32 fn_800350A0(const GXTexObj* texture);                   // GXGetTexObjFmt
void fn_80035284(void* texture, s32 map);                   // GXLoadTexObj
void fn_800350DC(GXTexObj* texture, GXTexRegion* region, s32 map);         // GXLoadTexObjPreLoaded
void fn_800352D8(GXTlutObj* palette, void* colors, s32 format, u16 count);      // GXInitTlutObj
void fn_80035320(GXTlutObj* palette, u32 name);             // GXLoadTlut
void fn_800353BC(GXTexRegion* region, u8 is32Bit, u32 even, s32 evenSize, u32 odd, s32 oddSize);       // GXInitTexCacheRegion
void fn_800354DC(GXTexRegion* region, u32 even, u32 evenSize, u32 odd, u32 oddSize);    // GXInitTexPreLoadRegion
void fn_8003556C(GXTlutRegion* region, u32 address, s32 size);      // GXInitTlutRegion
void fn_800355B4(GXTexRegion* region);                      // GXInvalidateTexRegion
void fn_800356C0();                                         // GXInvalidateTexAll
GXTexRegionCallback fn_80035708(GXTexRegionCallback function);      // GXSetTexRegionCallback
GXTlutRegionCallback fn_8003571C(GXTlutRegionCallback function);    // GXSetTlutRegionCallback
void fn_80035730(const GXTexObj* texture, GXTexRegion* region);     // GXPreLoadEntireTexture
void fn_80035BAC(s32 stage, s32 indirect, s32 format, s32 bias, s32 matrix, s32 wrapS, s32 wrapT, u8 add,     // GXSetTevIndirect
                 u8 lod, s32 alpha);
void fn_80035C48(s32 matrix, const f32 offset[2][3], s8 exponent);      // GXSetIndTexMtx
void fn_80035DA8(s32 stage, s32 scaleS, s32 scaleT);        // GXSetIndTexCoordScale
void fn_80035F7C(s32 stage, s32 coord, s32 map);            // GXSetIndTexOrder
void fn_800360B4(u8 count);                                 // GXSetNumIndStages
void fn_800360E0(s32 stage);                                // GXSetTevDirect
void fn_80036128(s32 stage, s32 indirect, u8 isSigned, u8 replace, s32 matrix);         // GXSetTevIndWarp
void fn_8003618C(s32 stage);                                // GXSetTevIndRepeat
void fn_800362C4(s32 stage, s32 mode);                      // GXSetTevOp
void fn_80036468(s32 stage, s32 a, s32 b, s32 c, s32 d);    // GXSetTevColorIn
void fn_800364E8(s32 stage, s32 a, s32 b, s32 c, s32 d);    // GXSetTevAlphaIn
void fn_8003656C(s32 stage, s32 op, s32 bias, s32 scale, u8 clamp, s32 out);                    // GXSetTevColorOp
void fn_8003662C(s32 stage, s32 op, s32 bias, s32 scale, u8 clamp, s32 out);                    // GXSetTevAlphaOp
void fn_800366EC(s32 reg, GXColor color);                   // GXSetTevColor
void fn_80036760(s32 reg, GXColorS10 color);                // GXSetTevColorS10
void fn_800367D4(s32 reg, GXColor color);                   // GXSetTevKColor
void fn_80036848(s32 stage, s32 color);                     // GXSetTevKColorSel
void fn_800368B4(s32 stage, s32 alpha);                     // GXSetTevKAlphaSel
void fn_80036920(s32 stage, s32 rasters, s32 textures);     // GXSetTevSwapMode
void fn_80036978(s32 table, s32 red, s32 green, s32 blue, s32 alpha);       // GXSetTevSwapModeTable
void fn_80036A18(s32 comp0, u8 ref0, s32 op, s32 comp1, u8 ref1);       // GXSetAlphaCompare
void fn_80036A68(s32 op, s32 format, u32 bias);             // GXSetZTexture
void fn_80036AEC(s32 stage, s32 coord, s32 map, s32 channel);           // GXSetTevOrder
void fn_80036C8C(u8 count);                                 // GXSetNumTevStages
void fn_80036CC0(s32 type, f32 start, f32 end, f32 nearZ, f32 farZ, GXColor color);             // GXSetFog
void fn_80036E74(u8 on, u16 center, const void* table);     // GXSetFogRangeAdj
void fn_80036F74(s32 type, s32 source, s32 destination, s32 op);        // GXSetBlendMode
void fn_80037078(u8 on);                                    // GXSetColorUpdate
void fn_800370B8(u8 on);                                    // GXSetAlphaUpdate
void fn_800370F8(u8 test, s32 function, u8 write);          // GXSetZMode
void fn_80037170(u8 beforeTexture);                         // GXSetZCompLoc
void fn_800371B0(s32 pixels, s32 depth);                    // GXSetPixelFmt
void fn_800372C0(u8 on);                                    // GXSetDither
void fn_80037300(u8 on, u8 alpha);                          // GXSetDstAlpha
void fn_80037354(u8 odd, u8 even);                          // GXSetFieldMask
void fn_8003738C(u8 field, u8 halfAspect);                  // GXSetFieldMode
void fn_80037410(void* list, u32 size);                     // GXBeginDisplayList
u32 fn_800374D8();                                          // GXEndDisplayList: its size
void fn_800375AC(const void* list, u32 size);                // GXCallDisplayList
void fn_8003761C(Mtx44* m, s32 type);                       // GXSetProjection
void fn_8003777C(const Mtx34* m, u32 matrix);               // GXLoadPosMtxImm
void fn_800377B8(u16 index, u32 matrix);                    // GXLoadPosMtxIndx
void fn_800377E8(const Mtx34* m, u32 matrix);               // GXLoadNrmMtxImm
void fn_80037828(u16 index, u32 matrix);                    // GXLoadNrmMtxIndx3x3
void fn_8003785C(u32 matrix);                               // GXSetCurrentMtx
void fn_80037898(const Mtx34* m, u32 matrix, s32 type);     // GXLoadTexMtxImm
void fn_8003791C(u16 index, u32 matrix, s32 type);           // GXLoadTexMtxIndx
void fn_80037980(u32 field, f32 x, f32 y, f32 width, f32 height, f32 nearZ, f32 farZ);          // GXSetViewportJitter
void fn_80037A9C(f32 x, f32 y, f32 width, f32 height, f32 nearZ, f32 farZ);                     // GXSetViewport
void fn_80037AC0(u32 x, u32 y, u32 width, u32 height);      // GXSetScissor
void fn_80037B70(s32 x, s32 y);                             // GXSetScissorBoxOffset
void fn_80037BB4(s32 mode);                                 // GXSetClipMode
void fn_80037C60();                                         // GXInitXfRasMetric: starts the counters

// What goes between GXBegin and the end of the vertices.
inline void GXPosition2f32(f32 x, f32 y) {
    gGxFifo.mF32 = x;
    gGxFifo.mF32 = y;
}
inline void GXPosition3f32(f32 x, f32 y, f32 z) {
    gGxFifo.mF32 = x;
    gGxFifo.mF32 = y;
    gGxFifo.mF32 = z;
}
inline void GXTexCoord2f32(f32 s, f32 t) {
    gGxFifo.mF32 = s;
    gGxFifo.mF32 = t;
}
inline void GXPosition2s8(s8 x, s8 y) {
    gGxFifo.mS8 = x;
    gGxFifo.mS8 = y;
}
inline void GXPosition3s16(s16 x, s16 y, s16 z) {
    gGxFifo.mS16 = x;
    gGxFifo.mS16 = y;
    gGxFifo.mS16 = z;
}
inline void GXNormal3s8(s8 x, s8 y, s8 z) {
    gGxFifo.mU8 = x;
    gGxFifo.mU8 = y;
    gGxFifo.mU8 = z;
}
inline void GXTexCoord2u8(u8 s, u8 t) {
    gGxFifo.mU8 = s;
    gGxFifo.mU8 = t;
}
inline void GXTexCoord2s16(s16 s, s16 t) {
    gGxFifo.mS16 = s;
    gGxFifo.mS16 = t;
}
inline void GXTexCoord2u16(u16 s, u16 t) {
    gGxFifo.mU16 = s;
    gGxFifo.mU16 = t;
}
inline void GXColor1u16(u16 color) { gGxFifo.mU16 = color; }        // RGB565
inline void GXColor4u8(u8 r, u8 g, u8 b, u8 a) {
    gGxFifo.mU8 = r;
    gGxFifo.mU8 = g;
    gGxFifo.mU8 = b;
    gGxFifo.mU8 = a;
}
inline void GXColor1x8(u8 index) { gGxFifo.mU8 = index; }

