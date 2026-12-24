#include "Game/PauseMenu.hpp"

#include "Engine/DrawFifo.hpp"
#include "Engine/Font.hpp"
#include "Engine/ScreenFade.hpp"
#include "Engine/TextBox.hpp"
#include "Engine/Camera.hpp"
#include "Engine/Math.hpp"
#include "Engine/MoviePlayer.hpp"
#include "Engine/Placement.hpp"
#include "Engine/Renderer.hpp"
#include "Engine/Vec.hpp"
#include "Engine/Video.hpp"
#include "Game/CameraView.hpp"
#include "Game/Controls.hpp"
#include "Game/Craft.hpp"
#include "Game/CraftParts.hpp"
#include "Game/Game.hpp"
#include "Game/Hud.hpp"
#include "Game/Music.hpp"
#include "Game/Overlay.hpp"
#include "Game/Packages.hpp"
#include "Game/Picture.hpp"
#include "Game/Progress.hpp"
#include "Game/SoundGroups.hpp"
#include "Sdk/GX.hpp"
#include "Sdk/Printf.hpp"
#include "System/Heap.hpp"
#include "System/Memory.hpp"
#include "System/Random.hpp"
#include "System/Str.hpp"

#ifndef __MWERKS__              // operator new is MemNew, which may return null
void* operator new(unsigned long size) { return MemNew(size); }
#endif

extern u32 lbl_80096118;                                    // the lights of the menus, a guess


// The text boxes

// Sound; most are guesses

GXColor kPauseTitleColor = {0xFF, 0xFF, 0xFF, 0xFF};
GXColor kPauseTextColor = {0xEB, 0xD7, 0x7D, 0xFF};
GXColor kPauseBlinkTo = {0xE0, 0x20, 0x20, 0xFF};
GXColor kPauseBlinkFrom = {0xFF, 0xC8, 0xC8, 0xFF};
GXColor kPauseReachedColor = {0x46, 0xE1, 0x46, 0xFF};
GXColor kPauseMarkShadow = {0x00, 0x00, 0x00, 0xFF};
GXColor kPauseBarColor = {0xF3, 0x67, 0x29, 0xFF};
GXColor kPauseBarBack = {0x5A, 0x5A, 0x5A, 0xFF};
GXColor kPauseBarShadow = {0x00, 0x00, 0x00, 0x80};
GXColor kPauseLightColor = {0xFF, 0xFF, 0xFF, 0x00};
GXColor kPauseAmbient = {0x87, 0x81, 0x78, 0x00};
f32 kPauseBarWidth = 175.0f;
f32 kPauseBarHeight = 14.0f;
f32 kPauseBarAbove = 14.0f;
f32 kPauseDarkness = 0.5f;
f32 kObjectiveScale = 0.8f;
f32 kObjectiveLines = -4.0f;
f32 kObjectiveGap = 3.0f;
f32 gObjectivesTextX = 80.0f;
f32 kObjectiveWidth = 250.0f;
f32 kObjectiveLeast = 20.0f;
f32 kObjectiveMarkGap = 10.0f;
f32 kObjectiveMarkScale = 1.2f;

PauseMenu gPauseMenu;

PauseText gPauseTexts[kNumPauseItems] = {
    {320.0f, 100.0f, 0.65f, 2, &kPauseTextColor, "Main/Objectives", nullptr},
    {320.0f, 268.0f, 0.7f, 2, &kPauseTitleColor, "Main/Paused", nullptr},
    {320.0f, 320.0f, 0.6f, 2, &kPauseTextColor, "Main/Continue", nullptr},
    {320.0f, 345.0f, 0.6f, 2, &kPauseTextColor, "Main/Abort", nullptr},
    {320.0f, 345.0f, 0.6f, 2, &kPauseTextColor, "Main/AbortTraining", nullptr},
    {320.0f, 370.0f, 0.6f, 2, &kPauseTextColor, "Main/gSettings", nullptr},
    {320.0f, 395.0f, 0.6f, 2, &kPauseTextColor, "Main/sSettings", nullptr},
    {320.0f, 294.0f, 0.55f, 2, &kPauseTextColor, "Game/ckpOn", nullptr},
    {320.0f, 294.0f, 0.55f, 2, &kPauseTextColor, "Game/ckpOff", nullptr},
    {320.0f, 316.0f, 0.55f, 2, &kPauseTextColor, "Game/enCamOn", nullptr},
    {320.0f, 316.0f, 0.55f, 2, &kPauseTextColor, "Game/enCamOff", nullptr},
    {320.0f, 338.0f, 0.55f, 2, &kPauseTextColor, "Game/aRollOn", nullptr},
    {320.0f, 338.0f, 0.55f, 2, &kPauseTextColor, "Game/aRollOff", nullptr},
    {320.0f, 360.0f, 0.55f, 2, &kPauseTextColor, "Game/aLevelOn", nullptr},
    {320.0f, 360.0f, 0.55f, 2, &kPauseTextColor, "Game/aLevelOff", nullptr},
    {320.0f, 382.0f, 0.55f, 2, &kPauseTextColor, "Game/crossOn", nullptr},
    {320.0f, 382.0f, 0.55f, 2, &kPauseTextColor, "Game/crossOff", nullptr},
    {320.0f, 404.0f, 0.55f, 2, &kPauseTextColor, "Game/rumbleOn", nullptr},
    {320.0f, 404.0f, 0.55f, 2, &kPauseTextColor, "Game/rumbleOff", nullptr},
    {320.0f, 432.0f, 0.55f, 2, &kPauseTextColor, "Game/Back", nullptr},
    {320.0f, 313.0f, 0.55f, 2, &kPauseTextColor, "Sound/musVolume", nullptr},
    {320.0f, 335.0f, 0.55f, 2, &kPauseTextColor, "Sound/sfxVolume", nullptr},
    {320.0f, 357.0f, 0.55f, 2, &kPauseTextColor, "Sound/speechVolume", nullptr},
    {320.0f, 379.0f, 0.55f, 2, &kPauseTextColor, "Sound/Mono", nullptr},
    {320.0f, 379.0f, 0.55f, 2, &kPauseTextColor, "Sound/Stereo", nullptr},
    {320.0f, 422.0f, 0.55f, 2, &kPauseTextColor, "Sound/Back", nullptr},
    {320.0f, 308.0f, 0.65f, 2, &kPauseTitleColor, "Abort/Abort", nullptr},
    {320.0f, 308.0f, 0.65f, 2, &kPauseTitleColor, "Abort/AbortTraining", nullptr},
    {320.0f, 348.0f, 0.65f, 2, &kPauseTextColor, "Abort/Sure", nullptr},
    {252.0f, 388.0f, 0.65f, 2, &kPauseTextColor, "Abort/yes", nullptr},
    {380.0f, 388.0f, 0.65f, 2, &kPauseTextColor, "Abort/no", nullptr},
};

