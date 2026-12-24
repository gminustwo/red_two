#include "Game/FrontEnd.hpp"

#include "Engine/MoviePlayer.hpp"
#include "Engine/Renderer.hpp"
#include "Engine/Video.hpp"
#include "Game/Game.hpp"
#include "Game/Music.hpp"
#include "Game/ObjectRegistry.hpp"
#include "Game/Progress.hpp"
#include "Game/SoundGroups.hpp"
#include "Game/Sounds.hpp"
#include "Game/Text.hpp"
#include "Sdk/GX.hpp"
#include "Sdk/OS.hpp"
#include "System/Sha1.hpp"
#include "System/Log.hpp"
#include "System/Memory.hpp"
#include "System/Runtime.hpp"
#include "System/Str.hpp"
#include "System/System.hpp"

extern const u8 lbl_7FDE2350[71][20];   // the SHA-1 of the passcodes; see PasscodesInput
#ifdef __MWERKS__
u8 lbl_7FDE22C8[0x88] = {0};            // the data of the file's start; what is in it doesn't matter here
const u8 lbl_7FDE2350[71][20] = {0};
u8 lbl_7FDE28DC[0x528] = {0};
FrontEndStep lbl_7FDE2E04[kNumScreens] = {0};
u8 lbl_7FDE2FCC[0x39C] = {0};
#endif

extern u8 lbl_800962F0;             // the settings were changed since the last start, a guess
extern u8 lbl_800962F1;             // the credits were chosen from the special features
extern s8 lbl_800962F2;             // the pilot's place in the table of the leaders, -1 for none
extern u8 lbl_800962F3;             // the demo's number
extern u8 lbl_800962F4;             // how often it was shown

static inline bool HasCheat(u32 flag) { return (gProgress.mCheats & flag) != 0; }
static inline bool HasUnlock(u32 flag) { return (gProgress.mUnlocks & flag) != 0; }
static inline bool HasOption(u32 flag) { return (gProgress.mOptions & flag) != 0; }

#define RECTANGLE(left, top, right, bottom)     \
    GXPosition2f32(left, top);                  \
    GXPosition2f32(right, top);                 \
    GXPosition2f32(right, bottom);              \
    GXPosition2f32(left, bottom)

void FrontEndDrawBar(FrontEnd* frontEnd) {
    GXColor color;
    const f32 y = frontEnd->mBarY;
    f32 x = -167.5f, width = 175.0f, height = 14.0f;
    const GXColor back = {0x5A, 0x5A, 0x5A, 0xFF};
    const GXColor bar = {0xF3, 0x67, 0x29, 0xFF};
    const GXColor shadow = {0, 0, 0, 0x80};
    const f32 level = frontEnd->mBarLevel;
    fn_7FD33BDC(lbl_80096200);
    fn_8003785C(60);
    fn_800347C8(4, false, 0, 0, 0, 2, 1);
    fn_8003477C(1);
    fn_80036F74(1, 4, 5, 0);
    fn_800370F8(false, 7, false);
    fn_80037170(true);
    fn_800333A4(0);
    fn_800322F4();
    fn_80031E54(9, 1);
    fn_80032340(0, 9, 0, 4, 0);
    fn_80036468(0, 15, 10, 12, 15);
    fn_8003656C(0, 0, 0, 0, true, 0);
    fn_800364E8(0, 7, 1, 6, 7);
    fn_8003662C(0, 0, 0, 0, true, 0);
    fn_80036AEC(0, 0xFF, 0xFF, 4);
    fn_80032AA4(0);
    fn_80036C8C(1);
    fn_80033294(6, 0);

    color.r = shadow.r;
    color.g = shadow.g;
    color.b = shadow.b;
    color.a = shadow.a * frontEnd->mBarAlpha;
    fn_80034614(4, color);
    fn_800366EC(1, color);
    fn_80037BB4(0);
    fn_80033130(0x80, 0, 4);
    RECTANGLE(x + 2.0f, y + 2.0f, x + 2.0f + width, y - 2.0f + height);

    color.r = back.r;
    color.g = back.g;
    color.b = back.b;
    color.a = back.a * frontEnd->mBarAlpha;
    fn_80034614(4, color);
    fn_800366EC(1, color);
    fn_80037BB4(0);
    fn_80033130(0x80, 0, 4);
    RECTANGLE(x, y, x + width, y + height);

    color.r = bar.r;
    color.g = bar.g;
    color.b = bar.b;
    color.a = bar.a * frontEnd->mBarAlpha;
    fn_80034614(4, color);
    fn_800366EC(1, color);
    fn_80037BB4(0);
    fn_80033130(0x80, 0, 4);
    RECTANGLE(x + 1.0f, y + 1.0f, x + 1.0f + (width - 2.0f) * level, y + 1.0f + height - 2.0f);
}

static inline f32 TextX(const FrontEnd* frontEnd, s32 text) {
    f32 y, x;
    fn_7FD3EA58(&frontEnd->mTexts[text], &x, &y);
    return x;
}

void FrontEndShowScreen(FrontEnd* frontEnd, u8 screen, u8 row) {
    long i;
    for (i = 0; i < 2; i++) {
        if (frontEnd->mBlinks[i] != 0) {
            fn_7FD3F260(frontEnd->mBlinks[i], false);
            frontEnd->mBlinks[i] = 0;
        }
    }
    frontEnd->mRow = row;
    frontEnd->mFirstRow = 0;
    lbl_800962EF = screen;
    frontEnd->mSideways = false;
    frontEnd->mNextScreen = kScreenNone;
    frontEnd->mNumTexts = 0;
    frontEnd->mNumRows = 0;
    frontEnd->mPictureFades = false;
    frontEnd->mTextsFade = false;
    frontEnd->mObjectsLeave = false;
    frontEnd->mChanging = false;
    frontEnd->x35_ = 3;
    fn_7FD768B4(frontEnd);
    for (i = 0; i < FrontEnd::kNumTexts; i++) {
        fn_7FD3E9F8(&frontEnd->mTexts[i], 1.0f);
        fn_7FD3E998(&frontEnd->mTexts[i], 0.0f, 0.0f);
        fn_7FD3EA00(&frontEnd->mTexts[i], 0, 0xFF, 0xFF, 0xFF, 0xFF);
        fn_7FD3EA00(&frontEnd->mTexts[i], 3, 0xFF, 0xFF, 0xFF, 0xFF);
        fn_7FD3E9B8(&frontEnd->mTexts[i], false);
        fn_7FD3EA2C(&frontEnd->mTexts[i], frontEnd->mFont);
        fn_7FD3E990(&frontEnd->mTexts[i], nullptr);
        fn_7FD3E9C0(&frontEnd->mTexts[i], 0);
        frontEnd->mGlow[i] = 0.0f;
        frontEnd->mAlpha[i] = 1.0f;
        frontEnd->mOtherRow[i] = -1;
        frontEnd->mTextNode[i] = -1;
    }
    for (i = 0; i < FrontEnd::kNumIcons; i++) frontEnd->mRowOrder[i] = 0;
    if (!frontEnd->mKeepsIcons) {
        for (i = 0; i < FrontEnd::kNumIcons; i++) fn_7FD77924(&frontEnd->mIcon[i]);
    } else {
        frontEnd->mKeepsIcons = false;
    }
    if (fn_8004DD64(&lbl_7FDE2E04[lbl_800962EF])) lbl_7FDE2E04[lbl_800962EF].Call(frontEnd);
    frontEnd->mNumShown[frontEnd->mPage] = frontEnd->mNumTexts;
    for (i = 0; i < frontEnd->mNumTexts; i++) frontEnd->mTextX[i] = TextX(frontEnd, i);
    for (i = frontEnd->mFirstRow; i < frontEnd->mNumRows; i++) {
        if (frontEnd->mRowOrder[i] & 1) {
            frontEnd->mIcon[i].mRight = false;
        } else {
            frontEnd->mIcon[i].mRight = true;
        }
    }
}

void FrontEndGoTo(FrontEnd* frontEnd, u8 screen, u8 row) {
    frontEnd->mNextScreen = screen;
    frontEnd->mDelay = 0.0f;
    frontEnd->mNextRow = row;
    frontEnd->mChanging = true;
    if (screen == kScreenLeave || u8(screen - 4) <= 2 || (screen == kScreenLeaders && frontEnd->mFromMission)) {
        frontEnd->mObjectsLeave = true;
        frontEnd->x35_ = 0;
    }
    if (frontEnd->mObjectsLeave) FrontEndSetObjects(frontEnd, 30, 10, 22, false);
    if (frontEnd->x35_ != 3) {
        fn_7FD767BC(frontEnd, frontEnd->mPage ^ 1);
        fn_7FD7AEF4(&frontEnd->mWipe);
        frontEnd->x35_ = 3;
    }
    if (frontEnd->x33_) {
        for (int i = 0; i < 5; i++) fn_7FD79DE0(frontEnd->mFlights[i]);
        frontEnd->x33_ = false;
    }
}

// The next text of the page.
static inline void AddText(FrontEnd* frontEnd, const char* name, bool mirrored, f32 x, f32 y) {
    TextSetUpBox(TextGetByName(name), &frontEnd->mTexts[frontEnd->mNumTexts], mirrored, x, y);
}

