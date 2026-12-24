#pragma once

#include "Sdk/GX.hpp"
#include "types.h"

// A picture in a file, as the game's converter wrote it.
struct ImageHeader {
    u16 mWidth;
    u16 mHeight;
    u16 mFormat;                    // +0x04: a number of the converter's own, see kImageFormats
    u16 mMipmaps;                   // +0x06: only the lowest bit is looked at
    u16 x08_;
    u16 mMaxLod;                    // +0x0A
    u8 x0c_[0x14];

    void* GetPixels() { return this + 1; }
};
CHECK_SIZEOF(ImageHeader, 0x20);

typedef GXColor HudColor;

// One of the pictures the sights are drawn with, always centered on its place.
struct HudSprite {
    enum {
        kOpaque = 1,                // not blended with what is behind it
        kKeepPixels = 2             // the image isn't freed with it
    };

    GXTexObj mTexture;
    HudColor mColor;                // +0x20
    u32 mFlags;                     // +0x24
    ImageHeader* mImage;            // +0x28

    void SetColor(u8 r, u8 g, u8 b, u8 a) {
        mColor.r = r;
        mColor.g = g;
        mColor.b = b;
        mColor.a = a;
    }
};
CHECK_SIZEOF(HudSprite, 0x2C);

void fn_7FC6910C(HudSprite* sprite, void* image, bool blend, u32 wrap); // sets it up
void fn_7FC69254(HudSprite* sprite);                                    // frees it
void fn_7FC6929C(HudSprite* sprite);                                    // before the next ones
void fn_7FC69444();                                                     // the flat screen, once before all of them
void fn_7FC69494(HudSprite* sprite, u8 r, u8 g, u8 b, u8 a);            // SetColor
void fn_7FC694A8(HudSprite* sprite, bool centered, f32 x, f32 y, f32 width, f32 height);     // not turned
// Its sizes are in pixels of the image, the place goes from -1 to 1.
void fn_7FC69634(HudSprite* sprite, bool inPixels, f32 x, f32 y, f32 width, f32 height, f32 radians);
f32 fn_7FC690A0(bool up, f32 now, f32 time, f32 dt, f32 most);          // moves it to 'most' or to 0