PauseRow gPauseMainPage[] = {
    {false, 0, {kPausePaused}},
    {true, 0, {kPauseContinue}},
    {true, 1, {kPauseAbort, kPauseAbortTraining}},
    {true, 0, {kPauseGameSettings}},
    {true, 0, {kPauseSoundSettings}},
    {false, 0, {kNumPauseItems}},
};
PauseRow gPauseGamePage[] = {
    {false, 0, {kPausePaused}},
    {true, 1, {kPauseCockpitOn, kPauseCockpitOff}},
    {true, 1, {kPauseEnemyCameraOn, kPauseEnemyCameraOff}},
    {true, 1, {kPauseAutoRollOn, kPauseAutoRollOff}},
    {true, 1, {kPauseAutoLevelOn, kPauseAutoLevelOff}},
    {true, 1, {kPauseCrosshairOn, kPauseCrosshairOff}},
    {true, 1, {kPauseRumbleOn, kPauseRumbleOff}},
    {true, 0, {kPauseGameBack}},
    {false, 0, {kNumPauseItems}},
};
PauseRow gPauseSoundPage[] = {
    {false, 0, {kPausePaused}},
    {true, 0, {kPauseMusic}},
    {true, 0, {kPauseEffects}},
    {true, 0, {kPauseSpeech}},
    {true, 1, {kPauseMono, kPauseStereo}},
    {true, 0, {kPauseSoundBack}},
    {false, 0, {kNumPauseItems}},
};
PauseRow gPauseAbortPage[] = {
    {false, 0, {kPausePaused}},
    {false, 1, {kPauseAbortTitle, kPauseAbortTrainingTitle}},
    {false, 0, {kPauseSure}},
    {true, 0, {kPauseYes}},
    {true, 0, {kPauseNo}},
    {false, 0, {kNumPauseItems}},
};

char kPauseTexts[] = "PauseMenu/";

// Bits of Progress::mOptions
enum {
    kOptionCockpit = 0x01,
    kOptionEnemyCamera = 0x02,
    kOptionAutoRoll = 0x04,
    kOptionAutoLevel = 0x08,
    kOptionCrosshair = 0x10,
    kOptionRumble = 0x20
};

static inline void SetColor(TextBox* box, const GXColor* color) {
    fn_7FD3EA00(box, 0, color->r, color->g, color->b, color->a);
}

static inline void ShowText(s32 item) {
    if (gPauseTexts[item].mBox) return;
    char name[256];
    StrCopy(name, kPauseTexts);
    StrAppend(name, gPauseTexts[item].mName);
    TextBox* box = TextMakeAlignedBox(TextGetByName(name), 2, gPauseTexts[item].mX, gPauseTexts[item].mY);
    gPauseTexts[item].mBox = box;
    SetColor(box, gPauseTexts[item].mColor);
    fn_7FD3E9D4(box, true, 3.0f, 2.0f, 0.5f);
}

static inline void DropBox(TextBox** box) {
    if (*box) {
        fn_7FD3E1F8(*box, true);
        *box = nullptr;
    }
}

static inline s32 StateOf(s32 item) {
    switch (item) {
    case kPauseRumbleOn:
        if (gProgress.mOptions & kOptionRumble) return 0;
        return 1;
    case kPauseCockpitOn:
        if (gProgress.mOptions & kOptionCockpit) return 0;
        return 1;
    case kPauseEnemyCameraOn:
        if (gProgress.mOptions & kOptionEnemyCamera) return 0;
        return 1;
    case kPauseAutoRollOn:
        if (gProgress.mOptions & kOptionAutoRoll) return 0;
        return 1;
    case kPauseAutoLevelOn:
        if (gProgress.mOptions & kOptionAutoLevel) return 0;
        return 1;
    case kPauseCrosshairOn:
        if (gProgress.mOptions & kOptionCrosshair) return 0;
        return 1;
    case kPauseMono:
        switch (gProgress.mSound.mMode) {
        case 0:
            return 0;
        case 1:
            return 1;
        }
        break;
    case kPauseAbort:
        if (gGame.mMission == 0) return 1;
        return 0;
    case kPauseAbortTitle:
        if (gGame.mMission == 0) return 1;
        return 0;
    default:
        return 0;
    }
    return 0;
}

s32 PauseState(s32 row) { return StateOf(gPauseMenu.mPage[row].mItems[0]); }

bool PauseChange(s32 row, s32 way) {
    const s32 item = gPauseMenu.mPage[row].mItems[0];
    switch (item) {
    case kPauseRumbleOn:
        ProgressSetOption(&gProgress, !(gProgress.mOptions & kOptionRumble), kOptionRumble);
        return true;
    case kPauseCockpitOn:
        ProgressSetOption(&gProgress, !(gProgress.mOptions & kOptionCockpit), kOptionCockpit);
        return true;
    case kPauseEnemyCameraOn:
        ProgressSetOption(&gProgress, !(gProgress.mOptions & kOptionEnemyCamera), kOptionEnemyCamera);
        return true;
    case kPauseAutoRollOn:
        ProgressSetOption(&gProgress, !(gProgress.mOptions & kOptionAutoRoll), kOptionAutoRoll);
        return true;
    case kPauseAutoLevelOn:
        ProgressSetOption(&gProgress, !(gProgress.mOptions & kOptionAutoLevel), kOptionAutoLevel);
        return true;
    case kPauseCrosshairOn:
        ProgressSetOption(&gProgress, !(gProgress.mOptions & kOptionCrosshair), kOptionCrosshair);
        if (gProgress.mOptions & kOptionCrosshair)
            gCraftManager.mCraft->mHealth.x3c_();
        else
            gCraftManager.mCraft->mHealth.x40_();
        return true;
    case kPauseMono:
        switch (gProgress.mSound.mMode) {
        case 0:
            ProgressSetSoundMode(&gProgress, way < 0 ? 1 : 1);
            return true;
        default:
            ProgressSetSoundMode(&gProgress, way < 0 ? 0 : 0);
            return true;
        }
    }
    return false;
}

static inline void HideText(s32 item) { DropBox(&gPauseTexts[item].mBox); }

void PauseMove(s32 way) {
    if (gPauseMenu.mBlink) {
        fn_7FD3F260(gPauseMenu.mBlink, 0);
        gPauseMenu.mBlink = 0;
    }
    for (s32 row = 0; gPauseMenu.mPage[row].mItems[0] != kNumPauseItems; row++) {
        const s32 state = StateOf(gPauseMenu.mPage[row].mItems[0]);
        for (s32 i = 0; i <= gPauseMenu.mPage[row].mLast; i++) {
            if (i == state) {
                const s32 item = gPauseMenu.mPage[row].mItems[i];
                if (!gPauseTexts[item].mBox) ShowText(item);
            } else {
                const s32 item = gPauseMenu.mPage[row].mItems[i];
                if (gPauseTexts[item].mBox) HideText(item);
            }
        }
    }
    if (way == 0) {
        const PauseRow* row = gPauseMenu.mPage;
        s32 i = 0;
        while (row->mItems[0] != kNumPauseItems) {
            if (gPauseMenu.mItem == row->mItems[0]) break;
            row++;
            i++;
        }
        gPauseMenu.mRow = i;
    } else {
        s32 before = gPauseMenu.mRow;
        const s32 item = gPauseMenu.mItem;
        const PauseRow* row = gPauseMenu.mPage;
        s32 i = 0;
        for (; row->mItems[0] != kNumPauseItems; row++, i++) {
            if (row->mCanChoose && item != row->mItems[0]) before = i;
            if (item == row->mItems[0]) break;
        }
        if (way < 0) {
            gPauseMenu.mItem = gPauseMenu.mPage[before].mItems[0];
            PauseMove(0);
            return;
        }
        for (row = &gPauseMenu.mPage[i]; row->mItems[0] != kNumPauseItems; row++, i++) {
            if (item != row->mItems[0] && row->mCanChoose) {
                gPauseMenu.mItem = gPauseMenu.mPage[i].mItems[0];
                PauseMove(0);
                return;
            }
        }
    }
    for (s32 row = 0; gPauseMenu.mPage[row].mItems[0] != kNumPauseItems; row++) {
        if (gPauseMenu.mPage[row].mCanChoose) {
            const s32 item = gPauseMenu.mPage[row].mItems[StateOf(gPauseMenu.mPage[row].mItems[0])];
            if (gPauseTexts[item].mBox) SetColor(gPauseTexts[item].mBox, &kPauseTextColor);
        }
    }
    gPauseMenu.mBlink = fn_7FD3F0C0(gPauseTexts[gPauseMenu.mPage[gPauseMenu.mRow]
                                                    .mItems[StateOf(gPauseMenu.mPage[gPauseMenu.mRow].mItems[0])]]
                                        .mBox, 0, &kPauseBlinkFrom, &kPauseBlinkTo, true, 0.5f);
}