void LicensesSetup(FrontEnd* frontEnd) {
    frontEnd->mDelay = 3.0f;
    frontEnd->mNextRow = 0;
    frontEnd->mNextScreen = kScreenCardError;
    fn_7FD76500(frontEnd, 0);
    frontEnd->mPictureFades = true;
    AddText(frontEnd, "FrntEnd_License_License1", false, 320.0f, 70.0f);
    frontEnd->mNumTexts++;
    AddText(frontEnd, "FrntEnd_License_License2", false, 320.0f, 160.0f);
    frontEnd->mNumTexts++;
    AddText(frontEnd, "FrntEnd_License_License3", false, 320.0f, 225.0f);
    frontEnd->mNumTexts++;
    AddText(frontEnd, "FrntEnd_License_License4", false, 320.0f, 290.0f);
    frontEnd->mNumTexts++;
    AddText(frontEnd, "FrntEnd_License_License5", false, 320.0f, 380.0f);
    fn_7FD3EA00(&frontEnd->mTexts[frontEnd->mNumTexts], 1, 0x1A, 0x5C, 0xC9, 0xFF);
    fn_7FD3EA00(&frontEnd->mTexts[frontEnd->mNumTexts], 2, 0xFF, 0x36, 0, 0xFF);
    frontEnd->mNumTexts++;
    AddText(frontEnd, "FrntEnd_License_License6", false, 320.0f, 420.0f);
    frontEnd->mNumTexts++;
    for (int i = 0; i < frontEnd->mNumTexts; i++) {
        fn_7FD3E9F8(&frontEnd->mTexts[i], 1.0f);
        fn_7FD3E9B8(&frontEnd->mTexts[i], true);
        fn_7FD3E998(&frontEnd->mTexts[i], 0.0f, 0.0f);
        fn_7FD3EA00(&frontEnd->mTexts[i], 0, 0xFF, 0xFF, 0xFF, 0xFF);
    }
}

void fn_7FD6C070(FrontEnd*) {}

void fn_7FD6C074(FrontEnd* frontEnd) {
    frontEnd->mDelay = 2.0f;
    frontEnd->mNextRow = 0;
    frontEnd->mNextScreen = kScreen2;
}

void fn_7FD6C090(FrontEnd*) {}

void fn_7FD6C094(FrontEnd* frontEnd) {
    frontEnd->mDelay = 2.0f;
    frontEnd->mNextRow = 0;
    frontEnd->mNextScreen = kScreen3;
}

void fn_7FD6C0B0(FrontEnd*) {}

void fn_7FD6C0B4(FrontEnd* frontEnd) {
    frontEnd->mDelay = 2.0f;
    frontEnd->mNextRow = 0;
    frontEnd->mNextScreen = kScreenCardError;
}

void fn_7FD6C0D0(FrontEnd*) {}

void TitleSetup(FrontEnd* frontEnd) {
    frontEnd->mObjectsLeave = true;
    frontEnd->x35_ = 0;
    MusicPlay(0x58, 0x26, 0x74, 0, 0.0f);
    frontEnd->mNumRows = 2;
    frontEnd->mIdle = 30.0f;
    AddText(frontEnd, "FrntEnd_StartScrn_start", false, 160.0f, 80.0f);
    frontEnd->mNumTexts++;
    AddText(frontEnd, "FrntEnd_StartScrn_options", false, 160.0f, 107.0f);
    frontEnd->mNumTexts++;
    for (int i = 0; i < frontEnd->mNumTexts; i++) {
        fn_7FD3E9B8(&frontEnd->mTexts[i], true);
        fn_7FD3EA1C(&frontEnd->mTexts[i], 0.8f);
    }
    FrontEndMarkRow(frontEnd);
    fn_7FD76500(frontEnd, 2);
    FrontEndSetObjects(frontEnd, 5, 10, 18, false);
    fn_7FD30B8C(false);
    fn_7FD7695C(frontEnd, 21);
    lbl_800962F2 = -1;
}

void TitleInput(FrontEnd* frontEnd) {
    if (frontEnd->mPressed) frontEnd->mIdle = 30.0f;
    if (frontEnd->mPressed & kButtonA || (frontEnd->mPressed & kButtonStart && frontEnd->mRow == 0)) {
        fn_7FD5123C(kSoundAccept, 0x40);
        fn_7FD77158(&frontEnd->mLaser, frontEnd->mRow, 1, frontEnd->mPage);
        if (frontEnd->mRow == 0) {
            FrontEndGoTo(frontEnd, kScreenPilots, 0);
        } else {
            FrontEndGoTo(frontEnd, kScreenOptions, 0);
        }
    } else {
        frontEnd->mIdle -= gGame.mDelta;
        if (frontEnd->mIdle <= 0.0f) FrontEndGoTo(frontEnd, kScreenDemo, 0);
    }
}

void DemoSetup(FrontEnd* frontEnd) {
    const u8 demos[4][2] = {{8, 1}, {1, 0}, {3, 0}, {5, 0}};
    gGame.mNextStep = kStepMission;
    gGame.mHangarChoice = -1;
    lbl_800962F4++;
    if (lbl_800962F4 >= 10) {
        lbl_800962F3 = 1;
        lbl_800962F4 = 0;
        gGame.mNextMission = 12;
        gGame.mNextPart = 0;
    } else {
        if (lbl_800962F3 < 3) {
            lbl_800962F3++;
        } else {
            lbl_800962F3 = 0;
        }
        gGame.mNextMission = demos[lbl_800962F3][0];
        gGame.mNextPart = demos[lbl_800962F3][1];
    }
    FrontEndSetObjects(frontEnd, 30, 10, 24, true);
    fn_7FD30A38();
}

static inline const FrontEndObject* BackObject(const FrontEnd* frontEnd) {
    return frontEnd->mBacks[frontEnd->mBackKinds[frontEnd->mPage] - 14];
}
static inline f32 TimeOf(const FrontEndObject* object) { return object->mTime; }
static inline f32 EndOf(const FrontEndObject* object) { return lbl_7FE1DFC8[object->mKind - 5].mEnd; }
static inline bool IsOver(const FrontEndObject* object) { return TimeOf(object) == EndOf(object); }

void DemoUpdate(FrontEnd* frontEnd) {
    if (frontEnd->mWipe.mState == 3 && fn_7FD30AC0()) {
        if (IsOver(BackObject(frontEnd))) {
            SoundOnlyMusic(true);
            gGame.x219_ = true;
        }
    }
}

// The last text gets its place on the model, and its mark.
static inline void PlaceRow(FrontEnd* frontEnd, s32 text, s32 icon) {
    frontEnd->mTextNode[frontEnd->mNumTexts] = text;
    fn_7FD77960(&frontEnd->mIcon[frontEnd->mNumTexts], icon);
}

// Where the row's mark is, beside its place.
static inline void PlaceIcon(FrontEnd* frontEnd, f32 x, f32 y) {
    FrontEndIcon* icon = &frontEnd->mIcon[frontEnd->mNumTexts];
    icon->mX = x;
    icon->mY = y;
}

// A column of the leaders' table.
static inline void AddColumn(FrontEnd* frontEnd, s32 align, f32 scale) {
    fn_7FD3E9C0(&frontEnd->mTexts[frontEnd->mNumTexts], align);
    fn_7FD3EA2C(&frontEnd->mTexts[frontEnd->mNumTexts], frontEnd->mFont);
    fn_7FD3EA1C(&frontEnd->mTexts[frontEnd->mNumTexts], scale);
}

void OptionsSetup(FrontEnd* frontEnd) {
    FrontEndSetObjects(frontEnd, 6, 11, 24, false);
    frontEnd->mObjectsLeave = true;
    frontEnd->x35_ = 0;
    AddText(frontEnd, "FrntEnd_opts_main_rogueLeaders", true, 0.0f, 0.0f);
    PlaceRow(frontEnd, 4, 5);
    frontEnd->mNumTexts++;
    AddText(frontEnd, "FrntEnd_opts_main_passcodes", true, 0.0f, 0.0f);
    PlaceRow(frontEnd, 6, 7);
    frontEnd->mNumTexts++;
    AddText(frontEnd, "FrntEnd_opts_main_gameSettings", true, 0.0f, 0.0f);
    PlaceRow(frontEnd, 8, 9);
    frontEnd->mNumTexts++;
    AddText(frontEnd, "FrntEnd_opts_main_videoSettings", true, 0.0f, 0.0f);
    PlaceRow(frontEnd, 10, 11);
    frontEnd->mNumTexts++;
    AddText(frontEnd, "FrntEnd_opts_main_soundSettings", true, 0.0f, 0.0f);
    PlaceRow(frontEnd, 12, 13);
    frontEnd->mNumTexts++;
    AddText(frontEnd, "FrntEnd_opts_main_specialFeatures", true, 0.0f, 0.0f);
    PlaceRow(frontEnd, 14, 15);
    frontEnd->mNumTexts++;
    AddText(frontEnd, "FrntEnd_opts_main_back", true, 0.0f, 0.0f);
    PlaceRow(frontEnd, 16, 17);
    frontEnd->mNumTexts++;
    AddText(frontEnd, "FrntEnd_opts_main_options", true, 0.0f, 0.0f);
    frontEnd->mTextNode[frontEnd->mNumTexts] = 3;
    fn_7FD3EA00(&frontEnd->mTexts[frontEnd->mNumTexts], 0, 0xEB, 0xD7, 0x7D, 0xFF);
    frontEnd->mNumTexts++;
    for (int i = 0; i < frontEnd->mNumTexts; i++) fn_7FD3E9B8(&frontEnd->mTexts[i], true);
    frontEnd->mNumRows = 7;
    FrontEndMarkRow(frontEnd);
    fn_7FD76500(frontEnd, 2);
    fn_7FD7695C(frontEnd, 21);
}

void OptionsInput(FrontEnd* frontEnd) {
    if (frontEnd->mPressed & kButtonB || (frontEnd->mPressed & kButtonA && frontEnd->mRow == 6)) {
        fn_7FD77158(&frontEnd->mLaser, 6, 1, frontEnd->mPage);
        fn_7FD5123C(kSoundBack, 0x40);
        if (gProgress.mDirty && lbl_800962F0) ProgressSave(&gProgress);
        FrontEndGoTo(frontEnd, kScreenTitle, 1);
    } else if (frontEnd->mPressed & kButtonA) {
        fn_7FD5123C(kSoundAccept, 0x40);
        fn_7FD7695C(frontEnd, 21);
        fn_7FD77158(&frontEnd->mLaser, frontEnd->mRow, 1, frontEnd->mPage);
        switch (frontEnd->mRow) {
        case 0:
            FrontEndGoTo(frontEnd, kScreenLeaders, 0);
            break;
        case 1:
            FrontEndGoTo(frontEnd, kScreenPasscodes, 0);
            break;
        case 2:
            FrontEndGoTo(frontEnd, kScreenGame, 0);
            break;
        case 3:
            FrontEndGoTo(frontEnd, kScreenVideo, 0);
            break;
        case 4:
            FrontEndGoTo(frontEnd, kScreenSound, 0);
            break;
        case 5:
            FrontEndGoTo(frontEnd, kScreenSpecial, 0);
            break;
        }
    }
}

