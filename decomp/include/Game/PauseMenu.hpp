#pragma once

#include "Engine/ModelPackage.hpp"
#include "Game/Picture.hpp"
#include "Game/Text.hpp"
#include "Sdk/GX.hpp"
#include "types.h"

// The pause menu. The picture darkens and is copied (fn_7FCDA380); then the menu runs in place of the mission, over that
// copy, with the mission's objectives, its own package and fonts, and a movie's sound. The memory for that is lent by the
// craft's texture buffers, whose contents wait in ARAM.

// The texts, an index into gPauseTexts. Two that stand in one place are the two states of a setting.
enum PauseItem {
    kPauseObjectives,
    kPausePaused,
    kPauseContinue,
    kPauseAbort,
    kPauseAbortTraining,
    kPauseGameSettings,
    kPauseSoundSettings,
    kPauseCockpitOn,
    kPauseCockpitOff,
    kPauseEnemyCameraOn,
    kPauseEnemyCameraOff,
    kPauseAutoRollOn,
    kPauseAutoRollOff,
    kPauseAutoLevelOn,
    kPauseAutoLevelOff,
    kPauseCrosshairOn,
    kPauseCrosshairOff,
    kPauseRumbleOn,
    kPauseRumbleOff,
    kPauseGameBack,
    kPauseMusic,
    kPauseEffects,
    kPauseSpeech,
    kPauseMono,
    kPauseStereo,
    kPauseSoundBack,
    kPauseAbortTitle,
    kPauseAbortTrainingTitle,
    kPauseSure,
    kPauseYes,
    kPauseNo,
    kNumPauseItems                  // also ends a page
};

struct PauseText {
    f32 mX;
    f32 mY;
    f32 mScale;                     // +0x08: nobody reads it
    s32 mAlign;                     // +0x0C: nor this
    const GXColor* mColor;          // +0x10
    const char* mName;              // +0x14: behind "PauseMenu/"
    TextBox* mBox;                  // +0x18: null while it doesn't show
};
CHECK_SIZEOF(PauseText, 0x1C);

// A line of a page.
struct PauseRow {
    bool mCanChoose;
    u8 mLast;                       // +0x01: the last one used in mItems
    s32 mItems[3];                  // +0x04: PauseItems, one for each state; the first is kNumPauseItems at the page's end
};
CHECK_SIZEOF(PauseRow, 0x10);

struct PauseMenu {
    enum { kNumObjectives = 5 };

    bool mOpen;
    bool mStarting;                 // +0x001: the picture darkens
    bool mCopied;                   // +0x002: and is copied: the menu can open
    bool mOver;                     // +0x003: the menu has faded out
    bool mEnding;                   // +0x004: the picture gets bright again
    f32 mDark;                      // +0x008: 0 to 1
    const PauseRow* mPage;          // +0x00C: null for none
    s32 mRow;                       // +0x010: the chosen one
    s32 mItem;                      // +0x014: and its first item
    u32 mBlink;                     // +0x018: what makes its text blink
    f32 mBar;                       // +0x01C: a volume's bar appears from 0 to 1, disappears from -1 to 0
    char mLevel[16];                // +0x020: "l00", which mission's objectives these are
    TextBox* mObjectives[kNumObjectives];   // +0x030
    f32 mHeights[kNumObjectives];   // +0x044: in pixels, these two
    f32 mTops[kNumObjectives];      // +0x058
    u8 x06c_[4];
    f32 mObjectivesX;               // +0x070
    f32 mObjectivesY;
    Picture mCheck;                 // +0x078: before an objective that is reached
    Picture mBullet;                // +0x0D4: before the others
    u8 mReached;                    // +0x130: a bit for each objective, these two
    u8 mHidden;                     // +0x131
    ModelHandle mSymbol;            // +0x134: the Rebels' symbol, which turns in front of the picture
    f32 mShown;                     // +0x138: 0 to 1 while the menu fades in, -1 to 0 while it fades out
    f32 mAlpha;                     // +0x13C
    void* mPixels;                  // +0x140: the copied picture
    GXTexObj mPicture;              // +0x144
    f32 mAngle;                     // +0x164: these two are only counted
    s32 mCount;                     // +0x168
    void* mPackage;                 // +0x16C: "pauseMenu"
    Font* mBigFont;                 // +0x170
    Font* mSmallFont;               // +0x174
    bool mEffectsChanged;           // +0x178: the stick moves that volume; a sound plays when it stops
    bool mSpeechChanged;            // +0x179
    u32 mOldMode;                   // +0x17C: of the renderer
};
CHECK_OFFSETOF(PauseMenu, mBlink, 0x18);
CHECK_OFFSETOF(PauseMenu, mCheck, 0x78);
CHECK_OFFSETOF(PauseMenu, mReached, 0x130);
CHECK_OFFSETOF(PauseMenu, mPicture, 0x144);
CHECK_OFFSETOF(PauseMenu, mOldMode, 0x17C);
CHECK_SIZEOF(PauseMenu, 0x180);

extern PauseMenu gPauseMenu;
extern PauseText gPauseTexts[kNumPauseItems];

s32 PauseState(s32 row);                                    // which of its items a line shows now
bool PauseChange(s32 row, s32 way);                         // the next state of a setting; false if it has none
void PauseMove(s32 way);                                    // up (-1) or down (1), or only shows the states (0)
void PauseShowPage(const PauseRow* page, s32 item);         // null: no page
void fn_7FCD9284();                                         // clears it, before a level
bool fn_7FCD93D0();                                         // every frame of a mission: whether the menu runs
void PauseStart();                                          // begins to darken the picture
bool fn_7FCD9888(f32 dt);                                   // every frame of the menu; always false
void fn_7FCDA190();                                         // draws the menu
void fn_7FCDA380();                                         // at the end of a mission's frame: darkens and copies it
void fn_7FCDA51C(s32 number, s32 state);                    // an objective: 0 hidden, 1 shown, 2 reached
void PauseDrawBar();
void PauseDrawPicture();
void PauseOpen();
void PauseClose();

// The objectives, the buttons and the borrowed memory
void fn_7FCDB0E0(const char* level);                        // makes the texts of the objectives
void fn_7FCDB45C();                                         // the same for the mission
void fn_7FCDB598();                                         // draws the marks before them
bool fn_7FCDB818(f32 dt);                                   // these four: once, then again and again while held: down
bool fn_7FCDB910(f32 dt);                                   // up
bool fn_7FCDBA08(f32 dt);                                   // A
f32 fn_7FCDBA2C(f32 dt);                                    // left; how fast, 0 for not
f32 fn_7FCDBBDC(f32 dt);                                    // right
void fn_7FCDBFC4();                                         // borrows the memory
void* fn_7FCDC170(u32 size);                                // some of it, null if there isn't enough
void fn_7FCDC248(void* memory);                             // gives it back
void fn_7FCDC2F8();                                         // the end of all that
