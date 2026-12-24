#ifdef __MWERKS__
#define MATERIAL_OWN_DATA
#endif
#include "Engine/MaterialStages.hpp"

#include "Engine/MainLight.hpp"
#include "Engine/ModelPackage.hpp"
#include "Engine/MoviePlayer.hpp"
#include "Engine/Reflection.hpp"
#include "Engine/SphereMap.hpp"
#include "Engine/LightSets.hpp"
#include "Engine/TevColors.hpp"
#include "Game/Progress.hpp"
#include "Game/Weather.hpp"
#include "System/Heap.hpp"
#include "System/Memory.hpp"

typedef void (*MaterialSetup)(const Material* material, const Shadow* shadow, s32 konst);

RenderState* lbl_80096208;
u8 lbl_8009620C;
u8 lbl_8009620D;
u8 lbl_8009620E;
u8 lbl_8009620F;
u8 gTevSwapSet[16];
u8 gTevAlphaConstSet[16];
u8 gTevColorOpSet[16];
u8 gTevAlphaOpSet[16];
TevStages* lbl_80095428 = reinterpret_cast<TevStages*>(0xCDCDCDCD);

#include "Engine/StageSettings.hpp"      // expands to uses of the variables above

enum { kNumMaterialKinds = 34 };

// Tables, at the end of the file.
extern const s32 kKindShiny[kNumMaterialKinds];
extern const s32 kKindDetail0[kNumMaterialKinds];
extern const s32 kKindDetail2[kNumMaterialKinds];
extern const s32 kKindDetail3[kNumMaterialKinds];
extern const s32 kKindDetail4[kNumMaterialKinds];
extern const s32 kKindDetail5[kNumMaterialKinds];
extern const MaterialSetup kMaterialSetups[kNumMaterialKinds];

static inline void LoadPicture(const MaterialTexture* texture, s32 map) {
    fn_80035284(const_cast<GXTexObj*>(&texture->mTexture), map);
}

static inline u32 PictureMatrix(const Material* material) { return material->mFlags & kMaterialX100000 ? 33 : kAsItIs; }
static inline bool HasFlag(const Material* material, u32 flag) { return material->mFlags & flag ? true : false; }

void fn_7FD347F0() {
    RenderState* state = static_cast<RenderState*>(HeapAlloc(sizeof(RenderState), 0));
    MemClear(state, sizeof(RenderState));
    lbl_80096208 = state;
    state->mFrame = 0;
    state->mNow[1] = 1;
    state->mNow[0] = 1;
    state->mWanted[0] = 1;
    state->mWanted[1] = 1;
    state->mBlack.r = 0;
    state->mBlack.g = 0;
    state->mBlack.b = 0;
    state->mBlack.a = 0;
    state->mWhite.r = 255;
    state->mWhite.g = 255;
    state->mWhite.b = 255;
    state->mWhite.a = 255;
    fn_7FD2F774(&state->mMatrices[0], false, 1.0f);
    fn_7FD2F774(&state->mMatrices[1], true, 0.885f);
    lbl_80095428 = &state->mStages;
}

void fn_7FD34898() {
    RenderState* state = lbl_80096208;
    state->mFrame++;
    state->mNow[0] = state->mWanted[1];
    state->mNow[1] = state->mWanted[0];
    state->mWanted[1] = 0;
    state->mWanted[0] = 0;
    if (state->mFrame % 64 == 0) state->mWanted[0] = 1;
    if ((state->mFrame + 32) % 64 == 0) state->mWanted[1] = 1;
    fn_80037898(&state->mMatrices[0], 67, 0);
    fn_80037898(&state->mMatrices[1], 70, 0);
    fn_80036978(0, 0, 1, 2, 3);
    fn_80036978(1, 0, 1, 2, 1);
    fn_80036978(2, 0, 1, 2, 0);
    if (gProgress.mCheats & 0x8000) {
        fn_80036978(0, 1, 1, 1, 3);
        fn_80036978(1, 1, 1, 1, 1);
        fn_80036978(2, 1, 1, 1, 0);
    }
    f32 width = fn_80035080(fn_7FD33C88(lbl_80096200));
    state->mTexelScale = fn_7FD33C38(lbl_80096200) / width;
}

u8 fn_7FD34A38(s32 which) {
    const RenderState* state = lbl_80096208;
    if (which == 1) return state->mNow[1];
    return state->mNow[0];
}