void LeadersSetup(FrontEnd* frontEnd) {
    frontEnd->x3c_ = true;
    MusicPlay(0x58, 0x26, 0x74, 0, 0.0f);
    AddText(frontEnd, "FrntEnd_opts_leaders_back", true, 0.0f, 25.0f);
    frontEnd->mTextNode[frontEnd->mNumTexts] = 3;
    fn_7FD3EA1C(&frontEnd->mTexts[frontEnd->mNumTexts], 0.8f * 0.8f);
    f32 x = -50.0f, y = 0.0f;
    PlaceIcon(frontEnd, x, y);
    frontEnd->mNumTexts++;
    AddText(frontEnd, "FrntEnd_opts_leaders_rogueLeaders", true, 0.0f, 0.0f);
    frontEnd->mTextNode[frontEnd->mNumTexts] = 2;
    fn_7FD3EA00(&frontEnd->mTexts[frontEnd->mNumTexts], 0, 0xEB, 0xD7, 0x7D, 0xFF);
    frontEnd->mNumTexts++;
    fn_7FD3E9C0(&frontEnd->mTexts[frontEnd->mNumTexts], 3);
    fn_7FD3EA2C(&frontEnd->mTexts[frontEnd->mNumTexts], frontEnd->mFont);
    fn_7FD3E998(&frontEnd->mTexts[frontEnd->mNumTexts], 0.0f, 25.0f);
    fn_7FD3EA1C(&frontEnd->mTexts[frontEnd->mNumTexts], 0.7f);
    frontEnd->mNumTexts++;
    int i;
    for (i = 0; i < 5; i++) {
        AddColumn(frontEnd, 2, 0.7f);
        frontEnd->mNumTexts++;
        // The medals above the columns, with the ace's if there is one
        if (gProgress.mUnlocks & 0x200) {
            fn_7FD3E418(&frontEnd->mTexts[frontEnd->mNumTexts], "\x04\x10      \x11      \x12      \x18");
        } else {
            fn_7FD3E418(&frontEnd->mTexts[frontEnd->mNumTexts], "\x04\x10      \x11      \x12");
        }
        AddColumn(frontEnd, 0, 0.8f);
        frontEnd->mNumTexts++;
        AddColumn(frontEnd, 0, 0.5f);
        fn_7FD3EA00(&frontEnd->mTexts[frontEnd->mNumTexts], 0, 0xFF, 0xFF, 0xFF, 0xFF);
        fn_7FD3E998(&frontEnd->mTexts[frontEnd->mNumTexts], 0.0f, -12.0f);
        frontEnd->mNumTexts++;
        AddColumn(frontEnd, 2, 0.5f);
        frontEnd->mNumTexts++;
        AddColumn(frontEnd, 2, 0.5f);
        frontEnd->mNumTexts++;
        AddColumn(frontEnd, 2, 0.5f);
        frontEnd->mNumTexts++;
        AddColumn(frontEnd, 2, 0.5f);
        frontEnd->mNumTexts++;
    }
    bool isLeader;
    if (lbl_800962F2 < 5) {
        isLeader = true;
    } else {
        isLeader = false;
    }
    for (i = 0; i < frontEnd->mNumTexts; i++) fn_7FD3E9B8(&frontEnd->mTexts[i], true);
    fn_7FD780A8(&frontEnd->mLeaders, isLeader);
    frontEnd->mNumRows = 1;
    FrontEndMarkRow(frontEnd);
    FrontEndSetObjects(frontEnd, 7, 10, 24, false);
    frontEnd->x38_ = 0.0f;
    frontEnd->mSmokeTime = 1.5f;
}

void LeadersInput(FrontEnd* frontEnd) {
    f32 speed = frontEnd->x38_;
    if (speed < 1.0f) speed = 1.0f;
    frontEnd->x38_ -= 4.0f * (speed * gObjectDelta);
    if (frontEnd->x38_ < 1.0f) frontEnd->x38_ = 20.0f;
    frontEnd->mSmokeTime += 0.1f * gObjectDelta;
    if (frontEnd->mSmokeTime >= 5.0f) frontEnd->mSmokeTime -= 5.0f;
    if (frontEnd->mPressed & kButtonB || frontEnd->mPressed & kButtonA) {
        if (frontEnd->mPressed & kButtonB) {
            fn_7FD5123C(kSoundBack, 0x40);
        } else {
            fn_7FD5123C(kSoundAccept, 0x40);
        }
        fn_7FD77158(&frontEnd->mLaser, frontEnd->mRow, 1, frontEnd->mPage);
        fn_7FD78100(&frontEnd->mLeaders);
        if (frontEnd->mFromMission) {
            FrontEndGoTo(frontEnd, kScreenTitle, 0);
            frontEnd->mFromMission = false;
        } else {
            FrontEndGoTo(frontEnd, kScreenOptions, 0);
        }
    } else if (frontEnd->mPressed & (kButtonUp | kButtonDown)) {
        fn_7FD5123C(kSoundMove, 0x40);
        fn_7FD7883C(&frontEnd->mLeaders);
    }
}

void PasscodesSetup(FrontEnd* frontEnd) {
    frontEnd->x04_ = 0;
    frontEnd->mCode[0] = 1;
    for (int i = 0; i < FrontEnd::kCodeLength; i++) frontEnd->mCode[i + 1] = '-';     // the letters are typed over them
    frontEnd->mCode[9] = 0;
    fn_7FD3E418(&frontEnd->mTexts[frontEnd->mNumTexts], frontEnd->mCode);
    fn_7FD3E9A4(&frontEnd->mTexts[frontEnd->mNumTexts], -144.0f, 20.0f);
    fn_7FD3E9C0(&frontEnd->mTexts[frontEnd->mNumTexts], 2);
    fn_7FD3EA1C(&frontEnd->mTexts[frontEnd->mNumTexts], 0.68f);
    fn_7FD3E998(&frontEnd->mTexts[frontEnd->mNumTexts], 10.0f, 0.0f);
    frontEnd->mTextNode[frontEnd->mNumTexts] = 2;
    PlaceIcon(frontEnd, 161.0f, -86.0f);
    frontEnd->mNumTexts++;
    AddText(frontEnd, "FrntEnd_opts_passcodes_enterCode", true, 0.0f, 0.0f);
    frontEnd->mTextNode[frontEnd->mNumTexts] = 3;
    frontEnd->mNumTexts++;
    AddText(frontEnd, "FrntEnd_opts_passcodes_back", true, 0.0f, 0.0f);
    frontEnd->mTextNode[frontEnd->mNumTexts] = 5;
    frontEnd->mNumTexts++;
    AddText(frontEnd, "FrntEnd_opts_passcodes_passcodes", true, 0.0f, 5.0f);
    frontEnd->mTextNode[frontEnd->mNumTexts] = 1;
    fn_7FD3EA00(&frontEnd->mTexts[frontEnd->mNumTexts], 0, 0xEB, 0xD7, 0x7D, 0xFF);
    frontEnd->mNumTexts++;
    for (int i = 0; i < frontEnd->mNumTexts; i++) fn_7FD3E9B8(&frontEnd->mTexts[i], true);
    frontEnd->mNumRows = 3;
    FrontEndMarkRow(frontEnd);
    FrontEndSetObjects(frontEnd, 8, 13, 24, false);
    fn_7FD7B7E4(&frontEnd->mRing, frontEnd->mPage, 1);
    fn_7FD7AC10(frontEnd->mRingObject);
    frontEnd->x08_ = 0;
    frontEnd->x0c_ = 0;
}

static inline void ToggleUnlock(u32 flag) {
    const bool on = HasUnlock(flag);
    SetUnlockFlag(&gProgress, flag, !on);
}
static inline void ToggleCheat(u32 flag) {
    const bool on = HasCheat(flag);
    SetCheatFlag(&gProgress, flag, !on);
}

