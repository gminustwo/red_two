#include "Game/Loading.hpp"

#include "Engine/DebugText.hpp"
#include "Engine/ScreenFade.hpp"
#include "Engine/TextBox.hpp"
#include "Engine/Camera.hpp"
#include "Engine/Placement.hpp"
#include "Engine/Renderer.hpp"
#include "Engine/Vec.hpp"
#include "Engine/Video.hpp"
#include "Game/CameraView.hpp"
#include "Game/Controls.hpp"
#include "Game/Craft.hpp"
#include "Game/FrontEnd.hpp"
#include "Game/Game.hpp"
#include "Game/GameSetup.hpp"
#include "Game/MissionTables.hpp"
#include "Game/Music.hpp"
#include "Game/Overlay.hpp"
#include "Game/Packages.hpp"
#include "Game/Picture.hpp"
#include "Game/Progress.hpp"
#include "Game/Sounds.hpp"
#include "Game/Text.hpp"
#include "Sdk/GX.hpp"
#include "Sdk/OS.hpp"
#include "System/Heap.hpp"
#include "System/Pad.hpp"
#include "System/Reset.hpp"
#include "System/Thread.hpp"
#include "System/Ticks.hpp"

enum {
    kLevelTitle = 22
};

Loading gLoading;

// Graphics SDK; the names in the comments are guesses from the arguments


// Text boxes

// Files

u32 fn_7FC02EAC(s32 forever) {
    while (forever) fn_8003C448();
    return 1;
}

void LoadingWait() {
    const u8* done;
    do {
        done = fn_7FD59A84();
        if (OverlayUpdate()) {
            Placement place;
            PlacementReset(&place);
            fn_7FC14C6C(&gGame.mCamera, &place, 4.0f / 3.0f, 55.0f);
            VideoSkipTimes();
            do {
                done = fn_7FD59A84();
                LoadingFrameBegin(true);
                LoadingFrameDraw(true);
                LoadingFrameEnd(true);
            } while (!*done || gGame.mHalted);
            break;
        }
        ThreadYield();
    } while (!*done || gGame.mHalted);
}

void LoadingWaitFor(volatile s32* left) {
    while (*left > 0 || gGame.mHalted) {
        if (OverlayUpdate()) {
            Placement place;
            PlacementReset(&place);
            fn_7FC14C6C(&gGame.mCamera, &place, 4.0f / 3.0f, 55.0f);
            VideoSkipTimes();
            while (*left > 0 || gGame.mHalted) {
                LoadingFrameBegin(true);
                LoadingFrameDraw(true);
                LoadingFrameEnd(true);
            }
            break;
        }
        ThreadYield();
    }
}

void LoadingRun() {
    Placement place;
    PlacementReset(&place);
    fn_7FC14C6C(&gGame.mCamera, &place, 4.0f / 3.0f, 55.0f);
    GlideStart(&gLoading.mFade, 255.0f, 0.0f, 1.0f, kGlideLinear, nullptr);
    VideoSkipTimes();
    OverlaySetMode(1);
    gLoading.mLicensesDone = false;
    gLoading.mWait = 0.0f;
    gLoading.mFadeSpeed = 0.4f;
    if (FrontEndIsDemo()) {
        gLoading.mWait = 1.0f;
        gLoading.mFadeSpeed = 0.25f;
    }
    gLoading.mMusicWait = 0.0f;
    if (gGame.mNextStep == kStepScenes && gGame.mNextMission == kLevelTitle) gLoading.mMusicWait = 2.5f;

    const u8* done;
    do {
        done = fn_7FD59A84();
        if (gLoading.mLicensesWanted) LicensesLoad();
        LoadingFrameBegin(false);
        if (gLoading.mWait > 0.0f) {
            gLoading.mWait -= gGame.mDelta;
        } else {
            GlideUpdate(&gLoading.mFade, gGame.mDelta * gLoading.mFadeSpeed);
        }
        if (gLoading.mLicenses && gLoading.mTimeLeft < 0.0f && gLoading.mAlpha == 0.0f) {
            LicensesFree();
            ProgressLoad(&gProgress);
            gLoading.mLicensesDone = true;
        }
        if (gLoading.mMusicWait != 0.0f) {
            gLoading.mMusicWait -= gGame.mDelta;
            if (gLoading.mMusicWait <= 0.0f) {
                gLoading.mMusicWait = 0.0f;
                MusicStop(2000);
            }
            SoundsUpdate(gGame.mDelta);
        }
        LoadingFrameDraw(false);
        LoadingPictureDraw();
        if (gLoading.mLicenses) LicensesDraw();
        LoadingFrameEnd(false);
    } while (!*done || gGame.mHalted || gLoading.mLicensesWanted || gLoading.mLicenses);

    if (!gLoading.mLicensesDone) fn_7FD5A600();
    VideoDropKept();
    OverlaySetMode(3);
}