void fn_7FD34A54(s32 which) {
    RenderState* state = lbl_80096208;
    if (which == 1) {
        state->mWanted[0] = 1;
    } else {
        state->mWanted[1] = 1;
    }
}

void fn_7FD34A78() {
    const GXColor* low;
    const GXColor* high;
    RenderState* state;
    if (!fn_7FD33C20(lbl_80096200)) return;
    fn_7FD33C14(lbl_80096200);
    state = lbl_80096208;
    fn_7FD34BA8();
    fn_7FD34BFC();
    fn_7FD2A270();
    fn_7FD34C3C(true);
    fn_80034614(0, state->mWhite);
    fn_80034614(1, state->mWhite);
    fn_800347C8(2, 0, 0, 0, 0, 0, 2);
    const Weather* weather = lbl_80096180;
    low = &weather->mNow.mLowColor;
    high = &weather->mNow.mHighColor;
    TevColorSetRgb(2, low->r, low->g, low->b);
    TevColorSetParts(3, high->r, high->g, high->b, DitherStrength(lbl_80096200));
    if (gProgress.mCheats & 0x8000) {
        TevColorSetRgb(2, low->g, low->g, low->g);
        TevColorSetParts(3, high->g, high->g, high->g, DitherStrength(lbl_80096200));
    }
}

void fn_7FD34BA8() {
    RenderState* state = lbl_80096208;
    state->mMaterial = nullptr;
    state->mShadow = nullptr;
    state->mLastReflection = nullptr;
    state->mLights = -1;
    state->mDetail = -1;
    state->mCullMode = -1;
    state->mBlend = -1;
    state->mFade = -1.0f;
    state->mFog = 0;
    state->mDepthTest = -1;
    state->mDepthWrite = 0;
    state->mNumStages = 16;
    state->mShininess[0] = -1.0f;
    state->mShininess[1] = -1.0f;
    state->mTinted = 0;
}

void fn_7FD34BFC() { lbl_80096208->mMaterial = nullptr; }

void fn_7FD34C0C() {
    if (lbl_80096208->mCullMode != -1) fn_800333A4(lbl_80096208->mCullMode);
}

void fn_7FD34C3C(u8 all) {
    s32 numStages = all ? 16 : lbl_80096208->mNumStages;
    s32 i;
    for (i = 0; i < numStages; i++) {
        if (gTevSwapSet[i] || all) {
            fn_80036920(i, 0, 0);
            gTevSwapSet[i] = 0;
        }
        if (gTevAlphaConstSet[i]) {
            fn_800368B4(i, 0);
            gTevAlphaConstSet[i] = 0;
        }
        if (gTevColorOpSet[i] || all) {
            fn_8003656C(i, 0, 0, 0, 1, 0);
            gTevColorOpSet[i] = 0;
        }
        if (gTevAlphaOpSet[i] || all) {
            fn_8003662C(i, 0, 0, 0, 1, 0);
            gTevAlphaOpSet[i] = 0;
        }
    }
    if (lbl_8009620C) {
        for (i = 0; i < numStages; i++) fn_800360E0(i);
        fn_800360B4(0);
        lbl_8009620C = 0;
    }
    if (lbl_8009620F || all) {
        fn_80035C48(1, lbl_80096208->mIndirect, 0);
        fn_80035C48(2, lbl_80096208->mIndirect, 0);
        lbl_8009620F = 0;
    }
    if (lbl_8009620D || all) {
        fn_80037170(true);
        fn_80036A18(7, 0, 0, 7, 0);
        lbl_8009620D = 0;
    }
    if (lbl_8009620E || all) {
        fn_80035DA8(0, 0, 0);
        lbl_8009620E = 0;
    }
}

static inline void SetBlend(s32 blend) {
    RenderState* state = lbl_80096208;
    if (blend == state->mBlend) return;
    switch (blend) {
    case 0: fn_80036F74(0, 0, 0, 5); break;
    case 1: fn_80036F74(1, 4, 5, 5); break;
    case 2: fn_80036F74(1, 4, 1, 5); break;
    case 3: fn_80036F74(3, 0, 0, 5); break;
    }
    state->mBlend = blend;
}

void fn_7FD34E58(s32 blend) { SetBlend(blend); }

static inline void SetDepth(s32 function, u8 write) {
    RenderState* state = lbl_80096208;
    if (function != state->mDepthTest || write != state->mDepthWrite) {
        fn_800370F8(1, function, write);
        state->mDepthTest = function;
        state->mDepthWrite = write;
    }
}

