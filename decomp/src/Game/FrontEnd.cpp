#include "Game/FrontEnd.hpp"

#include "Engine/Font.hpp"
#include "Engine/LevelRenderer.hpp"
#include "Engine/Math.hpp"
#include "Engine/MoviePlayer.hpp"
#include "Engine/Placement.hpp"
#include "Engine/ScreenFade.hpp"
#include "Engine/TextBox.hpp"
#include "Engine/Vec.hpp"
#include "Engine/Video.hpp"
#include "Game/Controls.hpp"
#include "Game/CraftCamera.hpp"
#include "Game/CraftUpgrades.hpp"
#include "Game/Demo.hpp"
#include "Game/Game.hpp"
#include "Game/MissionTables.hpp"
#include "Game/Music.hpp"
#include "Game/ObjectRegistry.hpp"
#include "Game/Packages.hpp"
#include "Game/Picture.hpp"
#include "Game/Progress.hpp"
#include "Game/Sounds.hpp"
#include "Game/Stats.hpp"
#include "Game/Text.hpp"
#include "Sdk/GX.hpp"
#include "System/Arrays.hpp"
#include "System/Heap.hpp"
#include "System/Random.hpp"
#include "System/Runtime.hpp"

extern const char* lbl_7FDE232C[9];         // the resources of FrontEnd::mTextures
extern const char* lbl_7FDE2BF8[20];        // the movies behind the menu
extern const char* lbl_800959E8[2];         // the resources of FrontEndWipe::mFiles
#ifdef __MWERKS__
u8 lbl_7FDE22C8[0x64] = {0};                // the data of the file's start; what is in it doesn't matter here
const char* lbl_7FDE232C[9] = {0};
u8 lbl_7FDE2350[0x8A8] = {0};
const char* lbl_7FDE2BF8[20] = {0};
u8 lbl_7FDE2C48[0x528] = {0};
FrontEndStep lbl_7FDE3170[kNumScreens] = {0};
#endif

void* fn_7FD3E13C(TextBox* box);                              // its constructor, which C++ gives no address of

// What new and delete are in the game; its compiler looks for null after new by itself.
#ifdef __MWERKS__
#define NEW                                                                                                                      \
    static void* operator new(unsigned long size);                                                                               \
    static void operator delete(void* it);
#else
#define NEW                                                                                                                      \
    static void* operator new(unsigned long size) noexcept { return MemNew(size); }                                              \
    static void operator delete(void* it) { MemDelete(it); }
#endif

// Memory for something that was taken out.
struct FrontEndUnused {
    FrontEndUnused() {
        x08_ = false;
        x09_ = false;
        x28_ = 0;
        Put(&mMemory, New(0xA000));
        Put(&mMore, New(0x2000));
    }
    ~FrontEndUnused() {
        Give(&mMemory);
        Give(&mMore);
    }
    static void Put(void** to, void* memory) {
        void** const at = to;
        *at = memory;
    }
    static void* New(u32 size) { return HeapAlloc(size, 0); }
    static void* Of(void** it) { return *it; }
    static void Drop(void* it) {
        void* const memory = it;
        HeapFree(memory);
    }
    static void Give(void** it) { Drop(Of(it)); }
    NEW

    void* mMemory;
    void* mMore;                    // +0x04
    bool x08_;
    bool x09_;
    u8 x0a_[0x1E];
    s32 x28_;                       // +0x28
    u8 x2c_[0x94];
};
CHECK_SIZEOF(FrontEndUnused, 0xC0);

// What FrontEnd's kinds of objects are when there is none, and mNext... when it stays the same.
enum {
    kNoMenu = 30,
    kKeepMenu,
    kNoBack = 22,
    kKeepBack,
    kAnyBack,                       // only for FrontEndSetObjects
    kNoThird = 10,
    kAnyThird11,                    // to 14, only for FrontEndSetObjects: one of two each
    kAnyThird12,
    kAnyThird13,
    kAnyThird14,
    kKeepThird,
    kNoPicture = 2,
    kKeepPicture,
    kKeepClip = 20,
    kNoWipe = 3,
    kFirstMenu = 5,                 // of the kinds with an object
    kFirstBack = 14
};

FrontEnd* lbl_800962E8;
extern FrontEndUnused* lbl_800962E0;
extern u8 lbl_800962EC;             // the level before the front end
// The mission's results, kept while its credits or movie run.
extern f32 lbl_800962FC;            // Stats::mTime
extern f32 lbl_80096300;            // and so on
extern u32 lbl_80096304;
extern u32 lbl_80096308;
extern u32 lbl_8009630C;
extern u32 lbl_80096310;
extern u32 lbl_80096314;
extern u32 lbl_80096318;
extern u32 lbl_8009631C;
extern s32 lbl_80096320;
extern u8 lbl_80096324[7];          // NewUpgradesGet

void FrontEndReset();

void FrontEndUnusedNew() { lbl_800962E0 = new FrontEndUnused; }

void FrontEndUnusedDelete() {
    if (lbl_800962E0) {
        delete lbl_800962E0;
        lbl_800962E0 = nullptr;
    }
}

bool FrontEndIsDemo() { return lbl_800962EF == kScreenDemo; }

