#pragma once

#include "Engine/Vec.hpp"
#include "Sdk/GX.hpp"
#include "types.h"

// Plain text over the picture, for the makers of the game: lines that scroll up and labels at places of the world. The
// functions that add text are gone from the game, so nothing ever shows; it is still set up and drawn every frame.

struct DebugLabel {
    enum {
        kCentered = 1,
        kInView = 2,                // the place is one as the camera sees it, not of the world
        kInWorld = 0x8000           // it has a place; x and y are lines and columns otherwise unused, a guess
    };

    s16 mX, mY;
    u16 mFlags;                     // +0x04
    u16 mLength;                    // +0x06
    Vec3 mPos;                      // +0x08
    const char* mText;              // +0x14
};
CHECK_SIZEOF(DebugLabel, 0x18);

struct DebugLine {
    f32 mTime;                      // seconds it has been there, -1 for none
    u16 mLength;                    // +0x04
    char mText[0xA2];               // +0x06
};
CHECK_SIZEOF(DebugLine, 0xA8);

struct DebugText {
    enum { kNumLabels = 128, kNumLines = 100, kFontSize = 0x20A0 };

    DebugLabel mLabels[kNumLabels];
    DebugLine mLines[kNumLines];    // +0x0C00: a ring
    char mChars[0x8000];            // +0x4DA0: the texts of the labels, a guess
    s32 mUsed;                      // +0xCDA0: of those, a guess
    s16 mLeft, mTop;                // +0xCDA4: the margins
    s16 mX, mY;                     // +0xCDA8: where the next text goes, a guess
    s32 mCount;                     // +0xCDAC: labels in this frame
    s32 mCharWidth, mCharHeight;    // +0xCDB0: on the screen
    s32 mCellWidth, mCellHeight;    // +0xCDB8: in the font's picture, 16 by 8 of them
    f32 mScale;                     // +0xCDC0
    f32 mAspect;                    // +0xCDC4
    s32 mWidth, mHeight;            // +0xCDC8: of the screen
    GXTexObj mTexture;              // +0xCDD0
    u8* mFont;                      // +0xCDF0
    u8 mOpaque;                     // +0xCDF4: draws without blending
    f32 mFarScale, mNearScale;      // +0xCDF8: of labels in the world
    f32 mNear, mFar;                // +0xCE00: their distances
    f32 mFarthest;                  // +0xCE08: labels behind it are left out
    s32 mNewest;                    // +0xCE0C: behind the newest line
};
CHECK_OFFSETOF(DebugText, mUsed, 0xCDA0);
CHECK_OFFSETOF(DebugText, mTexture, 0xCDD0);
CHECK_SIZEOF(DebugText, 0xCE10);

void fn_7FD48000();                                         // the state of the graphics chip for text
void DebugTextPrint(const char* text, s32 length, f32 x, f32 y, f32 scale);        // length 0: up to its end
f32 _camProject(Vec3* out, const Vec3* pos, bool inView);   // a place on the screen, from -1 to 1; the result: its depth
void DebugTextInit(s32 width, s32 height);
void DebugTextSetOpaque(u8 on);
void DebugTextSetDistances(f32 nearScale, f32 farScale, f32 near, f32 far, f32 farthest);
s32 DebugPrint(const char* format, ...);                    // nothing in this version of the game, returns 0
void DebugTextDraw();