void fn_7FD34F20(s32 function, u8 write) { SetDepth(function, write); }

static inline void SetCullMode(RenderState* state, s32 mode) {
    if (mode != state->mCullMode) {
        fn_800333A4(mode);
        state->mCullMode = mode;
    }
}

f32 fn_7FD34F94(const Material* material, const GXColor* color, s32 lights, const Shadow* shadow, s32 detail, u8 fog, f32 fade) {
    bool fogged;
    RenderState* state = lbl_80096208;
    const Reflection* reflection;
    bool bumps;
    bool depthWrite;
    s32 konst;
    bool unlit;
    s32 blend;
    s32 kind;
    if (material->mFlags & kMaterialAdd) {
        blend = 2;
    } else if (material->mFlags & kMaterialBlend || color->a < 255) {
        blend = 1;
    } else {
        blend = 0;
    }
    unlit = material->mFlags & kMaterialUnlit ? true : false;
    bool tinted = color->r < 255 || color->g < 255 || color->b < 255;
    depthWrite = blend != 0 ? fn_7FD3441C(lbl_80096200) : static_cast<u8>(1);
    if (material->mFlags & kMaterialNoDepthWrite) depthWrite = false;
    SetBlend(blend);
    SetDepth(fn_7FD33C94(lbl_80096200), depthWrite);
    fn_7FD2CBA4(0, reinterpret_cast<const Color*>(color));
    fn_7FD2CA50(1, material->mShine.a);
    if (material->mKind != 28 && shadow != nullptr) {
        if (!shadow->mKeepsDepth || unlit || HasFlag(material, kMaterialX40000)) shadow = nullptr;
    }

    reflection = lbl_80096208->mReflection;
    switch (lbl_80096180->mMode) {
    case 2: fogged = true; break;
    case 0: fogged = false; break;
    case 1: fogged = fog || lbl_80096180->xac_ > 0.0f; break;
    }
    if (HasFlag(material, kMaterialNoFog)) fogged = false;

    if (state->mMaterial == material && state->mShadow == shadow && state->mLastReflection == reflection && state->mFog == fogged &&
        state->mLights == lights && state->mDetail == detail && state->mTinted == tinted && state->mFade == fade) {
        return material->x28_ * fn_7FD341C8(lbl_80096200);
    }

    kind = *reinterpret_cast<const long*>(&material->mKind);
    if (material->mShineStrength > 0.05f && !(detail & 2)) {
        kind = kKindShiny[kind];
        state->mWanted[0] = 1;
    }
    if (detail & 8) kind = kKindDetail3[kind];
    if (detail & 4) kind = kKindDetail2[kind];
    if (detail & 1) kind = kKindDetail0[kind];
    if (detail & 16) kind = kKindDetail4[kind];
    if (detail & 32) kind = kKindDetail5[kind];
    bumps = false;
    if (kind >= 14 && kind <= 23) bumps = true;
    if (bumps) state->mWanted[1] = 1;

    if (unlit) {
        fn_800344AC(0, state->mWhite);
        fn_7FD2A2A8(0, 0, 1);
    } else {
        GXColor ambient = *reinterpret_cast<const GXColor*>(&lbl_800961A0->mAmbient);
        if (fade > 0.0f) {
            f32 rest = 1.0f - fade;
            ambient.r = 255.0f * fade + ambient.r * rest;
            ambient.g = 255.0f * fade + ambient.g * rest;
            ambient.b = 255.0f * fade + ambient.b * rest;
        }
        if (shadow != nullptr) {
            fn_800344AC(0, state->mBlack);
            fn_800344AC(1, ambient);
        } else {
            fn_800344AC(0, ambient);
        }
        s32 channels = shadow != nullptr ? 2 : 1;
        bool bySurface = !bumps;
        konst = 0;
        s32 colors;
        if (lights != 0) {
            colors = material->mFlags & kMaterialX10000 ? 1 : 2;
        } else {
            colors = 0;
        }
        if (lights != 0 && !(material->mFlags & kMaterialX10000)) {
            konst = 3;
            bySurface = false;
        }
        fn_7FD2A2A8(channels, colors, bySurface);
    }

    fn_7FD2A924(lbl_80095428);
    fn_7FD34C3C(false);
    kMaterialSetups[kind](material, shadow, konst);
    if (tinted) {
        fn_80036AEC(lbl_80095428->mStage, kNoCoord, kNoMap, kNoLight);
        fn_80036848(lbl_80095428->mStage, kKonst0);
        fn_80036468(lbl_80095428->mStage, kColorZero, kColorConst, kColorPrev, kColorZero);
        fn_800364E8(lbl_80095428->mStage, kAZero, kAZero, kAZero, kAPrev);
        fn_7FD2A940(lbl_80095428, 1, 0, 0);
    }
    if (reflection != nullptr) fn_7FD31D2C(reflection, lbl_80095428);
    if (fogged) WeatherAddStages(lbl_80095428, false);
    fn_7FD2A9E8(lbl_80095428);
    s32 cull = material->mFlags & kMaterialTwoSided ? 0 : 2;
    SetCullMode(state, cull);
    if (kind >= 24 && kind <= 27 && fn_7FD34408(lbl_80096200, 7) && fn_7FD2DBA4()) fn_7FD2DBAC();
    if (HasFlag(material, kMaterialCutOut) || reflection != nullptr) {
        fn_80036A18(6, 1, 0, 7, 0);
        fn_80037170(false);
        lbl_8009620D = 1;
    }
    state->mMaterial = material;
    state->mShadow = shadow;
    state->mLastReflection = reflection;
    state->mLights = lights;
    state->mDetail = detail;
    state->mFade = fade;
    state->mFog = fogged;
    state->mTinted = tinted;
    return material->x28_ * fn_7FD341C8(lbl_80096200);
}