void FrontEndBegin() { FrontEndReset(); }

void FrontEndReset() {
    lbl_800962EF = kScreenCardError;
    lbl_800962F3 = 0;
    lbl_800962F4 = 0;
    lbl_800962F0 = false;
    lbl_800962F1 = false;
    DemoReset();
}

// FrontEnd as its constructor sees it: with a part that has a destructor.
struct FrontEndPart {
    FrontEndPart() {}
    ~FrontEndPart() {}
};
struct NewFrontEnd : FrontEndPart {
    NewFrontEnd();
    NEW

    u8 x00_[0x70];
    u8 mTextBoxes[2 * FrontEnd::kNumTexts][sizeof(TextBox)];
    u8 x3b80_[0x2688];
    FrontEndIcon mIcons[2 * FrontEnd::kNumIcons];
    u8 x6520_[0x6C];
    LetterRing mRing;
    u8 x6698_[8];
    FrontEndWipe mWipe;
    void* mRingObject;
    FrontEndLaser mLaser;
    SelectGame mSelectGame;
    LeaderTable mLeaders;
    u8 x6784_[0x10];
    Gallery mGallery;
};
CHECK_OFFSETOF(NewFrontEnd, mTextBoxes, 0x70);
CHECK_OFFSETOF(NewFrontEnd, mIcons, 0x6208);
CHECK_OFFSETOF(NewFrontEnd, mRing, 0x658C);
CHECK_OFFSETOF(NewFrontEnd, mLaser, 0x6718);
CHECK_OFFSETOF(NewFrontEnd, mGallery, 0x6794);
CHECK_SIZEOF(NewFrontEnd, 0x6B80);

inline NewFrontEnd::NewFrontEnd() {
    fn_8004D7E0(mTextBoxes, ConstructFn(fn_7FD3E13C), DestructFn(fn_7FD3E1F8), sizeof(TextBox), 2 * FrontEnd::kNumTexts);
    fn_8004D7E0(mIcons, ConstructFn(fn_7FD775A4), nullptr, sizeof(FrontEndIcon), 2 * FrontEnd::kNumIcons);
    fn_7FD7B720(&mRing);
    fn_7FD7AE04(&mWipe);
    fn_7FD770B4(&mLaser);
    SelectGameInit(&mSelectGame);
    fn_7FD7809C(&mLeaders);
    fn_7FD7885C(&mGallery);
}

void FrontEndNew() {
    lbl_800962E8 = reinterpret_cast<FrontEnd*>(new NewFrontEnd);
    FrontEndInit(lbl_800962E8);
}

static inline WObject* Make(WObject* (*make)()) {
    gObjectPriority = 15;
    WObject* const object = make();
    return object;
}
static inline void SetUp(WObject* object, s32 kind) {
    FrontEndObjectFace* const face = reinterpret_cast<FrontEndObjectFace*>(object);
    face->SetUp(kind);
}

