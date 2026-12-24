#pragma once

#include "Engine/TextBox.hpp"
#include "types.h"

// (0x7FD86C78 to 0x7FD878C3, one source file) The craft of a mission as turning wire frames on the briefing room's
// screen, with a text below them. New ones fade in while the ones before them fade out.

struct BriefingCraftIcon {
    u8 mModel;                      // 0 to 11
    bool mUsable;                   // green, the others are red
    f32 mSize;                      // +0x04: these two flicker, each on its way to a target
    f32 mSizeTarget;
    f32 mDepth;                     // +0x0C
    f32 mDepthTarget;
    f32 mSizeTime;                  // +0x14: seconds for a change of 1
    f32 mDepthTime;
    f32 mAngleX;                    // +0x1C: degrees
    f32 mAngleY;
};
CHECK_SIZEOF(BriefingCraftIcon, 0x24);

#ifdef __MWERKS__
struct BriefingCraftBase {          // a guess: the constructor looks as if there were one
    BriefingCraftBase() {}
    ~BriefingCraftBase() {}
};
struct BriefingCraft : BriefingCraftBase {
#else
struct BriefingCraft {
#endif
    enum { kMostIcons = 12, kTextSize = 0x200 };

    BriefingCraft(u32 usable, u32 offered);     // a bit for each craft

    BriefingCraft* mNext;
    BriefingCraft* mPrev;
    u8 mCount;                      // +0x08
    BriefingCraftIcon mIcons[kMostIcons];       // +0x0C
    u16 mText[kTextSize];           // +0x1BC
    TextBox mBox;                   // +0x5BC
    u8 mDone;                       // +0x628: it fades out and deletes itself
    f32 mAlpha;                     // +0x62C
};
CHECK_OFFSETOF(BriefingCraft, mBox, 0x5BC);
CHECK_SIZEOF(BriefingCraft, 0x630);

void BriefingCraftLoad();                 // makes the wire frames
void BriefingCraftUnload();                 // and deletes them
void BriefingCraftIconDraw(BriefingCraftIcon* icon, f32 x, f32 y, f32 alpha);
BriefingCraft* BriefingCraftDelete(BriefingCraft* craft, s16 how);
void BriefingCraftDraw(BriefingCraft* craft);
void BriefingCraftUpdateAll();                 // updates all of them and their texts
void BriefingCraftDrawAll();                 // draws all of them
void BriefingCraftDeleteAll();                 // deletes all of them