// Nothing but its color.
void MaterialKind1(const Material* material, const Shadow*, s32) {
    fn_80036AEC(0, kNoCoord, kNoMap, kLights0);
    fn_80036468(0, kColorZero, kColorLit, kColor1, kColorZero);
    SetKonstAlpha(0, kKonst0Alpha);
    fn_800364E8(0, kAZero, kA1, kAConst, kAZero);
    fn_800366EC(2, material->mColor);
    fn_7FD2A940(lbl_80095428, 1, 0, 0);
}

// A texture.
void MaterialKind2(const Material* material, const Shadow* shadow, s32) {
    bool second = fn_7FD3C5EC(material);
    bool picture = HasFlag(material, kMaterialX40000);
    if (picture) {
        const u32 matrix = material->mFlags & kMaterialX100000 ? 33 : kAsItIs;
        fn_7FD30D98(lbl_80095428, 0, matrix, material->x2c_);
    }
    if (shadow != nullptr) fn_7FD3CBEC(shadow, lbl_80095428, kColorLit, kToPrev);
    {
        s32 coord, stage, map;
        map = lbl_80095428->mMap;
        stage = lbl_80095428->mStage;
        coord = lbl_80095428->mCoord;
        LoadTexture(&material->mTextures[0], map);
        fn_800327D4(coord, kCoord2, kFromTexture, kAsItIs, false, kNotAfter);
        fn_80036AEC(stage, coord, map, kLights0);
        fn_80036468(stage, kColorZero, picture ? kColorPrev : kColorTexture, shadow != nullptr ? kColorPrev : kColorLit, kColorZero);
        SetKonstAlpha(stage, kKonst0Alpha);
        fn_800364E8(stage, kAZero, kATexture, kAConst, kAZero);
        fn_7FD2A940(lbl_80095428, 1, 1, 1);
    }
    if (second) {
        s32 stage, map, coord, matrix;
        stage = lbl_80095428->mStage;
        coord = lbl_80095428->mCoord;
        map = lbl_80095428->mMap;
        if (material->mFlags & kMaterialX200000) {
            matrix = 36;
        } else {
            matrix = kAsItIs;
        }
        fn_80035284(const_cast<GXTexObj*>(&material->mTextures[material->mRoles[1].mTexture].mTexture), map);
        fn_800327D4(coord, kCoord2, kFromTexture, matrix, false, kNotAfter);
        fn_80036AEC(stage, coord, map, kNoLight);
        fn_80036468(stage, kColorZero, kColorZero, kColorZero, kColorPrev);
        fn_800364E8(stage, kAZero, kATexture, kAPrev, kAZero);
        fn_7FD2A940(lbl_80095428, 1, 1, 1);
    }
    if (material->mFlags & kMaterialX2000) fn_7FD2ABDC(lbl_80095428);
}