void FrontEndInit(FrontEnd* frontEnd) {
    f32 fovY;
    f32 aspect;
    Mtx34 matrix;
    Placement place;
    Vec3 dir;
    Color color;
    long i, page;
    CameraGetFovY(&fovY);
    CameraGetAspect(&aspect);
    PlacementReset(&place);
    place.mAxes[2][2] = -1.0f;
    place.mAxes[0][0] = -1.0f;
    PlacementMatrix(&place, &matrix);
    CameraPut(&matrix, fovY, aspect);
    dir.x = -0.2f;
    dir.z = -0.7f;
    dir.y = -fn_7FC8E954(1.0f - dir.x * dir.x - dir.z * dir.z);
    color.r = 0x80;
    color.g = 0x80;
    color.b = 0x80;
    color.a = 0xFF;
    LevelSetSuns(1, &dir, nullptr, &color, nullptr);
    fn_7FD767BC(frontEnd, 0);
    frontEnd->mHeld = 0;
    frontEnd->mPressed = 0;
    frontEnd->x669a_ = 0;
    frontEnd->x669b_ = 0;
    frontEnd->x669c_ = 0.0f;
    frontEnd->mFont = FontLoadStyle("FranklinGotCdITC", 24, 400, false, nullptr, nullptr);
    FontLoadAll();
    frontEnd->mNumTexts = 0;
    frontEnd->mNumShown[0] = 0;
    frontEnd->mNumShown[1] = 0;
    frontEnd->x68_[0] = 0.0f;
    frontEnd->x68_[1] = 0.0f;
    frontEnd->x60_[0] = 1.0f;
    frontEnd->x60_[1] = 0.0f;
    frontEnd->mClip = 0xFF;
    frontEnd->mNextClip = kKeepClip;
    frontEnd->x678c_ = 0.0f;
    frontEnd->x3f_ = 0;
    frontEnd->x3c_ = 0;
    fn_7FCC9A64(&frontEnd->mPictures[0], "dolby", true);
    lbl_800962F8 = 0.0f;
    frontEnd->mMenuKinds[0] = kNoMenu;
    frontEnd->mMenuKinds[1] = kNoMenu;
    frontEnd->mBackKinds[0] = kNoBack;
    frontEnd->mBackKinds[1] = kNoBack;
    frontEnd->mThirdKinds[0] = kNoThird;
    frontEnd->mThirdKinds[1] = kNoThird;
    frontEnd->mNextMenuKind = kKeepMenu;
    frontEnd->mNextBackKind = kKeepBack;
    frontEnd->mNextThirdKind = kKeepThird;
    frontEnd->mBarShows = 0;
    frontEnd->mBarLevel = 0.0f;
    frontEnd->mBarAlpha = 0.0f;
    frontEnd->mBarY = 0.0f;
    frontEnd->mPicture = kNoPicture;
    frontEnd->mNextPicture = kKeepPicture;
    frontEnd->mPictureAlpha = 0.0f;
    frontEnd->mTextAlpha = 0.0f;
    for (i = 0; i < FrontEnd::kNumTexts; i++) {
        frontEnd->mGlows[0][i] = 0.0f;
        frontEnd->mGlows[1][i] = 0.0f;
        frontEnd->mAlphas[0][i] = 0.0f;
        frontEnd->mAlphas[1][i] = 0.0f;
        fn_7FD3E9D4(&frontEnd->mTextBoxes[0][i], 1, 4.0f, 4.0f, 0.3f);
        fn_7FD3E9D4(&frontEnd->mTextBoxes[1][i], 1, 4.0f, 4.0f, 0.3f);
        frontEnd->mTextNodes[0][i] = -1;
        frontEnd->mTextNodes[1][i] = -1;
        frontEnd->mOtherRows[0][i] = -1;
        frontEnd->mOtherRows[1][i] = -1;
    }
    frontEnd->mFromMission = false;
    frontEnd->mPictureFades = false;
    frontEnd->mTextsFade = false;
    frontEnd->mObjectsLeave = false;
    frontEnd->x33_ = 0;
    frontEnd->mKeepsIcons = false;
    frontEnd->x35_ = 3;
    frontEnd->mBlinks[0] = 0;
    frontEnd->mBlinks[1] = 0;
    frontEnd->mFade = 0;

    frontEnd->mMedals = static_cast<MissionRecord*>(fn_7FD5A93C("medalreqs", nullptr));
    for (i = 0; i < 51; i++) {
        MissionRecord* const at = &frontEnd->mMedals[i];
        const f32 time = at->mMinutes;
        frontEnd->mMedals[i].mMinutes = s32(time) + 1.6666666f * (time - s32(time));
    }

    for (i = 0; i < 5; i++) {
        frontEnd->mFlights[i] = static_cast<FrontEndObject*>(Make(fn_7FD799B8));
        SetUp(frontEnd->mFlights[i], u8(i));
    }
    for (page = 0; page < 2; page++) {
        for (i = 0; i < 7; i++) {
            frontEnd->mBackObjects[page][i] = static_cast<FrontEndObject*>(Make(fn_7FD79DEC));
            SetUp(frontEnd->mBackObjects[page][i], i + 9);
            static_cast<FrontEndPageObject*>(frontEnd->mBackObjects[page][i])->mPage = page;
        }
        for (i = 0; i < 24; i++) {
            frontEnd->mMenuObjects[page][i] = static_cast<FrontEndObject*>(Make(fn_7FD79DEC));
            SetUp(frontEnd->mMenuObjects[page][i], u8(i));
            static_cast<FrontEndPageObject*>(frontEnd->mMenuObjects[page][i])->mPage = page;
        }
        for (i = 0; i < FrontEnd::kNumIcons; i++) {
            frontEnd->mIconObjects[page][i] = Make(fn_7FD7A3A8);
            SetUp(frontEnd->mIconObjects[page][i], 29);
            static_cast<FrontEndIconObject*>(frontEnd->mIconObjects[page][i])->mPage = page;
            static_cast<FrontEndIconObject*>(frontEnd->mIconObjects[page][i])->mBox = &frontEnd->mTextBoxes[page][i];
        }
        for (i = 0; i < FrontEnd::kNumIcons; i++) {
            frontEnd->mIcons[page][i].mBox = &frontEnd->mTextBoxes[page][i];
            frontEnd->mIcons[page][i].mPage = page;
        }
    }
    frontEnd->mRingObject = Make(fn_7FD7A8C4);
    SetUp(frontEnd->mRingObject, 30);
    SelectGameOpen(&frontEnd->mSelectGame);

    for (i = 0; i < 9; i++) {
        const PictureFile* const file = static_cast<PictureFile*>(fn_7FD5A93C(lbl_7FDE232C[i], nullptr));
        fn_7FCC9840(&frontEnd->mTextures[i], nullptr, file, file->mColors, true);
        if (i < 3) {                // the medals, as characters
            fn_7FD2C284(frontEnd->mFont, 16 + i, &frontEnd->mTextures[i], 10, -10, -6, 1, 0.7f);
        } else if (i == 8) {
            fn_7FD2C284(frontEnd->mFont, 24, &frontEnd->mTextures[i], 10, -10, -6, 1, 0.7f);
        } else {
            fn_7FD2C284(frontEnd->mFont, 16 + i, &frontEnd->mTextures[i], 0, 0, 0, 1, 1.0f);
        }
    }
    for (i = 0; i < 2; i++) {
        frontEnd->mWipe.mFiles[i] = static_cast<PictureFile*>(fn_7FD5A93C(lbl_800959E8[i], nullptr));
        fn_7FCC9840(&frontEnd->mWipe.mTextures[i], nullptr, frontEnd->mWipe.mFiles[i], frontEnd->mWipe.mFiles[i]->mColors, true);
    }
    fn_7FD7710C(&frontEnd->mLaser);
    {
        const PictureFile* const file = static_cast<PictureFile*>(fn_7FD5A93C("frontendSmoke", nullptr));
        fn_7FCC9840(&frontEnd->mSmoke, nullptr, file, file->mColors, false);
    }
    fn_7FD775DC();

    if (lbl_800962EF == 27) {       // from a mission
        if (gGame.mNextStep == 7) {
            if (lbl_800962EC == 0) {
                FrontEndShowScreen(frontEnd, 31, 0);
            } else if (gGame.mWon) {
                if (lbl_800962EC == 10) {
                    FrontEndShowScreen(frontEnd, 37, 0);
                    SetUnlockFlag(&gProgress, 1, true);
                    SetUnlockFlag(&gProgress, 2, true);
                    StatsAccuracy(&gStats, &lbl_8009630C, &lbl_80096310);
                    StatsEnemies(&gStats, &lbl_80096304, &lbl_80096308);
                    StatsFriendlies(&gStats, &lbl_80096314, &lbl_80096318);
                    lbl_800962FC = gStats.mTime;
                    lbl_80096320 = gStats.mLivesLost;
                    StatsTargeting(&gStats, &lbl_8009631C, &lbl_80096300);
                    for (i = 0; i < 7; i++) lbl_80096324[i] = NewUpgradesGet(i);
                } else {
                    FrontEndShowScreen(frontEnd, 28, 0);
                }
            } else {
                FrontEndShowScreen(frontEnd, 29, 0);
            }
        } else {
            FrontEndShowScreen(frontEnd, kScreenPilots, 0);
        }
    } else if (lbl_800962EF == kScreenDemo) {
        FrontEndShowScreen(frontEnd, kScreenTitle, 0);
    } else if (lbl_800962EF == 33) {
        if (lbl_800962EC == 0) {
            FrontEndShowScreen(frontEnd, 31, 0);
        } else {
            frontEnd->mFromMission = true;
            FrontEndShowScreen(frontEnd, 34, 0);
        }
    } else if (lbl_800962EF == kScreenCredits) {
        MusicPlay(0x58, 0x26, 0x74, 0, 0.0f);
        fn_7FD7695C(frontEnd, 21);
        FrontEndShowScreen(frontEnd, kScreenSpecial, 0);
    } else if (lbl_800962EF == 37) {
        gStats.mShots[0] = lbl_8009630C;
        gStats.mHits = lbl_80096310;
        gStats.mEnemies = lbl_80096304;
        gStats.mEnemiesDestroyed = lbl_80096308;
        gStats.mFriendlies = lbl_80096314;
        gStats.mTime = lbl_800962FC;
        gStats.mLivesLost = lbl_80096320;
        gStats.mTargetingUses = lbl_8009631C;
        gStats.mTargetingTime = lbl_80096300;
        for (i = 0; i < 7; i++) NewUpgradesAdd(i, lbl_80096324[i]);
        lbl_800962EC = 10;
        FrontEndShowScreen(frontEnd, 28, 0);
    } else if (lbl_800962EF == kScreenAudioTest) {
        MusicPlay(0x58, 0x26, 0x74, 0, 0.0f);
        fn_7FD7695C(frontEnd, 21);
        FrontEndShowScreen(frontEnd, kScreenSpecial, 0);
    } else {
        FrontEndShowScreen(frontEnd, lbl_800962EF, 0);
    }
}