void PauseShowPage(const PauseRow* page, s32 item) {
    s32 row;
    if (gPauseMenu.mPage) {
        if (gPauseMenu.mBlink) fn_7FD3F260(gPauseMenu.mBlink, 0);
        for (row = 0; gPauseMenu.mPage[row].mItems[0] != kNumPauseItems; row++) {
            for (s32 i = 0; i <= gPauseMenu.mPage[row].mLast; i++) DropBox(&gPauseTexts[gPauseMenu.mPage[row].mItems[i]].mBox);
        }
        gPauseMenu.mBlink = 0;
        gPauseMenu.mPage = nullptr;
    }
    if (page) {
        gPauseMenu.mPage = page;
        gPauseMenu.mRow = 0;
        gPauseMenu.mItem = item;
        for (row = 0; gPauseMenu.mPage[row].mItems[0] != kNumPauseItems; row++) {
            const s32 shown = gPauseMenu.mPage[row].mItems[PauseState(row)];
            ShowText(shown);
        }
        PauseMove(0);
    }
    gPauseMenu.mBar = 0.0f;
}

void fn_7FCD9284() {
    gPauseMenu.mOpen = false;
    gPauseMenu.mStarting = false;
    gPauseMenu.mCopied = false;
    gPauseMenu.mOver = false;
    gPauseMenu.mEnding = false;
    int i;
    for (i = 0; i < kNumPauseItems; i++) gPauseTexts[i].mBox = nullptr;
    // The original clears 32, over what follows the five there are: that is all set before it is used.
    TextBox** const boxes = gPauseMenu.mObjectives;
    for (i = 0; i < 32; i++) boxes[i] = nullptr;
    gPauseMenu.mHidden = 0;
    gPauseMenu.mReached = 0;
}

static inline void SetHudAlpha(Hud* hud, f32 alpha) { hud->mAlpha = alpha; }

static inline bool StartPressed() {
    bool pressed = false;
    if (ControlsPressed(kPadStart) && !ControlsHeld(kPadZ)) pressed = true;
    return pressed;
}

bool fn_7FCD93D0() {
    if (StartPressed() && !gPauseMenu.mEnding && !VideoIsWide() && !gGame.x1ce_ && !gGame.x1cc_ && !gGame.x219_ && !gGame.x21a_ &&
        !gGame.mInScene) {
        if (!gPauseMenu.mOpen && !gPauseMenu.mStarting) {
            PauseStart();
        } else if (gPauseMenu.mOpen && !gPauseMenu.mOver && gPauseMenu.mShown == 1.0f) {
            gPauseMenu.mShown = -1.0f;
            fn_7FD30A38();
        }
    }
    if (gPauseMenu.mStarting && !gPauseMenu.mCopied) {
        if (gGame.mInScene || VideoIsWide()) {
            gPauseMenu.mStarting = false;
            return false;
        }
        if ((gPauseMenu.mDark += 4.0f * gGame.mDelta) > 1.0f) gPauseMenu.mDark = 1.0f;
        gGame.mDelta *= 1.0f - gPauseMenu.mDark;
        if (gGame.mDelta < 0.001f) gGame.mDelta = 0.001f;
        SetHudAlpha(&lbl_7FDF6310, 1.0f - FAbs(gPauseMenu.mDark));
        return false;
    }
    if (gPauseMenu.mStarting && gPauseMenu.mCopied) {
        VideoWait(false);
        VideoSetHalves();
        OverlaySetMode(Overlay::kPaused);
        PauseOpen();
        gPauseMenu.mOpen = true;
        gPauseMenu.mStarting = false;
        gPauseMenu.mCopied = false;
        gPauseMenu.mAngle = 0.0f;
        gPauseMenu.mCount = 180;
        gPauseMenu.mOldMode = fn_7FD2CF18(0);
        char movie[40];
        fn_80051498(movie, "Rogue2/clip%02d.movie", Random() % 18 + 1);
        fn_7FD308BC(movie, 13);
        return true;
    }
    if (gPauseMenu.mOpen && gPauseMenu.mOver && !gGame.mHalted && fn_7FD30AC0()) {
        VideoWait(false);
        VideoDropKept();
        PauseClose();
        fn_7FCDC248(gPauseMenu.mPixels);
        fn_7FCDC2F8();
        OverlaySetMode(Overlay::kPlay);
        gPauseMenu.mOpen = false;
        gPauseMenu.mStarting = false;
        gPauseMenu.mCopied = false;
        gPauseMenu.mOver = false;
        gPauseMenu.mEnding = true;
        gPauseMenu.mDark = 1.0f;
        gGame.mDelta = 0.001f;
        SetHudAlpha(&lbl_7FDF6310, 1.0f - FAbs(gPauseMenu.mDark));
        return false;
    }
    if (gPauseMenu.mEnding) {
        if (gGame.mInScene || VideoIsWide()) {
            gPauseMenu.mStarting = false;
            gPauseMenu.mEnding = false;
            return false;
        }
        if ((gPauseMenu.mDark -= 4.0f * gGame.mDelta) <= 0.0f) {
            gPauseMenu.mDark = 0.0f;
            gPauseMenu.mEnding = false;
            return false;
        }
        gGame.mDelta *= 1.0f - gPauseMenu.mDark;
        if (gGame.mDelta < 0.001f) gGame.mDelta = 0.001f;
        SetHudAlpha(&lbl_7FDF6310, 1.0f - FAbs(gPauseMenu.mDark));
        return false;
    }
    return gPauseMenu.mOpen;
}

void PauseStart() {
    gPauseMenu.mStarting = true;
    gPauseMenu.mDark = 0.0f;
    MusicPlayPause(0x78, 0x75, 0x67, 500);
    VolumePause(true, true);
    gPauseMenu.mEffectsChanged = false;
    gPauseMenu.mSpeechChanged = false;
}

enum {
    kSoundBar = 0x1E1,
    kSoundMove = 0x1E5
};

static inline void SetVec(Vec3* v, f32 x, f32 y, f32 z) {
    v->x = x;
    v->y = y;
    v->z = z;
}

static inline void PlayMove() { fn_7FD5123C(kSoundMove, 0x40); }
static inline void PlayChoose() { fn_7FD5123C(kSoundBar, 0x40); }
static inline void SaveIfChanged() {
    if (gProgress.mDirty) ProgressSave(&gProgress);
}
static inline f32 Bar() { return gPauseMenu.mBar; }

static inline void Fade(TextBox* box) {
    if (box) fn_7FD3E9F8(box, gPauseMenu.mAlpha);
}

// The name of a volume makes way for its bar.
static inline void FadeForBar(TextBox* box) {
    if (box) fn_7FD3E9F8(box, 1.0f - FAbs(Bar()));
}

