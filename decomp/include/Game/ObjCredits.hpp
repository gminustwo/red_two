#pragma once

#include "Engine/ScreenSprite.hpp"
#include "Engine/TextBox.hpp"
#include "Game/Picture.hpp"
#include "Game/WObject.hpp"
#include "types.h"

// (0x7FD66C40 to 0x7FD67C88) The credits, OBJcredits. The text says how it is to be shown, with # and a letter:
//   #l #c #r    left, centered, right
//   #s:N        starts a line, in size N
//   #p:N        leaves N times 12 units free
//   #g:N        N columns begin here; #e:N the Nth one of them starts
//   ##:N        the end of a page that is shown for N seconds
//   #m:1        what follows until ~ rolls up the screen: a tab goes to the second column, # starts a headline
//   #q          the last page: it stays
struct ObjCredits : WObject {
    enum State { kShowing, kEnding };
    enum PageState { kNextPage, kPageComes, kPageStays, kPageGoes, kRolling };
    enum { kNumBoxes = 18, kNumLines = 16, kNumShortLines = 14 };

    s32 mState;                     // +0x0E0
    s32 mPageState;                 // +0x0E4
    bool mLast;                     // +0x0E8: the last page is there, it stays until all fades out
    bool mDone;                     // +0x0E9
    f32 mScroll;                    // +0x0EC
    f32 mSpeed;                     // +0x0F0
    const u8* mNext;                // +0x0F4: what to show next
    const u8* mText;                // +0x0F8
    f32 mWait;                      // +0x0FC: seconds until the page goes
    f32 mFade;                      // +0x100: 0 to 1
    Font* mFont;                    // +0x104
    u32 mShown;                     // +0x108: a bit for each line on the page
    TextBox* mBoxes[kNumBoxes];     // +0x10C: when it rolls, the first two are the columns and the others headlines
    u16* mLines[kNumLines];         // +0x154: the text of those boxes, the two columns' longer than the others
    f32 mCircle;                    // +0x194: 1 to 0
    GXTexObj* mCircleTexture;       // +0x198
    Picture mCirclePicture;         // +0x19C
    ScreenSprite* mCircleSprite;    // +0x1F8: it gets smaller at the beginning
};
CHECK_OFFSETOF(ObjCredits, mNext, 0xF4);
CHECK_OFFSETOF(ObjCredits, mBoxes, 0x10C);
CHECK_OFFSETOF(ObjCredits, mCirclePicture, 0x19C);
CHECK_SIZEOF(ObjCredits, 0x1FC);

bool ObjCreditsInit(ObjCredits* credits);                           // true
void ObjCreditsDestroy(ObjCredits* credits);
ObjCredits* ObjCreditsDelete(ObjCredits* credits, s16 how);
void ObjCreditsDraw(ObjCredits* credits, s32 pass);
bool ObjCreditsIsDone(const ObjCredits* credits);
void ObjCreditsUpdate(ObjCredits* credits);
void ObjCreditsUpdatePage(ObjCredits* credits, f32 alpha, f32 delta);
bool ObjCreditsMakePage(ObjCredits* credits);                       // false: from here on it rolls
bool ObjCreditsRoll(ObjCredits* credits, f32 delta);                // true at its end