// Codes 0 to 7 work alone. 8 to 37 need the code 30 further on right after them, 68 the next two.
void PasscodesInput(FrontEnd* frontEnd) {
    if (frontEnd->mRow == 0) {
        if (frontEnd->mRing.mChosen != 1) {
            frontEnd->mRing.mChosen = 1;
            frontEnd->mRing.x28_ = 0;
            frontEnd->mRing.mFrom = frontEnd->mRing.mLetter;
            frontEnd->mRing.x2a_ = 0;
        }
    } else if (frontEnd->mRing.mChosen != 0) {
        frontEnd->mRing.mChosen = 0;
        frontEnd->mRing.x28_ = 0;
        frontEnd->mRing.mFrom = frontEnd->mRing.mLetter;
        frontEnd->mRing.x2a_ = 0;
    }
    if (frontEnd->mPressed & kButtonB) {
        fn_7FD5123C(kSoundBack, 0x40);
        if (frontEnd->mRow == 0) {
            if (frontEnd->x04_ != 0) {
                frontEnd->x04_--;
                frontEnd->mCode[frontEnd->x04_ + 1] = '-';
                fn_7FD3E418(&frontEnd->mTexts[0], frontEnd->mCode);
            }
        } else {
            fn_7FD7B92C(&frontEnd->mRing);
            fn_7FD77158(&frontEnd->mLaser, 2, 1, frontEnd->mPage);
            fn_7FD7AC28(frontEnd->mRingObject);
            FrontEndGoTo(frontEnd, kScreenOptions, 1);
        }
    } else if (frontEnd->mPressed & kButtonA) {
        fn_7FD5123C(kSoundAccept, 0x40);
        if (frontEnd->mRow == 0) {
            if (frontEnd->x04_ < FrontEnd::kCodeLength) {
                frontEnd->mCode[frontEnd->x04_ + 1] = fn_7FD7C490(&frontEnd->mRing);
                frontEnd->x04_++;
                fn_7FD3E418(&frontEnd->mTexts[0], frontEnd->mCode);
            }
        } else if (frontEnd->mRow == 1) {
            char code[9];
            int i;
            for (i = 0; i < 8 && frontEnd->mCode[i + 1] != '-'; i++) code[i] = frontEnd->mCode[i + 1];
            for (; i < 9; i++) code[i] = 0;
            const u8* hash = PasscodeHash(code, StrLength(code));
            int found;
            for (found = 0; found < 71; found++) {
                if (MemCompare(hash, lbl_7FDE2350[found], 20) == 0) break;
            }
            if (found == 71) {
                fn_7FD5123C(kSoundBad, 0x40);
                for (i = 0; i < FrontEnd::kCodeLength; i++) frontEnd->mCode[i + 1] = '-';
                fn_7FD3E418(&frontEnd->mTexts[0], frontEnd->mCode);
                frontEnd->x04_ = 0;
                frontEnd->x08_ = 0;
                frontEnd->x0c_ = 0;
                return;
            }
            if (found < 8) fn_7FD5123C(kSoundGood, 0x40);
            if (found < 1) {
                if (found == 0) ToggleCheat(0x8000);
                frontEnd->x08_ = 0;
                frontEnd->x0c_ = 0;
            } else if (found < 8) {
                SetUnlockFlag(&gProgress, 1 << (found - 1), true);
                frontEnd->x08_ = 0;
                frontEnd->x0c_ = 0;
            } else if (found < 0x26) {
                // The first of the two codes that belong together
                frontEnd->x08_ = found;
                fn_7FD5123C(kSoundBad, 0x40);
                for (i = 0; i < FrontEnd::kCodeLength; i++) frontEnd->mCode[i + 1] = '-';
                fn_7FD3E418(&frontEnd->mTexts[0], frontEnd->mCode);
                frontEnd->x04_ = 0;
                frontEnd->x0c_ = 1;
            } else if (found == frontEnd->x08_ + 30 && frontEnd->x0c_ == 1) {
                const u32 unlocks[11] = {0x400, 0x800, 0x1000, 0x2000, 0x4000, 0x8000, 0x10000, 0x20000,
                                          0x40000, 0x200000, 0x40};
                const u32 cheats[19] = {0x10000, 0x20000, 0x40000, 0x80000, 0x100000, 0x1, 0x2, 0x8, 0x10, 0x20, 0x40,
                                        0x80, 0x100, 0x200, 0x400, 0x800, 0x1000, 0x2000, 0x4000};
                const int which = found - 0x26;
                fn_7FD5123C(kSoundGood, 0x40);
                if (which < 11) {
                    ToggleUnlock(unlocks[which]);
                } else {
                    ToggleCheat(cheats[which - 11]);
                }
                frontEnd->x08_ = 0;
                frontEnd->x0c_ = 0;
            } else if (found >= 0x44 && found < 0x45) {
                // The first of three
                frontEnd->x08_ = found;
                fn_7FD5123C(kSoundBad, 0x40);
                for (i = 0; i < FrontEnd::kCodeLength; i++) frontEnd->mCode[i + 1] = '-';
                fn_7FD3E418(&frontEnd->mTexts[0], frontEnd->mCode);
                frontEnd->x04_ = 0;
                frontEnd->x0c_ = 1;
            } else if (found == frontEnd->x08_ + 1 && frontEnd->x0c_ == 1) {
                fn_7FD5123C(kSoundBad, 0x40);
                for (i = 0; i < FrontEnd::kCodeLength; i++) frontEnd->mCode[i + 1] = '-';
                fn_7FD3E418(&frontEnd->mTexts[0], frontEnd->mCode);
                frontEnd->x04_ = 0;
                frontEnd->x0c_ = 2;
            } else if (found == frontEnd->x08_ + 2 && frontEnd->x0c_ == 2) {
                fn_7FD5123C(kSoundGood, 0x40);
                ToggleCheat(0x200000);
                frontEnd->x08_ = 0;
                frontEnd->x0c_ = 0;
            } else {
                fn_7FD5123C(kSoundBad, 0x40);
                for (i = 0; i < FrontEnd::kCodeLength; i++) frontEnd->mCode[i + 1] = '-';
                fn_7FD3E418(&frontEnd->mTexts[0], frontEnd->mCode);
                frontEnd->x04_ = 0;
                frontEnd->x08_ = 0;
                frontEnd->x0c_ = 0;
            }
        } else if (frontEnd->mRow == 2) {
            fn_7FD77158(&frontEnd->mLaser, frontEnd->mRow, 1, frontEnd->mPage);
            fn_7FD7B92C(&frontEnd->mRing);
            fn_7FD7AC28(frontEnd->mRingObject);
            FrontEndGoTo(frontEnd, kScreenOptions, 1);
        }
    }
}

void GameSettingsSetup(FrontEnd* frontEnd) {
    AddText(frontEnd, "FrntEnd_opts_gameSettings_cockpitOn", true, 0.0f, 0.0f);
    frontEnd->mTextNode[frontEnd->mNumTexts] = 2;
    frontEnd->mNumTexts++;
    AddText(frontEnd, "FrntEnd_opts_gameSettings_enemyCamOn", true, 0.0f, 0.0f);
    frontEnd->mTextNode[frontEnd->mNumTexts] = 4;
    frontEnd->mNumTexts++;
    AddText(frontEnd, "FrntEnd_opts_gameSettings_rollOn", true, 0.0f, 0.0f);
    frontEnd->mTextNode[frontEnd->mNumTexts] = 6;
    frontEnd->mNumTexts++;
    AddText(frontEnd, "FrntEnd_opts_gameSettings_levelOn", true, 0.0f, 0.0f);
    frontEnd->mTextNode[frontEnd->mNumTexts] = 8;
    frontEnd->mNumTexts++;
    AddText(frontEnd, "FrntEnd_opts_gameSettings_crosshairOn", true, 0.0f, 0.0f);
    frontEnd->mTextNode[frontEnd->mNumTexts] = 10;
    frontEnd->mNumTexts++;
    AddText(frontEnd, "FrntEnd_opts_gameSettings_rumbleOn", true, 0.0f, 0.0f);
    frontEnd->mTextNode[frontEnd->mNumTexts] = 12;
    frontEnd->mNumTexts++;
    AddText(frontEnd, "FrntEnd_opts_gameSettings_restoreDefault", true, 0.0f, 0.0f);
    frontEnd->mTextNode[frontEnd->mNumTexts] = 16;
    frontEnd->mNumTexts++;
    AddText(frontEnd, "FrntEnd_opts_gameSettings_back", true, 0.0f, 0.0f);
    frontEnd->mTextNode[frontEnd->mNumTexts] = 14;
    frontEnd->mNumTexts++;
    AddText(frontEnd, "FrntEnd_opts_gameSettings_gameSettings", true, 0.0f, 0.0f);
    frontEnd->mTextNode[frontEnd->mNumTexts] = 1;
    fn_7FD3EA00(&frontEnd->mTexts[frontEnd->mNumTexts], 0, 0xEB, 0xD7, 0x7D, 0xFF);
    frontEnd->mNumTexts++;
    // The same rows when they are off
    frontEnd->mOtherRow[frontEnd->mNumTexts] = 0;
    AddText(frontEnd, "FrntEnd_opts_gameSettings_cockpitOff", true, 0.0f, 0.0f);
    frontEnd->mTextNode[frontEnd->mNumTexts] = 2;
    fn_7FD3EA00(&frontEnd->mTexts[frontEnd->mNumTexts], 0, 0xFF, 0xFF, 0xFF, 0xFF);
    frontEnd->mNumTexts++;
    frontEnd->mOtherRow[frontEnd->mNumTexts] = 1;
    AddText(frontEnd, "FrntEnd_opts_gameSettings_enemyCamOff", true, 0.0f, 0.0f);
    fn_7FD3EA00(&frontEnd->mTexts[frontEnd->mNumTexts], 0, 0xFF, 0xFF, 0xFF, 0xFF);
    frontEnd->mTextNode[frontEnd->mNumTexts] = 4;
    frontEnd->mNumTexts++;
    frontEnd->mOtherRow[frontEnd->mNumTexts] = 2;
    AddText(frontEnd, "FrntEnd_opts_gameSettings_rollOff", true, 0.0f, 0.0f);
    frontEnd->mTextNode[frontEnd->mNumTexts] = 6;
    fn_7FD3EA00(&frontEnd->mTexts[frontEnd->mNumTexts], 0, 0xFF, 0xFF, 0xFF, 0xFF);
    frontEnd->mNumTexts++;
    frontEnd->mOtherRow[frontEnd->mNumTexts] = 3;
    AddText(frontEnd, "FrntEnd_opts_gameSettings_levelOff", true, 0.0f, 0.0f);
    frontEnd->mTextNode[frontEnd->mNumTexts] = 8;
    fn_7FD3EA00(&frontEnd->mTexts[frontEnd->mNumTexts], 0, 0xFF, 0xFF, 0xFF, 0xFF);
    frontEnd->mNumTexts++;
    frontEnd->mOtherRow[frontEnd->mNumTexts] = 4;
    AddText(frontEnd, "FrntEnd_opts_gameSettings_crosshairOff", true, 0.0f, 0.0f);
    frontEnd->mTextNode[frontEnd->mNumTexts] = 10;
    fn_7FD3EA00(&frontEnd->mTexts[frontEnd->mNumTexts], 0, 0xFF, 0xFF, 0xFF, 0xFF);
    frontEnd->mNumTexts++;
    frontEnd->mOtherRow[frontEnd->mNumTexts] = 5;
    AddText(frontEnd, "FrntEnd_opts_gameSettings_rumbleOff", true, 0.0f, 0.0f);
    frontEnd->mTextNode[frontEnd->mNumTexts] = 12;
    fn_7FD3EA00(&frontEnd->mTexts[frontEnd->mNumTexts], 0, 0xFF, 0xFF, 0xFF, 0xFF);
    frontEnd->mNumTexts++;
    for (int i = 0; i < frontEnd->mNumTexts; i++) {
        if (i < 9) fn_7FD3E9B8(&frontEnd->mTexts[i], true);
    }
    GameSettingsShow(frontEnd, -1);
    frontEnd->mNumRows = 8;
    FrontEndMarkRow(frontEnd);
    FrontEndSetObjects(frontEnd, 9, 12, 24, false);
}

