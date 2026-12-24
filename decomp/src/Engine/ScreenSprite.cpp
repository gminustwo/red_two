#include "Engine/ScreenSprite.hpp"

#include "Engine/Renderer.hpp"
#include "Engine/TextureCache.hpp"
#include "System/Heap.hpp"
#include "System/Memory.hpp"

ScreenSprites* lbl_800961F8;

void fn_7FD33140() {
    ScreenSprites* sprites = static_cast<ScreenSprites*>(HeapAlloc(sizeof(ScreenSprites), 0));
    MemClear(sprites, sizeof(ScreenSprites));
    fn_8002FF74(&sprites->mProjection, 0.0f, 480.0f, 0.0f, 640.0f, 0.0f, 1000.0f);
    lbl_800961F8 = sprites;
}

ScreenSprite* fn_7FD331A0(ScreenSprite* sprite) {
    ScreenSprites* sprites = lbl_800961F8;
    MemClear(sprite, sizeof(ScreenSprite));
    sprite->mStretch = 1.0f;
    sprite->mAlpha = 1.0f;
    sprite->mScale = 1.0f;
    sprite->mShown = true;
    sprite->mColor.r = 255;
    sprite->mColor.g = 255;
    sprite->mColor.b = 255;
    sprite->mColor.a = 255;
    if (static_cast<s32>(sprites->mCount) < ScreenSprites::kMaxSprites) sprites->mSprites[sprites->mCount++] = sprite;
    return sprite;
}

ScreenSprite* fn_7FD3322C(ScreenSprite* sprite, s16 free) {
    if (sprite != nullptr) {
        ScreenSprites* sprites = lbl_800961F8;
        fn_7FD40994(sprite->mTexture);
        u32 i;
        for (i = 0; i < sprites->mCount; i++) {
            if (sprites->mSprites[i] == sprite) {
                sprites->mSprites[i] = i == sprites->mCount - 1 ? nullptr : sprites->mSprites[sprites->mCount - 1];
                break;
            }
        }
        if (i != sprites->mCount) sprites->mCount--;
        if (free > 0) MemDelete(sprite);
    }
    return sprite;
}

void fn_7FD332FC(ScreenSprite* sprite, GXTexObj* texture) {
    sprite->mTexture = texture;
    sprite->mWidth = fn_80035080(texture);
    sprite->mHeight = fn_80035090(texture);
}

void fn_7FD33388(ScreenSprite* sprite, f32 x, f32 y) {
    sprite->mX = x;
    sprite->mY = y;
}

void fn_7FD33394(ScreenSprite* sprite, u8 shown) { sprite->mShown = shown; }

void fn_7FD3339C(ScreenSprite* sprite, u8 r, u8 g, u8 b, u8 a) {
    sprite->mColor.r = r;
    sprite->mColor.g = g;
    sprite->mColor.b = b;
    sprite->mColor.a = a;
}

void fn_7FD333B0(ScreenSprite* sprite, f32 scale) { sprite->mScale = scale; }

void fn_7FD333B8(ScreenSprite* sprite, f32 stretch) { sprite->mStretch = stretch; }

static inline bool HasPicture(const ScreenSprite* sprite) { return sprite->mShown && sprite->mTexture != nullptr; }
static inline bool IsSeen(const ScreenSprite* sprite) {
    return HasPicture(sprite) && sprite->mAlpha > 0.0f;
}

void fn_7FD333C0(f32) {
    bool ready;
    u32 i;
    const ScreenSprite* sprite;
    ScreenSprites* sprites = lbl_800961F8;
    if (static_cast<s32>(sprites->mCount) == 0) return;
    ready = false;
    for (i = 0; i < sprites->mCount; i++) {
        sprite = sprites->mSprites[i];
        if (IsSeen(sprite)) {
            if (!ready) {
                fn_7FD3375C();
                ready = true;
            }
            fn_7FD3348C(sprite);
        }
    }
}

void fn_7FD3348C(const ScreenSprite* sprite) {
    if (static_cast<u8>(255.0f * sprite->mShadowAlpha * sprite->mAlpha) != 0)
        fn_7FD33504(sprite, true, sprite->mShadowX, sprite->mShadowY);
    fn_7FD33504(sprite, false, 0.0f, 0.0f);
}

void fn_7FD33504(const ScreenSprite* sprite, bool shadow, f32 moveX, f32 moveY) {
    f32 width;
    f32 height;
    GXColor color;
    if (shadow) {
        color.r = color.g = color.b = 0;
        color.a = static_cast<u8>(sprite->mShadowAlpha * sprite->mColor.a);
    } else {
        color = sprite->mColor;
    }
    color.a = static_cast<u8>(color.a * sprite->mAlpha);
    fn_800366EC(1, color);
    fn_80035284(sprite->mTexture, 0);

    // In sixteenths of a pixel, with half a pixel more on each side.
    width = sprite->mStretch * (sprite->mWidth * sprite->mScale);
    height = sprite->mHeight * sprite->mScale;
    s32 across = static_cast<s32>(16.0f * width);
    s32 down = static_cast<s32>(16.0f * height);
    s32 left;
    s32 right;
    s32 top;
    s32 bottom;
    left = static_cast<s32>(16.0f * (sprite->mX + moveX) - (across + 16) / 2);
    top = static_cast<s32>(16.0f * (sprite->mY + moveY) - (down + 16) / 2);
    right = left + (across + 16);
    bottom = top + (down + 16);
    fn_80037BB4(0);
    fn_80033130(0x80, 0, 4);
    GXPosition3s16(left, top, -500);
    GXTexCoord2u16(0, 0);
    GXPosition3s16(right, top, -500);
    GXTexCoord2u16(0x400, 0);
    GXPosition3s16(right, bottom, -500);
    GXTexCoord2u16(0x400, 0x400);
    GXPosition3s16(left, bottom, -500);
    GXTexCoord2u16(0, 0x400);
}

void fn_7FD3375C() {
    fn_7FD33BDC(lbl_80096200);
    fn_800322F4();
    fn_80031E54(9, 1);
    fn_80031E54(13, 1);
    fn_80032340(0, 9, 1, 3, 4);
    fn_80032340(0, 13, 1, 2, 10);
    fn_8003785C(60);
    fn_8003761C(&lbl_800961F8->mProjection, 1);
    fn_80037A9C(0.0f, 0.0f, 640.0f, 480.0f, 0.0f, 1.0f);
    fn_80037AC0(0, 0, 640, 480);

    // The picture's color and alpha times the sprite's.
    fn_80032AA4(1);
    fn_800327D4(0, 1, 4, 60, false, 125);
    fn_8003477C(0);
    fn_80036C8C(1);
    fn_80036AEC(0, 0, 0, 255);
    fn_80036468(0, 15, 8, 2, 15);
    fn_8003656C(0, 0, 0, 0, true, 0);
    fn_800364E8(0, 7, 4, 1, 7);
    fn_8003662C(0, 0, 0, 0, true, 0);
    fn_80036F74(1, 4, 5, 5);
    fn_800370F8(false, 7, false);
    fn_80037170(true);
    fn_800333A4(0);
    fn_80036A18(7, 0, 0, 7, 0);
}
