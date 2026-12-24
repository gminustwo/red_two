#include "Engine/MovingTexture.hpp"

#include "Engine/Math.hpp"
#include "Engine/TextureCache.hpp"
#include "System/Heap.hpp"
#include "System/Memory.hpp"

void fn_7FD40030() {
    MovingTextures* all = static_cast<MovingTextures*>(HeapAlloc(sizeof(MovingTextures), 0));
    MemClear(all, sizeof(MovingTextures));
    lbl_80096228 = all;
}

MovingTexture::MovingTexture() {
    MovingTextures* all = lbl_80096228;
    MemClear(this, sizeof(MovingTexture));
    fn_7FD40424(this, 5, 1, 0.0f, 0.0f, 0.0f, 0, 0, 0);
    if (s32(all->mCount) < MovingTextures::kMax) all->mItems[all->mCount++] = this;
}

MovingTexture* fn_7FD400F8(MovingTexture* texture, s16 how) {
    if (texture) {
        MovingTextures* all = lbl_80096228;
        u32 i;
        for (i = 0; i < all->mCount; i++) {
            if (all->mItems[i] == texture) {
                all->mItems[i] = i == all->mCount - 1 ? nullptr : all->mItems[all->mCount - 1];
                break;
            }
        }
        // A mistake of the game: it asks whether the list is full, not whether the texture was in it.
        if (i != MovingTextures::kMax) all->mCount--;
        if (texture->mFrames) HeapFree(texture->mFrames);
        fn_7FD40994(texture);
        if (how > 0) MemDelete(texture);
    }
    return texture;
}

void fn_7FD401D0(MovingTexture* texture, u8* pixels) {
    u32 i, total, size;
    total = 0;
    size = texture->mWidth * texture->mHeight;
    switch (texture->mFormat) {
        case 0:
        case 14: size >>= 1; break;
        case 3:
        case 4:
        case 5: size <<= 1; break;
        case 6: size <<= 2; break;
    }
    for (i = 0; i <= texture->mMaxLevel; i++) total += size / (1 << (i * 2));
    for (i = 0; f32(i) < texture->mNumFrames; i++) {
        texture->mFrames[i] = pixels;
        pixels += total;
    }
}

void fn_7FD4039C(MovingTexture* texture, u16 width, u16 height, s32 format, s32 wrapS, s32 wrapT, u8 maxLevel, u32 frames) {
    texture->mWidth = width;
    texture->mHeight = height;
    texture->mFormat = format;
    texture->mWrapS = wrapS;
    texture->mWrapT = wrapT;
    texture->mMaxLevel = maxLevel;
    texture->mNumFrames = frames;
    if (texture->mFrames) HeapFree(texture->mFrames);
    texture->mFrames = static_cast<void**>(HeapAlloc(frames * sizeof(void*), 0));
}

void fn_7FD40424(MovingTexture* texture, s32 minFilter, s32 magFilter, f32 minLod, f32 maxLod, f32 bias, u8 clampBias,
                 u8 edgeLod, s32 anisotropy) {
    texture->mMinFilter = minFilter;
    texture->mMagFilter = magFilter;
    texture->mMinLod = minLod;
    texture->mMaxLod = maxLod;
    texture->mBias = bias;
    texture->mClampBias = clampBias;
    texture->mEdgeLod = edgeLod;
    texture->mAnisotropy = anisotropy;
}

void fn_7FD40448(MovingTexture* texture, u8 r4, f32 rate) {
    texture->mFrameSize = fn_80034A10(texture->mWidth, texture->mHeight, texture->mFormat, texture->mMaxLevel, texture->mMaxLevel);
    texture->x34_ = r4;
    texture->mRate = rate;
    texture->mTime = 0.0f;
}

GXTexObj* fn_7FD404B4(GXTexObj* texture) { return texture; }

static inline void Advance(MovingTexture* texture, f32 delta) {
    texture->mTime += delta * texture->mRate;
    const s32 frame = fn_7FC8F94C(fn_7FC8E90C(texture->mTime, texture->mNumFrames));
    fn_7FD40A08(texture, texture->mFrames[frame], texture->mWidth, texture->mHeight, texture->mFormat, texture->mWrapS,
                texture->mWrapT, texture->mMaxLod > 0.0f);
    fn_80034ED0(texture, texture->mMinFilter, texture->mMagFilter, texture->mMinLod, texture->mMaxLod - 1.0f, texture->mBias,
                texture->mClampBias, texture->mEdgeLod, texture->mAnisotropy);
}

void fn_7FD404B8(f32 delta) {
    MovingTextures* all = lbl_80096228;
    for (u32 i = 0; i < all->mCount; i++) Advance(all->mItems[i], delta);
}
