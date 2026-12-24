#pragma once

#include "Engine/Vec.hpp"
#include "Sdk/GX.hpp"
#include "types.h"

// Pictures drawn over the finished frame, on a screen of 640 by 480, each with a shadow if it has one.
struct ScreenSprite {
    u8 mShown;
    f32 mX;                     // +0x04: the center
    f32 mY;
    GXColor mColor;             // +0x0C
    f32 mAlpha;                 // +0x10: times the color's
    f32 mScale;
    f32 mStretch;               // +0x18: times the width
    f32 mShadowX;               // +0x1C: from the sprite
    f32 mShadowY;
    f32 mShadowAlpha;           // +0x24: 0 for none
    GXTexObj* mTexture;
    f32 mWidth;                 // +0x2C
    f32 mHeight;
};
CHECK_OFFSETOF(ScreenSprite, mTexture, 0x28);
CHECK_SIZEOF(ScreenSprite, 0x34);

struct ScreenSprites {
    enum { kMaxSprites = 32 };

    u32 mCount;
    ScreenSprite* mSprites[kMaxSprites];
    Mtx44 mProjection;          // +0x84
};
CHECK_OFFSETOF(ScreenSprites, mProjection, 0x84);
CHECK_SIZEOF(ScreenSprites, 0xC4);
extern ScreenSprites* lbl_800961F8;

void fn_7FD33140();                                             // makes the list, once
ScreenSprite* fn_7FD331A0(ScreenSprite* sprite);                // constructor
ScreenSprite* fn_7FD3322C(ScreenSprite* sprite, s16 free);      // destructor
void fn_7FD332FC(ScreenSprite* sprite, GXTexObj* texture);
void fn_7FD33388(ScreenSprite* sprite, f32 x, f32 y);
void fn_7FD33394(ScreenSprite* sprite, u8 shown);
void fn_7FD3339C(ScreenSprite* sprite, u8 r, u8 g, u8 b, u8 a);
void fn_7FD333B0(ScreenSprite* sprite, f32 scale);
void fn_7FD333B8(ScreenSprite* sprite, f32 stretch);
void fn_7FD333C0(f32 delta);                                    // draws them all; the time is not used
void fn_7FD3348C(const ScreenSprite* sprite);                   // one, with its shadow
void fn_7FD33504(const ScreenSprite* sprite, bool shadow, f32 moveX, f32 moveY);
void fn_7FD3375C();                                             // sets the graphics chip up for them
