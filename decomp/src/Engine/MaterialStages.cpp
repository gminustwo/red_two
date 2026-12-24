#ifdef __MWERKS__
#define MATERIAL_OWN_DATA
#endif
#include "Engine/MaterialStages.hpp"

#include "Engine/MainLight.hpp"
#include "Engine/Math.hpp"
#include "Engine/SphereMap.hpp"
#include "Engine/VertexMesh.hpp"
#include "Engine/WaterLook.hpp"
#include "Game/Game.hpp"
#include "System/Memory.hpp"
#include "System/Random.hpp"

#ifdef __MWERKS__
u8 gTevSwapSet[16];                     // Engine/Material.cpp has them; one file in the original
u8 gTevAlphaConstSet[16];
u8 gTevColorOpSet[16];
u8 gTevAlphaOpSet[16];
#endif
#include "Engine/StageSettings.hpp"      // after the variables above

extern const Vec3 lbl_7FDCA034;         // x

// What these set has to be put back later, so it is written down.
static inline void SetIndirectStages(u8 count) {
    fn_800360B4(count);
    lbl_8009620C = 1;
}
static inline void SetIndirectMatrix(s32 matrix, const f32 offset[2][3], s8 exponent) {
    fn_80035C48(matrix, offset, exponent);
    lbl_8009620F = 1;
}

#define LOAD_PICTURE(MATERIAL, NUMBER, MAP) fn_80035284(const_cast<GXTexObj*>(&(MATERIAL)->mTextures[NUMBER].mTexture), MAP)

static inline void Set(Vec3* v, f32 x, f32 y, f32 z) {
    v->x = x;
    v->y = y;
    v->z = z;
}

static inline bool HasFlag(const Material* material, u32 flag) {
    if (material->mFlags & flag) return true;
    return false;
}

enum { kRoleColor = 0, kRoleOpacity = 1, kRoleGlow = 2, kRoleHeight = 5 };       // places in Material::mRoles: guesses

void MaterialKind12(const Material* material, const Shadow* shadow, s32 konst) {
    LoadTexture(&material->mTextures[0], 0);
    LOAD_FIXED(fn_7FD33C88(lbl_80096200), 1);
    LOAD_FIXED(fn_7FD33C58(lbl_80096200), 2);
    fn_800327D4(0, kCoord2, kFromTexture, kAsItIs, false, kNotAfter);
    fn_800327D4(1, kCoord3, kFromNormal, 30, true, 64);
    fn_800327D4(2, kCoord3, kFromNormal, 30, true, 67);
    fn_80036AEC(0, 0, 0, kNoLight);
    fn_80036AEC(1, 2, 2, kLights0);
    fn_80036AEC(2, 0, 0, kNoLight);
    fn_80036AEC(3, 1, 1, kNoLight);
    fn_80036AEC(4, kNoCoord, kNoMap, kLights0);
    fn_80036848(0, kKonst1Alpha);
    fn_80036468(0, kColorConst, kColorZero, kAlphaTexture, kColorZero);
    fn_80036468(1, kColorLit, kColorTexture, kAlpha0, kColorPrev);
    fn_80036468(2, kColorZero, kColorTexture, kColorPrev, kColorZero);
    fn_80036468(3, kColorZero, kColorTexture, kColor0, kColorZero);
    SetColorOp(3, kTevAdd, kNoBias, kTimes1, true, kTo1);
    fn_80036468(4, kColorZero, kColor1, kColorLit, kColorPrev);
    fn_800364E8(0, kAZero, kAZero, kAZero, kAZero);
    fn_800364E8(1, kAZero, kAZero, kAZero, kAZero);
    fn_800364E8(2, kAZero, kAZero, kAZero, kAZero);
    fn_800364E8(3, kAZero, kAZero, kAZero, kAZero);
    SetKonstAlpha(4, kKonst0Alpha);
    fn_800364E8(4, kAZero, kAZero, kAZero, kAConst);
    fn_7FD3C470(material->mShininess, 0);
    fn_7FD3C594(material, 1);
    fn_7FD2A940(lbl_80095428, 5, 3, 3);
}

void MaterialKind8(const Material* material, const Shadow* shadow, s32 konst) {
    LoadTexture(&material->mTextures[0], 0);
    LOAD_FIXED(fn_7FD33C88(lbl_80096200), 1);
    fn_800327D4(0, kCoord2, kFromTexture, kAsItIs, false, kNotAfter);
    fn_800327D4(1, kCoord3, kFromNormal, 30, true, 64);
    fn_80036AEC(0, 0, 0, kLights0);
    fn_80036AEC(1, 0, 0, kNoLight);
    fn_80036AEC(2, 1, 1, kNoLight);
    fn_80036AEC(3, kNoCoord, kNoMap, kNoLight);
    fn_80036848(0, kKonst1Alpha);
    fn_80036468(0, kColorConst, kColorZero, kAlphaTexture, kColorLit);
    SetColorOp(0, kTevAdd, kNoBias, kTimes1, true, kTo1);
    fn_80036468(1, kColorZero, kColor1, kColorTexture, kColorZero);
    SetColorOp(1, kTevAdd, kNoBias, kTimes1, true, kTo2);
    fn_80036468(2, kColorZero, kColor0, kColor1, kColorZero);
    fn_80036468(3, kColorZero, kColorPrev, kAlpha1, kColor2);
    fn_800364E8(0, kAZero, kAZero, kAZero, kATexture);
    SetKonstAlpha(1, kKonstQuarter);
    SetSwap(1, 0, 1);
    fn_800364E8(1, kAZero, kATexture, kAPrev, kAConst);
    SetAlphaOp(1, kTevAdd, kSubHalf, kTimes4, true, kToPrev);
    fn_800364E8(2, kAZero, kATexture, kAPrev, kAZero);
    SetAlphaOp(2, kTevAdd, kNoBias, kTimes1, true, kTo1);
    SetKonstAlpha(3, kKonst0Alpha);
    fn_800364E8(3, kAZero, kAZero, kAZero, kAConst);
    fn_7FD3C470(material->mShininess, 0);
    fn_7FD3C594(material, 1);
    fn_7FD2A940(lbl_80095428, 4, 2, 2);
}

void MaterialKind13(const Material* material, const Shadow* shadow, s32 konst) {
    LoadTexture(&material->mTextures[0], 0);
    LOAD_FIXED(fn_7FD33C88(lbl_80096200), 1);
    LOAD_FIXED(fn_7FD33C58(lbl_80096200), 2);
    fn_800327D4(0, kCoord2, kFromTexture, kAsItIs, false, kNotAfter);
    fn_800327D4(1, kCoord3, kFromNormal, 30, true, 64);
    fn_800327D4(2, kCoord3, kFromNormal, 30, true, 67);
    fn_80036AEC(0, 0, 0, kNoLight);
    fn_80036AEC(1, 2, 2, kLights0);
    fn_80036AEC(2, 0, 0, kNoLight);
    fn_80036AEC(3, 1, 1, kLights0);
    fn_80036AEC(4, kNoCoord, kNoMap, kNoLight);
    fn_80036848(0, kKonst1Alpha);
    fn_80036468(0, kColorConst, kColorZero, kAlphaTexture, kColorZero);
    fn_80036468(1, kColorLit, kColorTexture, kAlpha0, kColorPrev);
    fn_80036468(2, kColorZero, kColorTexture, kColorPrev, kColorZero);
    fn_80036468(3, kColorZero, kColorLit, kColor0, kColorZero);
    SetColorOp(3, kTevAdd, kNoBias, kTimes1, true, kTo1);
    fn_80036468(4, kColorZero, kColor1, kAlpha1, kColorPrev);
    fn_800364E8(0, kAZero, kAZero, kAZero, kAZero);
    fn_800364E8(1, kAZero, kAZero, kAZero, kAZero);
    SetKonstAlpha(2, kKonstQuarter);
    SetSwap(2, 0, 1);
    fn_800364E8(2, kATexture, kAZero, kAZero, kAConst);
    SetAlphaOp(2, kTevAdd, kSubHalf, kTimes4, true, kToPrev);
    fn_800364E8(3, kAZero, kATexture, kAPrev, kAZero);
    SetAlphaOp(3, kTevAdd, kNoBias, kTimes1, true, kTo1);
    SetKonstAlpha(4, kKonst0Alpha);
    fn_800364E8(4, kAZero, kAZero, kAZero, kAConst);
    fn_7FD3C470(material->mShininess, 0);
    fn_7FD3C594(material, 1);
    fn_7FD2A940(lbl_80095428, 5, 3, 3);
}