// A texture that shines by itself where its alpha, or another texture, says so.
void MaterialKind3(const Material* material, const Shadow* shadow, s32) {
    bool two = material->mRoles[2].mTexture != material->mRoles[0].mTexture;
    if (shadow != nullptr) fn_7FD3CBEC(shadow, lbl_80095428, kColorLit, kToPrev);
    s32 glow, stage, stage2, coord, map, map2;
    stage2 = (stage = lbl_80095428->mStage) + 1;
    coord = lbl_80095428->mCoord;
    map2 = (map = lbl_80095428->mMap) + 1;
    LoadTexture(&material->mTextures[0], map);
    if (two) {
        fn_7FD2A940(lbl_80095428, 2, 1, 2);
        fn_80035284(const_cast<GXTexObj*>(&material->mTextures[material->mRoles[2].mTexture].mTexture), map2);
        glow = map2;
    } else {
        fn_7FD2A940(lbl_80095428, 2, 1, 1);
        glow = map;
    }
    fn_800327D4(coord, kCoord2, kFromTexture, kAsItIs, false, kNotAfter);
    fn_80036AEC(stage, coord, glow, kLights0);
    fn_80036AEC(stage2, coord, map, kNoLight);
    fn_80036848(stage, kKonst1Alpha);
    fn_80036468(stage, kColorConst, kColorZero, kAlphaTexture, shadow != nullptr ? kColorPrev : kColorLit);
    fn_80036468(stage2, kColorZero, kColorPrev, kColorTexture, kColorZero);
    fn_800364E8(stage, kAZero, kAZero, kAZero, kAZero);
    SetKonstAlpha(stage2, kKonst0Alpha);
    fn_800364E8(stage2, kAZero, kAZero, kAZero, kAConst);
}

// A color with highlights.
void MaterialKind4(const Material* material, const Shadow*, s32) {
    fn_800327D4(0, kCoord3, kFromNormal, 30, true, 64);
    LOAD_FIXED(fn_7FD33C88(lbl_80096200), 0);
    fn_7FD3C470(material->mShininess, false);
    fn_80036AEC(0, 0, 0, kNoLight);
    fn_80036AEC(1, kNoCoord, kNoMap, kLights0);
    fn_80036AEC(2, kNoCoord, kNoMap, kLights0);
    fn_80036468(0, kColorZero, kColorTexture, kColor0, kColorZero);
    fn_80036468(1, kColorZero, kColorLit, kColorPrev, kColorZero);
    fn_80036468(2, kColorZero, kColor2, kColorLit, kColorPrev);
    fn_800364E8(0, kATexture, kAZero, kAZero, kA2);
    fn_800364E8(1, kAZero, kAZero, kAZero, kAPrev);
    SetKonstAlpha(2, kKonst0Alpha);
    fn_800364E8(2, kAZero, kAPrev, kAConst, kAZero);
    fn_7FD3C594(material, 1);
    fn_800366EC(3, material->mColor);
    fn_7FD2A940(lbl_80095428, 3, 1, 1);
}

// The same with the environment map.
void MaterialKind9(const Material* material, const Shadow*, s32) {
    fn_800327D4(0, kCoord3, kFromNormal, 30, true, 64);
    fn_800327D4(1, kCoord3, kFromNormal, 30, true, 67);
    LOAD_FIXED(fn_7FD33C88(lbl_80096200), 0);
    LOAD_FIXED(fn_7FD33C58(lbl_80096200), 1);
    fn_80036AEC(0, 0, 0, kNoLight);
    fn_80036AEC(1, 1, 1, kLights0);
    fn_80036AEC(2, kNoCoord, kNoMap, kLights0);
    SetSwap(1, 0, 1);
    fn_80036468(0, kColorZero, kColorTexture, kColor0, kColorZero);
    SetColorOp(0, kTevAdd, kNoBias, kTimes1, true, kTo2);
    fn_80036468(1, kColorLit, kColorTexture, kAlpha0, kColorZero);
    fn_80036468(2, kColorZero, kColor1, kColorPrev, kColor2);
    fn_800364E8(0, kATexture, kAZero, kAZero, kA1);
    fn_800364E8(1, kAZero, kATexture, kA0, kAPrev);
    SetKonstAlpha(2, kKonst0Alpha);
    fn_800364E8(2, kAZero, kAPrev, kAConst, kAZero);
    fn_7FD3C470(material->mShininess, false);
    fn_7FD3C594(material, 1);
    fn_800366EC(2, material->mColor);
    fn_7FD2A940(lbl_80095428, 3, 2, 2);
}