void LicensesStart() {
    fn_7FD5A27C("legal", "legal", 0);
    gLoading.mLicensesWanted = true;
    gLoading.mLicenses = false;
    gGame.mNextMission = kLevelTitle;
    fn_7FD5A4A0(3);
}

// The picture's own pixels as coordinates
static inline void ScreenSetUp() {
    if (lbl_80096200) fn_7FD33BDC(lbl_80096200);
    Mtx44 projection;
    fn_8002FF74(&projection, 0.0f, gGame.mHeight, 0.0f, gGame.mWidth, 0.0f, 1.0f);
    fn_8003761C(&projection, 1);
    fn_80037A9C(0.0f, 0.0f, gGame.mWidth, gGame.mHeight, 0.0f, 1.0f);
    fn_80037AC0(0, 0, gGame.mWidth, gGame.mHeight);
}

void LicensesDraw() {
    gLoading.mTimeLeft -= gGame.mDelta;
    if (gLoading.mTimeLeft > 0.0f && gLoading.mAlpha < 1.0f) {
        if ((gLoading.mAlpha += 2.0f * gGame.mDelta) > 1.0f) gLoading.mAlpha = 1.0f;
    }
    if (gLoading.mTimeLeft < 0.0f && gLoading.mAlpha > 0.0f) {
        if ((gLoading.mAlpha -= 2.0f * gGame.mDelta) < 0.0f) gLoading.mAlpha = 0.0f;
    }
    ScreenSetUp();
    fn_7FCC9EA8(&gLoading.mDolby);
    fn_7FCCA630(&gLoading.mDolby, 273.0f, 310.0f, 1.0f, 0);
    fn_7FD3F324(gGame.mDelta, 0, 0);
    ScreenDarken(s32(255.0f * gLoading.mAlpha));
}

void LicensesLoad() {
    if (fn_7FD5A458("legal") <= 0) return;
    fn_7FD599E0(true);
    void* block = HeapAlloc(0x1000000, 0);      // a guess: keeps the fonts and boxes out of the largest free block
    fn_7FD5A0B4("legal", "legal", 0, nullptr);
    gLoading.mFonts[0] = FontLoadStyle("FranklinGothicNo2", 24, 400, false, nullptr, nullptr);
    gLoading.mFonts[1] = FontLoadStyle("FranklinGotCdITC", 24, 400, false, nullptr, nullptr);
    gLoading.mBoxes[0] = TextMakeBox(TextGetByName("FrntEnd/License/License1a"), 188.0f, 68.5f);
    fn_7FD3EA1C(gLoading.mBoxes[0], 0.57f);
    fn_7FD3EA24(gLoading.mBoxes[0], 1.3f);
    gLoading.mBoxes[1] = TextMakeBox(TextGetByName("FrntEnd/License/License1b"), 388.0f, 70.0f);
    gLoading.mBoxes[2] = TextMakeBox(TextGetByName("FrntEnd/License/License1c"), 320.0f, 94.0f);
    gLoading.mBoxes[3] = TextMakeBox(TextGetByName("FrntEnd/License/License2"), 320.0f, 160.0f);
    gLoading.mBoxes[4] = TextMakeBox(TextGetByName("FrntEnd/License/License3"), 320.0f, 225.0f);
    gLoading.mBoxes[5] = TextMakeBox(TextGetByName("FrntEnd/License/License4"), 320.0f, 290.0f);
    gLoading.mBoxes[6] = TextMakeBox(TextGetByName("FrntEnd/License/License5"), 320.0f, 380.0f);
    fn_7FD3EA00(gLoading.mBoxes[6], 1, 255, 255, 255, 255);
    fn_7FD3EA00(gLoading.mBoxes[6], 2, 255, 54, 0, 255);
    gLoading.mBoxes[7] = TextMakeBox(TextGetByName("FrntEnd_License_License6"), 320.0f, 420.0f);
    for (int i = 0; i < Loading::kNumBoxes; i++) {
        fn_7FD3E9F8(gLoading.mBoxes[i], 1.0f);
        fn_7FD3E9B8(gLoading.mBoxes[i], 1);
        fn_7FD3E998(gLoading.mBoxes[i], 0.0f, 0.0f);
        fn_7FD3EA00(gLoading.mBoxes[i], 0, 255, 255, 255, 255);
    }
    fn_7FCC9A64(&gLoading.mDolby, "dolby", true);
    gLoading.mAlpha = 0.0f;
    gLoading.mTimeLeft = 5.0f;
    gLoading.mLicensesWanted = false;
    gLoading.mLicenses = true;
    HeapFree(block);
    fn_7FD5A414("legal");
    fn_7FD599E0(false);
}