void MaterialKind24(const Material* material, const Shadow* shadow, s32 konst) {
    const bool glows = fn_7FD3C5EC(material);
    LoadTexture(&material->mTextures[0], 0);
    LOAD_PICTURE(material, material->mRoles[kRoleHeight].mTexture, 1);
    const s32 emboss = fn_7FD2DB6C() + kCoordEmboss;
    fn_800327D4(0, kCoord2, kFromTexture, kAsItIs, false, kNotAfter);
    fn_800327D4(1, kCoord2, kFromTexture, kAsItIs, false, kNotAfter);
    const bool flip = HasFlag(material, kMaterialFlipEmboss);
    const s32 first = s32(flip ? 2 : 1);
    const s32 second = s32(flip ? 1 : 2);
    fn_7FD2A968(lbl_80095428, 2, emboss, kFromCoord0, first == 2 ? 0 : 1, 1);
    fn_80036AEC(0, first, 1, kLights0);
    fn_80036AEC(1, second, 1, kLights0);
    fn_80036468(0, kColorZero, kColorTexture, kColorLit, kColorLit);
    SetColorOp(0, kTevAdd, kNoBias, kTimes1, false, kToPrev);
    fn_80036468(1, kColorZero, kColorTexture, kColorLit, kColorPrev);
    SetColorOp(1, kTevSub, kNoBias, kTimes1, true, kTo1);
    fn_800364E8(0, kAZero, kAZero, kAZero, kAZero);
    fn_800364E8(1, kAZero, kAZero, kAZero, kAZero);
    fn_7FD2A940(lbl_80095428, 2, 3, 2);
    if (shadow) fn_7FD3CBEC(shadow, lbl_80095428, kColor1, kTo1);
    s32 stage = lbl_80095428->mStage;
    fn_7FD2A940(lbl_80095428, 1, 0, 0);
    fn_80036AEC(stage, 0, 0, kNoLight);
    fn_80036468(stage, kColorZero, kColorTexture, kColor1, kColorZero);
    SetKonstAlpha(stage, kKonst0Alpha);
    fn_800364E8(stage, kAZero, kATexture, kAConst, kAZero);
    if (glows) {
        const s32 map = lbl_80095428->mMap;
        stage = lbl_80095428->mStage;
        fn_7FD2A940(lbl_80095428, 1, 0, 1);
        LOAD_PICTURE(material, material->mRoles[kRoleOpacity].mTexture, map);
        const s32 coord = fn_7FD2A980(lbl_80095428, kCoord2, kFromTexture, kAsItIs, false, kNotAfter);
        fn_80036AEC(stage, coord, map, kNoLight);
        fn_80036468(stage, kColorZero, kColorZero, kColorZero, kColorPrev);
        fn_800364E8(stage, kAZero, kATexture, kAPrev, kAZero);
    }
}

void MaterialKind25(const Material* material, const Shadow* shadow, s32 konst) {
    s32 emboss, first, second, glowMap;
    LoadTexture(&material->mTextures[0], 0);
    LOAD_PICTURE(material, material->mRoles[kRoleHeight].mTexture, 1);
    if (material->mRoles[kRoleGlow].mTexture != material->mRoles[kRoleColor].mTexture) {
        LOAD_PICTURE(material, material->mRoles[kRoleGlow].mTexture, 2);
        glowMap = 2;
    } else {
        glowMap = 0;
    }
    emboss = fn_7FD2DB6C() + kCoordEmboss;
    const bool flip = HasFlag(material, kMaterialFlipEmboss);
    first = s32(flip ? 1 : 0);
    second = s32(flip ? 0 : 1);
    fn_800327D4(0, kCoord2, kFromTexture, kAsItIs, false, kNotAfter);
    fn_800327D4(1, kCoord2, kFromTexture, kAsItIs, false, kNotAfter);
    fn_800327D4(2, kCoord2, kFromTexture, kAsItIs, false, kNotAfter);
    // Always 1: first is 0 or 1 here. Kind 24 tests for the second coordinate it has.
    fn_7FD2A968(lbl_80095428, 3, emboss, kFromCoord0, first == 3 ? 0 : 1, 1);
    fn_80036AEC(0, first, 1, kLights0);
    fn_80036AEC(1, second, 1, kLights0);
    fn_80036468(0, kColorZero, kColorTexture, kColorLit, kColorLit);
    SetColorOp(0, kTevAdd, kNoBias, kTimes1, false, kToPrev);
    fn_80036468(1, kColorZero, kColorTexture, kColorLit, kColorPrev);
    SetColorOp(1, kTevSub, kNoBias, kTimes1, true, kTo0);
    fn_800364E8(0, kAZero, kAZero, kAZero, kAZero);
    fn_800364E8(1, kAZero, kAZero, kAZero, kAZero);
    fn_7FD2A940(lbl_80095428, 2, 4, glowMap == 2 ? 3 : 2);
    if (shadow) fn_7FD3CBEC(shadow, lbl_80095428, kColor0, kTo0);
    const s32 stage = lbl_80095428->mStage;
    const s32 next = stage + 1;
    fn_80036AEC(stage, 1, glowMap, kNoLight);
    fn_80036AEC(next, 2, 0, kNoLight);
    fn_80036848(stage, kKonst1Alpha);
    fn_80036468(stage, kColorConst, kColorZero, kAlphaTexture, kColor0);
    fn_80036468(next, kColorZero, kColorTexture, kColorPrev, kColorZero);
    fn_800364E8(stage, kAZero, kAZero, kAZero, kAZero);
    SetKonstAlpha(next, kKonst0Alpha);
    fn_800364E8(next, kAZero, kAZero, kAZero, kAConst);
    fn_7FD2A940(lbl_80095428, 2, 0, 0);
}

void MaterialKind26(const Material* material, const Shadow* shadow, s32 konst) {
    LoadTexture(&material->mTextures[0], 0);
    const s32 emboss = fn_7FD2DB6C() + kCoordEmboss;
    fn_800327D4(0, kCoord2, kFromTexture, kAsItIs, false, kNotAfter);
    const bool flip = HasFlag(material, kMaterialFlipEmboss);
    const s32 first = s32(flip ? 1 : 0);
    const s32 second = s32(flip ? 0 : 1);
    fn_7FD2A968(lbl_80095428, 1, emboss, kFromCoord0, first == 1 ? 0 : 1, 0);
    fn_80036AEC(0, first, 0, kLights0);
    fn_80036AEC(1, second, 0, kLights0);
    fn_80036468(0, kColorZero, kAlphaTexture, kColorLit, kColorLit);
    SetColorOp(0, kTevAdd, kNoBias, kTimes1, false, kToPrev);
    fn_80036468(1, kColorZero, kAlphaTexture, kColorLit, kColorPrev);
    SetColorOp(1, kTevSub, kNoBias, kTimes1, true, kTo1);
    fn_800364E8(0, kAZero, kAZero, kAZero, kAZero);
    fn_800364E8(1, kAZero, kAZero, kAZero, kAZero);
    fn_7FD2A940(lbl_80095428, 2, 2, 1);
    if (shadow) fn_7FD3CBEC(shadow, lbl_80095428, kColor1, kTo1);
    const s32 stage = lbl_80095428->mStage;
    fn_7FD2A940(lbl_80095428, 1, 0, 0);
    fn_80036AEC(stage, 0, 0, kNoLight);
    fn_80036468(stage, kColorZero, kColorTexture, kColor1, kColorZero);
    SetKonstAlpha(stage, kKonst0Alpha);
    fn_800364E8(stage, kAZero, kAZero, kAZero, kAConst);
}

void MaterialKind27(const Material* material, const Shadow* shadow, s32 konst) {
    LoadTexture(&material->mTextures[0], 0);
    LOAD_FIXED(fn_7FD33C88(lbl_80096200), 1);
    const s32 emboss = fn_7FD2DB6C() + kCoordEmboss;
    fn_800327D4(0, kCoord2, kFromTexture, kAsItIs, false, kNotAfter);
    fn_800327D4(1, kCoord3, kFromNormal, 30, true, 64);
    const bool flip = HasFlag(material, kMaterialFlipEmboss);
    const s32 first = s32(flip ? 2 : 0);
    const s32 second = s32(flip ? 0 : 2);
    fn_7FD2A968(lbl_80095428, 2, emboss, kFromCoord0, first == 2 ? 0 : 1, 0);
    fn_80036AEC(0, first, 0, kLights0);
    fn_80036AEC(1, second, 0, kLights0);
    fn_80036468(0, kColorZero, kAlphaTexture, kColorLit, kColorLit);
    SetColorOp(0, kTevAdd, kNoBias, kTimes1, false, kToPrev);
    fn_80036468(1, kColorZero, kAlphaTexture, kColorLit, kColorPrev);
    SetColorOp(1, kTevSub, kNoBias, kTimes1, true, kTo1);
    fn_800364E8(0, kAZero, kAZero, kAZero, kAZero);
    fn_800364E8(1, kAZero, kAZero, kAZero, kAZero);
    fn_7FD2A940(lbl_80095428, 2, 3, 2);
    if (shadow) fn_7FD3CBEC(shadow, lbl_80095428, kColor1, kTo1);
    const s32 stage = lbl_80095428->mStage;
    const s32 shine = stage + 1;
    const s32 last = stage + 2;
    fn_7FD2A940(lbl_80095428, 3, 0, 0);
    fn_80036AEC(stage, 0, 0, kNoLight);
    fn_80036AEC(shine, 1, 1, kNoLight);
    fn_80036AEC(last, kNoCoord, kNoMap, kNoLight);
    fn_80036468(stage, kColorZero, kColorTexture, kColor1, kColorZero);
    fn_80036468(shine, kColorZero, kColor0, kColor1, kColorZero);
    SetColorOp(shine, kTevAdd, kNoBias, kTimes1, true, kTo1);
    fn_80036468(last, kColorZero, kAlpha1, kColor1, kColorPrev);
    SetKonstAlpha(stage, kKonstQuarter);
    SetSwap(stage, 0, 1);
    fn_800364E8(stage, kATexture, kAZero, kAZero, kAConst);
    SetAlphaOp(stage, kTevAdd, kSubHalf, kTimes4, true, kToPrev);
    fn_800364E8(shine, kAZero, kATexture, kAPrev, kAZero);
    SetAlphaOp(shine, kTevAdd, kNoBias, kTimes1, true, kTo1);
    SetKonstAlpha(last, kKonst0Alpha);
    fn_800364E8(last, kAZero, kAZero, kAZero, kAConst);
    fn_7FD3C470(material->mShininess, 0);
    fn_7FD3C594(material, 1);
}