static inline void Destruct(FrontEnd* frontEnd) {
    if (frontEnd) {
        fn_7FD78930(&frontEnd->mGallery, -1);
        fn_7FD770CC(&frontEnd->mLaser, -1);
        fn_7FD7AEA0(&frontEnd->mWipe, -1);
        fn_7FD7B7A4(&frontEnd->mRing, -1);
        fn_8004D768(frontEnd->mTextBoxes, DestructFn(fn_7FD3E1F8), sizeof(TextBox), 2 * FrontEnd::kNumTexts);
        MemDelete(frontEnd);
    }
}

void FrontEndDelete(FrontEnd* frontEnd) {
    s32 i, page;
    fn_7FD778EC();
    for (i = 0; i < 5; i++) ObjectDelete(frontEnd->mFlights[i]);
    for (page = 0; page < 2; page++) {
        for (i = 0; i < FrontEnd::kNumIcons; i++) ObjectDelete(frontEnd->mIconObjects[page][i]);
        for (i = 0; i < 24; i++) ObjectDelete(frontEnd->mMenuObjects[page][i]);
        for (i = 0; i < 7; i++) ObjectDelete(frontEnd->mBackObjects[page][i]);
    }
    ObjectDelete(frontEnd->mRingObject);
    SelectGameClose(&frontEnd->mSelectGame);
    FontReleaseAll();
    fn_7FD5A0F0("feData");
    for (i = 0; i < 1; i++) fn_7FCC9E20(&frontEnd->mPictures[i]);
    LevelSetSuns(0, nullptr, nullptr, nullptr, nullptr);
    LevelSetAmbient(nullptr);
    fn_7FD30BA4(0xFF);
    Destruct(frontEnd);
}