// A texture with highlights.
void MaterialKind5(const Material* material, const Shadow* shadow, s32) {
    if (shadow != nullptr) fn_7FD3CBEC(shadow, lbl_80095428, kColorLit, kToPrev);
    s32 stage, stage2, stage3, coord, coord2, map, map2;
    stage2 = (stage = lbl_80095428->mStage) + 1;
    stage3 = stage + 2;
    coord2 = (coord = lbl_80095428->mCoord) + 1;
    map2 = (map = lbl_80095428->mMap) + 1;
    LoadTexture(&material->mTextures[0], map);
    LOAD_FIXED(fn_7FD33C88(lbl_80096200), map2);
    fn_7FD3C470(material->mShininess, false);
    fn_800327D4(coord, kCoord2, kFromTexture, kAsItIs, false, kNotAfter);
    fn_800327D4(coord2, kCoord3, kFromNormal, 30, true, 64);
    fn_80036AEC(stage, coord, map, kLights0);
    fn_80036AEC(stage2, coord2, map2, kNoLight);
    fn_80036AEC(stage3, kNoCoord, kNoMap, kLights0);
    fn_80036468(stage, kColorZero, kColorTexture, shadow != nullptr ? kColorPrev : kColorLit, kColorZero);
    SetColorOp(stage, kTevAdd, kNoBias, kTimes1, true, kTo1);
    fn_80036468(stage2, kColorZero, kColorTexture, kColor0, kColorZero);
    SetColorOp(stage2, kTevAdd, kNoBias, kTimes1, true, kTo2);
    fn_80036468(stage3, kColorZero, kColor2, shadow != nullptr ? kColorPrev : kColorLit, kColor1);
    SetKonstAlpha(stage, kKonst0Alpha);
    fn_800364E8(stage, kAZero, kATexture, kAConst, kAZero);
    fn_800364E8(stage2, kAZero, kAZero, kAZero, kAPrev);
    fn_800364E8(stage3, kAZero, kAZero, kAZero, kAPrev);
    fn_7FD3C594(material, 1);
    fn_7FD2A940(lbl_80095428, 3, 2, 2);
}

// The same with the environment map.
void MaterialKind10(const Material* material, const Shadow*, s32) {
    bool picture = HasFlag(material, kMaterialX40000);
    s32 stage;
    s32 map = lbl_80095428->mMap;
    s32 map2 = map + 1;
    s32 map3 = map + 2;
    s32 coord = fn_7FD2A980(lbl_80095428, kCoord2, kFromTexture, kAsItIs, false, kNotAfter);
    s32 coord2 = fn_7FD2A980(lbl_80095428, kCoord3, kFromNormal, 30, true, 64);
    s32 coord3 = fn_7FD2A980(lbl_80095428, kCoord3, kFromNormal, 30, true, 67);
    fn_7FD2A940(lbl_80095428, 0, 0, 3);
    if (picture) {
        const u32 matrix = material->mFlags & kMaterialX100000 ? 33 : kAsItIs;
        fn_7FD30D98(lbl_80095428, 1, matrix, 0.0f);
        s32 stage = lbl_80095428->mStage;
        fn_7FD2A940(lbl_80095428, 1, 0, 0);
        fn_80036AEC(stage, coord, map, kNoLight);
        fn_80036468(stage, kColorZero, kColorTexture, kColorPrev, kColorZero);
        fn_800364E8(stage, kAZero, kAZero, kAZero, kAPrev);
    }
    stage = lbl_80095428->mStage;
    s32 stage2 = stage + 1;
    s32 stage3 = stage + 2;
    s32 stage4 = stage + 3;
    fn_7FD2A940(lbl_80095428, 4, 0, 0);
    LoadTexture(&material->mTextures[0], map);
    LOAD_FIXED(fn_7FD33C88(lbl_80096200), map2);
    LOAD_FIXED(fn_7FD33C58(lbl_80096200), map3);
    fn_7FD3C470(material->mShininess, false);
    fn_80036AEC(stage, coord3, map3, kLights0);
    fn_80036AEC(stage2, coord, map, kNoLight);
    fn_80036AEC(stage3, coord2, map2, kNoLight);
    fn_80036AEC(stage4, kNoCoord, kNoMap, kLights0);
    fn_80036468(stage, kColorLit, kColorTexture, kAlpha0, kColorZero);
    SetColorOp(stage, kTevAdd, kNoBias, kTimes1, true, kTo1);
    fn_80036468(stage2, kColorZero, picture ? kColorPrev : kColorTexture, kColor1, kColorZero);
    fn_80036468(stage3, kColorZero, kColorTexture, kColor0, kColorZero);
    SetColorOp(stage3, kTevAdd, kNoBias, kTimes1, true, kTo1);
    fn_80036468(stage4, kColorZero, kColor1, kColorLit, kColorPrev);
    fn_800364E8(stage, kAZero, kAZero, kAZero, kATexture);
    fn_800364E8(stage2, kAZero, kAZero, kAZero, kAPrev);
    fn_800364E8(stage3, kAZero, kAZero, kAZero, kAPrev);
    SetKonstAlpha(stage4, kKonst0Alpha);
    fn_800364E8(stage4, kAZero, kAPrev, kAConst, kAZero);
    fn_7FD3C594(material, 1);
}