// Which of the volumes, as in ProgressSetVolume
enum VolumeKind {
    kMusicVolume = 0,
    kEffectsVolume = 1,
    kSpeechVolume = 2
};

bool fn_7FCD9888(f32 dt) {
    bool fading = false;
    f32 value = 0.6f * gGame.mTime;
    Vec3 light;
    const f32 cosine = fn_80053884(value);
    SetVec(&light, fn_80053A18(value), -0.4f, cosine);
    fn_7FC90D50(&light);
    fn_7FD33CA4(lbl_80096200, lbl_80096118, &kPauseAmbient);
    fn_7FD34208(lbl_80096200, lbl_80096118, 1, &kPauseLightColor, &light);
    if (gGame.x1ce_) return false;

    bool effects = false;
    bool speech = false;
    if (gPauseMenu.mShown >= 0.0f && gPauseMenu.mShown < 1.0f) {
        if ((gPauseMenu.mShown += 2.0f * dt) > 1.0f) gPauseMenu.mShown = 1.0f;
        fading = true;
    } else if (gPauseMenu.mShown < 0.0f) {
        if ((gPauseMenu.mShown += 2.0f * dt) >= 0.0f) {
            if (!fn_7FD30AC0()) {
                gPauseMenu.mShown = -0.0001f;
                return false;
            }
            gPauseMenu.mShown = 0.0f;
            gPauseMenu.mOver = true;
            gPauseMenu.mEnding = false;
            if (gGame.x21a_ && gGame.mMission != 0) {
                MusicStopEvent();
                MusicStopMission(0);
                MusicPlay(0x6E, 0x65, 0x67, 0, 0.0f);
                MusicKeep();
            }
            MusicStopPause(500);
            VolumePause(false, true);
            fn_7FD2CF18(gPauseMenu.mOldMode);
            return false;
        }
        fading = true;
    }
    if (fading) {
        gPauseMenu.mAlpha = fn_7FC8E6BC(1.5707964f * FAbs(gPauseMenu.mShown));
        gPauseMenu.mAlpha = gPauseMenu.mAlpha > 1.0f ? 1.0f : gPauseMenu.mAlpha < 0.0f ? 0.0f : gPauseMenu.mAlpha;
        s32 i;
        for (i = 0; i < kNumPauseItems; i++) Fade(gPauseTexts[i].mBox);
        for (i = 0; i < PauseMenu::kNumObjectives; i++) {
            if (gPauseMenu.mObjectives[i]) fn_7FD3E9F8(gPauseMenu.mObjectives[i], gPauseMenu.mAlpha);
        }
    } else {
        gPauseMenu.mAlpha = 1.0f;
    }
    if (gPauseMenu.mShown != 1.0f) return false;

    if (gPauseMenu.mBar == 0.0f && fn_7FCDB818(dt)) {
        PauseMove(1);
        PlayMove();
    } else if (gPauseMenu.mBar == 0.0f && fn_7FCDB910(dt)) {
        PauseMove(-1);
        PlayMove();
    } else if (gPauseMenu.mBar == 0.0f && fn_7FCDBA2C(dt)) {
        if (gPauseMenu.mPage[gPauseMenu.mRow].mItems[0] == kPauseNo) {
            PauseMove(-1);
            PlayMove();
        } else if (PauseChange(gPauseMenu.mRow, -1)) {
            PauseMove(0);
            PlayChoose();
        }
    } else if (gPauseMenu.mBar == 0.0f && fn_7FCDBBDC(dt)) {
        if (gPauseMenu.mPage[gPauseMenu.mRow].mItems[0] == kPauseYes) {
            PauseMove(1);
            PlayMove();
        } else if (PauseChange(gPauseMenu.mRow, 1)) {
            PauseMove(0);
            PlayChoose();
        }
    } else if (gPauseMenu.mBar != 0.0f && ControlsAxisValue(&value, kAxisStickX) && FAbs(value) > 0.25f) {
        const VolumeKind which = gPauseMenu.mItem == kPauseMusic     ? kMusicVolume
                                 : gPauseMenu.mItem == kPauseEffects ? kEffectsVolume
                                                                     : kSpeechVolume;
        s32 level = s32(2.0f * value) + gProgress.mSound.mVolumes[which];
        if (level < 0)
            level = 0;
        else if (level > 127)
            level = 127;
        ProgressSetVolume(&gProgress, which, level);
        switch (which) {
        case kEffectsVolume:
            effects = true;
            break;
        case kSpeechVolume:
            speech = true;
            break;
        }
    } else if (gPauseMenu.mBar == 0.0f && ControlsPressed(kPadB)) {
        if (gPauseMenu.mPage == gPauseGamePage) {
            PauseShowPage(gPauseMainPage, kPauseGameSettings);
            PlayChoose();
            SaveIfChanged();
        } else if (gPauseMenu.mPage == gPauseSoundPage) {
            PauseShowPage(gPauseMainPage, kPauseSoundSettings);
            PlayChoose();
            SaveIfChanged();
        } else if (gPauseMenu.mPage == gPauseAbortPage) {
            PauseShowPage(gPauseMainPage, kPauseAbort);
            PlayChoose();
        } else {
            PauseShowPage(gPauseMainPage, kPauseContinue);
            PlayChoose();
        }
    } else if (fn_7FCDBA08(dt)) {
        switch (gPauseMenu.mPage[gPauseMenu.mRow].mItems[0]) {
        case kPauseContinue:
            PlayChoose();
            gPauseMenu.mShown = -1.0f;
            fn_7FD30A38();
            break;
        case kPauseAbort:
            PauseShowPage(gPauseAbortPage, kPauseNo);
            PlayChoose();
            break;
        case kPauseGameSettings:
            PauseShowPage(gPauseGamePage, kPauseGameBack);
            PlayChoose();
            break;
        case kPauseGameBack:
            PauseShowPage(gPauseMainPage, kPauseGameSettings);
            PlayChoose();
            SaveIfChanged();
            break;
        case kPauseSoundSettings:
            PauseShowPage(gPauseSoundPage, kPauseSoundBack);
            PlayChoose();
            break;
        case kPauseYes:
            if (gGame.mMission == 0) {
                gGame.mWon = true;
                gGame.mLostReason = 0;
            } else {
                gGame.mNextStep = kStepBriefing;
                gGame.x270_ = true;
            }
            gGame.x21a_ = true;
            gPauseMenu.mShown = -1.0f;
            fn_7FD30A38();
            PlayChoose();
            break;
        case kPauseNo:
            PauseShowPage(gPauseMainPage, kPauseAbort);
            PlayChoose();
            break;
        case kPauseSoundBack:
            PauseShowPage(gPauseMainPage, kPauseSoundSettings);
            PlayChoose();
            SaveIfChanged();
            break;
        case kPauseMusic:
        case kPauseEffects:
        case kPauseSpeech:
            gPauseMenu.mBar = gPauseMenu.mBar == 0.0f ? 0.01f : -1.0f;
            PlayChoose();
            break;
        default:
            if (PauseChange(gPauseMenu.mRow, 1)) {
                PauseMove(0);
                PlayChoose();
            }
            break;
        }
    }

    if (!effects && gPauseMenu.mEffectsChanged) VolumeTestEffects();
    if (!speech && gPauseMenu.mSpeechChanged) VolumeTestVoices();
    gPauseMenu.mEffectsChanged = effects;
    gPauseMenu.mSpeechChanged = speech;
    gPauseMenu.mAngle = fn_7FC8E90C(gPauseMenu.mAngle + 10.0f * dt, 360.0f);
    gPauseMenu.mCount--;
    if (gPauseMenu.mBar != 0.0f) {
        if (gPauseMenu.mBar > 0.0f) {
            if ((gPauseMenu.mBar += 2.0f * dt) > 1.0f) gPauseMenu.mBar = 1.0f;
        } else if (gPauseMenu.mBar < 0.0f) {
            if ((gPauseMenu.mBar += 2.0f * dt) > 0.0f) gPauseMenu.mBar = 0.0f;
        }
        FadeForBar(gPauseTexts[gPauseMenu.mPage[gPauseMenu.mRow].mItems[0]].mBox);
    }
    return false;
}