void MaterialKind14(const Material* material, const Shadow* shadow, s32 konst) {
    LoadTexture(&material->mTextures[0], 0);
    LOAD_PICTURE(material, 1, 1);
    fn_7FD3C3FC(2);
    fn_800327D4(0, kCoord2, kFromTexture, kAsItIs, false, kNotAfter);
    fn_800327D4(1, kCoord3, kFromTangent, 30, true, 70);
    fn_800327D4(2, kCoord3, kFromBinormal, 30, true, 70);
    fn_800327D4(3, kCoord3, kFromNormal, 30, true, 67);
    fn_80036AEC(0, 1, 2 | kMapOff, kNoLight);
    fn_80036AEC(1, 2, 2 | kMapOff, kNoLight);
    fn_80036AEC(2, 3, 2, kLights0);
    fn_80036AEC(3, 0, 0, kNoLight);
    SetIndirectStages(1);
    fn_80035F7C(0, 0, 1);
    fn_80035BAC(0, 0, 0, kIndBiasST, kIndMatrix0S, kIndDrop, kIndDrop, false, false, 0);
    fn_80035BAC(1, 0, 0, kIndBiasST, kIndMatrix0T, kIndDrop, kIndDrop, true, false, 0);
    fn_80035BAC(2, 0, 0, kIndNoBias, kIndNone, kIndKeep, kIndKeep, true, false, 0);
    if (material->mFlags & (kMaterialBumpHalfX | kMaterialBumpHalfY)) fn_7FD3C39C(material);
    fn_80036468(0, kColorZero, kColorZero, kColorZero, kColorZero);
    fn_80036468(1, kColorZero, kColorZero, kColorZero, kColorZero);
    fn_80036848(2, konst);
    fn_80036468(2, kColorZero, kColorTexture, kColorConst, kColorLit);
    fn_80036468(3, kColorZero, kColorPrev, kColorTexture, kColorZero);
    fn_800364E8(0, kAZero, kAZero, kAZero, kATexture);
    fn_800364E8(1, kAZero, kAZero, kAZero, kAPrev);
    fn_800364E8(2, kAZero, kAZero, kAZero, kAPrev);
    SetKonstAlpha(3, kKonst0Alpha);
    fn_800364E8(3, kAZero, kAPrev, kAConst, kAZero);
    fn_7FD2A940(lbl_80095428, 4, 4, 3);
}

void MaterialKind15(const Material* material, const Shadow* shadow, s32 konst) {
    LoadTexture(&material->mTextures[0], 0);
    LOAD_PICTURE(material, 1, 1);
    fn_7FD3C3FC(2);
    fn_800327D4(0, kCoord2, kFromTexture, kAsItIs, false, kNotAfter);
    fn_800327D4(1, kCoord3, kFromTangent, 30, true, 70);
    fn_800327D4(2, kCoord3, kFromBinormal, 30, true, 70);
    fn_800327D4(3, kCoord3, kFromNormal, 30, true, 67);
    fn_80036AEC(0, 0, 0, kNoLight);
    fn_80036AEC(1, 1, 2 | kMapOff, kNoLight);
    fn_80036AEC(2, 2, 2 | kMapOff, kLights0);
    fn_80036AEC(3, 3, 2, kNoLight);
    SetIndirectStages(1);
    fn_80035F7C(0, 0, 1);
    fn_80035BAC(1, 0, 0, kIndBiasST, kIndMatrix0S, kIndDrop, kIndDrop, false, false, 0);
    fn_80035BAC(2, 0, 0, kIndBiasST, kIndMatrix0T, kIndDrop, kIndDrop, true, false, 0);
    fn_80035BAC(3, 0, 0, kIndNoBias, kIndNone, kIndKeep, kIndKeep, true, false, 0);
    if (material->mFlags & (kMaterialBumpHalfX | kMaterialBumpHalfY)) fn_7FD3C39C(material);
    fn_80036468(0, kColorZero, kColorZero, kColorZero, kColorTexture);
    SetColorOp(0, kTevAdd, kNoBias, kTimes1, true, kTo1);
    fn_80036468(1, kColorZero, kAlpha1, kColor1, kColorZero);
    fn_80036468(2, kColorZero, kColorLit, kColor1, kColorPrev);
    fn_80036468(3, kColorZero, kColorTexture, kColor1, kColorPrev);
    SetKonstAlpha(0, kKonst1Alpha);
    fn_800364E8(0, kAConst, kAZero, kATexture, kAZero);
    SetAlphaOp(0, kTevAdd, kNoBias, kTimes1, true, kTo1);
    fn_800364E8(1, kAZero, kAZero, kAZero, kAZero);
    fn_800364E8(2, kAZero, kAZero, kAZero, kAZero);
    SetKonstAlpha(3, kKonst0Alpha);
    fn_800364E8(3, kAZero, kAZero, kAZero, kAConst);
    fn_7FD2A940(lbl_80095428, 4, 4, 3);
}

void MaterialKind16(const Material* material, const Shadow* shadow, s32 konst) {
    LoadTexture(&material->mTextures[0], 0);
    LOAD_PICTURE(material, 1, 1);
    fn_7FD3C3FC(2);
    LOAD_FIXED(fn_7FD33C88(lbl_80096200), 3);
    fn_800327D4(0, kCoord2, kFromTexture, kAsItIs, false, kNotAfter);
    fn_800327D4(1, kCoord3, kFromTangent, 30, true, 70);
    fn_800327D4(2, kCoord3, kFromBinormal, 30, true, 70);
    fn_800327D4(3, kCoord3, kFromNormal, 30, true, 67);
    fn_800327D4(4, kCoord3, kFromNormal, 30, true, 73);
    fn_80036AEC(0, 1, 2 | kMapOff, kNoLight);
    fn_80036AEC(1, 2, 2 | kMapOff, kNoLight);
    fn_80036AEC(2, 3, 2, kLights0);
    fn_80036AEC(3, 4, 3, kNoLight);
    fn_80036AEC(4, kNoCoord, kNoMap, kNoLight);
    fn_80036AEC(5, 0, 0, kNoLight);
    SetIndirectStages(1);
    fn_80035F7C(0, 0, 1);
    fn_80035BAC(0, 0, 0, kIndBiasST, kIndMatrix0S, kIndDrop, kIndDrop, false, false, 0);
    fn_80035BAC(1, 0, 0, kIndBiasST, kIndMatrix0T, kIndDrop, kIndDrop, true, false, 0);
    fn_80035BAC(2, 0, 0, kIndNoBias, kIndNone, kIndKeep, kIndKeep, true, false, 0);
    fn_80035BAC(3, 0, 0, kIndNoBias, kIndNone, kIndKeep, kIndKeep, true, false, 0);
    if (material->mFlags & (kMaterialBumpHalfX | kMaterialBumpHalfY)) fn_7FD3C39C(material);
    fn_80036468(0, kColorZero, kColorZero, kColorZero, kColorZero);
    fn_80036468(1, kColorZero, kColorZero, kColorZero, kColorZero);
    fn_80036848(2, konst);
    fn_80036468(2, kColorZero, kColorTexture, kColorConst, kColorLit);
    SetColorOp(2, kTevAdd, kNoBias, kTimes1, true, kTo1);
    fn_80036468(3, kColorZero, kColor0, kColor1, kColorZero);
    fn_80036468(4, kColorZero, kAlpha1, kColorPrev, kColorZero);
    fn_80036468(5, kColorZero, kColorTexture, kColor1, kColorPrev);
    fn_800364E8(0, kAZero, kAZero, kAZero, kAZero);
    fn_800364E8(1, kAZero, kAZero, kAZero, kAZero);
    fn_800364E8(2, kAZero, kAZero, kAZero, kAZero);
    fn_800364E8(3, kAZero, kAZero, kAZero, kATexture);
    SetAlphaOp(3, kTevAdd, kNoBias, kTimes1, true, kTo1);
    fn_800364E8(4, kAZero, kAZero, kAZero, kAZero);
    SetKonstAlpha(5, kKonst0Alpha);
    fn_800364E8(5, kAZero, kATexture, kAConst, kAZero);
    fn_7FD3C470(material->mShininess, 1);
    fn_7FD3C594(material, 1);
    fn_7FD2A940(lbl_80095428, 6, 5, 4);
}