// Shows the text of a switch that fits.
static inline void ShowSwitch(FrontEnd* frontEnd, s32 row, u8 option) {
    if (gProgress.mOptions & option) {
        fn_7FD3E9B8(&frontEnd->mTexts[row], true);
        fn_7FD3E9B8(&frontEnd->mTexts[row + 9], false);
    } else {
        fn_7FD3E9B8(&frontEnd->mTexts[row], false);
        fn_7FD3E9B8(&frontEnd->mTexts[row + 9], true);
    }
}

void GameSettingsShow(FrontEnd* frontEnd, s32 row) {
    if (frontEnd->mFade) {
        fn_7FD3F260(frontEnd->mFade, false);
        frontEnd->mFade = 0;
    }
    ShowSwitch(frontEnd, 0, 1);
    ShowSwitch(frontEnd, 1, 2);
    ShowSwitch(frontEnd, 2, 4);
    ShowSwitch(frontEnd, 3, 8);
    ShowSwitch(frontEnd, 4, 0x10);
    ShowSwitch(frontEnd, 5, 0x20);
}

static inline bool IsOptionOff(u32 option) { return HasOption(option) ^ 1; }

void GameSettingsInput(FrontEnd* frontEnd) {
    if (frontEnd->mPressed & kButtonB) {
        fn_7FD5123C(kSoundBack, 0x40);
        fn_7FD77158(&frontEnd->mLaser, 7, 1, frontEnd->mPage);
        FrontEndGoTo(frontEnd, kScreenOptions, 2);
    } else if (frontEnd->mPressed & kButtonA && frontEnd->mRow == 6) {
        fn_7FD5123C(kSoundAccept, 0x40);
        frontEnd->mTextsFade = true;
        FrontEndGoTo(frontEnd, kScreenGameDefaults, 6);
    } else if (frontEnd->mPressed & kButtonA && frontEnd->mRow == 7) {
        fn_7FD5123C(kSoundAccept, 0x40);
        fn_7FD77158(&frontEnd->mLaser, frontEnd->mRow, 1, frontEnd->mPage);
        FrontEndGoTo(frontEnd, kScreenOptions, 2);
    } else if (frontEnd->mRow < 6 &&
               (frontEnd->mPressed & kButtonA || frontEnd->mPressed & (kButtonLeft | kButtonRight))) {
        fn_7FD5123C(kSoundAccept, 0x40);
        switch (frontEnd->mRow) {
        case 0:
            ProgressSetOption(&gProgress, IsOptionOff(1), 1);
            break;
        case 1:
            ProgressSetOption(&gProgress, IsOptionOff(2), 2);
            break;
        case 2:
            ProgressSetOption(&gProgress, IsOptionOff(4), 4);
            break;
        case 3:
            ProgressSetOption(&gProgress, IsOptionOff(8), 8);
            break;
        case 4:
            ProgressSetOption(&gProgress, IsOptionOff(0x10), 0x10);
            break;
        case 5:
            ProgressSetOption(&gProgress, IsOptionOff(0x20), 0x20);
            break;
        }
        GameSettingsShow(frontEnd, frontEnd->mRow);
    }
}

void GameDefaultsSetup(FrontEnd* frontEnd) {
    ConfirmDefaultsSetup(frontEnd, "FrntEnd_opts_gameSettings_gameSettings");
    fn_7FD3E9A4(&frontEnd->mTexts[0], 300.0f, 260.0f);
    fn_7FD3E9A4(&frontEnd->mTexts[1], 460.0f, 260.0f);
    fn_7FD3E9A4(&frontEnd->mTexts[2], 410.0f, 210.0f);
    TextSetUpBox(TextGetByName("FrntEnd_opts_gameSettings_restoreDefault"), &frontEnd->mTexts[3], true, 0.0f, 0.0f);
    frontEnd->mTextNode[3] = 16;
    TextSetUpBox(TextGetByName("FrntEnd_opts_gameSettings_gameSettings"), &frontEnd->mTexts[4], true, 0.0f, 0.0f);
    frontEnd->mTextNode[4] = 1;
    fn_7FD3EA00(&frontEnd->mTexts[4], 0, 0xEB, 0xD7, 0x7D, 0xFF);
}

void ConfirmDefaultsSetup(FrontEnd* frontEnd, const char* title) {
    frontEnd->mTextsFade = true;
    AddText(frontEnd, "FrntEnd_opts_confirm_yes", false, 200.0f, 250.0f);
    fn_7FD3E9C0(&frontEnd->mTexts[frontEnd->mNumTexts], 3);
    frontEnd->mNumTexts++;
    AddText(frontEnd, "FrntEnd_opts_confirm_no", false, 440.0f, 250.0f);
    fn_7FD3E9C0(&frontEnd->mTexts[frontEnd->mNumTexts], 0);
    frontEnd->mNumTexts++;
    AddText(frontEnd, "FrntEnd_opts_confirm_areYouSure", false, 320.0f, 180.0f);
    fn_7FD3E9C0(&frontEnd->mTexts[frontEnd->mNumTexts], 2);
    frontEnd->mNumTexts++;
    AddText(frontEnd, "FrntEnd_opts_confirm_restoreDefaultSettings", false, 320.0f, 370.0f);
    fn_7FD3E9C0(&frontEnd->mTexts[frontEnd->mNumTexts], 2);
    frontEnd->mNumTexts++;
    AddText(frontEnd, title, false, 320.0f, 70.0f);
    fn_7FD3EA00(&frontEnd->mTexts[frontEnd->mNumTexts], 0, 0xEB, 0xD7, 0x7D, 0xFF);
    fn_7FD3E9C0(&frontEnd->mTexts[frontEnd->mNumTexts], 2);
    frontEnd->mNumTexts++;
    for (int i = 0; i < frontEnd->mNumTexts; i++) {
        fn_7FD3E9B8(&frontEnd->mTexts[i], true);
        fn_7FD3EA1C(&frontEnd->mTexts[i], 0.8f * 0.8f);
    }
    frontEnd->mRow = 1;
    frontEnd->mNumRows = 2;
    frontEnd->mSideways = true;
    FrontEndMarkRow(frontEnd);
}

void GameDefaultsInput(FrontEnd* frontEnd) {
    if (frontEnd->mPressed & kButtonA) {
        if (frontEnd->mRow == 0) {
            fn_7FD5123C(kSoundGood, 0x40);
            ProgressResetOptions(&gProgress);
        } else {
            fn_7FD5123C(kSoundBad, 0x40);
        }
        FrontEndGoTo(frontEnd, kScreenGame, 6);
    } else if (frontEnd->mPressed & kButtonB) {
        fn_7FD5123C(kSoundBack, 0x40);
        FrontEndGoTo(frontEnd, kScreenGame, 6);
    }
}

void VideoSettingsSetup(FrontEnd* frontEnd) {
    FrontEndSetObjects(frontEnd, 10, 14, 24, false);
    fn_7FD76904(frontEnd);
    AddText(frontEnd, "FrntEnd_opts_videoSettings_progressive", true, 0.0f, 0.0f);
    frontEnd->mTextNode[frontEnd->mNumTexts] = 2;
    fn_7FD3EA00(&frontEnd->mTexts[frontEnd->mNumTexts], 0, 0xFF, 0xFF, 0xFF, 0xFF);
    fn_7FD77960(&frontEnd->mIcon[frontEnd->mNumTexts], 3);
    PlaceIcon(frontEnd, -4.0f, 19.0f);
    frontEnd->mNumTexts++;
    if (fn_8003D274()) {
        AddText(frontEnd, "FrntEnd_opts_videoSettings_restoreDefault", true, 0.0f, -47.0f);
        PlaceRow(frontEnd, 6, 7);
        PlaceIcon(frontEnd, -4.0f, 59.0f);
        frontEnd->mNumTexts++;
    }
    AddText(frontEnd, "FrntEnd_opts_videoSettings_back", true, 0.0f, -47.0f);
    PlaceRow(frontEnd, 4, 5);
    PlaceIcon(frontEnd, -4.0f, 59.0f);
    frontEnd->mNumTexts++;
    AddText(frontEnd, "FrntEnd_opts_videoSettings_videoSettings", true, 0.0f, 47.0f);
    frontEnd->mTextNode[frontEnd->mNumTexts] = 1;
    fn_7FD3EA00(&frontEnd->mTexts[frontEnd->mNumTexts], 0, 0xEB, 0xD7, 0x7D, 0xFF);
    frontEnd->mNumTexts++;
    AddText(frontEnd, "FrntEnd_opts_videoSettings_interlace", true, 0.0f, 0.0f);
    frontEnd->mTextNode[frontEnd->mNumTexts] = 2;
    fn_7FD3EA00(&frontEnd->mTexts[frontEnd->mNumTexts], 0, 0xFF, 0xFF, 0xFF, 0xFF);
    frontEnd->mNumTexts++;
    for (int i = 0; i < frontEnd->mNumTexts; i++) fn_7FD3E9B8(&frontEnd->mTexts[i], true);
    if (!fn_8003D274()) {
        frontEnd->mFirstRow = 1;
        frontEnd->mNumRows = 2;
        frontEnd->mRow = 1;
    } else {
        frontEnd->mNumRows = 3;
        frontEnd->mOtherRow[4] = 0;
    }
    VideoSettingsShow(frontEnd);
    FrontEndMarkRow(frontEnd);
}

// Progressive or interlaced; gray without the cable for the first.
static inline void ShowVideoMode(FrontEnd* frontEnd) {
    if (fn_8003D274()) {
        if (SysIsProgressive()) {
            fn_7FD3E9B8(&frontEnd->mTexts[0], true);
            fn_7FD3E9B8(&frontEnd->mTexts[frontEnd->mNumRows + 1], false);
        } else {
            fn_7FD3E9B8(&frontEnd->mTexts[0], false);
            fn_7FD3E9B8(&frontEnd->mTexts[frontEnd->mNumRows + 1], true);
        }
    } else {
        fn_7FD3E9B8(&frontEnd->mTexts[0], false);
        fn_7FD3E9B8(&frontEnd->mTexts[frontEnd->mNumRows + 1], true);
        fn_7FD3EA00(&frontEnd->mTexts[frontEnd->mNumRows + 1], 0, 0x80, 0x80, 0x80, 0xFF);
    }
}