static inline f32 Away(f32 far) { return far * (1.0f - fn_7FC8E6BC(1.5707964f * FAbs(gPauseMenu.mShown))); }

void fn_7FCDA190() {
    PauseDrawPicture();
    Mtx34 m;
    Placement place;
    PlacementReset(&place);
    fn_7FC14C6C(&gGame.mCamera, &place, 4.0f / 3.0f, 55.0f);
    SetLens(gGame.mCamera.mFovY, gGame.mCamera.mAspect, gGame.mCamera.mNear, gGame.mCamera.mFar);
    VideoSmoothEdges();
    const f32 time = gGame.mTime;
    fn_7FC8FF80(&m, 4.0f * fn_80053A18(0.31f * time) - 2.0f);
    const f32 turn = Away(180.0f);
    const f32 sway = 6.0f * fn_80053884(0.33f * time) - 3.0f;
    fn_7FC908C0(&m, sway + turn);
    fn_7FC907F8(&m, 0.0f, 0.0f, 17.27f + Away(100.0f));
    fn_7FD2DED4(lbl_80096118);
    if (gPauseMenu.mShown <= 0.0f)
        ModelSetAlpha(gPauseMenu.mSymbol, u8(255.0f * gPauseMenu.mAlpha));
    else
        ModelSetAlpha(gPauseMenu.mSymbol, 255);
    ModelDraw(gPauseMenu.mSymbol, 0, &m, 0, 0.0f);
    fn_7FD2DED4(1);
    fn_7FD3F324(gGame.mDelta, 0, 0);
    fn_7FCDB598();
    if (gPauseMenu.mBar != 0.0f) PauseDrawBar();
    RestoreLens();
}

static inline void Darken() { ScreenDarken(s32(255.0f - kPauseDarkness * (255.0f * FAbs(gPauseMenu.mDark)))); }

void fn_7FCDA380() {
    if (gPauseMenu.mEnding) {
        Darken();
    } else if (gPauseMenu.mStarting) {
        Darken();
        if (!(gPauseMenu.mDark < 1.0f)) {
            fn_7FCDBFC4();
            gPauseMenu.mPixels = fn_7FCDC170(gGame.mWidth * gGame.mHeight * 2);
            if (lbl_80096200) fn_7FD33BDC(lbl_80096200);
            fn_800370F8(1, 3, 1);
            fn_8003351C(0, 0, gGame.mWidth, gGame.mHeight);
            fn_80033620(gGame.mWidth, gGame.mHeight, 4, 0);
            fn_80033D10(gPauseMenu.mPixels, 0);
            fn_80034C34(&gPauseMenu.mPicture, gPauseMenu.mPixels, gGame.mWidth, gGame.mHeight, 4, 0, 0, 0);
            gPauseMenu.mCopied = true;
        }
    }
}

void fn_7FCDA51C(s32 number, s32 state) {
    if (number < 0) return;
    if (number > 4) return;
    if (state < 0 || state > 2) return;
    switch (state) {
    case 0:
        gPauseMenu.mHidden |= 1 << number;
        gPauseMenu.mReached &= ~(1 << number);
        break;
    case 1:
        gPauseMenu.mHidden &= ~(1 << number);
        gPauseMenu.mReached &= ~(1 << number);
        break;
    case 2:
        gPauseMenu.mHidden &= ~(1 << number);
        gPauseMenu.mReached |= 1 << number;
        break;
    }
}

static inline void DrawCorners(f32 left, f32 top, f32 right, f32 bottom) {
    GXPosition2f32(left, top);
    GXPosition2f32(right, top);
    GXPosition2f32(right, bottom);
    GXPosition2f32(left, bottom);
}

static inline void DrawBox(f32 left, f32 top, f32 width, f32 height) {
    const f32 right = left + width;
    const f32 bottom = top + height;
    DrawCorners(left, top, right, bottom);
}

// One pixel in from the edges of a box; its width is less already.
static inline void DrawInside(f32 x, f32 y, f32 width, f32 height) {
    const f32 left = 1.0f + x;
    const f32 top = 1.0f + y;
    const f32 right = left + width;
    const f32 bottom = top + height - 2.0f;
    DrawCorners(left, top, right, bottom);
}

static inline s32 Volume(s32 which) { return gProgress.mSound.mVolumes[which]; }

// Of the volume that is being changed.
void PauseDrawBar() {
    f32 part = 0.5f;
    const f32 x = 0.5f * (gGame.mWidth - kPauseBarWidth);
    const f32 y = gPauseTexts[gPauseMenu.mItem].mY - kPauseBarAbove;
    switch (gPauseMenu.mItem) {
    case kPauseMusic:
        part = Volume(0) / 127.0f;
        break;
    case kPauseEffects:
        part = Volume(1) / 127.0f;
        break;
    case kPauseSpeech:
        part = Volume(2) / 127.0f;
        break;
    }
    fn_7FD33BDC(lbl_80096200);
    GXColor color;
    Mtx44 projection;
    fn_8002FF74(&projection, 0.0f, gGame.mHeight, 0.0f, gGame.mWidth, 0.0f, 1.0f);
    fn_8003761C(&projection, 1);
    fn_8003785C(60);
    fn_800347C8(4, 0, 0, 0, 0, 2, 1);
    fn_8003477C(1);
    fn_80036F74(1, 4, 5, 0);
    fn_800370F8(0, 7, 0);
    fn_80037170(1);
    fn_800333A4(0);
    fn_800322F4();
    fn_80031E54(9, 1);
    fn_80032340(0, 9, 0, 4, 0);
    fn_80036468(0, 15, 10, 12, 15);
    fn_8003656C(0, 0, 0, 0, 1, 0);
    fn_800364E8(0, 7, 1, 6, 7);
    fn_8003662C(0, 0, 0, 0, 1, 0);
    fn_80036AEC(0, 0xFF, 0xFF, 4);
    fn_80032AA4(0);
    fn_80036C8C(1);
    fn_80033294(6, 0);

    color.r = kPauseBarShadow.r;
    color.g = kPauseBarShadow.g;
    color.b = kPauseBarShadow.b;
    color.a = u8(gPauseMenu.mAlpha * (kPauseBarShadow.a * FAbs(gPauseMenu.mBar)));
    fn_80034614(4, color);
    fn_800366EC(1, color);
    fn_80037BB4(0);
    fn_80033130(0x80, 0, 4);
    DrawBox(2.0f + x, 2.0f + y, kPauseBarWidth, kPauseBarHeight);

    color.r = kPauseBarBack.r;
    color.g = kPauseBarBack.g;
    color.b = kPauseBarBack.b;
    color.a = u8(gPauseMenu.mAlpha * (kPauseBarBack.a * FAbs(gPauseMenu.mBar)));
    fn_80034614(4, color);
    fn_800366EC(1, color);
    fn_80037BB4(0);
    fn_80033130(0x80, 0, 4);
    DrawBox(x, y, kPauseBarWidth, kPauseBarHeight);

    color.r = kPauseBarColor.r;
    color.g = kPauseBarColor.g;
    color.b = kPauseBarColor.b;
    color.a = u8(gPauseMenu.mAlpha * (kPauseBarColor.a * FAbs(gPauseMenu.mBar)));
    fn_80034614(4, color);
    fn_800366EC(1, color);
    fn_80037BB4(0);
    fn_80033130(0x80, 0, 4);
    DrawInside(x, y, (kPauseBarWidth - 2.0f) * part, kPauseBarHeight);
}