void MaterialKind20(const Material* material, const Shadow* shadow, s32 konst) {
    LoadTexture(&material->mTextures[0], 0);
    LOAD_PICTURE(material, 1, 1);
    fn_7FD3C3FC(2);
    LOAD_FIXED(fn_7FD33C88(lbl_80096200), 3);
    LOAD_FIXED(fn_7FD33C58(lbl_80096200), 4);
    fn_800327D4(0, kCoord2, kFromTexture, kAsItIs, false, kNotAfter);
    fn_800327D4(1, kCoord3, kFromTangent, 30, true, 70);
    fn_800327D4(2, kCoord3, kFromBinormal, 30, true, 70);
    fn_800327D4(3, kCoord3, kFromNormal, 30, true, 67);
    fn_800327D4(4, kCoord3, kFromNormal, 30, true, 73);
    fn_80036AEC(0, 1, 2 | kMapOff, kNoLight);
    fn_80036AEC(1, 2, 2 | kMapOff, kNoLight);
    fn_80036AEC(2, 3, 2, kLights0);
    fn_80036AEC(3, 3, 4, kNoLight);
    fn_80036AEC(4, 4, 3, kNoLight);
    fn_80036AEC(5, kNoCoord, kNoMap, kNoLight);
    fn_80036AEC(6, 0, 0, kNoLight);
    SetIndirectStages(1);
    fn_80035F7C(0, 0, 1);
    fn_80035BAC(0, 0, 0, kIndBiasST, kIndMatrix0S, kIndDrop, kIndDrop, false, false, 0);
    fn_80035BAC(1, 0, 0, kIndBiasST, kIndMatrix0T, kIndDrop, kIndDrop, true, false, 0);
    fn_80035BAC(2, 0, 0, kIndNoBias, kIndNone, kIndKeep, kIndKeep, true, false, 0);
    fn_8003618C(3);
    fn_80035BAC(4, 0, 0, kIndNoBias, kIndNone, kIndKeep, kIndKeep, true, false, 0);
    if (material->mFlags & (kMaterialBumpHalfX | kMaterialBumpHalfY)) fn_7FD3C39C(material);
    fn_80036468(0, kColorZero, kColorZero, kColorZero, kColorZero);
    fn_80036468(1, kColorZero, kColorZero, kColorZero, kColorZero);
    fn_80036848(2, konst);
    fn_80036468(2, kColorZero, kColorTexture, kColorConst, kColorLit);
    fn_80036468(3, kColorPrev, kColorTexture, kAlpha0, kColorZero);
    SetColorOp(3, kTevAdd, kNoBias, kTimes1, true, kTo1);
    fn_80036468(4, kColorZero, kColor0, kColor1, kColorZero);
    fn_80036468(5, kColorZero, kAlpha1, kColorPrev, kColorZero);
    fn_80036468(6, kColorZero, kColorTexture, kColor1, kColorPrev);
    fn_800364E8(0, kAZero, kAZero, kAZero, kAZero);
    fn_800364E8(1, kAZero, kAZero, kAZero, kAZero);
    fn_800364E8(2, kAZero, kAZero, kAZero, kAZero);
    fn_800364E8(3, kAZero, kAZero, kAZero, kAZero);
    fn_800364E8(4, kAZero, kAZero, kAZero, kATexture);
    SetAlphaOp(4, kTevAdd, kNoBias, kTimes1, true, kTo1);
    fn_800364E8(5, kAZero, kAZero, kAZero, kAZero);
    SetKonstAlpha(6, kKonst0Alpha);
    fn_800364E8(6, kAZero, kATexture, kAConst, kAZero);
    fn_7FD2A940(lbl_80095428, 7, 5, 5);
    fn_7FD3C470(material->mShininess, 1);
    fn_7FD3C594(material, 1);
}

void MaterialKind17(const Material* material, const Shadow* shadow, s32 konst) {
    LoadTexture(&material->mTextures[0], 0);
    LOAD_PICTURE(material, 1, 1);
    fn_7FD3C3FC(2);
    LOAD_FIXED(fn_7FD33C88(lbl_80096200), 3);
    fn_800327D4(0, kCoord2, kFromTexture, kAsItIs, false, kNotAfter);
    fn_800327D4(1, kCoord3, kFromTangent, 30, true, 70);
    fn_800327D4(2, kCoord3, kFromBinormal, 30, true, 70);
    fn_800327D4(3, kCoord3, kFromNormal, 30, true, 67);
    fn_800327D4(4, kCoord3, kFromNormal, 30, true, 73);
    fn_80036AEC(0, 0, 0, kNoLight);
    fn_80036AEC(1, 1, 2 | kMapOff, kNoLight);
    fn_80036AEC(2, 2, 2 | kMapOff, kNoLight);
    fn_80036AEC(3, 3, 2, kLights0);
    fn_80036AEC(4, 4, 3, kNoLight);
    SetIndirectStages(1);
    fn_80035F7C(0, 0, 1);
    fn_80035BAC(1, 0, 0, kIndBiasST, kIndMatrix0S, kIndDrop, kIndDrop, false, false, 0);
    fn_80035BAC(2, 0, 0, kIndBiasST, kIndMatrix0T, kIndDrop, kIndDrop, true, false, 0);
    fn_80035BAC(3, 0, 0, kIndNoBias, kIndNone, kIndKeep, kIndKeep, true, false, 0);
    fn_80035BAC(4, 0, 0, kIndNoBias, kIndNone, kIndKeep, kIndKeep, true, false, 0);
    if (material->mFlags & (kMaterialBumpHalfX | kMaterialBumpHalfY)) fn_7FD3C39C(material);
    fn_80036468(0, kColorZero, kColorZero, kColorZero, kColorZero);
    fn_80036468(1, kColorZero, kColorZero, kColorZero, kColorZero);
    fn_80036468(2, kColorZero, kColorZero, kColorZero, kColorZero);
    fn_80036848(3, konst);
    fn_80036468(3, kColorZero, kColorTexture, kColorConst, kColorLit);
    SetColorOp(3, kTevAdd, kNoBias, kTimes1, true, kTo1);
    fn_80036468(4, kColorZero, kColor0, kColor1, kColorZero);
    SetKonstAlpha(0, kKonstQuarter);
    SetSwap(0, 0, 1);
    fn_800364E8(0, kAZero, kATexture, kAPrev, kAConst);
    SetAlphaOp(0, kTevAdd, kSubHalf, kTimes4, true, kTo1);
    fn_800364E8(1, kAZero, kAZero, kAZero, kAZero);
    fn_800364E8(2, kAZero, kAZero, kAZero, kAZero);
    fn_800364E8(3, kAZero, kAZero, kAZero, kAZero);
    fn_800364E8(4, kAZero, kATexture, kA1, kAZero);
    SetAlphaOp(4, kTevAdd, kNoBias, kTimes1, true, kTo1);
    fn_7FD2A940(lbl_80095428, 5, 5, 4);
    if (shadow) {
        fn_7FD3CBEC(shadow, lbl_80095428, kColor1, kTo1);
        const s32 stage = lbl_80095428->mStage;
        fn_80036AEC(stage, kNoCoord, kNoMap, kNoLight);
        fn_80036468(stage, kColorZero, kColor0, kColor1, kColorZero);
        fn_800364E8(stage, kAZero, kAZero, kAZero, kAPrev);
        fn_7FD2A940(lbl_80095428, 1, 0, 0);
    }
    const s32 stage = lbl_80095428->mStage;
    const s32 last = stage + 1;
    fn_80036AEC(stage, kNoCoord, kNoMap, kNoLight);
    fn_80036AEC(last, 0, 0, kNoLight);
    fn_80036468(stage, kColorZero, kAlpha1, kColorPrev, kColorZero);
    fn_80036468(last, kColorZero, kColorTexture, kColor1, kColorPrev);
    fn_800364E8(stage, kAZero, kAZero, kAZero, kAZero);
    SetKonstAlpha(last, kKonst0Alpha);
    fn_800364E8(last, kAZero, kATexture, kAConst, kAZero);
    fn_7FD2A940(lbl_80095428, 2, 0, 0);
    fn_7FD3C470(material->mShininess, 1);
    fn_7FD3C594(material, 1);
}