static inline f32 EndOf(const FrontEndObject* object) { return lbl_7FE1DFC8[object->mKind - 5].mEnd; }

static inline f32 EndOfKind(s32 kind) { return lbl_7FE1DFC8[kind - 5].mEnd; }
static inline void SetUntil(FrontEndObject* object, f32 end) { object->mUntil = end; }
void FrontEndUpdate(FrontEnd* frontEnd) {
    f32 x, y;
    s32 moved, i, k, page;
    lbl_800962F8 += gGame.mDelta;
    if (frontEnd->x669c_ < 0.95f) frontEnd->x669c_ += gGame.mDelta;

    frontEnd->x669b_ = 0;
    u8 held = 0;
    if (ControlsStick(&x, &y)) {
        if (x > 0.5f)
            held |= kButtonRight;
        else if (x < -0.5f)
            held |= kButtonLeft;
        if (y > 0.5f)
            held |= kButtonDown;
        else if (y < -0.5f)
            held |= kButtonUp;
    }
    const u8 stick = held;
    if (ControlsHeld(4)) held |= kButtonDown;
    if (ControlsHeld(8)) held |= kButtonUp;
    if (ControlsHeld(1)) held |= kButtonLeft;
    if (ControlsHeld(2)) held |= kButtonRight;
    if (!held) frontEnd->x669c_ = 0.0f;
    if (ControlsHeld(0x100)) held |= kButtonA;
    if (ControlsHeld(0x200)) held |= kButtonB;
    if (ControlsHeld(0x1000)) held |= kButtonStart;
    const s32 changed = held ^ frontEnd->x669a_;
    frontEnd->x669b_ = held & changed;
    frontEnd->x669a_ = held;
    if (frontEnd->x669c_ >= 0.95f) {        // again and again while it is held
        frontEnd->x669b_ |= stick;
        frontEnd->x669c_ = 0.8f;
    }
    if (!frontEnd->mChanging && frontEnd->mPictureAlpha == 255.0f && frontEnd->mTextAlpha == 255.0f &&
        frontEnd->mWipe.mState == kNoWipe) {
        frontEnd->mPressed = frontEnd->x669b_;
        frontEnd->mHeld = frontEnd->x669a_;
    } else {
        frontEnd->mPressed = 0;
        frontEnd->mHeld = 0;
    }

    if (frontEnd->mNextScreen != kScreenNone) {
        if (frontEnd->mDelay > 0.0f) {
            frontEnd->mDelay -= gGame.mDelta;
            if (frontEnd->mDelay < 0.0f) frontEnd->mDelay = 0.0f;
        } else if ((!frontEnd->mPictureFades || frontEnd->mPictureAlpha == 0.0f) &&
                   (!frontEnd->mTextsFade || frontEnd->mTextAlpha == 0.0f) &&
                   (!frontEnd->mObjectsLeave ||
                    (frontEnd->mMenuKinds[frontEnd->mPage] == kNoMenu && frontEnd->mBackKinds[frontEnd->mPage] == kNoBack &&
                     frontEnd->mThirdKinds[frontEnd->mPage] == kNoThird))) {
            FrontEndShowScreen(frontEnd, frontEnd->mNextScreen, frontEnd->mNextRow);
        } else {
            if (frontEnd->mPictureFades) {
                frontEnd->mPictureAlpha -= 8.0f * (59.94f * gGame.mDelta);
                if (frontEnd->mPictureAlpha <= 0.0f) frontEnd->mPictureAlpha = 0.0f;
            }
            frontEnd->mTextAlpha -= 8.0f * (59.94f * gGame.mDelta);
            if (frontEnd->mTextAlpha <= 0.0f) frontEnd->mTextAlpha = 0.0f;
        }
    }

    moved = false;
    if (frontEnd->mNumRows != 0) {
        if ((frontEnd->mSideways == 0 && frontEnd->mPressed & kButtonDown) ||
            (frontEnd->mSideways == 1 && frontEnd->mPressed & kButtonRight)) {
            fn_7FD5123C(kSoundMove, 0x40);
            frontEnd->mRow++;
            if (frontEnd->mRow >= frontEnd->mNumRows)
                frontEnd->mRow = frontEnd->mNumRows - 1;
            else
                moved = true;
        }
        if ((frontEnd->mSideways == 0 && frontEnd->mPressed & kButtonUp) ||
            (frontEnd->mSideways == 1 && frontEnd->mPressed & kButtonLeft)) {
            fn_7FD5123C(kSoundMove, 0x40);
            frontEnd->mRow--;
            if (frontEnd->mRow < frontEnd->mFirstRow)
                frontEnd->mRow = frontEnd->mFirstRow;
            else
                moved = true;
        }
    }
    if (moved) FrontEndMarkRow(frontEnd);
    SelectGameUpdate(&frontEnd->mSelectGame);
    if (fn_8004DD64(&lbl_7FDE3170[lbl_800962EF])) lbl_7FDE3170[lbl_800962EF].Call(frontEnd);

    if (frontEnd->mNextPicture != kKeepPicture) {
        if (frontEnd->mPicture == kNoPicture) {
            frontEnd->mPicture = frontEnd->mNextPicture;
            frontEnd->mNextPicture = kKeepPicture;
            frontEnd->mPictureAlpha = 0.0f;
        } else {
            frontEnd->mPictureAlpha -= 8.0f * (59.94f * gGame.mDelta);
            if (frontEnd->mPictureAlpha <= 0.0f) {
                frontEnd->mPicture = frontEnd->mNextPicture;
                frontEnd->mNextPicture = kKeepPicture;
                frontEnd->mPictureAlpha = 0.0f;
            }
        }
    } else if (frontEnd->mPictureAlpha < 255.0f && (frontEnd->mNextScreen == kScreenNone || frontEnd->mDelay != 0.0f)) {
        frontEnd->mPictureAlpha += 8.0f * (59.94f * gGame.mDelta);
        if (frontEnd->mPictureAlpha > 255.0f) frontEnd->mPictureAlpha = 255.0f;
    }
    if ((frontEnd->mNextScreen == kScreenNone || frontEnd->mDelay > 0.0f) && frontEnd->mTextAlpha < 255.0f) {
        frontEnd->mTextAlpha += 8.0f * (59.94f * gGame.mDelta);
        if (frontEnd->mTextAlpha > 255.0f) frontEnd->mTextAlpha = 255.0f;
    }

    for (i = 0; i < frontEnd->mNumTexts; i++) {
        if (frontEnd->mOtherRow[i] != -1) {
            frontEnd->mGlow[i] = frontEnd->mGlow[frontEnd->mOtherRow[i]];
        } else if (frontEnd->mNumRows != 0 && i == frontEnd->mRow) {
            if (frontEnd->mGlow[i] < 1.0f) {
                frontEnd->mGlow[i] += 4.0f * gGame.mDelta;
                if (frontEnd->mGlow[i] > 1.0f) frontEnd->mGlow[i] = 1.0f;
            }
        } else if (frontEnd->mGlow[i] > 0.0f) {
            frontEnd->mGlow[i] -= 4.0f * gGame.mDelta;
            if (frontEnd->mGlow[i] < 0.0f) frontEnd->mGlow[i] = 0.0f;
        }
        fn_7FD3E9F8(&frontEnd->mTexts[i], 1.0f / 255.0f * (frontEnd->mTextAlpha * frontEnd->mAlpha[i]));
        const f32 shadow = 4.0f + 2.0f * frontEnd->mGlow[i];
        fn_7FD3E9D4(&frontEnd->mTexts[i], 1, shadow, shadow, 0.3f + 0.15f * frontEnd->mGlow[i]);
    }

    const s32 shown = frontEnd->mPage;
    for (i = 0; i < 2; i++) {
        fn_7FD767BC(frontEnd, i);
        if (frontEnd->mMenuKinds[i] != kNoMenu) {
            for (k = 0; k < frontEnd->mNumShown[i]; k++) {
                if (frontEnd->mTextNodes[i][k] != -1) {
                    fn_7FD7A288(frontEnd->mMenuObjects[i][frontEnd->mMenuKinds[i] - kFirstMenu], frontEnd->mTextNodes[i][k],
                                &frontEnd->mMatrices[i][k]);
                    fn_7FD3E990(&frontEnd->mTextBoxes[i][k], &frontEnd->mMatrices[i][k]);
                }
            }
        }
    }
    fn_7FD767BC(frontEnd, shown);

    if (frontEnd->mNextMenuKind != kKeepMenu) {
        frontEnd->mMenuKinds[frontEnd->mPage] = frontEnd->mNextMenuKind;
        frontEnd->mNextMenuKind = kKeepMenu;
        if (frontEnd->mMenuKinds[frontEnd->mPage] != kNoMenu) {
            SetUntil(frontEnd->mMenus[frontEnd->mMenuKinds[frontEnd->mPage] - kFirstMenu], EndOfKind(frontEnd->mMenus[frontEnd->mMenuKinds[frontEnd->mPage] - kFirstMenu]->mKind));
        }
    }
    if (frontEnd->mNextBackKind != kKeepBack) {
        frontEnd->mBackKinds[frontEnd->mPage] = frontEnd->mNextBackKind;
        frontEnd->mNextBackKind = kKeepBack;
        if (frontEnd->mBackKinds[frontEnd->mPage] != kNoBack) {
            SetUntil(frontEnd->mBacks[frontEnd->mBackKinds[frontEnd->mPage] - kFirstBack], EndOfKind(frontEnd->mBacks[frontEnd->mBackKinds[frontEnd->mPage] - kFirstBack]->mKind));
        }
    }
    if (frontEnd->mNextThirdKind != kKeepThird) {
        frontEnd->mThirdKinds[frontEnd->mPage] = frontEnd->mNextThirdKind;
        frontEnd->mNextThirdKind = kKeepThird;
        if (frontEnd->mThirdKinds[frontEnd->mPage] != kNoThird) {
            SetUntil(frontEnd->mMenus[frontEnd->mThirdKinds[frontEnd->mPage] - kFirstMenu], EndOfKind(frontEnd->mMenus[frontEnd->mThirdKinds[frontEnd->mPage] - kFirstMenu]->mKind));
        }
    }

    if (frontEnd->mBarShows) {
        if (frontEnd->mBarAlpha < 1.0f) {
            frontEnd->mBarAlpha += 2.0f * gGame.mDelta;
            if (frontEnd->mBarAlpha > 1.0f) frontEnd->mBarAlpha = 1.0f;
        }
    } else if (frontEnd->mBarAlpha > 0.0f) {
        frontEnd->mBarAlpha -= 2.0f * gGame.mDelta;
        if (frontEnd->mBarAlpha < 0.0f) frontEnd->mBarAlpha = 0.0f;
    }

    if (frontEnd->mNextClip != kKeepClip) {
        if (frontEnd->x6788_ <= 0.0f) {
            frontEnd->x678c_ -= 1600.0f * gGame.mDelta;
            if (frontEnd->x678c_ <= 0.0f) {
                frontEnd->x678c_ = 0.0f;
                frontEnd->mClip = frontEnd->mNextClip;
                frontEnd->mNextClip = kKeepClip;
                fn_7FD308BC(lbl_7FDE2BF8[frontEnd->mClip], 1);
            }
            fn_7FD30BA4(frontEnd->x678c_);
        } else {
            frontEnd->x6788_ -= gGame.mDelta;
            if (frontEnd->x6788_ <= 0.0f) frontEnd->x6788_ = 0.0f;
        }
    } else if (frontEnd->x678c_ < 255.0f) {
        frontEnd->x678c_ += 1600.0f * gGame.mDelta;
        if (frontEnd->x678c_ > 255.0f) frontEnd->x678c_ = 255.0f;
        fn_7FD30BA4(frontEnd->x678c_);
    }
    fn_7FD789D8(&frontEnd->mGallery);
    fn_7FD7726C(&frontEnd->mLaser);
    for (page = 0; page < 2; page++)
        for (i = 0; i < FrontEnd::kNumIcons; i++) fn_7FD779BC(&frontEnd->mIcons[page][i]);
    fn_7FD7AF84(&frontEnd->mWipe);
    fn_7FD7B938(&frontEnd->mRing, frontEnd->mHeld);
    fn_7FD78150(&frontEnd->mLeaders);
    if (gGame.x219_ == 1) VideoKeep();
}