void PauseDrawPicture() {
    GXColor white = {0xFF, 0xFF, 0xFF, 0xFF};
    fn_7FD33BDC(lbl_80096200);
    Mtx44 projection;
    fn_8002FF74(&projection, 0.0f, 1.0f, 0.0f, 1.0f, 0.0f, 1.0f);
    fn_8003761C(&projection, 1);
    Mtx34 m;
    fn_7FC8FF44(&m, -0.5f, -0.5f, 0.0f);
    fn_7FC907F8(&m, 0.5f, 0.5f, 0.0f);
    fn_8003777C(&m, 0);
    fn_8003785C(0);
    fn_80036468(0, 15, 2, 8, 15);
    fn_8003656C(0, 0, 0, 0, 1, 0);
    fn_800364E8(0, 7, 1, 4, 7);
    fn_8003662C(0, 0, 0, 0, 1, 0);
    fn_80036AEC(0, 0, 0, 0xFF);
    fn_800327D4(0, 1, 4, 60, 0, 125);
    fn_80036A18(7, 0, 0, 7, 0);
    fn_80036F74(1, 4, 5, 0);
    fn_800370F8(0, 7, 0);
    fn_80037170(1);
    fn_800333A4(0);
    fn_8003477C(0);
    fn_80036C8C(1);
    fn_80032AA4(1);
    fn_800322F4();
    fn_80031E54(9, 1);
    fn_80031E54(13, 1);
    fn_80032340(0, 9, 0, 4, 0);
    fn_80032340(0, 13, 1, 4, 0);
    fn_80035284(&gPauseMenu.mPicture, 0);
    fn_800366EC(1, white);
    fn_80037BB4(0);
    fn_80033130(0x80, 0, 4);
    GXPosition2f32(0.0f, 0.0f);
    GXPosition2f32(0.0f, 0.0f);         // the odd ones are places in the picture
    GXPosition2f32(1.0f, 0.0f);
    GXPosition2f32(1.0f, 0.0f);
    GXPosition2f32(1.0f, 1.0f);
    GXPosition2f32(1.0f, 1.0f);
    GXPosition2f32(0.0f, 1.0f);
    GXPosition2f32(0.0f, 1.0f);
}

void PauseOpen() {
    static const char* sides[6] = {"lft", "frt", "rgt", "bck", "top", "bot"};
    u32 size;
    u32 position;
    fn_7FD5A6D8("pauseMenu", &position, &size);
    gPauseMenu.mPackage = fn_7FCDC170(size + 128);
    fn_7FD59D94(gPauseMenu.mPackage, "pauseMenu", "pauseMenu", 1, 0);
    void* info = fn_7FD5A8A4("FranklinGotCdITC_24_400_N/info", nullptr);
    void* map = fn_7FD5A8A4("FranklinGotCdITC_24_400_N/map", nullptr);
    gPauseMenu.mBigFont = FontLoadStyle("FranklinGotCdITC", 24, 400, false, info, map);
    fn_7FD2C108(gPauseMenu.mBigFont, 'j', 4);
    info = fn_7FD5A8A4("FranklinGothicNo2_12_400_N/info", nullptr);
    map = fn_7FD5A8A4("FranklinGothicNo2_12_400_N/map", nullptr);
    gPauseMenu.mSmallFont = FontLoadStyle("FranklinGothicNo2", 12, 400, false, info, map);
    fn_7FCC9BA8(&gPauseMenu.mBullet, fn_7FD5A8A4("imPBullet", nullptr), true);
    fn_7FCC9BA8(&gPauseMenu.mCheck, fn_7FD5A8A4("imPCheck", nullptr), true);
    gPauseMenu.mSymbol = ModelNew("RebelsymbolPause", 0);
    gPauseMenu.mShown = 0.0f;
    ModelSetFlags(gPauseMenu.mSymbol, 0x10080, 0);
    ModelPose(gPauseMenu.mSymbol);
    gPauseMenu.mPage = nullptr;
    gPauseMenu.mBlink = 0;
    gPauseMenu.mRow = 0;
    PauseShowPage(gPauseMainPage, kPauseContinue);
    fn_7FCDB45C();
    char name[64];
    void* pictures[6];
    for (int i = 0; i < 6; i++) {
        fn_80051498(name, "eMapGold/%s", sides[i]);
        pictures[i] = fn_7FD5A8A4(name, nullptr);
    }
    fn_7FD340A4(lbl_80096200, pictures);
}

void PauseClose() {
    PauseShowPage(nullptr, 1);
    s32 i;
    for (i = 0; i < kNumPauseItems; i++) DropBox(&gPauseTexts[i].mBox);
    for (i = 0; i < PauseMenu::kNumObjectives; i++) DropBox(&gPauseMenu.mObjectives[i]);
    ModelDelete(gPauseMenu.mSymbol);
    fn_7FCC9E20(&gPauseMenu.mBullet);
    fn_7FCC9E20(&gPauseMenu.mCheck);
    FontRelease(gPauseMenu.mBigFont);
    FontRelease(gPauseMenu.mSmallFont);
    fn_7FD5A0F0("pauseMenu");
    fn_7FCDC248(gPauseMenu.mPackage);
    fn_7FD340C8(lbl_80096200);
}

// The objectives

void fn_7FCDB0E0(const char* level) {
    StrCopy(gPauseMenu.mLevel, level);
    f32 widest = 0.0f;
    f32 y = 0.0f;                       // this first sum is not used
    f32 left, right, top, bottom;
    char name[128];
    s32 i, number;
    for (i = number = 0; i < PauseMenu::kNumObjectives; i++) {
        fn_80051498(name, "PauseMenu/Objectives/%s/%d", level, number + 1);
        const int index = TextFind(name);
        const TextEntry* const entry = TextGet(index);
        if ((gPauseMenu.mHidden & (1 << i)) || index < 0) {
            if (gPauseMenu.mObjectives[i]) fn_7FD3E1F8(gPauseMenu.mObjectives[i], true);
            gPauseMenu.mObjectives[i] = nullptr;
            gPauseMenu.mHeights[i] = 0.0f;
            if (index >= 0) number++;
            continue;
        }
        TextBox* box;
        if ((box = gPauseMenu.mObjectives[i]) == nullptr) {
            box = new TextBox;
            gPauseMenu.mObjectives[i] = box;
        }
        fn_7FD3EA2C(box, gPauseMenu.mSmallFont);
        fn_7FD3E9A4(box, 0.0f, 0.0f);
        fn_7FD3E9C0(box, 0);
        if (!(gPauseMenu.mReached & (1 << i)))
            SetColor(box, &kPauseTextColor);
        else
            SetColor(box, &kPauseReachedColor);
        fn_7FD3E9D4(box, true, 3.0f, 2.0f, 0.5f);
        fn_7FD3EA1C(box, kObjectiveScale);
        fn_7FD3E998(box, 0.0f, kObjectiveLines);
        fn_7FD3E9C8(box, 1, kObjectiveWidth);
        fn_7FD3E454(box, entry->mText);
        fn_7FD3EB1C(box, &left, &right, &top, &bottom);
        gPauseMenu.mHeights[i] = bottom - top;
        if (gPauseMenu.mHeights[i] < kObjectiveLeast) gPauseMenu.mHeights[i] = kObjectiveLeast;
        gPauseMenu.mTops[i] = top;
        y += gPauseMenu.mHeights[i] + kObjectiveGap;
        if (right > widest) widest = right;
        number++;
    }
    const f32 mark = 16.0f * kObjectiveMarkScale;
    widest += kObjectiveMarkGap + mark;
    gPauseMenu.mObjectivesX = (gGame.mWidth - widest) / 2.0f;
    gPauseMenu.mObjectivesY = 110.0f;
    gObjectivesTextX = gPauseMenu.mObjectivesX + mark;
    y = gPauseMenu.mObjectivesY;
    for (i = 0; i < PauseMenu::kNumObjectives; i++) {
        if (gPauseMenu.mObjectives[i]) {
            fn_7FD3E9A4(gPauseMenu.mObjectives[i], gObjectivesTextX, y - gPauseMenu.mTops[i]);
            y += gPauseMenu.mHeights[i] + kObjectiveGap;
        }
    }
    ShowText(kPauseObjectives);
}

