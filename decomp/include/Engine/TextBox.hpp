#pragma once

#include "Engine/Font.hpp"
#include "Engine/Vec.hpp"
#include "Sdk/GX.hpp"
#include "types.h"

// (0x7FD3DFA8 to 0x7FD4002F) Pieces of text on the screen, 640 by 480 units large.

// Characters below 32 that mean something else.
enum TextCode {
    kTextColor = 1,                 // 1 to 4: what follows has this one of the box's four colors
    kTextNewLine = 10,
    kTextSkip = 13,
    kTextIcon = 16                  // 16 to 27: a button's picture
};

// A character that has its place.
struct TextGlyph {
    enum { kIcon = 0x8000 };

    s16 mX;                         // in sixteenths
    s16 mY;
    u16 mGlyph;                     // of the font, or kIcon + the icon
    u8 mColor;
};
CHECK_SIZEOF(TextGlyph, 8);

struct TextBox {
    TextBox();

    u8 mLayer;
    u8 mShown;
    Font* mFont;                    // +0x04
    s32 mAlign;                     // +0x08: 0 left, 2 center, 3 right
    u8 mWraps;                      // +0x0C
    f32 mWrapWidth;                 // +0x10: a line that is longer ends at the next space
    f32 mX;                         // +0x14
    f32 mY;
    GXColor mColors[4];             // +0x1C
    f32 mAlpha;                     // +0x2C
    f32 mLetterSpace;               // +0x30
    f32 mLineSpace;
    f32 mScale;                     // +0x38
    f32 mStretch;                   // +0x3C: wider, but not higher
    f32 mShadowX;                   // +0x40
    f32 mShadowY;
    f32 mShadowAlpha;               // +0x48
    TextGlyph* mGlyphs;             // +0x4C
    s32 mGlyphsRoom;                // +0x50: these four are numbers of characters
    s32 mNumGlyphs;
    u16* mText;                     // +0x58
    s32 mTextRoom;
    s32 mLength;                    // +0x60: with the 0 at the end
    u8 x64_[4];
    Mtx34* mMatrix;                 // +0x68: may be null
};
CHECK_OFFSETOF(TextBox, mColors, 0x1C);
CHECK_OFFSETOF(TextBox, mGlyphs, 0x4C);
CHECK_SIZEOF(TextBox, 0x6C);

// Something about a box that changes by and by.
struct TextFade {
    enum Kind { kColor, kScale, kText };
    enum { kLoops = 1 };

    s32 mKind;
    u32 mFlags;
    TextBox* mBox;                  // +0x08: null for a free one
    f32 mRate;                      // +0x0C
    f32 mTime;                      // +0x10: 0 to 1
    GXColor mTo;                    // +0x14: the color halfway; at both ends it is mFrom
    GXColor mFrom;
    s32 mColor;                     // +0x1C: which of the box's
    f32 mScaleRange;                // +0x20: nothing makes such a fade
    f32 mScaleFrom;
    TextBox* mOther;                // +0x28: the box with the new text
    u32 mId;                        // +0x2C
};
CHECK_SIZEOF(TextFade, 0x30);

struct TextBoxes {
    enum { kMax = 160, kNumFades = 64 };

    s32 mCount;
    TextBox* mItems[kMax];
    TextFade mFades[kNumFades];     // +0x284
    Mtx44 mProjection;              // +0xE84
    GXTexObj* mTexture;             // +0xEC4: the last font's
    u32 mNextId;
};
CHECK_OFFSETOF(TextBoxes, mFades, 0x284);
CHECK_OFFSETOF(TextBoxes, mProjection, 0xE84);
CHECK_SIZEOF(TextBoxes, 0xECC);
extern TextBoxes* lbl_80096220;

void fn_7FD3DFA8();                                             // makes the list
void fn_7FD3E010(u16* to, const char* from);                    // widens a text
TextBox* fn_7FD3E1F8(TextBox* box, s16 how);                    // the destructor; how > 0: frees it as well
void fn_7FD3E304(TextBox* box, const TextBox* from, bool text); // makes it look the same; text: with the text, too
void fn_7FD3E418(TextBox* box, const char* text);
void fn_7FD3E454(TextBox* box, const u16* text);
void fn_7FD3E534(TextBox* box);                                 // finds the characters' places
void fn_7FD3E990(TextBox* box, Mtx34* matrix);
void fn_7FD3E998(TextBox* box, f32 letterSpace, f32 lineSpace);
void fn_7FD3E9A4(TextBox* box, f32 x, f32 y);
void fn_7FD3E9B0(TextBox* box, u8 layer);
void fn_7FD3E9B8(TextBox* box, s32 shown);
void fn_7FD3E9C0(TextBox* box, s32 align);                      // 0 left, 2 center, 3 right
void fn_7FD3E9C8(TextBox* box, s32 wraps, f32 width);
void fn_7FD3E9D4(TextBox* box, bool on, f32 x, f32 y, f32 alpha);       // its shadow
void fn_7FD3E9F8(TextBox* box, f32 alpha);
void fn_7FD3EA00(TextBox* box, s32 which, u8 r, u8 g, u8 b, u8 a);
void fn_7FD3EA1C(TextBox* box, f32 scale);
void fn_7FD3EA24(TextBox* box, f32 stretch);
void fn_7FD3EA2C(TextBox* box, Font* font);
void fn_7FD3EA34(TextBox* box, f32 x, f32 y);                   // moves it by so much
u8 fn_7FD3EA50(const TextBox* box);
void fn_7FD3EA58(const TextBox* box, f32* x, f32* y);           // where it is, with its matrix
void fn_7FD3EAE8(const TextBox* box, s32 which, u8* r, u8* g, u8* b, u8* a);
s32 fn_7FD3EB14(const TextBox* box);
void fn_7FD3EB1C(TextBox* box, f32* left, f32* right, f32* top, f32* bottom);   // how large it is; any may be null

// Fades have numbers, so that nobody keeps a pointer to one that ended. rate: 1 / its seconds.
TextFade* fn_7FD3EDAC(TextBox* box, u32 flags);                 // a new one, null if there are too many
void fn_7FD3EE14(TextBox* box, TextFade* fade, f32 delta);
u32 fn_7FD3F0C0(TextBox* box, s32 which, const GXColor* from, const GXColor* to, u32 flags, f32 rate);
u32 fn_7FD3F140(TextBox* box, const u16* text, f32 rate);       // changes to another text
void fn_7FD3F260(u32 fade, u8 finish);                          // ends one: see the next
void fn_7FD3F29C(TextFade* fade, u8 finish);                    // it does not loop any longer; without finish it ends at once
TextBox* fn_7FD3F2E4(u32 fade);                                 // the box with the new text
TextFade* fn_7FD3FA50(u32 fade);

void fn_7FD3F324(f32 delta, u8 firstLayer, u8 lastLayer);       // draws the boxes
void fn_7FD3F46C(TextBox* box);
void fn_7FD3F54C(TextBox* box, bool shadow, f32 x, f32 y);
u16* fn_7FD3FB5C(const char* text);                             // widened, until the next call; null if it is too long
void fn_7FD3FCA4();                                             // sets the graphics chip up
u16* fn_7FD3FE64(u16* to, const u16* format, ...);              // like sprintf, but knows only %d, %f and %s