void VideoSettingsShow(FrontEnd* frontEnd) { ShowVideoMode(frontEnd); }

void VideoSettingsInput(FrontEnd* frontEnd) {
    if (frontEnd->mPressed & kButtonB) {
        fn_7FD5123C(kSoundBack, 0x40);
        fn_7FD77158(&frontEnd->mLaser, frontEnd->mNumRows - 1, 1, frontEnd->mPage);
        FrontEndGoTo(frontEnd, kScreenOptions, 3);
    } else if (frontEnd->mPressed & kButtonA && frontEnd->mRow == frontEnd->mNumRows - 2) {
        fn_7FD5123C(kSoundAccept, 0x40);
        frontEnd->mTextsFade = true;
        FrontEndGoTo(frontEnd, kScreenVideoDefaults, 1);
    } else if (frontEnd->mPressed & kButtonA && frontEnd->mRow == frontEnd->mNumRows - 1) {
        fn_7FD5123C(kSoundAccept, 0x40);
        fn_7FD77158(&frontEnd->mLaser, frontEnd->mNumRows - 1, 1, frontEnd->mPage);
        FrontEndGoTo(frontEnd, kScreenOptions, 3);
    } else if (frontEnd->mPressed & kButtonA || frontEnd->mPressed & (kButtonLeft | kButtonRight)) {
        fn_7FD5123C(kSoundAccept, 0x40);
        switch (frontEnd->mRow) {
        case 0:
            if (!SysIsProgressive()) {
                VideoSetProgressive(true);
                SysSetProgressive(true);
                LogPrintf("VIDEO: Temporarely switching to progressive mode\n");
                frontEnd->mTextsFade = true;
                FrontEndGoTo(frontEnd, kScreenVideoConfirm, 0);
            } else {
                ProgressSetProgressive(&gProgress, false);
                VideoSetProgressive(false);
                SysSetProgressive(false);
            }
            break;
        }
        ShowVideoMode(frontEnd);
    }
}

void VideoConfirmSetup(FrontEnd* frontEnd) {
    frontEnd->mDelay = 5.0f;
    frontEnd->mNextScreen = kScreenVideoBack;
    frontEnd->mNextRow = 0;
    frontEnd->mTextsFade = true;
    AddText(frontEnd, "FrntEnd_opts_videoSettings_confirm_yes", false, 100.0f, 290.0f);
    fn_7FD3E9C0(&frontEnd->mTexts[frontEnd->mNumTexts], 3);
    fn_7FD3EA1C(&frontEnd->mTexts[frontEnd->mNumTexts], 0.8f * 0.8f);
    frontEnd->mNumTexts++;
    AddText(frontEnd, "FrntEnd_opts_videoSettings_confirm_no", false, 250.0f, 290.0f);
    fn_7FD3E9C0(&frontEnd->mTexts[frontEnd->mNumTexts], 0);
    fn_7FD3EA1C(&frontEnd->mTexts[frontEnd->mNumTexts], 0.8f * 0.8f);
    frontEnd->mNumTexts++;
    AddText(frontEnd, "FrntEnd_opts_videoSettings_videoSettings", true, 0.0f, 47.0f);
    frontEnd->mTextNode[frontEnd->mNumTexts] = 1;
    fn_7FD3EA00(&frontEnd->mTexts[frontEnd->mNumTexts], 0, 0xEB, 0xD7, 0x7D, 0xFF);
    frontEnd->mNumTexts++;
    AddText(frontEnd, "FrntEnd_opts_videoSettings_confirm_confirmProgressive", false, 0.0f, 90.0f);
    frontEnd->mTextNode[frontEnd->mNumTexts] = 1;
    fn_7FD3EA1C(&frontEnd->mTexts[frontEnd->mNumTexts], 0.8f * 0.8f);
    frontEnd->mNumTexts++;
    for (int i = 0; i < frontEnd->mNumTexts; i++) fn_7FD3E9B8(&frontEnd->mTexts[i], true);
    frontEnd->mRow = 1;
    frontEnd->mNumRows = 2;
    frontEnd->mSideways = true;
    FrontEndMarkRow(frontEnd);
}

void VideoDefaultsSetup(FrontEnd* frontEnd) {
    ConfirmDefaultsSetup(frontEnd, "Frntend_opts_videoSettings_videoSettings");
    fn_7FD3E9A4(&frontEnd->mTexts[0], 90.0f, 260.0f);
    fn_7FD3E9A4(&frontEnd->mTexts[1], 250.0f, 260.0f);
    fn_7FD3E9A4(&frontEnd->mTexts[2], 135.0f, 205.0f);
    TextSetUpBox(TextGetByName("FrntEnd_opts_videoSettings_restoreDefault"), &frontEnd->mTexts[3], true, 0.0f, 0.0f);
    frontEnd->mTextNode[3] = 6;
    TextSetUpBox(TextGetByName("FrntEnd_opts_videoSettings_videoSettings"), &frontEnd->mTexts[4], true, 0.0f, 47.0f);
    frontEnd->mTextNode[4] = 1;
    fn_7FD3EA00(&frontEnd->mTexts[4], 0, 0xEB, 0xD7, 0x7D, 0xFF);
}

void VideoDefaultsInput(FrontEnd* frontEnd) {
    if (frontEnd->mPressed & kButtonA) {
        if (frontEnd->mRow == 0) {
            fn_7FD5123C(kSoundGood, 0x40);
            fn_7FD578A8(&gProgress);
        } else {
            fn_7FD5123C(kSoundBad, 0x40);
        }
        FrontEndGoTo(frontEnd, kScreenVideo, 1);
    } else if (frontEnd->mPressed & kButtonB) {
        fn_7FD5123C(kSoundBack, 0x40);
        FrontEndGoTo(frontEnd, kScreenVideo, 1);
    }
}

void VideoConfirmInput(FrontEnd* frontEnd) {
    if (frontEnd->mPressed & kButtonB) {
        fn_7FD5123C(kSoundBack, 0x40);
    back:
        FrontEndGoTo(frontEnd, kScreenVideoBack, 0);
    } else if (frontEnd->mPressed & kButtonA) {
        if (frontEnd->mRow == 0) {
            fn_7FD5123C(kSoundGood, 0x40);
            ProgressSetProgressive(&gProgress, true);
            LogPrintf("VIDEO: User confirmed progressive mode\n");
            FrontEndGoTo(frontEnd, kScreenVideo, 0);
        } else {
            fn_7FD5123C(kSoundBad, 0x40);
            goto back;
        }
    }
}

void VideoFallBackSetup(FrontEnd* frontEnd) {
    LogPrintf("VIDEO: Emergency fallback to interlaced mode\n");
    VideoSetProgressive(false);
    SysSetProgressive(false);
    FrontEndGoTo(frontEnd, kScreenVideo, 0);
}

void SoundSettingsSetup(FrontEnd* frontEnd) {
    AddText(frontEnd, "FrntEnd_opts_soundSettings_musicVolume", true, 0.0f, 0.0f);
    frontEnd->mTextNode[frontEnd->mNumTexts] = 5;
    frontEnd->mNumTexts++;
    AddText(frontEnd, "FrntEnd_opts_soundSettings_fxVolume", true, 0.0f, 0.0f);
    frontEnd->mTextNode[frontEnd->mNumTexts] = 7;
    frontEnd->mNumTexts++;
    AddText(frontEnd, "FrntEnd_opts_soundSettings_speechVolume", true, 0.0f, 0.0f);
    frontEnd->mTextNode[frontEnd->mNumTexts] = 9;
    frontEnd->mNumTexts++;
    AddText(frontEnd, "FrntEnd_opts_soundSettings_mono", true, 0.0f, 0.0f);
    frontEnd->mTextNode[frontEnd->mNumTexts] = 11;
    frontEnd->mNumTexts++;
    AddText(frontEnd, "FrntEnd_opts_soundSettings_restoreDefault", true, 0.0f, 0.0f);
    frontEnd->mTextNode[frontEnd->mNumTexts] = 13;
    frontEnd->mNumTexts++;
    AddText(frontEnd, "FrntEnd_opts_soundSettings_back", true, 0.0f, 0.0f);
    frontEnd->mTextNode[frontEnd->mNumTexts] = 15;
    frontEnd->mNumTexts++;
    AddText(frontEnd, "FrntEnd_opts_soundSettings_soundSettings", true, 0.0f, 0.0f);
    frontEnd->mTextNode[frontEnd->mNumTexts] = 4;
    fn_7FD3EA00(&frontEnd->mTexts[frontEnd->mNumTexts], 0, 0xEB, 0xD7, 0x7D, 0xFF);
    frontEnd->mNumTexts++;
    frontEnd->mOtherRow[frontEnd->mNumTexts] = 3;
    AddText(frontEnd, "FrntEnd_opts_soundSettings_stereo", true, 0.0f, 0.0f);
    frontEnd->mTextNode[frontEnd->mNumTexts] = 11;
    fn_7FD3EA00(&frontEnd->mTexts[frontEnd->mNumTexts], 0, 0xFF, 0xFF, 0xFF, 0xFF);
    frontEnd->mNumTexts++;
    for (int i = 0; i < frontEnd->mNumTexts; i++) fn_7FD3E9B8(&frontEnd->mTexts[i], true);
    frontEnd->mNumRows = 6;
    SoundSettingsShow(frontEnd);
    FrontEndMarkRow(frontEnd);
    FrontEndSetObjects(frontEnd, 11, 11, 24, false);
}

static inline void ShowSoundMode(FrontEnd* frontEnd) {
    if (gProgress.mSound.mMode) {
        fn_7FD3E9B8(&frontEnd->mTexts[3], false);
        fn_7FD3E9B8(&frontEnd->mTexts[7], true);
    } else {
        fn_7FD3E9B8(&frontEnd->mTexts[3], true);
        fn_7FD3E9B8(&frontEnd->mTexts[7], false);
    }
}