// A texture whose alpha tells how strong the highlights are.
void MaterialKind6(const Material* material, const Shadow* shadow, s32) {
    LoadTexture(&material->mTextures[0], 0);
    LOAD_FIXED(fn_7FD33C88(lbl_80096200), 1);
    fn_800327D4(0, kCoord2, kFromTexture, kAsItIs, false, kNotAfter);
    fn_800327D4(1, kCoord3, kFromNormal, 30, true, 64);
    fn_7FD2A940(lbl_80095428, 0, 2, 2);
    if (shadow != nullptr) fn_7FD3CBEC(shadow, lbl_80095428, kColorLit, kToPrev);
    s32 stage = lbl_80095428->mStage;
    s32 stage2 = stage + 1;
    s32 stage3 = stage + 2;
    fn_7FD2A940(lbl_80095428, 3, 0, 0);
    fn_80036AEC(stage, 0, 0, kLights0);
    fn_80036AEC(stage2, 1, 1, kLights0);
    fn_80036AEC(stage3, 0, 0, kNoLight);
    fn_80036468(stage, kColorZero, shadow != nullptr ? kColorPrev : kColorLit, kColorTexture, kColorZero);
    SetColorOp(stage, kTevAdd, kNoBias, kTimes1, true, kTo1);
    fn_80036468(stage2, kColorZero, shadow != nullptr ? kColorPrev : kColorLit, kColor0, kColorZero);
    fn_80036468(stage3, kColorZero, kColorPrev, kAlpha1, kColor1);
    SetKonstAlpha(stage, kKonstQuarter);
    SetSwap(stage, 0, 1);
    fn_800364E8(stage, kATexture, kAZero, kAZero, kAConst);
    SetAlphaOp(stage, kTevAdd, kSubHalf, kTimes4, true, kToPrev);
    fn_800364E8(stage2, kAZero, kATexture, kAPrev, kAZero);
    SetAlphaOp(stage2, kTevAdd, kNoBias, kTimes1, true, kTo1);
    SetKonstAlpha(stage3, kKonst0Alpha);
    fn_800364E8(stage3, kAZero, kATexture, kAConst, kAZero);
    fn_7FD3C470(material->mShininess, false);
    fn_7FD3C594(material, 1);
}

// The same with the environment map.
void MaterialKind11(const Material* material, const Shadow*, s32) {
    LoadTexture(&material->mTextures[0], 0);
    LOAD_FIXED(fn_7FD33C88(lbl_80096200), 1);
    LOAD_FIXED(fn_7FD33C58(lbl_80096200), 2);
    fn_800327D4(0, kCoord2, kFromTexture, kAsItIs, false, kNotAfter);
    fn_800327D4(1, kCoord3, kFromNormal, 30, true, 64);
    fn_800327D4(2, kCoord3, kFromNormal, 30, true, 67);
    fn_80036AEC(0, 2, 2, kLights0);
    fn_80036AEC(1, 0, 0, kNoLight);
    fn_80036AEC(2, 1, 1, kLights0);
    fn_80036AEC(3, 0, 0, kNoLight);
    fn_80036468(0, kColorLit, kColorTexture, kAlpha0, kColorZero);
    fn_80036468(1, kColorZero, kColorTexture, kColorPrev, kColorZero);
    fn_80036468(2, kColorZero, kColorLit, kColor0, kColorZero);
    SetColorOp(2, kTevAdd, kNoBias, kTimes1, true, kTo1);
    fn_80036468(3, kColorZero, kColor1, kAlpha1, kColorPrev);
    fn_800364E8(0, kAZero, kAZero, kAZero, kAZero);
    SetKonstAlpha(1, kKonstQuarter);
    SetSwap(1, 0, 1);
    fn_800364E8(1, kATexture, kAZero, kAZero, kAConst);
    SetAlphaOp(1, kTevAdd, kSubHalf, kTimes4, true, kToPrev);
    fn_800364E8(2, kAZero, kATexture, kAPrev, kAZero);
    SetAlphaOp(2, kTevAdd, kNoBias, kTimes1, true, kTo1);
    SetKonstAlpha(3, kKonst0Alpha);
    fn_800364E8(3, kAZero, kATexture, kAConst, kAZero);
    fn_7FD2A940(lbl_80095428, 4, 3, 3);
    fn_7FD3C470(material->mShininess, false);
    fn_7FD3C594(material, 1);
}

