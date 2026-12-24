#pragma once

#include "Sdk/GX.hpp"
#include "types.h"

// A picture on the screen, loaded by its name. Its functions (7FCC9840 to 7FCCA824) come first in the HUD's file.

struct PictureFile {
    enum { kHeadSize = 0x20 };

    u16 mWidth;
    u16 mHeight;
    u16 mFormat;                    // +0x04: only the low byte
    u16 mMipmap;                    // +0x06: bit 0
    u16 x08_;                       // 1 in one made empty
    u16 mMaxLod;                    // +0x0A
    u32 x0c_;
    u16 x10_;
    u8 x12_[0xE];
    u16 mColors[1];                 // +0x20: the palette, or the pixels of one without
};
CHECK_OFFSETOF(PictureFile, mColors, 0x20);

// Where a part of the display is on the screen; a width or height of 0 is the screen's width.
struct HudArea {
    f32 mX, mY;
    f32 mWidth, mHeight;
};

struct Picture {
    enum {
        kPalette = 1,
        kGlow = 2,                  // added to what is behind it
        kFlag4 = 4,                 // the last argument of fn_7FCC9A64
        kAlphaPicture = 8,          // mAlphaTexture is used
        kLent = 0x10                // mFile isn't freed with it
    };

    GXTexObj mTexture;
    GXTexObj mAlphaTexture;         // +0x20
    GXTlutObj mPalette;             // +0x40
    PictureFile* mFile;             // +0x4C
    PictureFile* mAlphaFile;        // +0x50
    u8 mRed;                        // +0x54
    u8 mGreen;
    u8 mBlue;
    u8 mAlpha;
    u32 mFlags;                     // +0x58
};
CHECK_OFFSETOF(Picture, mFile, 0x4C);
CHECK_SIZEOF(Picture, 0x5C);

// Sets up a texture from the file; for one with a palette pixels points at that, and the pixels come behind it.
void fn_7FCC9840(GXTexObj* texture, GXTlutObj* palette, const PictureFile* file, const void* pixels, bool r7);
void fn_7FCC9A64(Picture* picture, const char* name, bool r5);              // loads it
void fn_7FCC9BA8(Picture* picture, void* file, bool r5);                    // sets it up with a file that is loaded
void fn_7FCC9BE8(Picture* picture, u16 width, u16 height, s32 format, u16 r7, bool r8);     // makes an empty one
u32 fn_7FCC9D5C(u16 width, u16 height, u16 format);                         // the bytes one takes; nothing calls it
void fn_7FCC9E20(Picture* picture);                                         // frees it
void fn_7FCC9EA8(Picture* picture);                                         // before it is drawn
// Draws a rectangle on the cockpit's panel instead of the screen.
void fn_7FCCA130(Picture* picture, f32 left, f32 right, f32 top, f32 bottom, f32 s0, f32 s1, f32 t0, f32 t1);
// Draws one of the characters in it; they are in columns and rows.
void fn_7FCCA348(Picture* picture, f32 x, f32 y, s32 number, s32 columns, s32 rows, f32 scale, s32 align);
void fn_7FCCA630(Picture* picture, f32 x, f32 y, f32 scale, s32 align);     // draws all of it