void SoundSettingsShow(FrontEnd* frontEnd) { ShowSoundMode(frontEnd); }

static inline const u8& Volume(const Progress* progress, s32 which) { return progress->mSound.mVolumes[which]; }

void SoundSettingsInput(FrontEnd* frontEnd) {
    if (frontEnd->mPressed & kButtonB) {
        fn_7FD5123C(kSoundBack, 0x40);
        fn_7FD77158(&frontEnd->mLaser, 5, 1, frontEnd->mPage);
        FrontEndGoTo(frontEnd, kScreenOptions, 4);
    } else if (frontEnd->mRow == 3) {
        if (frontEnd->mPressed & (kButtonA | kButtonLeft | kButtonRight)) {
            fn_7FD5123C(kSoundAccept, 0x40);
            ProgressSetSoundMode(&gProgress, gProgress.mSound.mMode ^ 1);
            ShowSoundMode(frontEnd);
        }
    } else if (frontEnd->mPressed & kButtonA) {
        fn_7FD5123C(kSoundAccept, 0x40);
        if (frontEnd->mRow < 3) {
            // One of the volumes: its bar opens over the row
            frontEnd->mKeepsIcons = true;
            frontEnd->x04_ = frontEnd->mRow;
            frontEnd->x08_ = Volume(&gProgress, frontEnd->x04_);
            frontEnd->mTextsFade = false;
            FrontEndGoTo(frontEnd, kScreenVolume, 0);
        } else if (frontEnd->mRow == 4) {
            frontEnd->mTextsFade = true;
            FrontEndGoTo(frontEnd, kScreenSoundDefaults, 4);
        } else if (frontEnd->mRow == 5) {
            fn_7FD77158(&frontEnd->mLaser, 5, 1, frontEnd->mPage);
            FrontEndGoTo(frontEnd, kScreenOptions, 4);
        }
    }
}

void VolumeSetup(FrontEnd* frontEnd) {
    AddText(frontEnd, "FrntEnd_opts_soundSettings_musicVolume", true, 0.0f, 0.0f);
    frontEnd->mTextNode[frontEnd->mNumTexts] = 5;
    frontEnd->mNumTexts++;
    AddText(frontEnd, "FrntEnd_opts_soundSettings_fxVolume", true, 0.0f, 0.0f);
    frontEnd->mTextNode[frontEnd->mNumTexts] = 7;
    frontEnd->mNumTexts++;
    AddText(frontEnd, "FrntEnd_opts_soundSettings_speechVolume", true, 0.0f, 0.0f);
    frontEnd->mTextNode[frontEnd->mNumTexts] = 9;
    frontEnd->mNumTexts++;
    AddText(frontEnd, "FrntEnd_opts_soundSettings_restoreDefault", true, 0.0f, 0.0f);
    frontEnd->mTextNode[frontEnd->mNumTexts] = 13;
    frontEnd->mNumTexts++;
    if (gProgress.mSound.mMode) {
        AddText(frontEnd, "FrntEnd_opts_soundSettings_stereo", true, 0.0f, 0.0f);
    } else {
        AddText(frontEnd, "FrntEnd_opts_soundSettings_mono", true, 0.0f, 0.0f);
    }
    frontEnd->mTextNode[frontEnd->mNumTexts] = 11;
    frontEnd->mNumTexts++;
    AddText(frontEnd, "FrntEnd_opts_soundSettings_back", true, 0.0f, 0.0f);
    frontEnd->mTextNode[frontEnd->mNumTexts] = 15;
    frontEnd->mNumTexts++;
    AddText(frontEnd, "FrntEnd_opts_soundSettings_soundSettings", true, 0.0f, 0.0f);
    frontEnd->mTextNode[frontEnd->mNumTexts] = 4;
    fn_7FD3EA00(&frontEnd->mTexts[frontEnd->mNumTexts], 0, 0xEB, 0xD7, 0x7D, 0xFF);
    frontEnd->mNumTexts++;
    for (int i = 0; i < frontEnd->mNumTexts; i++) fn_7FD3E9B8(&frontEnd->mTexts[i], true);
    fn_7FD3E9B8(&frontEnd->mTexts[frontEnd->x04_], false);
    ShowSoundMode(frontEnd);
    FrontEndMarkRow(frontEnd);
    frontEnd->mBarShows = true;
    frontEnd->mBarY = 126.0f - 27.0f * frontEnd->x04_ - 15.0f;
    VolumePause(true, true);
    frontEnd->mVolumeMoved = false;
}

void VolumeInput(FrontEnd* frontEnd) {
    bool moved = false;
    if (frontEnd->mPressed & kButtonB || frontEnd->mPressed & kButtonA) {
        VolumePause(false, false);
        if (frontEnd->mPressed & kButtonA) {
            ProgressSetVolume(&gProgress, frontEnd->x04_, frontEnd->x08_);
            fn_7FD5123C(kSoundAccept, 0x40);
        } else {
            ProgressApplyVolumes(&gProgress);
            fn_7FD5123C(kSoundBack, 0x40);
        }
        FrontEndGoTo(frontEnd, kScreenSound, frontEnd->x04_);
        frontEnd->mBarShows = false;
    } else if (frontEnd->mHeld & kButtonLeft) {
        frontEnd->x08_ -= 2;
        if (frontEnd->x08_ < 0) frontEnd->x08_ = 0;
        moved = true;
    } else if (frontEnd->mHeld & kButtonRight) {
        frontEnd->x08_ += 2;
        if (frontEnd->x08_ > 127) frontEnd->x08_ = 127;
        moved = true;
    }
    frontEnd->mBarLevel = 1.0f / 127.0f * frontEnd->x08_;
    if (moved) {
        f32 music = -1.0f;
        f32 effects = -1.0f;
        f32 speech = -1.0f;
        switch (frontEnd->x04_) {
        case 0:
            music = frontEnd->mBarLevel;
            break;
        case 1:
            effects = frontEnd->mBarLevel;
            break;
        case 2:
            speech = frontEnd->mBarLevel;
            break;
        }
        VolumeSetOptions(music, effects, speech);
    }
    // Lets the volume be heard once the bar stops
    if (!moved && frontEnd->mVolumeMoved) {
        switch (frontEnd->x04_) {
        case 0:
            VolumeTestMusic();
            break;
        case 1:
            VolumeTestEffects();
            break;
        case 2:
            VolumeTestVoices();
            break;
        }
    }
    frontEnd->mVolumeMoved = moved;
}

void SoundDefaultsSetup(FrontEnd* frontEnd) {
    ConfirmDefaultsSetup(frontEnd, "FrntEnd_opts_soundSettings_soundSettings");
    fn_7FD3E9A4(&frontEnd->mTexts[0], 190.0f, 260.0f);
    fn_7FD3E9A4(&frontEnd->mTexts[1], 350.0f, 260.0f);
    fn_7FD3E9A4(&frontEnd->mTexts[2], 235.0f, 210.0f);
    TextSetUpBox(TextGetByName("FrntEnd_opts_soundSettings_restoreDefault"), &frontEnd->mTexts[3], true, 0.0f, 0.0f);
    frontEnd->mTextNode[3] = 13;
    TextSetUpBox(TextGetByName("FrntEnd_opts_soundSettings_soundSettings"), &frontEnd->mTexts[4], true, 0.0f, 0.0f);
    frontEnd->mTextNode[4] = 4;
    fn_7FD3EA00(&frontEnd->mTexts[4], 0, 0xEB, 0xD7, 0x7D, 0xFF);
}

void SoundDefaultsInput(FrontEnd* frontEnd) {
    if (frontEnd->mPressed & kButtonA) {
        if (frontEnd->mRow == 0) {
            fn_7FD5123C(kSoundGood, 0x40);
            ProgressResetSound(&gProgress);
        } else {
            fn_7FD5123C(kSoundBad, 0x40);
        }
        FrontEndGoTo(frontEnd, kScreenSound, 4);
    } else if (frontEnd->mPressed & kButtonB) {
        fn_7FD5123C(kSoundBack, 0x40);
        FrontEndGoTo(frontEnd, kScreenSound, 4);
    }
}

