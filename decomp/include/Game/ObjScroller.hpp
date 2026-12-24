#pragma once

#include "Engine/Font.hpp"
#include "Game/Picture.hpp"
#include "Game/Text.hpp"
#include "Game/WObject.hpp"
#include "types.h"

// (0x7FD65DA4 to 0x7FD66C40) The opening of the first level, OBJscroller: "a long time ago", the logo that flies away, and the
// text that scrolls off into the distance.

struct ScrollerLetter {
    Vec3 mCorners[4];               // left top, right top, right bottom, left bottom
    s16 mPicture[4][2];             // +0x30: the same corners in the font's picture
};
CHECK_SIZEOF(ScrollerLetter, 0x40);

struct ObjScroller : WObject {
    enum {
        kDestroyNow = 8,            // of mFlags
        kFramesToClose = 4
    };

    bool mDone;                     // +0x0E0
    u32 mNumLetters;                // +0x0E4
    ScrollerLetter* mLetters;       // +0x0E8
    Font* mFont;                    // +0x0EC
    f32 mY;                         // +0x0F0: of the text
    f32 mZ;                         // +0x0F4: of the logo
    f32 mTime;                      // +0x0F8
    f32 mEnd;                       // +0x0FC
    Picture mLogo;                  // +0x100
    GXTexObj* mLogoTexture;         // +0x15C
    Picture mLongTime;              // +0x160
    GXTexObj* mLongTimeTexture;     // +0x1BC
    s32 mClosing;                   // +0x1C0: frames until it is freed, once Destroy was called
    u8 mAlpha;                      // +0x1C4
};
CHECK_OFFSETOF(ObjScroller, mTime, 0xF8);
CHECK_OFFSETOF(ObjScroller, mLongTime, 0x160);
CHECK_SIZEOF(ObjScroller, 0x1C8);

bool ObjScrollerInit(ObjScroller* scroller);                        // true
void ObjScrollerDestroy(ObjScroller* scroller);                     // not at once, the graphics chip may still use it
ObjScroller* ObjScrollerDelete(ObjScroller* scroller, s16 how);
bool ObjScrollerIsDone(const ObjScroller* scroller);
void ObjScrollerUpdate(ObjScroller* scroller);
void ObjScrollerDraw(ObjScroller* scroller, s32 pass);
f32 ObjScrollerSetText(ObjScroller* scroller, const TextEntry* text);       // -> where the last line is
// Places one; -> how far the next one is from it.
f32 ScrollerLetterSet(const Font* font, ScrollerLetter* letter, u16 character, f32 x, f32 y, f32 scaleX, f32 scaleY);
void ScrollerLetterMove(ScrollerLetter* letter, f32 x);
void ScrollerSetUpDraw(GXTexObj* texture);
