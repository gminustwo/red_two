#pragma once

#include "Engine/Material.hpp"
#include "Engine/TextureCache.hpp"
#include "Sdk/GX.hpp"

// Settings of a color stage that fn_7FD34C3C puts back later, so they are written down. Engine/Material.cpp defines what they
// are written to and includes this after it.
static inline void SetSwap(s32 stage, s32 rasters, s32 textures) {
    fn_80036920(stage, rasters, textures);
    gTevSwapSet[stage] = 1;
}
static inline void SetKonstAlpha(s32 stage, s32 alpha) {
    fn_800368B4(stage, alpha);
    gTevAlphaConstSet[stage] = 1;
}
static inline void SetColorOp(s32 stage, s32 op, s32 bias, s32 scale, u8 clamp, s32 out) {
    fn_8003656C(stage, op, bias, scale, clamp, out);
    gTevColorOpSet[stage] = 1;
}
static inline void SetAlphaOp(s32 stage, s32 op, s32 bias, s32 scale, u8 clamp, s32 out) {
    fn_8003662C(stage, op, bias, scale, clamp, out);
    gTevAlphaOpSet[stage] = 1;
}

static inline void LoadTexture(const MaterialTexture* texture, s32 map) {
    fn_80035284(const_cast<GXTexObj*>(&texture->mTexture), map);
    if (texture->mFormat == Material::kPaletteFormat) fn_80035320(const_cast<GXTlutObj*>(&texture->mPalette), 0);
}

// One that stays in the chip's memory. The game's compiler works the region out before the first argument.
#ifdef __MWERKS__
#define LOAD_FIXED(TEXTURE, MAP) fn_800350DC(TEXTURE, fn_7FD408E4(TEXTURE), MAP)
#else
#define LOAD_FIXED(TEXTURE, MAP)                                \
    do {                                                        \
        GXTexRegion* const region = fn_7FD408E4(TEXTURE);       \
        fn_800350DC(TEXTURE, region, MAP);                      \
    } while (0)
#endif
