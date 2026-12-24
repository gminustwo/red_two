#pragma once

#include "Engine/Vec.hpp"
#include "Sdk/GX.hpp"
#include "types.h"

// (7FD347F0 to about 7FD3C7xx) How surfaces look: turns a material into the graphics chip's color stages. One source file of the
// game; its first half is src/Engine/Material.cpp.

struct Reflection;
struct Shadow;

// Bits of Material::mFlags. Guesses from what they do to the stages.
enum MaterialFlags {
    kMaterialTwoSided = 0x1,
    kMaterialUnlit = 0x2,
    kMaterialCutOut = 0x4,          // tests alpha
    kMaterialX10 = 0x10,
    kMaterialBumpHalfX = 0x100,     // the bumps' texture is half as fine
    kMaterialBumpHalfY = 0x200,
    kMaterialClampS = 0x400,        // its textures do not repeat
    kMaterialClampT = 0x800,
    kMaterialFlipEmboss = 0x1000,   // bumps go in, not out
    kMaterialX2000 = 0x2000,
    kMaterialBlend = 0x4000,
    kMaterialAdd = 0x8000,
    kMaterialX10000 = 0x10000,
    kMaterialNoFog = 0x20000,
    kMaterialX40000 = 0x40000,
    kMaterialX100000 = 0x100000,
    kMaterialX200000 = 0x200000,
    kMaterialNoDepthWrite = 0x400000,
    kMaterialWarpNoX = 0x800000,    // for kind 32
    kMaterialWarpNoY = 0x1000000,
    kMaterialWarpJumps = 0x2000000
};

// One texture of a material.
struct MaterialTexture {
    u16 mWidth;
    u16 mHeight;
    u8 x04_;
    u8 mFormat;                     // +0x05: 9 has a palette, 6 is RGBA8
    u8 x06_[2];
    GXTlutObj mPalette;             // +0x08
    GXTexObj mTexture;              // +0x14
};
CHECK_OFFSETOF(MaterialTexture, mTexture, 0x14);
CHECK_SIZEOF(MaterialTexture, 0x34);

struct MaterialRole {
    s8 mTexture;                    // which one of the material's textures
    s8 x01_;
};

struct Material {
    enum { kMaxTextures = 4, kNumRoles = 6, kPaletteFormat = 9 };

    u8 x00_[0x10];
    s32 mKind;                      // +0x10: which function sets it up
    u32 mFlags;                     // +0x14
    GXColor mColor;                 // +0x18
    GXColor mShine;                 // +0x1C: the color of highlights; its alpha is what the alpha test compares with, a guess
    f32 mShininess;                 // +0x20
    f32 mShineStrength;             // +0x24: up to 0.05 is none
    f32 x28_;                       // the result of fn_7FD34F94, times the renderer's x1e0_
    f32 x2c_;                       // of the picture in fn_7FD30D98
    s32 mNumTextures;               // +0x30
    MaterialTexture mTextures[kMaxTextures];        // +0x34
    MaterialRole mRoles[kNumRoles]; // +0x104: 0 the picture, 1 and 2 ones added to it, guesses
};
CHECK_OFFSETOF(Material, mShininess, 0x20);
CHECK_OFFSETOF(Material, mTextures[0].mFormat, 0x39);
CHECK_OFFSETOF(Material, mTextures[0].mPalette, 0x3C);
CHECK_OFFSETOF(Material, mTextures[0].mTexture, 0x48);
CHECK_OFFSETOF(Material, mRoles, 0x104);
CHECK_SIZEOF(Material, 0x110);

// The end of a Material, from +0x30 on, seems to have been a struct of its own.
struct MaterialTextures {
    s32 mNumTextures;
    MaterialTexture mTextures[Material::kMaxTextures];
    MaterialRole mRoles[Material::kNumRoles];
};
CHECK_SIZEOF(MaterialTextures, sizeof(Material) - 0x30);

// The next free color stage, texture coordinate and texture while a material is set up. Its functions are 7FD2A924 to 7FD2A9E8.
struct TevStages {
    s32 mStage;
    s32 mCoord;
    s32 mMap;
    s32 mKeptCoord;                 // +0x0C: a coordinate set aside for the first texture, -1 for none
    s32 mKeptFunction;
    s32 mKeptStage;                 // +0x14
    s32 mKeptMap;
    s32 mKeptSource;                // +0x1C
};
CHECK_SIZEOF(TevStages, 0x20);