void LicensesFree() {
    FontRelease(gLoading.mFonts[1]);
    FontRelease(gLoading.mFonts[0]);
    gLoading.mFonts[0] = nullptr;
    for (int i = 0; i < Loading::kNumBoxes; i++) fn_7FD3E1F8(gLoading.mBoxes[i], true);
    fn_7FCC9E20(&gLoading.mDolby);
    fn_7FD5A0F0("legal");
    gLoading.mLicensesWanted = false;
    gLoading.mLicenses = false;
}

static inline void Position(f32 x, f32 y) {
    gGxFifo.mF32 = x;
    gGxFifo.mF32 = y;
}

static inline void TexCoord(u8 s, u8 t) {
    gGxFifo.mU8 = s;
    gGxFifo.mU8 = t;
}

void LoadingPictureDraw() {
    if (gLoading.mFade.GetValue() <= 0.0f) return;
    s32 width, height, y, x;
    void* texture = VideoGetKept(&width, &height, &y, &x);
    if (!texture) return;

    ScreenSetUp();
    fn_8003477C(0);
    fn_80035284(texture, 0);
    fn_80032AA4(1);
    fn_800327D4(0, 1, 4, 60, 0, 125);
    fn_80036C8C(1);
    fn_80036AEC(0, 0, 0, 255);
    fn_80036468(0, 15, 12, 8, 15);
    fn_8003656C(0, 0, 0, 0, 1, 0);
    fn_800364E8(0, 7, 7, 7, 7);
    fn_8003662C(0, 0, 0, 0, 1, 0);
    fn_80036A18(7, 0, 0, 7, 0);
    fn_80036F74(0, 1, 0, 0);
    fn_800370F8(0, 7, 0);
    fn_80037170(1);
    fn_800333A4(0);
    fn_8003785C(60);
    fn_800322F4();
    fn_80031E54(9, 1);
    fn_80031E54(13, 1);
    fn_80032340(0, 9, 0, 4, 0);
    fn_80032340(0, 13, 1, 0, 0);
    fn_80037BB4(0);
    fn_80033130(0x80, 0, 4);
    Position(x, y);
    TexCoord(0, 0);
    Position(x + width, y);
    TexCoord(1, 0);
    Position(x + width, y + height);
    TexCoord(1, 1);
    Position(x, y + height);
    TexCoord(0, 1);
    ScreenDarken(s32(gLoading.mFade.GetValue()));
}

void LoadingFrameBegin(bool unused) {
    FrameTicksNext();
    gGame.mDelta = GameFrameDelta();
    ResetUpdate();
    PadUpdate();
    ControlsTick(gGame.mDelta);
    OverlayUpdate();
}

void LoadingFrameDraw(bool unused) {
    SetLens(gGame.mCamera.mFovY, gGame.mCamera.mAspect, gGame.mCamera.mNear, gGame.mCamera.mFar);
    VideoWaitForRoom();
    VideoBeginFrame();
    MissionFogOff();
    fn_80032D4C();
    VideoBeginPicture(false);
}

void LoadingFrameEnd(bool dontShow) {
    if (!dontShow) DebugTextDraw();
    VideoEndFrame();
}
