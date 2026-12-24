#include "Game/HudSprite.hpp"

#include "Engine/Camera.hpp"
#include "Engine/Math.hpp"
#include "Game/Game.hpp"
#include "Game/HudSpriteInit.hpp"
#include "Game/ObjectRegistry.hpp"
#include "Sdk/GX.hpp"

// The pictures of the sights and of the display. They are drawn flat, on a screen that goes from -1 to 1 both ways.

f32 fn_7FC690A0(bool up, f32 now, f32 time, f32 dt, f32 most) {
    if (up) {
        if (now < most) {
            now += dt / time;
            if (now > most) now = most;
        } else if (now > most) {
            now -= dt / time;
            if (now < most) now = most;
        }
    } else {
        if (now > 0.0f) now -= dt / time;
        if (now < 0.0f) now = 0.0f;
    }
    return now;
}

void fn_7FC6910C(HudSprite* sprite, void* image, bool blend, u32 wrap) { HudSpriteInit(sprite, image, blend, wrap); }

void fn_7FC69254(HudSprite* sprite) { HudSpriteDrop(sprite); }

void fn_7FC6929C(HudSprite* sprite) {
    fn_7FD33BDC(lbl_80096200);
    fn_80036468(0, 15, 2, 8, 15);
    fn_8003656C(0, 0, 0, 0, 1, 0);
    fn_800364E8(0, 7, 1, 4, 7);
    fn_8003662C(0, 0, 0, 0, 1, 0);
    fn_80036AEC(0, 0, 0, 255);
    fn_800327D4(0, 1, 4, 0x3C, 0, 0x7D);
    fn_80036A18(7, 0, 0, 7, 0);
    if (sprite->mFlags & HudSprite::kOpaque)
        fn_80036F74(0, 1, 0, 0);
    else
        fn_80036F74(1, 4, 5, 0);
    fn_800370F8(0, 7, 0);
    fn_80037170(1);
    fn_800333A4(0);
    fn_8003477C(0);
    fn_80036C8C(1);
    fn_80032AA4(1);
    fn_800322F4();
    fn_80031E54(9, 1);
    fn_80031E54(13, 1);
    fn_80032340(0, 9, 0, 4, 0);
    fn_80032340(0, 13, 1, 0, 0);
    fn_80035284(&sprite->mTexture, 0);
}

void fn_7FC69444() { HudScreenStart(); }

void fn_7FC69494(HudSprite* sprite, u8 r, u8 g, u8 b, u8 a) { sprite->SetColor(r, g, b, a); }

void fn_7FC694A8(HudSprite* sprite, bool centered, f32 x, f32 y, f32 width, f32 height) {
    fn_800366EC(1, sprite->mColor);
    const f32 w = width * (f32(sprite->mImage->mWidth) / f32(gGame.mWidth >> 1));
    const f32 h = height * (f32(sprite->mImage->mHeight) / f32(gGame.mHeight >> 1));
    if (centered) {
        x -= 0.5f * w;
        y -= 0.5f * h;
    }
    const f32 right = x + w;
    const f32 top = y + h;
    fn_80037BB4(0);
    fn_80033130(0x80, 0, 4);
    GXPosition2f32(x, y);
    GXTexCoord2u8(0, 0);
    GXPosition2f32(right, y);
    GXTexCoord2u8(1, 0);
    GXPosition2f32(right, top);
    GXTexCoord2u8(1, 1);
    GXPosition2f32(x, top);
    GXTexCoord2u8(0, 1);
}

void fn_7FC69634(HudSprite* sprite, bool inPixels, f32 x, f32 y, f32 width, f32 height, f32 radians) {
    f32 cosine;
    const f32 sine = fn_7FC8E518(&cosine, radians);
    f32 w;
    f32 h;
    if (inPixels) {
        w = 0.5f * width * (f32(sprite->mImage->mWidth) / f32(gGame.mWidth >> 1));
        h = 0.5f * height * (f32(sprite->mImage->mHeight) / f32(gGame.mHeight >> 1));
    } else {
        w = 0.5f * width;
        h = 0.5f * height;
    }
    fn_800366EC(1, sprite->mColor);
    fn_80037BB4(0);
    fn_80033130(0x80, 0, 4);
    const f32 aspect = 0.75f * gObjectCamera->mAspect;
    GXPosition2f32(x + -1.0f * (cosine * w) - -1.0f * (sine * h), y + aspect * (-1.0f * (sine * w) + -1.0f * (cosine * h)));
    GXTexCoord2u8(0, 0);
    GXPosition2f32(x + (cosine * w) - -1.0f * (sine * h), y + aspect * ((sine * w) + -1.0f * (cosine * h)));
    GXTexCoord2u8(1, 0);
    GXPosition2f32(x + (cosine * w) - (sine * h), y + aspect * ((sine * w) + (cosine * h)));
    GXTexCoord2u8(1, 1);
    GXPosition2f32(x + -1.0f * (cosine * w) - (sine * h), y + aspect * (-1.0f * (sine * w) + (cosine * h)));
    GXTexCoord2u8(0, 1);
}