void MaterialKind21(const Material* material, const Shadow* shadow, s32 konst) {
    LoadTexture(&material->mTextures[0], 0);
    LOAD_PICTURE(material, 1, 1);
    fn_7FD3C3FC(2);
    LOAD_FIXED(fn_7FD33C88(lbl_80096200), 3);
    LOAD_FIXED(fn_7FD33C58(lbl_80096200), 4);
    fn_800327D4(0, kCoord2, kFromTexture, kAsItIs, false, kNotAfter);
    fn_800327D4(1, kCoord3, kFromTangent, 30, true, 70);
    fn_800327D4(2, kCoord3, kFromBinormal, 30, true, 70);
    fn_800327D4(3, kCoord3, kFromNormal, 30, true, 67);
    fn_800327D4(4, kCoord3, kFromNormal, 30, true, 73);
    fn_80036AEC(0, 0, 0, kNoLight);
    fn_80036AEC(1, 1, 2 | kMapOff, kNoLight);
    fn_80036AEC(2, 2, 2 | kMapOff, kNoLight);
    fn_80036AEC(3, 3, 2, kLights0);
    fn_80036AEC(4, 3, 4, kNoLight);
    fn_80036AEC(5, 4, 3, kNoLight);
    fn_80036AEC(6, kNoCoord, kNoMap, kNoLight);
    fn_80036AEC(7, 0, 0, kNoLight);
    SetIndirectStages(1);
    fn_80035F7C(0, 0, 1);
    fn_80035BAC(1, 0, 0, kIndBiasST, kIndMatrix0S, kIndDrop, kIndDrop, false, false, 0);
    fn_80035BAC(2, 0, 0, kIndBiasST, kIndMatrix0T, kIndDrop, kIndDrop, true, false, 0);
    fn_80035BAC(3, 0, 0, kIndNoBias, kIndNone, kIndKeep, kIndKeep, true, false, 0);
    fn_8003618C(4);
    fn_80035BAC(5, 0, 0, kIndNoBias, kIndNone, kIndKeep, kIndKeep, true, false, 0);
    if (material->mFlags & (kMaterialBumpHalfX | kMaterialBumpHalfY)) fn_7FD3C39C(material);
    fn_80036468(0, kColorZero, kColorZero, kColorZero, kColorTexture);
    SetColorOp(0, kTevAdd, kNoBias, kTimes1, true, kTo2);
    fn_80036468(1, kColorZero, kColorZero, kColorZero, kColorZero);
    fn_80036468(2, kColorZero, kColorZero, kColorZero, kColorZero);
    fn_80036848(3, konst);
    fn_80036468(3, kColorZero, kColorTexture, kColorConst, kColorLit);
    fn_80036468(4, kColorPrev, kColorTexture, kAlpha0, kColorZero);
    SetColorOp(4, kTevAdd, kNoBias, kTimes1, true, kTo1);
    fn_80036468(5, kColorZero, kColor0, kColorPrev, kColorZero);
    fn_80036468(6, kColorZero, kAlpha1, kColorPrev, kColorZero);
    fn_80036468(7, kColorZero, kColor2, kColor1, kColorPrev);
    SetKonstAlpha(0, kKonstQuarter);
    SetSwap(0, 0, 1);
    fn_800364E8(0, kAZero, kATexture, kAPrev, kAConst);
    SetAlphaOp(0, kTevAdd, kSubHalf, kTimes4, true, kTo1);
    fn_800364E8(1, kAZero, kAZero, kAZero, kAZero);
    fn_800364E8(2, kAZero, kAZero, kAZero, kAZero);
    fn_800364E8(3, kAZero, kAZero, kAZero, kAZero);
    fn_800364E8(4, kAZero, kAZero, kAZero, kAZero);
    fn_800364E8(5, kAZero, kA1, kATexture, kAZero);
    SetAlphaOp(5, kTevAdd, kNoBias, kTimes1, true, kTo1);
    fn_800364E8(6, kAZero, kAZero, kAZero, kAZero);
    SetKonstAlpha(7, kKonst0Alpha);
    fn_800364E8(7, kAZero, kATexture, kAConst, kAZero);
    fn_7FD2A940(lbl_80095428, 8, 5, 5);
    fn_7FD3C470(material->mShininess, 1);
    fn_7FD3C594(material, 1);
}

void MaterialKind18(const Material* material, const Shadow* shadow, s32 konst) {
    LoadTexture(&material->mTextures[0], 0);
    LOAD_PICTURE(material, 1, 1);
    fn_7FD3C3FC(2);
    LOAD_FIXED(fn_7FD33C88(lbl_80096200), 3);
    fn_800327D4(0, kCoord2, kFromTexture, kAsItIs, false, kNotAfter);
    fn_800327D4(1, kCoord3, kFromTangent, 30, true, 70);
    fn_800327D4(2, kCoord3, kFromBinormal, 30, true, 70);
    fn_800327D4(3, kCoord3, kFromNormal, 30, true, 67);
    fn_800327D4(4, kCoord3, kFromNormal, 30, true, 73);
    fn_80036AEC(0, 0, 0, kNoLight);
    fn_80036AEC(1, 1, 2 | kMapOff, kNoLight);
    fn_80036AEC(2, 2, 2 | kMapOff, kLights0);
    fn_80036AEC(3, 3, 2, kNoLight);
    fn_80036AEC(4, 4, 3, kNoLight);
    fn_80036AEC(5, kNoCoord, kNoMap, kNoLight);
    fn_80036AEC(6, kNoCoord, kNoMap, kNoLight);
    SetIndirectStages(1);
    fn_80035F7C(0, 0, 1);
    fn_80035BAC(1, 0, 0, kIndBiasST, kIndMatrix0S, kIndDrop, kIndDrop, false, false, 0);
    fn_80035BAC(2, 0, 0, kIndBiasST, kIndMatrix0T, kIndDrop, kIndDrop, true, false, 0);
    fn_80035BAC(3, 0, 0, kIndNoBias, kIndNone, kIndKeep, kIndKeep, true, false, 0);
    fn_80035BAC(4, 0, 0, kIndNoBias, kIndNone, kIndKeep, kIndKeep, true, false, 0);
    if (material->mFlags & (kMaterialBumpHalfX | kMaterialBumpHalfY)) fn_7FD3C39C(material);
    fn_80036468(0, kColorZero, kColorZero, kColorZero, kColorTexture);
    SetColorOp(0, kTevAdd, kNoBias, kTimes1, true, kTo2);
    fn_80036468(1, kColorZero, kColorZero, kColorZero, kColorZero);
    fn_80036468(2, kAlpha2, kColorZero, kColorZero, kColorLit);
    fn_80036848(3, konst);
    fn_80036468(3, kColorZero, kColorTexture, kColorConst, kColorPrev);
    SetColorOp(3, kTevAdd, kNoBias, kTimes1, true, kTo1);
    fn_80036468(4, kColorZero, kColor0, kColor1, kColorZero);
    fn_80036468(5, kColorZero, kAlpha1, kColorPrev, kColorZero);
    fn_80036468(6, kColorZero, kColor2, kColor1, kColorPrev);
    fn_800364E8(0, kAZero, kAZero, kAZero, kATexture);
    SetAlphaOp(0, kTevAdd, kNoBias, kTimes1, true, kTo1);
    SetKonstAlpha(1, kKonst1Alpha);
    fn_800364E8(1, kAConst, kAZero, kA1, kAZero);
    SetAlphaOp(1, kTevAdd, kNoBias, kTimes1, true, kTo2);
    fn_800364E8(2, kAZero, kAZero, kAZero, kAZero);
    fn_800364E8(3, kAZero, kAZero, kAZero, kAZero);
    fn_800364E8(4, kAZero, kATexture, kA1, kAZero);
    SetAlphaOp(4, kTevAdd, kNoBias, kTimes1, true, kTo1);
    fn_800364E8(5, kAZero, kAZero, kAZero, kAZero);
    SetKonstAlpha(6, kKonst0Alpha);
    fn_800364E8(6, kAZero, kAZero, kAZero, kAConst);
    fn_7FD2A940(lbl_80095428, 7, 5, 4);
    fn_7FD3C470(material->mShininess, 1);
    fn_7FD3C594(material, 1);
}