static inline void Leave(FrontEndObject* object) { object->mUntil = 0.0f; }

void FrontEndSetObjects(FrontEnd* frontEnd, u8 menu, s32 third, s32 back, s32 always) {
    if (menu != frontEnd->mMenuKinds[frontEnd->mPage] || always || menu == kNoMenu) {
        frontEnd->mNextMenuKind = menu;
        if (frontEnd->mMenuKinds[frontEnd->mPage] != kNoMenu)
            Leave(frontEnd->mMenuObjects[frontEnd->mPage][frontEnd->mMenuKinds[frontEnd->mPage] - kFirstMenu]);
        if (back == kAnyBack) {
            frontEnd->mNextBackKind = RandomRange(kFirstBack, 20);
            if (frontEnd->mNextBackKind == frontEnd->mBackKinds[frontEnd->mPage ^ 1]) {
                frontEnd->mNextBackKind = frontEnd->mNextBackKind + 1;
                if (frontEnd->mNextBackKind == 21) frontEnd->mNextBackKind = kFirstBack;
            }
        } else {
            frontEnd->mNextBackKind = back;
        }
        if (frontEnd->mBackKinds[frontEnd->mPage] != kNoBack)
            Leave(frontEnd->mBackObjects[frontEnd->mPage][frontEnd->mBackKinds[frontEnd->mPage] - kFirstBack]);
        if (third == kAnyThird11)
            frontEnd->mNextThirdKind = 21 + RandomUpTo(1);
        else if (third == kAnyThird12)
            frontEnd->mNextThirdKind = 23 + RandomUpTo(1);
        else if (third == kAnyThird13)
            frontEnd->mNextThirdKind = 25 + RandomUpTo(1);
        else if (third == kAnyThird14)
            frontEnd->mNextThirdKind = 27 + RandomUpTo(1);
        else
            frontEnd->mNextThirdKind = third;
        if (frontEnd->mThirdKinds[frontEnd->mPage] != kNoThird)
            Leave(frontEnd->mMenus[frontEnd->mThirdKinds[frontEnd->mPage] - kFirstMenu]);
    }
}