// What the graphics chip is set to, so that nothing is set twice.
struct RenderState {
    u32 mFrame;
    u8 mWanted[2];                  // +0x04: for the next frame, every 64th one in turn; see fn_7FD34A54
    u8 mNow[2];                     // +0x06
    TevStages mStages;              // +0x08
    const Material* mMaterial;      // +0x28: the last one set, and what it was set with
    const Shadow* mShadow;
    const Reflection* mLastReflection;      // +0x30
    s32 mLights;                    // +0x34
    f32 mFade;
    s32 mDetail;                    // +0x3C
    s32 mCullMode;                  // +0x40: these are -1 when unknown
    s32 mBlend;
    s32 mDepthTest;                 // +0x48
    u8 mDepthWrite;
    u8 mFog;
    u8 mNumStages;                  // +0x4E
    f32 mShininess[2];              // +0x50: what the matrices of fn_7FD3C470 were made for
    u8 x58_[4];
    u8 mTinted;                     // +0x5C: the last color was not white
    GXColor mWhite;                 // +0x5D
    GXColor mBlack;                 // +0x61
    f32 mIndirect[2][3];            // +0x68
    Mtx34 mMatrices[2];             // +0x80
    f32 mTexelScale;                // +0xE0
    const Reflection* mReflection;  // +0xE4: while one is drawn
};
CHECK_OFFSETOF(RenderState, mStages, 0x8);
CHECK_OFFSETOF(RenderState, mNumStages, 0x4E);
CHECK_OFFSETOF(RenderState, mWhite, 0x5D);
CHECK_OFFSETOF(RenderState, mMatrices, 0x80);
CHECK_SIZEOF(RenderState, 0xE8);

extern RenderState* lbl_80096208;
extern TevStages* lbl_80095428;                             // &lbl_80096208->mStages

// Which settings of a color stage are not the usual ones: set to 1 wherever a stage gets such a one, fn_7FD34C3C puts them back.
// src/Engine/Material.cpp defines them.
#ifndef MATERIAL_OWN_DATA
extern u8 gTevSwapSet[16];                                  // 7FE0B108
extern u8 gTevAlphaConstSet[16];                            // 7FE0B118
extern u8 gTevColorOpSet[16];                               // 7FE0B128
extern u8 gTevAlphaOpSet[16];                               // 7FE0B138
#endif
extern u8 lbl_8009620C;                                     // the same for the indirect stages
extern u8 lbl_8009620D;                                     // for the alpha test
extern u8 lbl_8009620E;                                     // for the scale of the first indirect stage
extern u8 lbl_8009620F;                                     // for the indirect matrices

void fn_7FD2A2A8(s32 what, s32 vertexColors, u8 r5);        // the lights of the color channels, a guess
void fn_7FD2A270();                                         // forgets what they were
void fn_7FD2A4A0();                                         // Engine/LightChannels.cpp
void fn_7FD2A924(TevStages* stages);                        // empties it
void fn_7FD2A940(TevStages* stages, s32 numStages, s32 numCoords, s32 numMaps);         // those are taken now
void fn_7FD2A968(TevStages* stages, s32 coord, s32 function, s32 source, s32 stage, s32 map);        // sets one aside
s32 fn_7FD2A980(TevStages* stages, s32 function, s32 source, u32 matrix, u8 normalize, u32 postMatrix);     // -> a new coordinate
void fn_7FD2A9E8(TevStages* stages);                        // tells the chip how many there are
void fn_7FD2ABDC(TevStages* stages);

void fn_7FD347F0();                                         // makes lbl_80096208
void fn_7FD34898();                                         // at the start of a frame
u8 fn_7FD34A38(s32 which);
void fn_7FD34A54(s32 which);
void fn_7FD34A78();                                         // back to the renderer's own way of drawing after fn_7FD33BDC
void fn_7FD34BA8();                                         // forgets what was set
void fn_7FD34BFC();                                         // forgets the last material
void fn_7FD34C0C();                                         // sets the cull mode again
void fn_7FD34C3C(u8 all);                                   // puts the stages' settings back
void fn_7FD34E58(s32 blend);                                // 0 none, 1 by alpha, 2 adding, 3 subtracting
void fn_7FD34F20(s32 function, u8 write);                   // the depth test
// Sets a material up. Returns its x28_ times the renderer's x1e0_.
f32 fn_7FD34F94(const Material* material, const GXColor* color, s32 lights, const Shadow* shadow, s32 detail, u8 fog, f32 fade);

bool fn_7FD3C5EC(const Material* material);
void fn_7FD3C470(f32 shininess, u8 second);                 // the texture matrix of highlights
void fn_7FD3C594(const Material* material, s32 reg);        // sets the color of highlights
void fn_7FD3CBEC(const Shadow* shadow, TevStages* stages, s32 color, s32 out);