void SpecialFeaturesSetup(FrontEnd* frontEnd) {
    frontEnd->mNumRows = 1;
    f32 y = 0.0f;
    f32 commentaryY;
    f32 aceY;
    frontEnd->mCommentaryOff = -1;
    frontEnd->mAceOff = -1;
    AddText(frontEnd, "FrntEnd_opts_specialFeatures_audioTest", true, 0.0f, y);
    frontEnd->mTextNode[frontEnd->mNumTexts] = 4;
    PlaceIcon(frontEnd, 3.0f, 0.0f);
    frontEnd->mNumTexts++;
    frontEnd->mNumRows++;
    y += 30.0f;
    AddText(frontEnd, "FrntEnd_opts_specialFeatures_teaserTrailer", true, 0.0f, y);
    frontEnd->mTextNode[frontEnd->mNumTexts] = 4;
    PlaceIcon(frontEnd, 1.0f, 0.0f);
    frontEnd->mNumTexts++;
    frontEnd->mNumRows++;
    y += 30.0f;
    if (gProgress.mUnlocks & 0x2) {
        AddText(frontEnd, "FrntEnd_opts_specialFeatures_makingOf", true, 0.0f, y);
        frontEnd->mTextNode[frontEnd->mNumTexts] = 4;
        PlaceIcon(frontEnd, 3.0f, 0.0f);
        frontEnd->mNumTexts++;
        frontEnd->mNumRows++;
        y += 30.0f;
    }
    if (gProgress.mUnlocks & 0x8) {
        AddText(frontEnd, "FrntEnd_opts_specialFeatures_developerCommentaryOff", true, 0.0f, y);
        frontEnd->mTextNode[frontEnd->mNumTexts] = 4;
        PlaceIcon(frontEnd, 1.0f, 0.0f);
        commentaryY = y;
        frontEnd->mCommentaryOff = frontEnd->mNumTexts;
        frontEnd->mNumTexts++;
        frontEnd->mNumRows++;
        y += 30.0f;
    }
    if (gProgress.mUnlocks & 0x40) {
        AddText(frontEnd, "FrntEnd_opts_specialFeatures_aceModeOff", true, 0.0f, y);
        frontEnd->mTextNode[frontEnd->mNumTexts] = 4;
        PlaceIcon(frontEnd, 1.0f, 0.0f);
        aceY = y;
        frontEnd->mAceOff = frontEnd->mNumTexts;
        frontEnd->mNumTexts++;
        frontEnd->mNumRows++;
        y += 30.0f;
    }
    if (gProgress.mUnlocks & 0x20) {
        AddText(frontEnd, "FrntEnd_opts_specialFeatures_musicMenu", true, 0.0f, y);
        frontEnd->mTextNode[frontEnd->mNumTexts] = 4;
        frontEnd->mNumTexts++;
        frontEnd->mNumRows++;
        y += 30.0f;
    }
    if (gProgress.mUnlocks & 0x10) {
        AddText(frontEnd, "FrntEnd_opts_specialFeatures_artGallery", true, 0.0f, y);
        frontEnd->mTextNode[frontEnd->mNumTexts] = 4;
        PlaceIcon(frontEnd, 3.0f, 0.0f);
        frontEnd->mNumTexts++;
        frontEnd->mNumRows++;
        y += 30.0f;
    }
    if (gProgress.mUnlocks & 0x1) {
        AddText(frontEnd, "FrntEnd_opts_specialFeatures_playCredits", true, 0.0f, y);
        frontEnd->mTextNode[frontEnd->mNumTexts] = 4;
        frontEnd->mNumTexts++;
        frontEnd->mNumRows++;
        y += 30.0f;
    }
    AddText(frontEnd, "FrntEnd_opts_specialFeatures_back", true, 0.0f, 0.0f);
    frontEnd->mTextNode[frontEnd->mNumTexts] = 6;
    PlaceIcon(frontEnd, 2.0f, 0.0f);
    frontEnd->mNumTexts++;
    // The next one to be unlocked, in gray
    if (!(gProgress.mUnlocks & 2)) {
        AddText(frontEnd, "FrntEnd_opts_specialFeatures_makingOf", true, 0.0f, y);
        fn_7FD3EA00(&frontEnd->mTexts[frontEnd->mNumTexts], 0, 0x80, 0x80, 0x80, 0xFF);
        frontEnd->mTextNode[frontEnd->mNumTexts] = 4;
        frontEnd->mNumTexts++;
    } else if (!(gProgress.mUnlocks & 8)) {
        AddText(frontEnd, "FrntEnd_opts_specialFeatures_developerCommentaryOff", true, 0.0f, y);
        fn_7FD3EA00(&frontEnd->mTexts[frontEnd->mNumTexts], 0, 0x80, 0x80, 0x80, 0xFF);
        frontEnd->mTextNode[frontEnd->mNumTexts] = 4;
        frontEnd->mNumTexts++;
    } else if (!(gProgress.mUnlocks & 0x40)) {
        AddText(frontEnd, "FrntEnd_opts_specialFeatures_aceModeOff", true, 0.0f, y);
        fn_7FD3EA00(&frontEnd->mTexts[frontEnd->mNumTexts], 0, 0x80, 0x80, 0x80, 0xFF);
        frontEnd->mTextNode[frontEnd->mNumTexts] = 4;
        frontEnd->mNumTexts++;
    }
    AddText(frontEnd, "FrntEnd_opts_specialFeatures_specialFeatures", true, 0.0f, 0.0f);
    frontEnd->mTextNode[frontEnd->mNumTexts] = 3;
    fn_7FD3EA00(&frontEnd->mTexts[frontEnd->mNumTexts], 0, 0xEB, 0xD7, 0x7D, 0xFF);
    frontEnd->mNumTexts++;
    if (gProgress.mUnlocks & 0x8) {
        frontEnd->mOtherRow[frontEnd->mNumTexts] = frontEnd->mCommentaryOff;
        AddText(frontEnd, "FrntEnd_opts_specialFeatures_developerCommentaryOn", true, 0.0f, commentaryY);
        frontEnd->mTextNode[frontEnd->mNumTexts] = 4;
        frontEnd->mCommentaryOn = frontEnd->mNumTexts;
        frontEnd->mNumTexts++;
    }
    if (gProgress.mUnlocks & 0x40) {
        frontEnd->mOtherRow[frontEnd->mNumTexts] = frontEnd->mAceOff;
        AddText(frontEnd, "FrntEnd_opts_specialFeatures_aceModeOn", true, 0.0f, aceY);
        frontEnd->mTextNode[frontEnd->mNumTexts] = 4;
        frontEnd->mAceOn = frontEnd->mNumTexts;
        frontEnd->mNumTexts++;
    }
    for (int i = 0; i < frontEnd->mNumTexts; i++) fn_7FD3E9B8(&frontEnd->mTexts[i], true);
    SpecialFeaturesShow(frontEnd);
    FrontEndMarkRow(frontEnd);
    FrontEndSetObjects(frontEnd, 12, 12, 24, false);
    fn_7FD7695C(frontEnd, 21);
}

// The developers' commentary and the ace mode, on or off.
static inline void ShowSpecialSwitches(FrontEnd* frontEnd) {
    if (frontEnd->mCommentaryOff != -1) {
        if (gProgress.mUnlocks & 0x100) {
            fn_7FD3E9B8(&frontEnd->mTexts[frontEnd->mCommentaryOff], false);
            fn_7FD3E9B8(&frontEnd->mTexts[frontEnd->mCommentaryOn], true);
        } else {
            fn_7FD3E9B8(&frontEnd->mTexts[frontEnd->mCommentaryOff], true);
            fn_7FD3E9B8(&frontEnd->mTexts[frontEnd->mCommentaryOn], false);
        }
    }
    if (frontEnd->mAceOff != -1) {
        if (gProgress.mUnlocks & 0x200) {
            fn_7FD3E9B8(&frontEnd->mTexts[frontEnd->mAceOff], false);
            fn_7FD3E9B8(&frontEnd->mTexts[frontEnd->mAceOn], true);
        } else {
            fn_7FD3E9B8(&frontEnd->mTexts[frontEnd->mAceOff], true);
            fn_7FD3E9B8(&frontEnd->mTexts[frontEnd->mAceOn], false);
        }
    }
}

void SpecialFeaturesShow(FrontEnd* frontEnd) { ShowSpecialSwitches(frontEnd); }

static inline long Row(const FrontEnd* frontEnd) { return frontEnd->mRow; }
static inline s32 LastRow(const FrontEnd* frontEnd) { return frontEnd->mNumRows - 1; }

void SpecialFeaturesInput(FrontEnd* frontEnd) {
    if (frontEnd->mPressed & kButtonB) {
        fn_7FD5123C(kSoundBack, 0x40);
        fn_7FD77158(&frontEnd->mLaser, frontEnd->mNumRows - 1, 1, frontEnd->mPage);
        FrontEndGoTo(frontEnd, kScreenOptions, 5);
        return;
    }
    // The feature of the row: those that are still locked have none
    s8 feature = frontEnd->mRow;
    if (feature >= 2 && !(gProgress.mUnlocks & 2)) feature++;
    if (feature >= 3 && !(gProgress.mUnlocks & 8)) feature++;
    if (feature >= 4 && !(gProgress.mUnlocks & 0x40)) feature++;
    if (feature >= 5 && !(gProgress.mUnlocks & 0x20)) feature++;
    if (feature >= 6 && !(gProgress.mUnlocks & 0x10)) feature++;
    if (feature >= 7 && !(gProgress.mUnlocks & 1)) feature++;
    if (frontEnd->mPressed & (kButtonA | kButtonLeft | kButtonRight)) {
        if (feature == 3) {
            fn_7FD5123C(kSoundAccept, 0x40);
            ToggleUnlock(0x100);
            ShowSpecialSwitches(frontEnd);
        } else if (feature == 4) {
            fn_7FD5123C(kSoundAccept, 0x40);
            ToggleUnlock(0x200);
            ShowSpecialSwitches(frontEnd);
        }
    }
    if (frontEnd->mPressed & kButtonA) {
        fn_7FD5123C(kSoundAccept, 0x40);
        if (Row(frontEnd) == LastRow(frontEnd)) {
            fn_7FD77158(&frontEnd->mLaser, LastRow(frontEnd), 1, frontEnd->mPage);
            FrontEndGoTo(frontEnd, kScreenOptions, 5);
        } else if (feature == 7) {
            fn_7FD77158(&frontEnd->mLaser, frontEnd->mRow, 1, frontEnd->mPage);
            frontEnd->mPictureFades = true;
            frontEnd->mObjectsLeave = true;
            lbl_800962F1 = true;
            FrontEndGoTo(frontEnd, kScreenCredits, 0);
        } else if (feature == 0) {
            fn_7FD77158(&frontEnd->mLaser, frontEnd->mRow, 1, frontEnd->mPage);
            frontEnd->mPictureFades = true;
            frontEnd->mObjectsLeave = true;
            FrontEndGoTo(frontEnd, kScreenAudioTest, 0);
        } else if (feature == 1 || feature == 2) {
            fn_7FD77158(&frontEnd->mLaser, frontEnd->mRow, 1, frontEnd->mPage);
            frontEnd->mObjectsLeave = true;
            frontEnd->x35_ = 0;
            if (feature == 1) {
                frontEnd->x04_ = 2;
            } else {
                frontEnd->x04_ = 1;
            }
            FrontEndGoTo(frontEnd, kScreenMovie, 0);
        } else if (feature == 5 || feature == 6) {
            fn_7FD77158(&frontEnd->mLaser, frontEnd->mRow, 1, frontEnd->mPage);
            frontEnd->mObjectsLeave = true;
            frontEnd->x35_ = 0;
            if (feature == 5) {
                frontEnd->x04_ = 0;
            } else {
                frontEnd->x04_ = 1;
            }
            FrontEndGoTo(frontEnd, kScreenGallery, 0);
        }
    }
}