void FrontEndMarkRow(FrontEnd* frontEnd) {
    s32 i;
    const GXColor from = {0xE0, 0x20, 0x20, 0xFF};
    const GXColor to = {0xEB, 0xD7, 0x7D, 0xFF};
    for (i = 0; i < 2; i++) {
        if (frontEnd->mBlinks[i]) {
            fn_7FD3F260(frontEnd->mBlinks[i], 0);
            frontEnd->mBlinks[i] = 0;
        }
    }
    for (i = frontEnd->mFirstRow; i < frontEnd->mNumRows; i++) {
        if (i == frontEnd->mRow)
            frontEnd->mBlinks[0] = fn_7FD3F0C0(&frontEnd->mTexts[i], 0, &from, &to, 1, 1.0f / 3.0f);
        else
            fn_7FD3EA00(&frontEnd->mTexts[i], 0, 0xFF, 0xFF, 0xFF, 0xFF);
    }
    for (i = 0; i < frontEnd->mNumTexts; i++) {
        if (frontEnd->mOtherRow[i] != -1) {
            if (frontEnd->mRow == frontEnd->mOtherRow[i])
                frontEnd->mBlinks[1] = fn_7FD3F0C0(&frontEnd->mTexts[i], 0, &from, &to, 1, 1.0f / 3.0f);
            else
                fn_7FD3EA00(&frontEnd->mTexts[i], 0, 0xFF, 0xFF, 0xFF, 0xFF);
        }
    }
    for (i = 0; i < frontEnd->mNumRows; i++) {
        if (i == frontEnd->mRow)
            fn_7FD78084(&frontEnd->mIcon[i]);
        else
            fn_7FD78090(&frontEnd->mIcon[i]);
    }
}