void MaterialKind22(const Material* material, const Shadow* shadow, s32 konst) {
    LoadTexture(&material->mTextures[0], 0);
    LOAD_PICTURE(material, 1, 1);
    fn_7FD3C3FC(2);
    LOAD_FIXED(fn_7FD33C88(lbl_80096200), 3);
    LOAD_FIXED(fn_7FD33C58(lbl_80096200), 4);
    fn_800327D4(0, kCoord2, kFromTexture, kAsItIs, false, kNotAfter);
    fn_800327D4(1, kCoord3, kFromTangent, 30, true, 70);
    fn_800327D4(2, kCoord3, kFromBinormal, 30, true, 70);
    fn_800327D4(3, kCoord3, kFromNormal, 30, true, 67);
    fn_800327D4(4, kCoord3, kFromNormal, 30, true, 73);
    fn_80036AEC(0, 0, 0, kNoLight);
    fn_80036AEC(1, 1, 2 | kMapOff, kNoLight);
    fn_80036AEC(2, 2, 2 | kMapOff, kLights0);
    fn_80036AEC(3, 3, 2, kNoLight);
    fn_80036AEC(4, 3, 4, kNoLight);
    fn_80036AEC(5, 4, 3, kNoLight);
    fn_80036AEC(6, kNoCoord, kNoMap, kNoLight);
    fn_80036AEC(7, kNoCoord, kNoMap, kNoLight);
    SetIndirectStages(1);
    fn_80035F7C(0, 0, 1);
    fn_80035BAC(1, 0, 0, kIndBiasST, kIndMatrix0S, kIndDrop, kIndDrop, false, false, 0);
    fn_80035BAC(2, 0, 0, kIndBiasST, kIndMatrix0T, kIndDrop, kIndDrop, true, false, 0);
    fn_80035BAC(3, 0, 0, kIndNoBias, kIndNone, kIndKeep, kIndKeep, true, false, 0);
    fn_8003618C(4);
    fn_80035BAC(5, 0, 0, kIndNoBias, kIndNone, kIndKeep, kIndKeep, true, false, 0);
    if (material->mFlags & (kMaterialBumpHalfX | kMaterialBumpHalfY)) fn_7FD3C39C(material);
    fn_80036468(0, kColorZero, kColorZero, kColorZero, kColorTexture);
    SetColorOp(0, kTevAdd, kNoBias, kTimes1, true, kTo2);
    fn_80036468(1, kColorZero, kColorZero, kColorZero, kColorZero);
    fn_80036468(2, kColorLit, kColorZero, kColorZero, kAlpha1);
    fn_80036848(3, konst);
    fn_80036468(3, kColorZero, kColorTexture, kColorConst, kColorPrev);
    fn_80036468(4, kColorPrev, kColorTexture, kAlpha0, kAlpha1);
    SetColorOp(4, kTevAdd, kNoBias, kTimes1, true, kTo1);
    fn_80036468(5, kColorZero, kColor0, kColorPrev, kColorZero);
    fn_80036468(6, kColorZero, kAlpha1, kColorPrev, kColorZero);
    fn_80036468(7, kColorZero, kColor2, kColor1, kColorPrev);
    SetKonstAlpha(0, kKonst1Alpha);
    fn_800364E8(0, kAConst, kAZero, kATexture, kAZero);
    SetAlphaOp(0, kTevAdd, kNoBias, kTimes1, true, kTo1);
    fn_800364E8(1, kAZero, kAZero, kAZero, kAZero);
    fn_800364E8(2, kAZero, kAZero, kAZero, kAZero);
    fn_800364E8(3, kAZero, kAZero, kAZero, kAZero);
    fn_800364E8(4, kAZero, kAZero, kAZero, kAZero);
    fn_800364E8(5, kATexture, kAZero, kA1, kAZero);
    SetAlphaOp(5, kTevAdd, kNoBias, kTimes1, true, kTo1);
    fn_800364E8(6, kAZero, kAZero, kAZero, kAZero);
    SetKonstAlpha(7, kKonst0Alpha);
    fn_800364E8(7, kAZero, kAZero, kAZero, kAConst);
    fn_7FD2A940(lbl_80095428, 8, 5, 5);
    fn_7FD3C470(material->mShininess, 1);
    fn_7FD3C594(material, 1);
}

void MaterialKind19(const Material* material, const Shadow* shadow, s32 konst) {
    LoadTexture(&material->mTextures[0], 0);
    LOAD_PICTURE(material, 1, 1);
    fn_7FD3C3FC(2);
    LOAD_FIXED(fn_7FD33C88(lbl_80096200), 3);
    fn_800327D4(0, kCoord2, kFromTexture, kAsItIs, false, kNotAfter);
    fn_800327D4(1, kCoord3, kFromTangent, 30, true, 70);
    fn_800327D4(2, kCoord3, kFromBinormal, 30, true, 70);
    fn_800327D4(3, kCoord3, kFromNormal, 30, true, 67);
    fn_800327D4(4, kCoord3, kFromNormal, 30, true, 73);
    fn_80036AEC(0, 0, 0, kNoLight);
    fn_80036AEC(1, 0, 0, kNoLight);
    fn_80036AEC(2, 1, 2 | kMapOff, kNoLight);
    fn_80036AEC(3, 2, 2 | kMapOff, kLights0);
    fn_80036AEC(4, 3, 2, kNoLight);
    fn_80036AEC(5, 4, 3, kNoLight);
    fn_80036AEC(6, kNoCoord, kNoMap, kNoLight);
    fn_80036AEC(7, kNoCoord, kNoMap, kNoLight);
    SetIndirectStages(1);
    fn_80035F7C(0, 0, 1);
    fn_80035BAC(2, 0, 0, kIndBiasST, kIndMatrix0S, kIndDrop, kIndDrop, false, false, 0);
    fn_80035BAC(3, 0, 0, kIndBiasST, kIndMatrix0T, kIndDrop, kIndDrop, true, false, 0);
    fn_80035BAC(4, 0, 0, kIndNoBias, kIndNone, kIndKeep, kIndKeep, true, false, 0);
    fn_80035BAC(5, 0, 0, kIndNoBias, kIndNone, kIndKeep, kIndKeep, true, false, 0);
    if (material->mFlags & (kMaterialBumpHalfX | kMaterialBumpHalfY)) fn_7FD3C39C(material);
    fn_80036468(0, kColorZero, kColorZero, kColorZero, kColorTexture);
    SetColorOp(0, kTevAdd, kNoBias, kTimes1, true, kTo2);
    fn_80036468(1, kColorZero, kColorZero, kColorZero, kColorZero);
    fn_80036468(2, kColorZero, kColorZero, kColorZero, kColorZero);
    fn_80036468(3, kAlpha2, kColorZero, kColorZero, kColorLit);
    fn_80036848(4, konst);
    fn_80036468(4, kColorZero, kColorTexture, kColorConst, kColorPrev);
    SetColorOp(4, kTevAdd, kNoBias, kTimes1, true, kTo1);
    fn_80036468(5, kColorZero, kColor0, kColor1, kColorZero);
    fn_80036468(6, kColorZero, kAlpha1, kColorPrev, kColorZero);
    fn_80036468(7, kColorZero, kColor2, kColor1, kColorPrev);
    fn_800364E8(0, kAZero, kAZero, kAZero, kATexture);
    SetKonstAlpha(1, kKonstQuarter);
    SetSwap(1, 0, 1);
    fn_800364E8(1, kAZero, kATexture, kAPrev, kAConst);
    SetAlphaOp(1, kTevAdd, kSubHalf, kTimes4, true, kTo1);
    SetKonstAlpha(2, kKonst1Alpha);
    fn_800364E8(2, kAConst, kAZero, kAPrev, kAZero);
    SetAlphaOp(2, kTevAdd, kNoBias, kTimes1, true, kTo2);
    fn_800364E8(3, kAZero, kAZero, kAZero, kAZero);
    fn_800364E8(4, kAZero, kAZero, kAZero, kAZero);
    fn_800364E8(5, kAZero, kATexture, kA1, kAZero);
    SetAlphaOp(5, kTevAdd, kNoBias, kTimes1, true, kTo1);
    fn_800364E8(6, kAZero, kAZero, kAZero, kAZero);
    SetKonstAlpha(7, kKonst0Alpha);
    fn_800364E8(7, kAZero, kAZero, kAZero, kAConst);
    fn_7FD2A940(lbl_80095428, 8, 5, 4);
    fn_7FD3C470(material->mShininess, 1);
    fn_7FD3C594(material, 1);
}

void MaterialKind23(const Material* material, const Shadow* shadow, s32 konst) {
    LoadTexture(&material->mTextures[0], 0);
    LOAD_PICTURE(material, 1, 1);
    fn_7FD3C3FC(2);
    LOAD_FIXED(fn_7FD33C88(lbl_80096200), 3);
    LOAD_FIXED(fn_7FD33C58(lbl_80096200), 4);
    fn_800327D4(0, kCoord2, kFromTexture, kAsItIs, false, kNotAfter);
    fn_800327D4(1, kCoord3, kFromTangent, 30, true, 70);
    fn_800327D4(2, kCoord3, kFromBinormal, 30, true, 70);
    fn_800327D4(3, kCoord3, kFromNormal, 30, true, 67);
    fn_800327D4(4, kCoord3, kFromNormal, 30, true, 73);
    fn_80036AEC(0, 0, 0, kNoLight);
    fn_80036AEC(1, 0, 0, kNoLight);
    fn_80036AEC(2, 1, 2 | kMapOff, kNoLight);
    fn_80036AEC(3, 2, 2 | kMapOff, kLights0);
    fn_80036AEC(4, 3, 2, kNoLight);
    fn_80036AEC(5, 3, 4, kNoLight);
    fn_80036AEC(6, 4, 3, kNoLight);
    fn_80036AEC(7, kNoCoord, kNoMap, kNoLight);
    fn_80036AEC(8, kNoCoord, kNoMap, kNoLight);
    SetIndirectStages(1);
    fn_80035F7C(0, 0, 1);
    fn_80035BAC(2, 0, 0, kIndBiasST, kIndMatrix0S, kIndDrop, kIndDrop, false, false, 0);
    fn_80035BAC(3, 0, 0, kIndBiasST, kIndMatrix0T, kIndDrop, kIndDrop, true, false, 0);
    fn_80035BAC(4, 0, 0, kIndNoBias, kIndNone, kIndKeep, kIndKeep, true, false, 0);
    fn_8003618C(5);
    fn_80035BAC(6, 0, 0, kIndNoBias, kIndNone, kIndKeep, kIndKeep, true, false, 0);
    if (material->mFlags & (kMaterialBumpHalfX | kMaterialBumpHalfY)) fn_7FD3C39C(material);
    fn_80036468(0, kColorZero, kColorZero, kColorZero, kColorTexture);
    SetColorOp(0, kTevAdd, kNoBias, kTimes1, true, kTo2);
    fn_80036468(1, kColorZero, kColorZero, kColorZero, kColorZero);
    fn_80036468(2, kColorZero, kColorZero, kColorZero, kColorZero);
    fn_80036468(3, kColorLit, kColorZero, kColorZero, kAlpha2);
    fn_80036848(4, konst);
    fn_80036468(4, kColorZero, kColorTexture, kColorConst, kColorPrev);
    fn_80036468(5, kColorPrev, kColorTexture, kAlpha0, kAlpha2);
    SetColorOp(5, kTevAdd, kNoBias, kTimes1, true, kTo1);
    fn_80036468(6, kColorZero, kColor0, kColorPrev, kColorZero);
    fn_80036468(7, kColorZero, kAlpha1, kColorPrev, kColorZero);
    fn_80036468(8, kColorZero, kColor2, kColor1, kColorPrev);
    fn_800364E8(0, kAZero, kAZero, kAZero, kATexture);
    SetKonstAlpha(1, kKonstQuarter);
    SetSwap(1, 0, 1);
    fn_800364E8(1, kAZero, kATexture, kAPrev, kAConst);
    SetAlphaOp(1, kTevAdd, kSubHalf, kTimes4, true, kTo1);
    SetKonstAlpha(2, kKonst1Alpha);
    fn_800364E8(2, kAConst, kAZero, kAPrev, kAZero);
    SetAlphaOp(2, kTevAdd, kNoBias, kTimes1, true, kTo2);
    fn_800364E8(3, kAZero, kAZero, kAZero, kAZero);
    fn_800364E8(4, kAZero, kAZero, kAZero, kAZero);
    fn_800364E8(5, kAZero, kAZero, kAZero, kAZero);
    fn_800364E8(6, kAZero, kATexture, kA1, kAZero);
    SetAlphaOp(6, kTevAdd, kNoBias, kTimes1, true, kTo1);
    fn_800364E8(7, kAZero, kAZero, kAZero, kAZero);
    SetKonstAlpha(8, kKonst0Alpha);
    fn_800364E8(8, kAZero, kAZero, kAZero, kAConst);
    fn_7FD2A940(lbl_80095428, 9, 5, 5);
    fn_7FD3C470(material->mShininess, 1);
    fn_7FD3C594(material, 1);
}

