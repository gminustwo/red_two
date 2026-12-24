#pragma once

#include "Engine/Glide.hpp"
#include "Engine/Vec.hpp"
#include "Game/Picture.hpp"
#include "Game/Text.hpp"
#include "types.h"

// The picture that stands while files are read. The first time it is the screen with the licenses.

struct Loading {
    enum { kNumBoxes = 8 };

    Glide mFade;                    // 0 to 255
    f32 mWait;                      // +0x20: seconds until the fade starts
    f32 mFadeSpeed;                 // +0x24
    bool mLicensesWanted;           // +0x28: until they are loaded
    bool mLicenses;                 // +0x29: they are shown
    bool mLicensesDone;             // +0x2A
    Font* mFonts[2];                // +0x2C
    TextBox* mBoxes[kNumBoxes];     // +0x34
    Picture mDolby;                 // +0x54
    f32 mAlpha;                     // +0xB0: of the licenses, 0 to 1
    f32 mTimeLeft;                  // +0xB4: seconds they stay
    f32 mMusicWait;                 // +0xB8: seconds until MusicStop, 0 for none
};
CHECK_OFFSETOF(Loading, mFonts, 0x2C);
CHECK_OFFSETOF(Loading, mAlpha, 0xB0);
CHECK_SIZEOF(Loading, 0xBC);

extern Loading gLoading;

u32 fn_7FC02EAC(s32 forever);
void LoadingWait();                 // for the files asked for
void LoadingWaitFor(volatile s32* left);     // until callbacks have counted this down to 0
void LoadingRun();
void LicensesStart();
void LicensesDraw();
void LicensesLoad();
void LicensesFree();
void LoadingPictureDraw();
void LoadingFrameBegin(bool unused);
void LoadingFrameDraw(bool unused);
void LoadingFrameEnd(bool dontShow);