void FrontEndDrawPages(FrontEnd* frontEnd, s32 second) {
    Mtx44 projection;
    u8 shown[FrontEnd::kNumTexts];
    s32 i, k;
    if (lbl_800962EF == kScreenMovie && frontEnd->x08_ != 0) {
        FrontEndDrawMovie(frontEnd);
        return;
    }
    const u8 page = frontEnd->mPage;
    if (frontEnd->mWipe.mState != kNoWipe) frontEnd->mPage ^= 1;
    for (i = 0; i < 2; i++) {
        fn_8003785C(0x3C);
        fn_7FD775E8();
        fn_8002FF74(&projection, 0.0f, gGame.mHeight, 0.0f, gGame.mWidth, 0.0f, 1.0f);
        fn_8003761C(&projection, 1);
        if (frontEnd->mPicture != kNoPicture) {
            Picture* const picture = &frontEnd->mPictures[frontEnd->mPicture];
            const u8 alpha = frontEnd->mPictureAlpha;
            picture->mRed = 0xFF;
            picture->mGreen = 0xFF;
            picture->mBlue = 0xFF;
            picture->mAlpha = alpha;
            fn_7FCC9EA8(&frontEnd->mPictures[frontEnd->mPicture]);
            f32 x, y;
            if (frontEnd->mPicture == 0) {
                x = 273.0f;
                y = 310.0f;
            } else {
                x = 0.0f;
                y = gGame.x27c_;
            }
            fn_7FCCA630(&frontEnd->mPictures[frontEnd->mPicture], x, y, 1.0f, 0);
        }
        fn_80037A9C(0.0f, 0.0f, gGame.mWidth, gGame.mHeight, 0.0f, 10.0f);
        fn_8002FF74(&projection, 0.5f * gGame.mHeight, 0.5f * -gGame.mHeight, 0.5f * -gGame.mWidth, 0.5f * gGame.mWidth, 0.0f,
                    1000.0f);
        fn_8003761C(&projection, 1);
        ObjectsDraw(0x20, 1);
        if (0.0f != frontEnd->mBarAlpha) FrontEndDrawBar(frontEnd);
        fn_80037A9C(0.0f, 0.0f, gGame.mWidth, gGame.mHeight, 0.0f, 1.0f);
        RestoreLens();
        ObjectsDraw(0, 1);
        fn_8003761C(&projection, 1);
        fn_7FD78AD0(&frontEnd->mGallery);
        for (k = 0; k < FrontEnd::kNumTexts; k++) {     // without the other page's texts
            shown[k] = fn_7FD3EA50(&frontEnd->mTextBoxes[frontEnd->mPage ^ 1][k]);
            fn_7FD3E9B8(&frontEnd->mTextBoxes[frontEnd->mPage ^ 1][k], 0);
        }
        fn_7FD3F324(gGame.mDelta, 0, 0);
        for (k = 0; k < FrontEnd::kNumTexts; k++) fn_7FD3E9B8(&frontEnd->mTextBoxes[frontEnd->mPage ^ 1][k], shown[k]);
        if (frontEnd->mMenuKinds[frontEnd->mPage] == 7 && lbl_800962F2 != -1 && frontEnd->x3c_) {
            fn_8003761C(&projection, 1);
            fn_7FD76A34(frontEnd);
        }
        fn_8003761C(&projection, 1);
        ObjectsDraw(0x22, 1);
        fn_7FD77340(&frontEnd->mLaser);
        fn_7FD77C50();
        for (k = 0; k < FrontEnd::kNumIcons; k++) fn_7FD77DCC(&frontEnd->mIcons[frontEnd->mPage][k]);
        RestoreLens();
        fn_7FD7BE60(&frontEnd->mRing, frontEnd->mPage);
        if (frontEnd->mWipe.mState == kNoWipe) break;
        if (i == 0)
            fn_7FD7B0DC(&frontEnd->mWipe, second);
        else
            fn_7FD7B10C(&frontEnd->mWipe, second);
        frontEnd->mPage ^= 1;
    }
    frontEnd->mPage = page;
}