void MaterialKind28(const Material* material, const Shadow* shadow, s32 konst) {
    const GroundPicture* picture = reinterpret_cast<const GroundPicture*>(shadow);
    s32 stage, next, coord, nextCoord, map;
    stage = lbl_80095428->mStage;
    map = lbl_80095428->mMap;
    next = stage + 1;
    fn_80035284(const_cast<GXTexObj*>(&picture->mTexture), 0);
    coord = fn_7FD2A980(lbl_80095428, kCoord3, kFromPos, 0, false, 85);
    nextCoord = fn_7FD2A980(lbl_80095428, kCoord3, kFromPos, 0, false, 88);
    fn_80037898(&picture->mMatrices[0], 85, 0);
    fn_80037898(&picture->mMatrices[1], 88, 0);
    fn_80036AEC(stage, coord, map, kLights0Alpha);
    fn_80036AEC(next, nextCoord, map, kLights0Alpha);
    fn_80036468(stage, kColorZero, kColorZero, kColorZero, kColorZero);
    fn_80036468(next, kColorZero, kColor0, kColor1, kColorZero);
    fn_800364E8(stage, kAConst, kATexture, kALit, kAZero);
    SetAlphaOp(stage, kTevMore, kNoBias, kTimes1, true, kToPrev);
    fn_800364E8(next, kAConst, kATexture, kALit, kAPrev);
    SetAlphaOp(next, kTevMore, kNoBias, kTimes1, true, kToPrev);
    fn_800366EC(1, picture->mColor);
    fn_800366EC(2, lbl_800961A0->mAmbient);
    fn_7FD2A940(lbl_80095428, 2, 0, 1);
}

void fn_7FD3B420(void* picture) {
    GroundPicture* const now = static_cast<GroundPicture*>(picture);
    fn_80035284(&now->mTexture, 0);
    fn_80037898(&now->mMatrices[0], 85, 0);
    fn_80037898(&now->mMatrices[1], 88, 0);
    fn_80034614(2, now->mColor);
    fn_800366EC(1, now->mColor);
}

void fn_7FD3B49C(void* picture) {
    const RenderState* state = lbl_80096208;
    Vec3 pos;
    GXLightObj light;
    VecScale(&pos, &lbl_800961A0->x1c_, -1e10f);
    fn_80034264(&light, state->mWhite);
    fn_80034164(&light, pos.x, pos.y, pos.z);
    fn_80034094(&light, 0.0f, 0.0f, 0);
    fn_80033F14(&light, 0.0f, 0);
    fn_8003428C(&light, 0x80);
    fn_800344AC(2, state->mBlack);
    fn_80034614(2, static_cast<GroundPicture*>(picture)->mColor);
    fn_800347C8(2, 1, 0, 0, 0x80, 2, 2);
    fn_7FD343FC(lbl_80096200, 7, true);
}

void fn_7FD3B5A8() { fn_800347C8(2, 0, 0, 0, 0, 0, 2); }

void MaterialKind29(const Material* material, const Shadow* shadow, s32 konst) {
    const WaterLook* look = lbl_80096240;
    f32 offset[2][3];
    Mtx34 m;
    fn_7FC8FEC4(&m, lbl_80096214 / 128.0f);
    m.m[0][2] = m.m[0][1];
    m.m[1][2] = m.m[1][1];
    m.m[1][1] = 0.0f;
    m.m[0][1] = 0.0f;
    fn_80037898(&m, 33, 1);
    fn_80035284(fn_7FD404B4(look->mBumps), 1);
    fn_800347C8(2, 0, 0, 1, 0, 0, 2);
    fn_800327D4(0, kCoord3, kFromPos, 0, false, 85);
    fn_800327D4(1, kCoord2, kFromPos, 33, false, kNotAfter);
    SetIndirectStages(1);
    fn_80035F7C(0, 1, 1);
    fn_80036128(0, 0, 1, 0, 1);
    MemClear(offset, sizeof(offset));
    offset[0][0] = offset[1][1] = lbl_80096210;
    SetIndirectMatrix(1, offset, 1);
    fn_80036AEC(0, 0, 0, kLights0Alpha);
    fn_80036AEC(1, kNoCoord, kNoMap, kNoLight);
    fn_80036468(0, kColorZero, kColorTexture, kColor0, kColorZero);
    fn_80036468(1, kColorZero, kColorZero, kColorZero, kColorPrev);
    fn_800364E8(0, kAZero, kATexture, kALit, kAZero);
    fn_800364E8(1, kAZero, kAPrev, kA0, kAZero);
    fn_7FD2A940(lbl_80095428, 2, 2, 2);
}

void fn_7FD3B7B4(void* picture) {
    WaterPicture* const now = static_cast<WaterPicture*>(picture);
    const GXColor color = now->mColor;
    fn_800366EC(1, color);
    fn_80035284(&now->mTexture, 0);
    fn_80037898(&now->mMatrix, 85, 0);
}

void MaterialKind30(const Material* material, const Shadow* shadow, s32 konst) {
    LoadTexture(&material->mTextures[0], 0);
    const s32 emboss = fn_7FD2DB6C() + kCoordEmboss;
    fn_800327D4(0, kCoord2, kFromTexture, kAsItIs, false, kNotAfter);
    const bool flip = HasFlag(material, kMaterialFlipEmboss);
    const s32 first = s32(flip ? 1 : 0);
    const s32 second = s32(flip ? 0 : 1);
    fn_7FD2A968(lbl_80095428, 1, emboss, kFromCoord0, first == 1 ? 0 : 1, 0);
    fn_80036AEC(0, first, 0, kLights0);
    fn_80036AEC(1, second, 0, kLights0);
    fn_80036AEC(2, 0, kNoMap, kNoLight);
    fn_80036AEC(3, 0, kNoMap, kNoLight);
    fn_80036AEC(4, 0, kNoMap, kNoLight);
    fn_80036AEC(5, first, 0, kNoLight);
    fn_80036AEC(6, 0, kNoMap, kNoLight);
    fn_80036468(0, kColorZero, kColorTexture, kColorLit, kColorLit);
    SetColorOp(0, kTevAdd, kNoBias, kTimes1, false, kToPrev);
    fn_80036468(1, kColorZero, kColorTexture, kColorLit, kColorPrev);
    SetColorOp(1, kTevSub, kNoBias, kTimes1, true, kToPrev);
    fn_80036468(2, kColorZero, kColorZero, kColorZero, kColorPrev);
    fn_80036468(3, kColorZero, kColorZero, kColorZero, kColorPrev);
    fn_80036468(4, kColorZero, kColorZero, kColorZero, kColorPrev);
    fn_80036468(5, kColorOne, kColorZero, kAlphaPrev, kColorPrev);
    SetColorOp(5, kTevSub, kNoBias, kTimes1, true, kToPrev);
    fn_80036848(6, kKonst0);
    fn_80036468(6, kColorZero, kColorConst, kColorPrev, kColorZero);
    fn_800364E8(0, kATexture, kAZero, kAZero, kAConst);
    SetAlphaOp(0, kTevAdd, kNoBias, kTimes1, false, kToPrev);
    fn_800364E8(1, kATexture, kAZero, kAZero, kAPrev);
    SetAlphaOp(1, kTevSub, kNoBias, kHalved, true, kTo1);
    fn_800364E8(2, kAZero, kAZero, kAZero, kA1);
    SetAlphaOp(2, kTevAdd, kSubHalf, kTimes2, true, kTo2);
    fn_800364E8(3, kA1, kAZero, kAZero, kAZero);
    SetAlphaOp(3, kTevSub, kAddHalf, kTimes2, true, kToPrev);
    fn_800364E8(4, kA2, kAZero, kAZero, kAPrev);
    SetAlphaOp(4, kTevAdd, kNoBias, kTimes2, true, kToPrev);
    SetKonstAlpha(5, kKonstQuarter);
    fn_800364E8(5, kAZero, kAConst, kATexture, kAPrev);
    SetKonstAlpha(6, kKonst0Alpha);
    fn_800364E8(6, kAZero, kAConst, kAPrev, kAZero);
    fn_7FD2A940(lbl_80095428, 7, 2, 1);
}