// A texture that shines by itself where its alpha says so, with highlights.
void MaterialKind7(const Material* material, const Shadow*, s32) {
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
    SetAlphaOp(0, kTevAdd, kNoBias, kTimes1, true, kTo1);
    fn_800364E8(1, kAZero, kAZero, kAZero, kAZero);
    fn_800364E8(2, kAZero, kATexture, kA1, kAZero);
    SetAlphaOp(2, kTevAdd, kNoBias, kTimes1, true, kTo1);
    SetKonstAlpha(3, kKonst0Alpha);
    fn_800364E8(3, kAZero, kAZero, kAZero, kAConst);
    fn_7FD3C470(material->mShininess, false);
    fn_7FD3C594(material, 1);
    fn_7FD2A940(lbl_80095428, 4, 2, 3);
}

// What a kind becomes with a highlight, and without some of what it has, by the bits of fn_7FD34F94's detail.
const s32 kKindShiny[kNumMaterialKinds] = {0,  1,  2,  3,  9,  10, 11, 12, 13, 9,  10, 11, 12, 13, 14, 15, 20,
                                           21, 22, 23, 20, 21, 22, 23, 24, 25, 26, 27, 28, 29, 30, 31, 32, 33};
const s32 kKindDetail0[kNumMaterialKinds] = {0,  1,  2,  3,  4,  5,  5,  7,  7,  9,  10, 10, 12, 12, 14, 15, 16,
                                             16, 18, 18, 20, 20, 22, 22, 24, 25, 26, 27, 28, 29, 30, 31, 32, 33};
const s32 kKindDetail2[kNumMaterialKinds] = {0, 1, 2, 3,  4,  5,  6,  7, 8, 9, 10, 11, 12, 13, 2,  3,  5,
                                             6, 7, 8, 10, 11, 12, 13, 2, 3, 2, 6,  28, 29, 30, 31, 32, 33};
const s32 kKindDetail3[kNumMaterialKinds] = {0,  1,  2,  3,  1,  2,  2,  3,  3,  1,  2,  2,  3,  3,  14, 15, 14,
                                             14, 15, 15, 14, 14, 15, 15, 24, 25, 26, 26, 28, 29, 30, 31, 32, 33};
const s32 kKindDetail4[kNumMaterialKinds] = {0,  1,  2,  3,  4,  5,  6,  7,  8,  9,  10, 11, 12, 13, 14, 15, 16,
                                             17, 18, 19, 20, 21, 22, 23, 24, 25, 2,  6,  28, 29, 30, 31, 32, 33};
const s32 kKindDetail5[kNumMaterialKinds] = {0,  1,  2,  2,  4,  5,  6,  5,  6,  9,  10, 11, 10, 11, 14, 14, 16,
                                             17, 16, 17, 20, 21, 20, 21, 24, 24, 26, 27, 28, 29, 30, 31, 32, 33};

const MaterialSetup kMaterialSetups[kNumMaterialKinds] = {
    nullptr,        MaterialKind1,  MaterialKind2,  MaterialKind3,  MaterialKind4,  MaterialKind5,  MaterialKind6,
    MaterialKind7,  MaterialKind8,  MaterialKind9,  MaterialKind10, MaterialKind11, MaterialKind12, MaterialKind13,
    MaterialKind14, MaterialKind15, MaterialKind16, MaterialKind17, MaterialKind18, MaterialKind19, MaterialKind20,
    MaterialKind21, MaterialKind22, MaterialKind23, MaterialKind24, MaterialKind25, MaterialKind26, MaterialKind27,
    MaterialKind28, MaterialKind29, MaterialKind30, MaterialKind31, MaterialKind32, MaterialKind33};