void fn_7FCDB45C() {
    switch (gGame.mMission) {
    case 0: fn_7FCDB0E0("l00"); break;
    case 1: fn_7FCDB0E0("l01"); break;
    case 2: fn_7FCDB0E0("l02"); break;
    case 3: fn_7FCDB0E0("l03"); break;
    case 4: fn_7FCDB0E0("l04"); break;
    case 5: fn_7FCDB0E0("l05"); break;
    case 6: fn_7FCDB0E0("l06"); break;
    case 7: fn_7FCDB0E0("l07"); break;
    case 8: fn_7FCDB0E0(gGame.mMissionPart == 0 ? "l08.1" : "l08.2"); break;
    case 9: fn_7FCDB0E0("l09"); break;
    case 10: fn_7FCDB0E0("l10"); break;
    case 11: fn_7FCDB0E0("b01"); break;
    case 12: fn_7FCDB0E0("b02"); break;
    case 13: fn_7FCDB0E0("b03"); break;
    case 14: fn_7FCDB0E0("b04"); break;
    case 15: fn_7FCDB0E0("b05"); break;
    case 16: fn_7FCDB0E0("b06"); break;
    case 17: fn_7FCDB0E0("b07"); break;
    default: fn_7FCDB0E0("l00"); break;
    }
}

static inline void SetColor(Picture* picture, const GXColor& color, u8 alpha) {
    picture->mRed = color.r;
    picture->mGreen = color.g;
    picture->mBlue = color.b;
    picture->mAlpha = alpha;
}

void fn_7FCDB598() {
    fn_8003785C(60);
    Mtx44 projection;
    fn_8002FF74(&projection, 0.0f, gGame.mHeight, 0.0f, gGame.mWidth, 0.0f, 1.0f);
    fn_8003761C(&projection, 1);
    f32 y = gPauseMenu.mObjectivesY - 2.0f;
    for (s32 i = 0; i < PauseMenu::kNumObjectives; i++) {
        if (gPauseMenu.mObjectives[i]) {
            if (!(gPauseMenu.mReached & (1 << i))) {
                fn_7FCC9EA8(&gPauseMenu.mBullet);
                SetColor(&gPauseMenu.mBullet, kPauseMarkShadow, u8(255.0f * gPauseMenu.mAlpha));
                fn_7FCCA630(&gPauseMenu.mBullet, 1.0f + gPauseMenu.mObjectivesX, 1.0f + y, kObjectiveMarkScale, 0);
                SetColor(&gPauseMenu.mBullet, kPauseTextColor, u8(255.0f * gPauseMenu.mAlpha));
                fn_7FCCA630(&gPauseMenu.mBullet, gPauseMenu.mObjectivesX, y, kObjectiveMarkScale, 0);
            } else {
                fn_7FCC9EA8(&gPauseMenu.mCheck);
                SetColor(&gPauseMenu.mCheck, kPauseMarkShadow, u8(255.0f * gPauseMenu.mAlpha));
                fn_7FCCA630(&gPauseMenu.mCheck, 1.0f + gPauseMenu.mObjectivesX, 1.0f + y, kObjectiveMarkScale, 0);
                SetColor(&gPauseMenu.mCheck, kPauseReachedColor, u8(255.0f * gPauseMenu.mAlpha));
                fn_7FCCA630(&gPauseMenu.mCheck, gPauseMenu.mObjectivesX, y, kObjectiveMarkScale, 0);
            }
            y += gPauseMenu.mHeights[i] + kObjectiveGap;
        }
    }
}

// The menu's buttons: true at once, then after a second and again and again

bool fn_7FCDB818(f32 dt) {
    static f32 wait = -1.0f;
    f32 much = 0.0f;
    f32 stick;
    ControlsAxisValue(&stick, kAxisStickY);
    if (ControlsHeld(kPadDown))
        much = 1.0f;
    else if (stick > 0.25f)
        much = FAbs(stick);
    else
        wait = -1.0f;
    if (much != 0.0f) {
        if (wait < 0.0f) {
            wait = 1.0f;
            return true;
        }
        if ((wait -= much * dt) <= 0.0f) {
            wait = 0.25f;
            return true;
        }
    }
    return false;
}

bool fn_7FCDB910(f32 dt) {
    static f32 wait = -1.0f;
    f32 much = 0.0f;
    f32 stick;
    ControlsAxisValue(&stick, kAxisStickY);
    if (ControlsHeld(kPadUp))
        much = 1.0f;
    else if (stick < -0.25f)
        much = FAbs(stick);
    else
        wait = -1.0f;
    if (much != 0.0f) {
        if (wait < 0.0f) {
            wait = 1.0f;
            return true;
        }
        if ((wait -= much * dt) <= 0.0f) {
            wait = 0.25f;
            return true;
        }
    }
    return false;
}

bool fn_7FCDBA08(f32) { return ControlsPressed(kPadA); }

// The right trigger makes a step larger, the left one smaller.
static inline f32 Steps() {
    f32 left, right;
    ControlsAxisValue(&left, kAxisLeft);
    ControlsAxisValue(&right, kAxisRight);
    right *= right;
    left *= left;
    return 1.0f + 18.0f * right - (left > 0.9f ? 0.9f : left);
}

f32 fn_7FCDBA2C(f32 dt) {
    static f32 wait = -1.0f;
    f32 much = 0.0f;
    f32 stick;
    ControlsAxisValue(&stick, kAxisStickX);
    if (ControlsHeld(kPadLeft))
        much = 1.0f;
    else if (stick < -0.25f)
        much = FAbs(stick);
    else
        wait = -1.0f;
    if (much != 0.0f) {
        if (wait < 0.0f) {
            wait = 1.0f;
            return Steps();
        }
        if ((wait -= much * dt) <= 0.0f) {
            wait = 0.25f;
            return Steps();
        }
    }
    return 0.0f;
}

f32 fn_7FCDBBDC(f32 dt) {
    static f32 wait = -1.0f;
    f32 much = 0.0f;
    f32 stick;
    ControlsAxisValue(&stick, kAxisStickX);
    if (ControlsHeld(kPadRight))
        much = 1.0f;
    else if (stick > 0.25f)
        much = FAbs(stick);
    else
        wait = -1.0f;
    if (much != 0.0f) {
        if (wait < 0.0f) {
            wait = 1.0f;
            return Steps();
        }
        if ((wait -= much * dt) <= 0.0f) {
            wait = 0.25f;
            return Steps();
        }
    }
    return 0.0f;
}