void MaterialKind31(const Material* material, const Shadow* shadow, s32 konst) {
    LoadTexture(&material->mTextures[0], 0);
    fn_800327D4(0, kCoord3, kFromPos, 0, false, 85);
    fn_80036AEC(0, 0, 0, kNoLight);
    fn_80036848(0, kKonst0);
    fn_80036468(0, kColorZero, kColorZero, kColorZero, kColorConst);
    fn_800368B4(0, kKonst0Alpha);         // not noted, so it stays set
    fn_800364E8(0, kAZero, kATexture, kAConst, kAZero);
    fn_7FD2A940(lbl_80095428, 1, 1, 1);
}

void fn_7FD3BD08(const Vec3* center, f32 radius) {
    Vec3 eye;
    Mtx34 scale, fromCamera, m, view;
    fn_8002FE1C(&scale, -radius, radius, -radius, radius, 0.5f, 0.5f, 0.5f, 0.5f);
    Vec3* const from = &eye;
    Set(from, center->x, center->y - 50.0f, center->z);
    fn_7FC90BA4(&view, &eye, &lbl_7FDCA034, center);
    fn_7FC90610(&fromCamera, &view, fn_7FD33C48(lbl_80096200));
    fn_7FC90610(&m, &scale, &fromCamera);
    fn_80037898(&m, 85, 0);
}

void MaterialKind32(const Material* material, const Shadow* shadow, s32 konst) {
    VertexMeshes* const screen = lbl_800961F0;
    const bool glows = HasFlag(material, kMaterialX10);
    f32 offset[2][3];
    Mtx34 first, second;
    fn_80035284(&screen->mPicture, 0);
    LOAD_PICTURE(material, 0, 1);
    fn_7FC8FEC4(&first, 4.0f);
    fn_7FC8FEC4(&second, 2.0f);
    if (material->mFlags & kMaterialWarpJumps) {
        f32 y = 0.5f * RandomFloat();
        fn_7FC907F8(&first, 0.2f * RandomFloat(), y, 0.0f);
        y = 0.8f * RandomFloat();
        fn_7FC907F8(&second, 0.1f * RandomFloat(), y, 0.0f);
    } else {
        f32 y = 0.9f * fn_80053884(0.09f * gGame.mTime);
        fn_7FC907F8(&first, 1.2f * fn_80053884(0.13f * gGame.mTime), y, 0.0f);
        y = 1.3f * fn_80053884(0.08f * gGame.mTime);
        fn_7FC907F8(&second, 1.2f * fn_80053A18(0.11f * gGame.mTime), y, 0.0f);
    }
    fn_80037898(&first, 30, 1);
    fn_80037898(&second, 33, 1);
    fn_800327D4(0, kCoord3, kFromPos, 0, false, 100);
    fn_800327D4(1, kCoord2, kFromTexture, 30, false, kNotAfter);
    fn_800327D4(2, kCoord2, kFromTexture, 33, false, kNotAfter);
    fn_80036AEC(0, kNoCoord, kNoMap, kNoLight);
    fn_80036AEC(1, 0, 0, kNoLight);
    fn_80036468(0, kColorZero, kColorZero, kColorZero, kColorZero);
    fn_80036848(1, kKonst0);
    fn_80036468(1, kColorConst, kColorZero, kColorZero, kColorTexture);
    fn_800364E8(0, kAZero, kAZero, kAZero, kAZero);
    SetKonstAlpha(1, kKonst0Alpha);
    fn_800364E8(1, kAZero, kAZero, kAZero, kAConst);
    SetIndirectStages(2);
    fn_80035F7C(0, 1, 1);
    fn_80035F7C(1, 2, 1);
    fn_80035BAC(0, 0, 0, kIndBiasSTU, kIndMatrix0, kIndDrop, kIndDrop, false, false, 0);
    fn_80035BAC(1, 1, 0, kIndNoBias, kIndMatrix0, kIndKeep, kIndKeep, true, false, 1);
    MemClear(offset, sizeof(offset));
    offset[0][0] = material->mFlags & kMaterialWarpNoX ? 0.0f : material->x2c_;
    offset[1][1] = material->mFlags & kMaterialWarpNoY ? 0.0f : material->x2c_;
    SetIndirectMatrix(1, offset, -4);
    fn_7FD2A940(lbl_80095428, 2, 3, 2);
    if (glows) {
        LOAD_PICTURE(material, 1, 2);
        fn_800327D4(3, kCoord2, kFromTexture, kAsItIs, false, kNotAfter);
        fn_80036AEC(2, 3, 2, kNoLight);
        fn_80036468(2, kColorZero, kColorZero, kColorZero, kColorPrev);
        fn_800364E8(2, kAZero, kATexture, kAPrev, kAZero);
        fn_7FD2A940(lbl_80095428, 1, 1, 1);
    }
}

void MaterialKind33(const Material* material, const Shadow* shadow, s32 konst) {
    f32 offset[2][3];
    fn_80035284(&lbl_800961F0->mPicture, 0);
    LOAD_PICTURE(material, 0, 1);
    LOAD_PICTURE(material, 0, 2);
    fn_800327D4(0, kCoord3, kFromPos, 0, false, 100);
    fn_800327D4(1, kCoord2, kFromTexture, kAsItIs, false, kNotAfter);
    fn_80036AEC(0, 0, 0, kNoLight);
    fn_80036AEC(1, 1, 2, kNoLight);
    fn_80036848(0, kKonst0);
    fn_80036468(0, kColorConst, kColorZero, kColorZero, kColorTexture);
    fn_80036468(1, kColorZero, kColorZero, kColorZero, kColorPrev);
    SetKonstAlpha(0, kKonst0Alpha);
    fn_800364E8(0, kAZero, kAZero, kAZero, kAConst);
    fn_800364E8(1, kAZero, kAPrev, kATexture, kAZero);
    SetIndirectStages(1);
    fn_80035F7C(0, 1, 1);
    fn_80036128(0, 0, 1, 0, 1);
    MemClear(offset, sizeof(offset));
    offset[0][0] = offset[1][1] = material->x2c_;
    SetIndirectMatrix(1, offset, -1);
    fn_7FD2A940(lbl_80095428, 2, 2, 3);
}

void fn_7FD3C39C(const Material* material) {
    const s32 x = material->mFlags & kMaterialBumpHalfX ? 1 : 0;
    const s32 y = material->mFlags & kMaterialBumpHalfY ? 1 : 0;
    fn_80035DA8(0, x, y);
    lbl_8009620E = 1;
}

void fn_7FD3C3FC(s32 map) {
    u8 changed;
    GXTexObj* texture = static_cast<GXTexObj*>(fn_7FD33C64(lbl_80096200, &changed));
    if (changed) {
        LOAD_FIXED(texture, map);
    } else {
        fn_80035284(texture, map);
    }
}

void fn_7FD3C470(f32 shininess, u8 second) {
    RenderState* state = lbl_80096208;
    Mtx34 m;
    if (second) {
        if (FAbs(shininess - state->mShininess[1]) < 0.1f) return;
        fn_7FD2F7F0(&m, &lbl_800961A0->x1c_, shininess);
        f32 x, scale;
        scale = state->mTexelScale;
        x = -0.5f * scale;
        m.m[0][0] += x;
        m.m[1][1] += 0.5f * scale;
        m.m[0][3] += x;
        m.m[1][3] += x;
        fn_80037898(&m, 73, 0);
        state->mShininess[1] = shininess;
    } else {
        if (FAbs(shininess - state->mShininess[0]) < 0.1f) return;
        fn_7FD2F7F0(&m, &lbl_800961A0->x1c_, shininess);
        fn_80037898(&m, 64, 0);
        state->mShininess[0] = shininess;
    }
}

void fn_7FD3C594(const Material* material, s32 reg) {
    GXColor color = material->mShine;
    color.a = u8(255.0f * material->mShineStrength);
    fn_800366EC(reg, color);
}

bool fn_7FD3C5EC(const Material* material) {
    bool glows = false;
    if (HasFlag(material, kMaterialX10) && material->mTextures[0].mFormat != 6 && !HasFlag(material, kMaterialCutOut)) glows = true;
    return glows;
}
