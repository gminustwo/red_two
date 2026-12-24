#pragma once

#include "Engine/MovingTexture.hpp"
#include "Engine/TextureCache.hpp"
#include "Engine/Material.hpp"
#include "Engine/Renderer.hpp"
#include "Engine/Vec.hpp"
#include "Sdk/GX.hpp"
#include "types.h"

// How the graphics chip is set up for each kind of material: which textures it reads, how their coordinates are made, and
// what each of its color stages works out. The second half of the source file that starts with src/Engine/Material.cpp: 7FD36DD8
// to 7FD3C643. A material's mKind is the place of its function in the table at 7FDD96A0.

// What a stage can read (the SDK's numbers). Its result is d + mix(a, b, c).
enum TevColorArg {
    kColorPrev,             // the last stage's color
    kAlphaPrev,
    kColor0,                // the registers
    kAlpha0,
    kColor1,
    kAlpha1,
    kColor2,
    kAlpha2,
    kColorTexture,
    kAlphaTexture,
    kColorLit,              // from the lights
    kAlphaLit,
    kColorOne,
    kColorHalf,
    kColorConst,
    kColorZero
};
enum TevAlphaArg {
    kAPrev,
    kA0,
    kA1,
    kA2,
    kATexture,
    kALit,
    kAConst,
    kAZero
};
enum TevOutput { kToPrev, kTo0, kTo1, kTo2 };
enum TevOp { kTevAdd, kTevSub, kTevMore = 14 };                 // the last: a > b ? c : 0
enum TevBias { kNoBias, kAddHalf, kSubHalf };
enum TevScale { kTimes1, kTimes2, kTimes4, kHalved };
enum TevSource { kNoCoord = 255, kNoMap = 255, kNoLight = 255, kMapOff = 256 };         // kMapOff: only the indirect stages read it
enum TexCoordFunction { kCoord3, kCoord2, kCoordEmboss };       // the last: + the light
enum TexCoordSource { kFromPos, kFromNormal, kFromBinormal, kFromTangent, kFromTexture, kFromCoord0 = 12 };
enum { kAsItIs = 60, kNotAfter = 125 };                         // texture matrices that change nothing
enum TevKonst { kKonstOne = 0, kKonstQuarter = 6, kKonst0 = 12, kKonst1 = 13, kKonst2 = 14, kKonst0Alpha = 28, kKonst1Alpha = 29 };
enum TevLight { kLights0, kLights1, kLights0Alpha };            // the color channel a stage gets
enum IndirectBias { kIndNoBias, kIndBiasST = 3, kIndBiasSTU = 7 };
enum IndirectMatrix { kIndNone, kIndMatrix0, kIndMatrix0S = 5, kIndMatrix0T = 9 };
enum IndirectWrap { kIndKeep = 0, kIndDrop = 6 };               // of the coordinate that is moved

// What kind 28 lays over the ground; the walks over the ground know it as a decal's mTexture.
struct GroundPicture {
    u8 x00_[4];
    GXTexObj mTexture;                  // +0x04
    u8 x24_[0xC];
    Mtx34 mMatrices[2];                 // +0x30: from the camera to the texture; the second for its alpha, a guess
    u8 x90_[0x5C];
    GXColor mColor;                     // +0xEC
};
CHECK_OFFSETOF(GroundPicture, mColor, 0xEC);

// The same for water.
struct WaterPicture {
    u8 x00_[4];
    GXTexObj mTexture;                  // +0x04
    u8 x24_[8];
    Mtx34 mMatrix;                      // +0x2C
    u8 x5c_[0x34];
    GXColor mColor;                     // +0x90
};
CHECK_OFFSETOF(WaterPicture, mColor, 0x90);

// The functions of the table. shadow: one that falls on the thing, or null; konst: what the lit color is multiplied by.
void MaterialKind1(const Material* material, const Shadow* shadow, s32 konst);
void MaterialKind2(const Material* material, const Shadow* shadow, s32 konst);
void MaterialKind3(const Material* material, const Shadow* shadow, s32 konst);
void MaterialKind4(const Material* material, const Shadow* shadow, s32 konst);
void MaterialKind5(const Material* material, const Shadow* shadow, s32 konst);
void MaterialKind6(const Material* material, const Shadow* shadow, s32 konst);
void MaterialKind7(const Material* material, const Shadow* shadow, s32 konst);
void MaterialKind8(const Material* material, const Shadow* shadow, s32 konst);
void MaterialKind9(const Material* material, const Shadow* shadow, s32 konst);
void MaterialKind10(const Material* material, const Shadow* shadow, s32 konst);
void MaterialKind11(const Material* material, const Shadow* shadow, s32 konst);
void MaterialKind12(const Material* material, const Shadow* shadow, s32 konst);
void MaterialKind13(const Material* material, const Shadow* shadow, s32 konst);
void MaterialKind14(const Material* material, const Shadow* shadow, s32 konst);
void MaterialKind15(const Material* material, const Shadow* shadow, s32 konst);
void MaterialKind16(const Material* material, const Shadow* shadow, s32 konst);
void MaterialKind17(const Material* material, const Shadow* shadow, s32 konst);
void MaterialKind18(const Material* material, const Shadow* shadow, s32 konst);
void MaterialKind19(const Material* material, const Shadow* shadow, s32 konst);
void MaterialKind20(const Material* material, const Shadow* shadow, s32 konst);
void MaterialKind21(const Material* material, const Shadow* shadow, s32 konst);
void MaterialKind22(const Material* material, const Shadow* shadow, s32 konst);
void MaterialKind23(const Material* material, const Shadow* shadow, s32 konst);
void MaterialKind24(const Material* material, const Shadow* shadow, s32 konst);
void MaterialKind25(const Material* material, const Shadow* shadow, s32 konst);
void MaterialKind26(const Material* material, const Shadow* shadow, s32 konst);
void MaterialKind27(const Material* material, const Shadow* shadow, s32 konst);
void MaterialKind28(const Material* material, const Shadow* picture, s32 konst);        // picture: a GroundPicture
void MaterialKind29(const Material* material, const Shadow* shadow, s32 konst);
void MaterialKind30(const Material* material, const Shadow* shadow, s32 konst);
void MaterialKind31(const Material* material, const Shadow* shadow, s32 konst);
void MaterialKind32(const Material* material, const Shadow* shadow, s32 konst);
void MaterialKind33(const Material* material, const Shadow* shadow, s32 konst);

void fn_7FD3B420(void* picture);                                // the next GroundPicture
void fn_7FD3B49C(void* picture);                                // before the first one: a light from the sun's side
void fn_7FD3B5A8();                                             // after the last one
void fn_7FD3B7B4(void* picture);                                // the next WaterPicture
void fn_7FD3BD08(const Vec3* center, f32 radius);               // a texture matrix that lays the picture there
void fn_7FD3C39C(const Material* material);                     // the scale of the bumps
void fn_7FD3C3FC(s32 map);                                      // the lights' texture for bumps, a guess