// The memory: up to four pieces, some of them in use by something else, whose contents are kept on the heap meanwhile

struct PauseBlock {                 // in front of each piece of memory given out
    PauseBlock* mPrev;
    PauseBlock* mNext;
    u32 mSize;                      // +0x08: this struct included
    s32 mFree;                      // +0x0C
    s32 mLast;                      // +0x10
    u8 x14_[0xC];
};
CHECK_SIZEOF(PauseBlock, 0x20);

struct PauseSaved {                 // what was there, right behind this
    PauseSaved* mNext;
    PauseSaved* mPrev;
    u32 mSize;                      // +0x08
    u8* mFrom;                      // +0x0C
};

struct PausePool {
    PauseBlock* mFirst;
    u32 mSize;                      // +0x04: what is in use already
    u32 mMost;                      // +0x08
    PauseSaved* mSaved;             // +0x0C
    bool mOpen;                     // +0x10
};
CHECK_SIZEOF(PausePool, 0x14);

enum { kNumPausePools = 4 };
PausePool gPausePools[kNumPausePools];

void* fn_7FCDBD8C(PausePool* pool, u32 size) {
    if (pool->mSize == 0) return nullptr;
    PauseBlock* block = pool->mFirst;
    while (block) {
        if (block->mFree && block->mSize - sizeof(PauseBlock) >= size) {
            const u32 rest = block->mSize - sizeof(PauseBlock) - size;
            if (rest > 0x40) {
                PauseBlock* const next = reinterpret_cast<PauseBlock*>(reinterpret_cast<u8*>(block) + block->mSize - rest);
                next->mSize = rest;
                next->mFree = 1;
                next->mLast = block->mLast;
                next->mPrev = block;
                if ((next->mNext = block->mNext) != nullptr) next->mNext->mPrev = next;
                block->mNext = next;
                block->mSize -= rest;
                block->mLast = 0;
            }
            block->mFree = 0;
            return block + 1;
        }
        if (block->mLast) break;
        block = block->mNext;
    }
    return nullptr;
}

// Makes the used part larger, so that a piece of this size fits
bool fn_7FCDBE50(PausePool* pool, u32 size) {
    size = (size + sizeof(PauseBlock) + 31) & ~31;
    PauseBlock* block;
    if (pool->mSize == 0) {
        block = nullptr;
    } else {
        block = pool->mFirst;
        for (;;) {
            if (block->mLast) break;
            block = block->mNext;
        }
        if (block->mFree) size -= block->mSize;
    }
    if (pool->mSize + size > pool->mMost) return false;
    PauseSaved* const saved = static_cast<PauseSaved*>(HeapAlloc(size + sizeof(PauseSaved), 8));
    if ((saved->mNext = pool->mSaved) != nullptr) saved->mNext->mPrev = saved;
    saved->mPrev = nullptr;
    pool->mSaved = saved;
    saved->mSize = size;
    saved->mFrom = reinterpret_cast<u8*>(pool->mFirst) + pool->mSize;
    MemCopy(saved + 1, saved->mFrom, saved->mSize);
    pool->mSize += size;
    if (!block) {
        block = pool->mFirst;
        block->mNext = nullptr;
        block->mPrev = nullptr;
        block->mFree = 1;
        block->mLast = 1;
        block->mSize = 0;
    } else if (!block->mFree) {
        block->mLast = 0;
        PauseBlock* const next = reinterpret_cast<PauseBlock*>(reinterpret_cast<u8*>(block) + block->mSize);
        next->mFree = 1;
        next->mLast = 1;
        next->mSize = 0;
        next->mPrev = block;
        next->mNext = nullptr;
        block->mNext = next;
        block = next;
    }
    block->mSize += size;
    return true;
}

static inline void PoolOpen(PausePool* pool, void* memory, u32 size, bool free) {
    pool->mSize = 0;
    pool->mMost = size;
    pool->mFirst = static_cast<PauseBlock*>(memory);
    pool->mSaved = nullptr;
    pool->mOpen = true;
    if (free) {
        pool->mSize = pool->mMost;
        pool->mFirst->mNext = nullptr;
        pool->mFirst->mPrev = nullptr;
        pool->mFirst->mFree = 1;
        pool->mFirst->mLast = 1;
        pool->mFirst->mSize = pool->mMost;
    }
}


void fn_7FCDBFC4() {
    gPausePools[0].mOpen = false;
    gPausePools[1].mOpen = false;
    gPausePools[2].mOpen = false;
    gPausePools[3].mOpen = false;
    void* memory;
    u32 size;
    CraftLendTextures(&gCraftManager, &memory, &size);
    u32 spareSize;
    void* spare = fn_7FD2BA18(&spareSize);
    PoolOpen(&gPausePools[0], memory, size, true);
    PoolOpen(&gPausePools[1], spare, spareSize, true);
    if ((memory = fn_7FD5A93C("tpool00_tpd", &size)) != nullptr) PoolOpen(&gPausePools[2], memory, size, false);
    char name[64];
    fn_80051498(name, "tpool%02d_tpd", gGame.mMissionPart + 1);
    if ((memory = fn_7FD5A93C(name, &size)) != nullptr) PoolOpen(&gPausePools[3], memory, size, false);
}

void* fn_7FCDC170(u32 size) {
    size = (size + 31) & ~31;
    s32 i;
    for (i = 0; i < kNumPausePools; i++) {
        if (gPausePools[i].mOpen) {
            void* const memory = fn_7FCDBD8C(&gPausePools[i], size);
            if (memory) return memory;
        }
    }
    for (i = 0; i < kNumPausePools; i++) {
        if (gPausePools[i].mOpen && fn_7FCDBE50(&gPausePools[i], size)) {
            void* const memory = fn_7FCDBD8C(&gPausePools[i], size);
            if (memory) return memory;
        }
    }
    return nullptr;
}

void fn_7FCDC248(void* memory) {
    if (!memory) return;
    PauseBlock* block = static_cast<PauseBlock*>(memory) - 1;
    PauseBlock* const next = block->mNext;
    if (next && next->mFree) {
        if ((block->mNext = next->mNext) != nullptr) block->mNext->mPrev = block;
        block->mSize += next->mSize;
        block->mLast = next->mLast;
    }
    PauseBlock* prev;
    if ((prev = block->mPrev) != nullptr && prev->mFree) {
        if ((prev->mNext = block->mNext) != nullptr) prev->mNext->mPrev = prev;
        prev->mSize += block->mSize;
        prev->mLast = block->mLast;
        block = prev;
    }
    block->mFree = 1;
}

static inline void PoolClose(PausePool* pool) {
    if (pool->mSize) {
        PauseSaved* saved = pool->mSaved;
        while (saved) {
            PauseSaved* const next = saved->mNext;
            MemCopy(saved->mFrom, saved + 1, saved->mSize);
            HeapFree(saved);
            saved = next;
        }
        pool->mSize = 0;
        pool->mSaved = nullptr;
    }
    pool->mOpen = false;
}

void fn_7FCDC2F8() {
    for (s32 i = 0; i < kNumPausePools; i++) {
        if (gPausePools[i].mOpen) PoolClose(&gPausePools[i]);
    }
    fn_7FD2BAA4();
    fn_7FC44FC0(&gCraftManager);
}
