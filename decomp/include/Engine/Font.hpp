#pragma once

#include "Sdk/GX.hpp"
#include "types.h"

// Fonts (7FD2BD10 to 7FD2C31F makes and searches them): one picture with all characters, and icons for buttons.

struct Glyph {
    s16 mLeft;                      // in the picture; the distance to mRight is its width on the screen, too
    s16 mTop;
    s16 mRight;
    s16 mBottom;
    s8 mRise;                       // +0x08: from the line up to its top
    s8 mBefore;                     // +0x09: free room at its left, may be negative
    u8 mWidth;                      // +0x0A
    s8 mAfter;                      // +0x0B
    u16 mCode;                      // +0x0C
    s16 mPairs;                     // +0x0E: the first of its pairs, -1 for none
};
CHECK_SIZEOF(Glyph, 0x10);

// Two characters that are closer together, or further apart, than others.
struct GlyphPair {
    u16 mFirst;
    u16 mSecond;
    s32 mDistance;
};

struct FontInfo {
    u32 mLineHeight;
    u16 mNumGlyphs;                 // +0x04
    u16 mNumPairs;
    u8 x08_[0x34];
    GlyphPair* mPairs;              // +0x3C
    Glyph mGlyphs[1];               // +0x40: mNumGlyphs of them
};
CHECK_OFFSETOF(FontInfo, mPairs, 0x3C);

// A button's picture between the letters.
struct FontIcon {
    GXTexObj* mTexture;
    s16 mY;                         // +0x04
    f32 mScale;                     // +0x08
    u16 mWidth;                     // +0x0C
    u16 mHeight;
    s16 mBefore;                    // +0x10
    s16 mAfter;
    u8 mShadow;                     // +0x14: whether it has one like the letters
};
CHECK_SIZEOF(FontIcon, 0x18);

struct Font {
    enum { kNumIcons = 12 };

    char mName[0x40];
    FontInfo* mInfo;                // +0x40
    GXTexObj* mTexture;
    u16* mPages[256];               // +0x48: for the upper byte of a character's code, then the glyph for the lower one
    u16 mWidth;                     // +0x448: of the picture
    u16 mHeight;
    s32 mAspect;                    // +0x44C: how many times wider it is than high
    FontIcon mIcons[kNumIcons];     // +0x450
    u8 mForeign;                    // +0x570: somebody else owns the info and the picture's pixels
    GXTexObj mOwnTexture;           // +0x574
};
CHECK_OFFSETOF(Font, mAspect, 0x44C);
CHECK_OFFSETOF(Font, mOwnTexture, 0x574);
CHECK_SIZEOF(Font, 0x594);

void fn_7FD2BCD0();                                             // makes the list of all fonts
// The file "fonts/<name>/info" and the picture "fonts/<name>/map", or both from memory. Null when there is such a font already.
Font* fn_7FD2BD10(const char* name, void* info, void* map);
void fn_7FD2C040(Font* font);                                   // frees it
void fn_7FD2C108(Font* font, u16 character, s32 count);         // moves so much of the room behind a character before it
const Glyph* FontFind(const Font* font, u16 code);
bool FontHas(const Font* font, u16 code);
// The icon for the code `character`, 0x10 and up.
void fn_7FD2C284(Font* font, s32 character, GXTexObj* texture, s16 before, s16 after, s16 y, u8 shadow, f32 scale);
void FontCorners(const Font* font, u16 code, s16 (*corners)[2]);        // four: its corners in the picture
const Glyph* fn_7FD2C194(const Font* font, u16 glyph);
u16 fn_7FD2C1A8(const Font* font, u16 code);                    // the character's glyph, 0 if the font lacks it
s32 fn_7FD2C218(const Font* font, const Glyph* glyph, u16 next);        // the pair's distance, 0 for most
const FontIcon* fn_7FD2C30C(const Font* font, s32 icon);
