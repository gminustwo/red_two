#include "Game/FrontEnd.hpp"

#include "Engine/MaterialEdit.hpp"
#include "Engine/Math.hpp"
#include "Engine/ModelExtras.hpp"
#include "Engine/ModelPackage.hpp"
#include "Engine/Renderer.hpp"
#include "Engine/Video.hpp"
#include "Game/Game.hpp"
#include "Game/Packages.hpp"
#include "Game/Progress.hpp"
#include "Game/Stats.hpp"
#include "Game/Text.hpp"
#include "Sdk/GX.hpp"
#include "Sdk/OS.hpp"
#include "Sdk/Printf.hpp"
#include "System/Heap.hpp"
#include "System/Memory.hpp"
#include "System/Random.hpp"
#include "System/Runtime.hpp"

// (0x7FD7646C to 0x7FD795F3) The end of the menus' source file: what the screens' functions in Game/FrontEnd, FrontEndOptions
// and FrontEndPilots share.

#ifdef __MWERKS__
#define WIDE(text) reinterpret_cast<const u16*>(L##text)
#else
#define WIDE(text) reinterpret_cast<const u16*>(u##text)
#endif

enum { kNumMarks = 60 };            // pictures of the turning symbol

extern const char* const lbl_7FDE2A1C[18];      // the missions' names, for TextGetByName
#ifdef __MWERKS__
u8 lbl_7FDE22C8[0x754] = {0};       // the data of the file's start; what is in it doesn't matter here
const char* const lbl_7FDE2A1C[18] = {0};
u8 lbl_7FDE2A64[0x1E4] = {0};

// The screens' functions, pointers to member functions in the game, which fills the tables when it starts; clang would do it
// before. The tables are the header's lbl_7FDE2E04 and lbl_7FDE3170.
struct FrontEndScreens : FrontEnd {
    void LicensesSetup(); void fn_7FD6C074(); void fn_7FD6C094(); void fn_7FD6C0B4(); void TitleSetup();
    void DemoSetup(); void OptionsSetup(); void LeadersSetup(); void PasscodesSetup(); void GameSettingsSetup();
    void GameDefaultsSetup(); void VideoSettingsSetup(); void VideoConfirmSetup(); void VideoFallBackSetup();
    void VideoDefaultsSetup(); void SoundSettingsSetup(); void VolumeSetup(); void SoundDefaultsSetup();
    void SpecialFeaturesSetup(); void FeatureMovieSetup(); void GallerySetup(); void CardErrorSetup();
    void SaveScreenSetup(); void PilotsSetup(); void PilotNameSetup(); void PilotConfirmSetup();
    void PilotEraseSetup(); void LeaveSetup(); void WonSetup(); void LostSetup(); void ResultsSetup();
    void TrainingSetup(); void WonAceSetup(); void GameOverSetup(); void CreditsSetup(); void AudioTestSetup();
    void EndingSetup(); void fn_7FD6C070(); void fn_7FD6C090(); void fn_7FD6C0B0(); void fn_7FD6C0D0();
    void TitleInput(); void DemoUpdate(); void OptionsInput(); void LeadersInput(); void PasscodesInput();
    void GameSettingsInput(); void GameDefaultsInput(); void VideoSettingsInput(); void VideoConfirmInput();
    void VideoDefaultsInput(); void SoundSettingsInput(); void VolumeInput(); void SoundDefaultsInput();
    void SpecialFeaturesInput(); void FeatureMovieUpdate(); void GalleryInput(); void CardErrorInput();
    void SaveScreenInput(); void PilotsInput(); void PilotNameInput(); void PilotConfirmInput();
    void PilotEraseInput(); void LeaveUpdate(); void WonUpdate(); void LostUpdate(); void ResultsInput();
    void TrainingInput(); void GameOverInput(); void CreditsUpdate(); void AudioTestUpdate(); void EndingUpdate();
};
typedef void (FrontEndScreens::*FrontEndMethod)();
#define STEP(name) &FrontEndScreens::name
FrontEndMethod gScreenSetups[kNumScreens] = {
    STEP(LicensesSetup), STEP(fn_7FD6C074), STEP(fn_7FD6C094), STEP(fn_7FD6C0B4), STEP(TitleSetup), STEP(DemoSetup),
    STEP(OptionsSetup), STEP(LeadersSetup), STEP(PasscodesSetup), STEP(GameSettingsSetup), STEP(GameDefaultsSetup),
    STEP(VideoSettingsSetup), STEP(VideoConfirmSetup), STEP(VideoFallBackSetup), STEP(VideoDefaultsSetup),
    STEP(SoundSettingsSetup), STEP(VolumeSetup), STEP(SoundDefaultsSetup), STEP(SpecialFeaturesSetup),
    STEP(FeatureMovieSetup), STEP(GallerySetup), STEP(CardErrorSetup), STEP(SaveScreenSetup), STEP(PilotsSetup),
    STEP(PilotNameSetup), STEP(PilotConfirmSetup), STEP(PilotEraseSetup), STEP(LeaveSetup), STEP(WonSetup),
    STEP(LostSetup), STEP(ResultsSetup), STEP(TrainingSetup), STEP(WonAceSetup), 0, STEP(GameOverSetup),
    STEP(CreditsSetup), STEP(AudioTestSetup), STEP(EndingSetup)
};
FrontEndMethod gScreenInputs[kNumScreens] = {
    STEP(fn_7FD6C070), STEP(fn_7FD6C090), STEP(fn_7FD6C0B0), STEP(fn_7FD6C0D0), STEP(TitleInput), STEP(DemoUpdate),
    STEP(OptionsInput), STEP(LeadersInput), STEP(PasscodesInput), STEP(GameSettingsInput), STEP(GameDefaultsInput),
    STEP(VideoSettingsInput), STEP(VideoConfirmInput), 0, STEP(VideoDefaultsInput), STEP(SoundSettingsInput),
    STEP(VolumeInput), STEP(SoundDefaultsInput), STEP(SpecialFeaturesInput), STEP(FeatureMovieUpdate),
    STEP(GalleryInput), STEP(CardErrorInput), STEP(SaveScreenInput), STEP(PilotsInput), STEP(PilotNameInput),
    STEP(PilotConfirmInput), STEP(PilotEraseInput), STEP(LeaveUpdate), STEP(WonUpdate), STEP(LostUpdate),
    STEP(ResultsInput), STEP(TrainingInput), 0, 0, STEP(GameOverInput), STEP(CreditsUpdate), STEP(AudioTestUpdate),
    STEP(EndingUpdate)
};
#undef STEP

u8 lbl_7FDE3338[0x27E0] = {0};
#endif

extern u8 lbl_800962EC;             // the mission before the menus
extern u8 lbl_800962EE;             // lives left
GXTexObj lbl_7FE1D7E8[kNumMarks];
bool lbl_80096344;                  // whether these are made
u8* lbl_80096348;                   // their pixels
bool lbl_8009634C;                  // a picture of the gallery has come

bool LoseLife();
void fn_7FD7800C(FrontEndIcon* icon, f32 x, f32 y);
void fn_7FD78330(LeaderTable* leaders);
void fn_7FD7853C(LeaderTable* leaders);
void fn_7FD78DF0(Gallery* gallery, s32 picture);
void fn_7FD78E94(void* data, u32 size, u32 user);

bool fn_7FD7646C() { return LoseLife(); }

// false when that was the last one.
bool LoseLife() {
    if (gProgress.mCheats & 8) return true;
    if (lbl_800962EF != kScreenNoLives) {
        if (lbl_800962EE == 1) {
            lbl_800962EF = kScreenNoLives;
            gGame.x21a_ = true;
            gGame.mNextStep = 6;
            return false;
        }
        lbl_800962EE--;
        return true;
    }
    return false;
}

void fn_7FD76500(FrontEnd* frontEnd, s32 picture) {
    if (frontEnd->mPicture != picture) frontEnd->mNextPicture = picture;
}

void MissionResults(const FrontEnd*, MissionRecord* record) {
    u32 count;
    f32 seconds = gStats.mTime, minute = 60.0f;
    f32 minutes = seconds / minute;
    record->mMinutes = minutes;
    s32(StatsEnemies(&gStats, nullptr, &count));
    record->mDestroyed = count;
    record->mAccuracy = StatsAccuracy(&gStats, nullptr, nullptr);
    if (lbl_800962EC != 15) {
        s32(StatsFriendlies(&gStats, nullptr, &count));
        record->mFriendliesLost = count;
    } else {
        record->mFriendliesLost = gStats.x4c_[2];
    }
    record->mLivesLost = gStats.mLivesLost;
    record->mTargeting = StatsTargeting(&gStats, nullptr, nullptr);
}

static inline u32 PartOfMinute(f32 minutes) { return fn_8004F5DC(60.0f * (minutes - fn_8004F5DC(minutes))); }

// Which of the missions' records a medal needs: three for each mission, medals 2 to 4.
static inline s32 WantedIndex(s32 mission, s32 medal) {
    s32 row = medal - 2;
    return mission * 3 + row;
}

// The medal for this: 2 to 4, 1 for the first flight without one, 5 for nothing new.
s32 MedalRank(const FrontEnd* frontEnd, const MissionRecord* record) {
    const u8 mission = lbl_800962EC;
    const s32 medal = gProgress.mPilots[gProgress.mPilot].mMedals[mission];
    if (medal == 4) return 5;
    s32 i;
    s32 last = medal + 1;
    for (i = 4; i >= last; i--) {
        const MissionRecord* const wanted = &frontEnd->mMedals[WantedIndex(mission, i)];
        const f32 wantedMinutes = wanted->mMinutes;
        const u32 wantedWhole = fn_8004F5DC(wantedMinutes);
        const f32 minutes = record->mMinutes;
        const u32 whole = fn_8004F5DC(minutes);
        u32 wantedSeconds = PartOfMinute(wantedMinutes);
        wantedSeconds += wantedWhole * 60;
        u32 seconds = PartOfMinute(minutes);
        seconds += whole * 60;
        if (seconds <= wantedSeconds && record->mDestroyed >= wanted->mDestroyed &&
            record->mAccuracy >= wanted->mAccuracy && ((mission != 15 && record->mFriendliesLost <= wanted->mFriendliesLost) ||
            (mission == 15 && record->mFriendliesLost >= wanted->mFriendliesLost)) && record->mLivesLost <= wanted->mLivesLost &&
            record->mTargeting >= wanted->mTargeting) {
            return i;
        }
    }
    if (medal == 0) return 1;
    return 5;
}

void fn_7FD767BC(FrontEnd* frontEnd, s32 page) {
    frontEnd->mPage = page;
    frontEnd->mTexts = frontEnd->mTextBoxes[frontEnd->mPage];
    frontEnd->mBlinks = frontEnd->mBlinkIds[frontEnd->mPage];
    frontEnd->mOtherRow = frontEnd->mOtherRows[frontEnd->mPage];
    frontEnd->mGlow = frontEnd->mGlows[frontEnd->mPage];
    frontEnd->mAlpha = frontEnd->mAlphas[frontEnd->mPage];
    frontEnd->mMenus = frontEnd->mMenuObjects[frontEnd->mPage];
    frontEnd->mBacks = frontEnd->mBackObjects[frontEnd->mPage];
    frontEnd->mIconObject = frontEnd->mIconObjects[frontEnd->mPage];
    frontEnd->mRowOrder = frontEnd->mRowOrders[frontEnd->mPage];
    frontEnd->mTextX = frontEnd->mWidths[frontEnd->mPage];
    frontEnd->mTextNode = frontEnd->mTextNodes[frontEnd->mPage];
    frontEnd->mIcon = frontEnd->mIcons[frontEnd->mPage];
}

void fn_7FD768B4(FrontEnd* frontEnd) {
    frontEnd->x5c_[frontEnd->mPage] = 1;
    frontEnd->x60_[frontEnd->mPage] = gGame.mWidth;
}

void fn_7FD76904(FrontEnd* frontEnd) {
    frontEnd->x5c_[frontEnd->mPage] = 0;
    frontEnd->x60_[frontEnd->mPage] = -gGame.mWidth;
}

void fn_7FD7695C(FrontEnd* frontEnd, s32 clip) {
    if (clip == 21) {
        frontEnd->mNextClip = RandomUpTo(18);
        frontEnd->mNextClip += OSGetTick();
        frontEnd->mNextClip = frontEnd->mNextClip % 19;
        if (frontEnd->mNextClip == frontEnd->mClip) {
            frontEnd->mNextClip++;
            if (frontEnd->mNextClip == 19) frontEnd->mNextClip = 0;
        }
    } else {
        if (frontEnd->mNextClip == frontEnd->mClip) return;
        frontEnd->mNextClip = clip;
    }
    if (frontEnd->mClip == 0xFF)
        frontEnd->x6788_ = 0.0f;
    else
        frontEnd->x6788_ = 0.2f;
}

static inline void Corner(f32 x, f32 y, f32 s0, f32 t0, f32 s1, f32 t1) {
    GXPosition2f32(x, y);
    GXTexCoord2f32(s0, t0);
    GXTexCoord2f32(s1, t1);
}
static inline f32 Scaled(f32 scale, u16 size) { return scale * size; }
static inline void Corner(f32 x, f32 y, f32 s, f32 t) {
    GXPosition2f32(x, y);
    GXTexCoord2f32(s, t);
}

// Smoke glows behind the pilot's own row.
void fn_7FD76A34(FrontEnd* frontEnd) {
    const s32 first = frontEnd->mLeaders.mFirstFive;
    if ((first && lbl_800962F2 >= 5) || (!first && lbl_800962F2 < 5)) return;
    f32 x, y;
    f32 edge[2][4], smoke2[2][4], smoke[2][4];
    GXColor color;
    s32 place;
    if (lbl_800962F2 >= 5)
        place = lbl_800962F2 - 5;
    else
        place = lbl_800962F2;
    fn_7FD3EA58(&frontEnd->mTexts[place * 7 + 3], &x, &y);
    x = 0.5f * s32(gGame.mWidth);
    y = 8.0f + (0.5f * gGame.mHeight - y);
    edge[0][0] = 0.6f;
    edge[0][1] = 0.0f;
    edge[0][2] = 0.0f;
    edge[0][3] = 0.0f;
    edge[1][0] = 0.0f;
    edge[1][1] = 1.0f;
    edge[1][2] = 0.0f;
    edge[1][3] = 0.0f;
    smoke[0][0] = 1.0f;
    smoke[0][1] = 0.0f;
    smoke[0][2] = 0.0f;
    smoke[0][3] = frontEnd->mSmokeTime;
    smoke[1][0] = 0.0f;
    smoke[1][1] = 4.0f;
    smoke[1][2] = 0.0f;
    smoke[1][3] = 0.2f * frontEnd->mSmokeTime;
    smoke2[0][0] = 1.0f;
    smoke2[0][1] = 0.0f;
    smoke2[0][2] = 0.0f;
    smoke2[0][3] = 0.4f;
    smoke2[1][0] = 0.0f;
    smoke2[1][1] = 2.0f;
    smoke2[1][2] = 0.0f;
    smoke2[1][3] = -frontEnd->mSmokeTime;
    const Mtx34* rows = reinterpret_cast<const Mtx34*>(smoke2);
    if (lbl_80096200) fn_7FD33BDC(lbl_80096200);
    fn_8003785C(60);
    fn_8003477C(0);
    fn_80036C8C(3);
    fn_80032AA4(3);
    fn_80037898(reinterpret_cast<const Mtx34*>(edge), 30, 1);
    fn_80037898(reinterpret_cast<const Mtx34*>(smoke), 33, 1);
    fn_80037898(rows, 36, 1);
    fn_800327D4(0, 1, 4, 30, false, 125);
    fn_800327D4(1, 1, 5, 33, false, 125);
    fn_800327D4(2, 1, 5, 36, false, 125);
    fn_80035284(&frontEnd->mWipe.mTextures[0], 0);
    fn_80035284(&frontEnd->mSmoke, 1);
    fn_80036AEC(0, 0, 0, 4);
    fn_80036468(0, 15, 12, 2, 15);
    fn_8003656C(0, 0, 0, 0, true, 0);
    fn_800364E8(0, 7, 1, 4, 7);
    fn_8003662C(0, 0, 0, 0, true, 0);
    fn_80036AEC(1, 1, 1, 4);
    fn_80036468(1, 15, 12, 0, 15);
    fn_8003656C(1, 0, 0, 0, true, 0);
    fn_800364E8(1, 7, 0, 4, 7);
    fn_8003662C(1, 0, 0, 0, true, 0);
    fn_80036AEC(2, 2, 1, 4);
    fn_80036468(2, 15, 12, 0, 15);
    fn_8003656C(2, 0, 0, 0, true, 0);
    fn_800364E8(2, 7, 0, 4, 7);
    fn_8003662C(2, 0, 0, 0, true, 0);
    fn_80036A18(7, 0, 0, 7, 0);
    fn_80036F74(1, 4, 1, 0);
    fn_800370F8(false, 7, false);
    fn_80037170(true);
    fn_800333A4(0);
    fn_800322F4();
    fn_80031E54(9, 1);
    fn_80031E54(13, 1);
    fn_80031E54(14, 1);
    fn_80032340(0, 9, 0, 4, 0);
    fn_80032340(0, 13, 1, 4, 0);
    fn_80032340(0, 14, 1, 4, 0);
    color.r = 0x7A;
    color.g = 0xB2;
    color.b = 0xFF;
    color.a = 0xFF;
    fn_800366EC(1, color);
    fn_80037BB4(0);
    fn_80033130(0x80, 0, 8);
    f32 height = 76.0f;
    Corner(-0.5f * gGame.mWidth, y, 1.0f, 1.0f, 1.0f, 1.0f);
    Corner(0.5f * gGame.mWidth, y, 1.0f, 0.0f, 1.0f, 0.0f);
    Corner(0.5f * gGame.mWidth, height + y, 0.2f, 0.0f, 0.0f, 0.0f);
    Corner(-0.5f * gGame.mWidth, height + y, 0.2f, 1.0f, 0.0f, 1.0f);
    Corner(-0.5f * gGame.mWidth, y, 1.0f, 1.0f, 0.0f, 1.0f);
    Corner(0.5f * gGame.mWidth, y, 1.0f, 0.0f, 0.0f, 0.0f);
    Corner(0.5f * gGame.mWidth, y - height, 0.2f, 0.0f, 1.0f, 0.0f);
    Corner(-0.5f * gGame.mWidth, y - height, 0.2f, 1.0f, 1.0f, 1.0f);
}

void* fn_7FD770B4(FrontEndLaser* laser) {
    laser->mOn = 0;
    laser->mX = 0.0f;
    laser->mY = 0.0f;
    return laser;
}

void* fn_7FD770CC(FrontEndLaser* laser, s16 how) {
    if (laser) {
        if (how > 0) MemDelete(laser);
    }
    return laser;
}

void fn_7FD7710C(FrontEndLaser* laser) {
    const PictureFile* const file = static_cast<PictureFile*>(fn_7FD5A93C("laser", nullptr));
    fn_7FCC9840(&laser->mTexture, nullptr, file, file->mColors, true);
}

void fn_7FD77158(FrontEndLaser* laser, s32 text, s32, u8 page) {
    f32 x, y;
    const u8 right = RandomUpTo(1);
    fn_7FD3EA58(&lbl_800962E8->mTexts[text], &x, &y);
    laser->mRight = right;
    laser->mPage = page;
    laser->mY = 10.0f + (0.5f * gGame.mHeight - y);
    laser->mOn = 1;
    if (laser->mRight == 0)
        laser->mX = 150.0f + 0.5f * gGame.mWidth;
    else
        laser->mX = -0.5f * gGame.mWidth - 150.0f;
}

void fn_7FD7726C(FrontEndLaser* laser) {
    if (laser->mOn == 1) {
        const f32 way = 3000.0f * gGame.mDelta;
        if (laser->mRight == 0) {
            laser->mX -= way;
            if (laser->mX < -0.5f * gGame.mWidth - 150.0f) laser->mOn = 0;
        } else {
            laser->mX += way;
            if (laser->mX > 150.0f + 0.5f * gGame.mWidth) laser->mOn = 0;
        }
    }
}

void fn_7FD77340(FrontEndLaser* laser) {
    if (laser->mOn == 1) {
        if (lbl_80096200) fn_7FD33BDC(lbl_80096200);
        fn_8003785C(60);
        fn_8003477C(0);
        fn_80036C8C(1);
        fn_80032AA4(1);
        fn_80036AEC(0, 0, 0, 0xFF);
        fn_80035284(&laser->mTexture, 0);
        fn_800327D4(0, 1, 4, 60, false, 125);
        fn_80036468(0, 15, 12, 8, 15);
        fn_8003656C(0, 0, 0, 0, true, 0);
        fn_800364E8(0, 7, 6, 4, 7);
        fn_8003662C(0, 0, 0, 0, true, 0);
        fn_80036A18(7, 0, 0, 7, 0);
        fn_80036F74(1, 1, 1, 0);
        fn_800370F8(false, 7, false);
        fn_80037170(true);
        fn_800333A4(0);
        fn_800322F4();
        fn_80031E54(9, 1);
        fn_80031E54(13, 1);
        fn_80032340(0, 9, 0, 4, 0);
        fn_80032340(0, 13, 1, 4, 0);
        f32 left, right, bottom, top;
        f32 halfWidth = 150.0f, halfHeight = 5.0f;
        if (laser->mRight == 0) {
            left = laser->mX - halfWidth;
            right = laser->mX + halfWidth;
        } else {
            right = laser->mX - halfWidth;
            left = laser->mX + halfWidth;
        }
        bottom = laser->mY - halfHeight;
        top = laser->mY + halfHeight;
        fn_80037BB4(0);
        fn_80033130(0x80, 0, 4);
        Corner(left, bottom, 0.0f, 0.0f);
        Corner(right, bottom, 1.0f, 0.0f);
        Corner(right, top, 1.0f, 1.0f);
        Corner(left, top, 0.0f, 1.0f);
    }
}

void* fn_7FD775A4(FrontEndIcon* icon) {
    fn_7FD77924(icon);
    icon->mPage = 0x7F;
    return icon;
}

void fn_7FD775DC() { lbl_80096344 = false; }

// Draws the turning symbol from 60 sides and keeps the pictures.
void fn_7FD775E8() {
    if (lbl_80096344) return;
    s32 i;
    const u32 size = fn_80034A10(32, 32, 1, false, 0);
    lbl_80096348 = static_cast<u8*>(HeapAlloc(size * kNumMarks, 0));
    MemClear(lbl_80096348, size * kNumMarks);
    DCFlushRange(lbl_80096348, size * kNumMarks);
    Mtx44 projection;
    fn_8002FF74(&projection, 0.5f * gGame.mHeight, 0.5f * -gGame.mHeight, 0.5f * -gGame.mWidth, 0.5f * gGame.mWidth, 0.0f, 1000.0f);
    fn_8003761C(&projection, 1);
    const ModelHandle model = ModelNew("rebelSymbolMenu", 0);
    ModelMakeWireFrame(model);
    const GXColor ambient = {0xFF, 0xFF, 0xFF, 0};
    fn_7FD33CA4(lbl_80096200, 1, &ambient);
    Mtx34 matrix, turn;
    Mtx34 place = *fn_7FD33C48(lbl_80096200);
    f32 height = 150.0f;            // the symbol's place, copied below
    Vec3 pos;
    pos.x = 0.0f;
    pos.y = height;
    pos.z = -50.0f;
    fn_7FC8FD64(&place, &pos, 3);
    for (i = 0; i < kNumMarks; i++) {
        fn_7FC90014(&turn, 90.0f * i / 60.0f);
        fn_7FC9077C(&turn, 0.5f);
        fn_7FC90610(&matrix, &place, &turn);
        ModelSetColor(model, 0xFF, 0xFF, 0xFF, 0xFF);
        ModelDrawWireFrame(model, &matrix, 3, 0);
        VideoCopyPart(lbl_80096348 + i * size, gGame.mWidth / 2 - 16, gGame.mHeight / 2 - 166, 32, 32, 40);
        fn_80034C34(&lbl_7FE1D7E8[i], lbl_80096348 + i * size, 32, 32, 1, 0, 0, false);
    }
    ModelDelete(model);
    lbl_80096344 = true;
}

void fn_7FD778EC() {
    if (lbl_80096344 == true) {
        HeapFree(lbl_80096348);
        lbl_80096344 = false;
    }
}

void fn_7FD77924(FrontEndIcon* icon) {
    icon->mWantedSpeed = 0.0f;
    icon->mAngle = 0.0f;
    icon->mSpeed = 0.0f;
    icon->mRight = 0;
    icon->mSize = 0.52f;
    icon->mScreenX = 0.0f;
    icon->mScreenY = 0.0f;
    icon->mX = 0.0f;
    icon->mY = 0.0f;
    icon->mNode = -1;
}

void fn_7FD77960(FrontEndIcon* icon, s16 node) {
    icon->mNode = node;
    icon->mObject = lbl_800962E8->mNextMenuKind != 31 ? lbl_800962E8->mMenus[lbl_800962E8->mNextMenuKind - 5]
        : lbl_800962E8->mMenuKinds[lbl_800962E8->mPage] != 30
        ? lbl_800962E8->mMenus[lbl_800962E8->mMenuKinds[lbl_800962E8->mPage] - 5] : nullptr;
}

void fn_7FD779BC(FrontEndIcon* icon) {
    Mtx34 matrix;
    f32 x, y;
    if (icon->mRight == 1) {
        if (icon->mNode != -1) {
            fn_7FD7A288(static_cast<FrontEndObject*>(icon->mObject), icon->mNode, &matrix);
            icon->mScreenX = icon->mX + (matrix.m[0][3] - 0.5f * gGame.mWidth);
            icon->mScreenY = icon->mY + (0.5f * gGame.mHeight - matrix.m[1][3]);
        } else {
            fn_7FD3EA58(icon->mBox, &x, &y);
            if (fn_7FD3EB14(icon->mBox) == 0)
                x -= 16.0f;
            else if (fn_7FD3EB14(icon->mBox) != 2)
                x += 20.0f;
            fn_7FD7800C(icon, x, y);
        }
    }
    if (0.0f != icon->mWantedSpeed) {
        if (icon->mSpeed < icon->mWantedSpeed) {
            icon->mSpeed += 700.0f * gGame.mDelta;
            if (icon->mSpeed > icon->mWantedSpeed) icon->mSpeed = icon->mWantedSpeed;
        }
        if (1.0f != icon->mSize) {
            icon->mSize += gGame.mDelta;
            if (icon->mSize > 1.0f) icon->mSize = 1.0f;
        }
    } else {
        if (0.52f != icon->mSize) {
            icon->mSize -= gGame.mDelta;
            if (icon->mSize < 0.52f) icon->mSize = 0.52f;
        }
        if (0.0f == icon->mAngle && 0.0f == icon->mSpeed) return;
        const f32 left = 180.0f - icon->mAngle;
        const f32 speed = 300.0f * (1.0f / 180.0f * left);
        if (speed > icon->mSpeed - 1400.0f * gGame.mDelta) icon->mSpeed = speed;
        if (icon->mSpeed < 1.0f && left < 1.0f) {
            icon->mSpeed = 0.0f;
            icon->mAngle = 0.0f;
        }
    }
    icon->mAngle += icon->mSpeed * gGame.mDelta;
    if (icon->mAngle >= 180.0f) icon->mAngle -= 180.0f;
}

// Before those of fn_7FD77DCC.
void fn_7FD77C50() {
    if (lbl_80096200) fn_7FD33BDC(lbl_80096200);
    fn_8003785C(60);
    fn_8003477C(0);
    fn_80036C8C(1);
    fn_80032AA4(1);
    fn_80036AEC(0, 0, 0, 4);
    fn_800327D4(0, 1, 4, 60, false, 125);
    fn_80036468(0, 15, 12, 2, 15);
    fn_8003656C(0, 0, 0, 0, true, 0);
    fn_800364E8(0, 7, 1, 4, 7);
    fn_8003662C(0, 0, 0, 0, true, 0);
    fn_80036A18(7, 0, 0, 7, 0);
    fn_80036F74(1, 4, 5, 0);
    fn_800370F8(false, 7, false);
    fn_80037170(true);
    fn_800333A4(0);
    fn_800322F4();
    fn_80031E54(9, 1);
    fn_80031E54(13, 1);
    fn_80032340(0, 9, 0, 4, 0);
    fn_80032340(0, 13, 1, 4, 0);
}

// In the color of its text, then its shadow.
void fn_7FD77DCC(FrontEndIcon* icon) {
    if (icon->mRight == 1) {
        u8 r, g, b, a;
        GXColor color;
        s32 mark;
        if (icon->mAngle > 90.0f)
            mark = 1.0f / 90.0f * (60.0f * (180.0f - icon->mAngle));
        else
            mark = 1.0f / 90.0f * (60.0f * icon->mAngle);
        if (mark > kNumMarks - 1) mark = kNumMarks - 1;
        fn_80035284(&lbl_7FE1D7E8[mark], 0);
        fn_7FD3EAE8(icon->mBox, 0, &r, &g, &b, &a);
        color.r = r;
        color.g = g;
        color.b = b;
        color.a = a;
        fn_800366EC(1, color);
        f32 left, right, bottom, top;
        f32 size = 16.0f;
        f32 half = size * icon->mSize;
        f32 x = icon->mScreenX, y = icon->mScreenY;
        left = x - half;
        right = x + half;
        bottom = y - half;
        top = y + half;
        fn_80037BB4(0);
        fn_80033130(0x80, 0, 4);
        Corner(left, bottom, 0.0f, 1.0f);
        Corner(right, bottom, 1.0f, 1.0f);
        Corner(right, top, 1.0f, 0.0f);
        Corner(left, top, 0.0f, 0.0f);
        left += 5.0f;
        right += 5.0f;
        bottom -= 5.0f;
        top -= 5.0f;
        color.r = 0;
        color.g = 0;
        color.b = 0;
        color.a = a >> 2;
        fn_800366EC(1, color);
        fn_80033130(0x80, 0, 4);
        Corner(left, bottom, 0.0f, 1.0f);
        Corner(right, bottom, 1.0f, 1.0f);
        Corner(right, top, 1.0f, 0.0f);
        Corner(left, top, 0.0f, 0.0f);
    }
}

void fn_7FD7800C(FrontEndIcon* icon, f32 x, f32 y) {
    icon->mScreenX = icon->mX + (x - 0.5f * gGame.mWidth);
    icon->mScreenY = icon->mY + (10.0f + (0.5f * gGame.mHeight - y));
}

void fn_7FD78084(FrontEndIcon* icon) { icon->mWantedSpeed = 300.0f; }

void fn_7FD78090(FrontEndIcon* icon) { icon->mWantedSpeed = 0.0f; }

void* fn_7FD7809C(LeaderTable* leaders) {
    leaders->mState = LeaderTable::kHidden;
    return leaders;
}

void fn_7FD780A8(LeaderTable* leaders, bool first) {
    if (first)
        leaders->mState = LeaderTable::kComes;
    else
        leaders->mState = LeaderTable::kSecondComes;
    leaders->mTime = 0.0f;
    leaders->mOffset = 500.0f;
    leaders->mPage = lbl_800962E8->mPage;
    fn_7FD7853C(leaders);
}

void fn_7FD78100(LeaderTable* leaders) {
    if (leaders->mState == LeaderTable::kGoes) {
        leaders->mState = LeaderTable::kLast;
    } else if (leaders->mState == LeaderTable::kSecondGoes) {
        leaders->mState = LeaderTable::kSecondLast;
    } else if (leaders->mState != LeaderTable::kHidden) {
        leaders->mState = LeaderTable::kLeaves;
        leaders->mLeftAt = leaders->mOffset;
        leaders->mTime = 0.0f;
    }
}

void fn_7FD78150(LeaderTable* leaders) {
    if (leaders->mState == LeaderTable::kHidden) return;
    leaders->mTime += 0.9f * gGame.mDelta;
    switch (leaders->mState) {
    case LeaderTable::kHidden: break;
    case LeaderTable::kComes:
    case LeaderTable::kSecondComes:
        if (leaders->mTime > 1.0f) {
            leaders->mTime = 0.0f;
            leaders->mOffset = 0.0f;
            leaders->mState++;
        } else {
            const f32 left = 1.0f - leaders->mTime;
            leaders->mOffset = 500.0f * (left * (left * (left * (left * left))));
        }
        fn_7FD78330(leaders);
        break;
    case LeaderTable::kStays:
    case LeaderTable::kSecondStays:
        if (leaders->mTime > 5.0f) {
            leaders->mTime = 0.0f;
            leaders->mState++;
        }
        break;
    case LeaderTable::kGoes:
    case LeaderTable::kSecondGoes:
    case LeaderTable::kLast:
    case LeaderTable::kSecondLast:
        if (leaders->mTime > 1.0f) {
            leaders->mTime = 0.0f;
            leaders->mOffset = -500.0f;
            if (leaders->mState == LeaderTable::kGoes)
                leaders->mState++;
            else if (leaders->mState == LeaderTable::kSecondGoes)
                leaders->mState = LeaderTable::kComes;
            else
                leaders->mState = LeaderTable::kHidden;
            fn_7FD7853C(leaders);
        } else {
            const f32 time = leaders->mTime;
            leaders->mOffset = -500.0f * (time * (time * (time * (time * time))));
        }
        fn_7FD78330(leaders);
        break;
    case LeaderTable::kLeaves:
        if (leaders->mTime > 1.0f) {
            leaders->mState = LeaderTable::kHidden;
        } else {
            leaders->mOffset = 500.0f * (leaders->mTime * leaders->mTime);
            if (leaders->mLeftAt < 0.0f)
                leaders->mOffset = leaders->mLeftAt - leaders->mOffset;
            else
                leaders->mOffset = leaders->mLeftAt + leaders->mOffset;
            fn_7FD78330(leaders);
        }
        break;
    }
}

enum { kUnlockAceMode = 0x200 };

// Puts the texts where they are now: a title, then seven for each place.
void fn_7FD78330(LeaderTable* leaders) {
    s32 i;
    TextBox* const texts = lbl_800962E8->mTextBoxes[leaders->mPage];
    fn_7FD3E9A4(&texts[2], 70.0f, 145.0f + leaders->mOffset);
    f32 x;
    if (gProgress.mUnlocks & kUnlockAceMode)
        x = 449.0f;
    else
        x = 500.0f;
    for (i = 0; i < 5; i++) {
        f32 step = 50.0f, high = 145.0f;
        const f32 y = high + step * i;
        fn_7FD3E9A4(&texts[i * 7 + 3], 115.0f, y - leaders->mOffset);
        fn_7FD3E9A4(&texts[i * 7 + 4], x, y - leaders->mOffset);
        fn_7FD3E9A4(&texts[i * 7 + 5], 160.0f, y + leaders->mOffset - 12.0f);
        fn_7FD3E9A4(&texts[i * 7 + 6], 6.0f + x, y - leaders->mOffset);
        fn_7FD3E9A4(&texts[i * 7 + 7], 49.0f + (6.0f + x), y - leaders->mOffset);
        fn_7FD3E9A4(&texts[i * 7 + 8], 98.0f + (6.0f + x), y - leaders->mOffset);
        fn_7FD3E9A4(&texts[i * 7 + 9], 147.0f + (6.0f + x), y - leaders->mOffset);
    }
}

// Writes the five pilots, their ranks and medals.
void fn_7FD7853C(LeaderTable* leaders) {
    char text[256];
    const u16* const ranks[17] = {
        WIDE("Trainee"),
        WIDE("Cadet"),
        WIDE("Ensign"),
        WIDE("Officer"),
        WIDE("Lieutenant"),
        WIDE("Flight Leader"),
        WIDE("Captain"),
        WIDE("Squad Leader"),
        WIDE("Gold Leader"),
        WIDE("Major"),
        WIDE("Commander"),
        WIDE("Colonel"),
        WIDE("General"),
        WIDE("Line Admiral"),
        WIDE("Fleet Admiral"),
        WIDE("Allied Commander"),
        WIDE("Galactic Allied Commander")
    };
    const u8 points[17] = {0, 7, 11, 16, 25, 36, 43, 51, 61, 71, 81, 91, 110, 130, 140, 150, 150};
    u16 name[256];
    const HighScore* score;
    s32 i, first;
    TextBox* const texts = lbl_800962E8->mTextBoxes[leaders->mPage];
    if (leaders->mState == LeaderTable::kComes) {
        fn_7FD3E454(&texts[2], TextGetByName("FrntEnd_opts_leaders_firstFive")->mText);
        leaders->mFirstFive = 1;
        first = 0;
    } else {
        fn_7FD3E454(&texts[2], TextGetByName("FrntEnd_opts_leaders_secondFive")->mText);
        leaders->mFirstFive = 0;
        first = 5;
    }
    for (i = 0; i < 5; i++) {
        score = &gProgress.mScores.mEntries[i + first];
        fn_80051498(text, "%s%c%c%c", "\x01", score->mName[0], score->mName[1], score->mName[2]);
        fn_7FD3E418(&texts[i * 7 + 3], text);
        const s32 gold = score->mGold * 10;
        const s32 silver = score->mSilver * 6;
        const s32 bronze = score->mBronze * 3;
        const s32 sum = bronze + silver + gold;
        s32 rank;
        for (rank = 16; rank >= 0; rank--) {
            if (sum >= points[rank]) break;
        }
        if (rank == 16) {           // the last two take more than medals
            rank -= 2;
            if (score->mFlags & 0x3C) rank++;
            if (score->x0b_ == 15) rank++;
        }
        fn_7FD3FE64(name, WIDE("%s\n%s"), TextGetByName(lbl_7FDE2A1C[score->mRank])->mText, ranks[rank]);
        fn_7FD3E454(&texts[i * 7 + 5], name);
        fn_80051498(text, "\x04%d", score->mBronze);
        fn_7FD3E418(&texts[i * 7 + 6], text);
        fn_80051498(text, "\x04%d", score->mSilver);
        fn_7FD3E418(&texts[i * 7 + 7], text);
        fn_80051498(text, "\x04%d", score->mGold);
        fn_7FD3E418(&texts[i * 7 + 8], text);
        if (gProgress.mUnlocks & kUnlockAceMode) {
            fn_80051498(text, "\x04%d", score->x0b_);
            fn_7FD3E418(&texts[i * 7 + 9], text);
        } else {
            fn_7FD3E9B8(&texts[i * 7 + 9], 0);
        }
    }
}

void fn_7FD7883C(LeaderTable* leaders) {
    if (leaders->mState == LeaderTable::kStays || leaders->mState == LeaderTable::kSecondStays) leaders->mTime = 5.0f;
}

void* fn_7FD7885C(Gallery* gallery) {
    lbl_8009634C = false;
    gallery->mState = Gallery::kClosed;
    gallery->mShown = 0;
    gallery->x3e9_ = Gallery::kNone;
    gallery->mLoading = Gallery::kNoFile;
    gallery->mPage = 0xFF;
    for (long i = 0; i < Gallery::kNumPictures; i++) {
        gallery->mLoaded[i] = 0;
        gallery->mFiles[i] = nullptr;
    }
    return gallery;
}

void* fn_7FD78930(Gallery* gallery, s16 how) {
    if (gallery) {
        for (s32 i = 0; i < Gallery::kNumPictures; i++) {
            if (gallery->mFiles[i]) HeapFree(gallery->mFiles[i]);
        }
        if (how > 0) MemDelete(gallery);
    }
    return gallery;
}

void fn_7FD789B4(Gallery* gallery) {
    gallery->mState = Gallery::kOpen;
    gallery->mPage = lbl_800962E8->mPage;
}

void fn_7FD789CC(Gallery* gallery) { gallery->mState = Gallery::kCloses; }

static inline u8 Runs(const FrontEndWipe* wipe) { return wipe->mState != FrontEndWipe::kNone; }

void fn_7FD789D8(Gallery* gallery) {
    if (lbl_8009634C) {
        lbl_8009634C = false;
        const PictureFile* const file = gallery->mFiles[gallery->mLoading];
        fn_7FCC9840(&gallery->mTextures[gallery->mLoading], nullptr, file, file->mColors, true);
        gallery->mLoaded[gallery->mLoading] = 1;
        gallery->mLoading = Gallery::kNoFile;
    }
    if (gallery->mState == Gallery::kOpen) {
        if (gallery->mState == Gallery::kOpen && gallery->mLoading == Gallery::kNoFile) {
            for (s32 i = 0; i < Gallery::kNumPictures; i++) {
                if (!gallery->mLoaded[i]) {
                    fn_7FD78DF0(gallery, i);
                    break;
                }
            }
        }
    } else if (gallery->mState == Gallery::kCloses) {
        if (Runs(&lbl_800962E8->mWipe) == false) gallery->mState = Gallery::kClosed;
    }
}

void fn_7FD78AD0(Gallery* gallery) {
    if (gallery->mState != Gallery::kClosed && gallery->mPage == s32(lbl_800962E8->mPage) &&
        s32(gallery->mLoaded[gallery->mShown]) == 1) {
        if (lbl_80096200) fn_7FD33BDC(lbl_80096200);
        fn_8003785C(60);
        fn_8003477C(0);
        fn_80036C8C(1);
        fn_80032AA4(1);
        fn_80036AEC(0, 0, 0, 0xFF);
        fn_800327D4(0, 1, 4, 60, false, 125);
        fn_80035284(&gallery->mTextures[gallery->mShown], 0);
        fn_80036468(0, 15, 12, 8, 15);
        fn_800364E8(0, 7, 6, 4, 7);
        fn_8003656C(0, 0, 0, 0, true, 0);
        fn_8003662C(0, 0, 0, 0, true, 0);
        fn_80036A18(7, 0, 0, 7, 0);
        fn_80036F74(1, 4, 5, 0);
        fn_800370F8(false, 7, false);
        fn_80037170(true);
        fn_800333A4(0);
        fn_800322F4();
        fn_80031E54(9, 1);
        fn_80031E54(13, 1);
        fn_80032340(0, 9, 0, 4, 0);
        fn_80032340(0, 13, 1, 4, 0);
        f32 scale;
        if (gallery->mShown == 0)
            scale = 0.3f;
        else
            scale = 0.4f;
        const PictureFile* const file = gallery->mFiles[gallery->mShown];
        f32 left, bottom, right, top;
        right = Scaled(scale, file->mWidth);
        top = Scaled(scale, file->mHeight);
        left = -right;
        bottom = -top;
        fn_80037BB4(0);
        fn_80033130(0x80, 0, 4);
        Corner(left, bottom, 0.0f, 1.0f);
        Corner(right, bottom, 1.0f, 1.0f);
        Corner(right, top, 1.0f, 0.0f);
        Corner(left, top, 0.0f, 0.0f);
    }
}

void fn_7FD78D88(Gallery* gallery, s32 picture) {
    if (picture == Gallery::kAny) {
        picture = RandomUpTo(Gallery::kNumPictures - 1);
        while (gallery->mLoaded[picture] != 1) {
            picture++;
            if (picture == Gallery::kNumPictures) {
                picture = 0;
                break;
            }
        }
    }
    gallery->mShown = picture;
}

void fn_7FD78DF0(Gallery* gallery, s32 picture) {
    const char* const names[Gallery::kNumPictures] = {
        "frontendGal/01", "frontendGal/02", "frontendGal/03", "frontendGal/04", "frontendGal/05", "frontendGal/06",
        "frontendGal/07", "frontendGal/08", "frontendGal/09", "frontendGal/ATAT", "frontendGal/AtSt", "frontendGal/AWing",
        "frontendGal/BWing", "frontendGal/Falcon", "frontendGal/ImpShuttle", "frontendGal/mawFuelTanks",
        "frontendGal/mawPlatform", "frontendGal/mine", "frontendGal/shieldGenerator", "frontendGal/spaceGunTurret",
        "frontendGal/Speeder", "frontendGal/TieFighter", "frontendGal/TieInterceptor", "frontendGal/CloudCar",
        "frontendGal/XWing", "frontendGal/XWingCockpit", "frontendGal/YWing",
    };
    gallery->mFiles[picture] = static_cast<PictureFile*>(fn_7FD59D30(names[picture], 0, 0, true, 0, fn_7FD78E94, picture));
    gallery->mLoading = picture;
}

void fn_7FD78E94(void*, u32, u32) { lbl_8009634C = true; }

#ifndef __MWERKS__
// What the game's compiler makes to fill the tables of the screens: it copies them from constants
extern const FrontEndStep lbl_7FDE2C48[], lbl_7FDE2DD4[], lbl_7FDE2FCC[], lbl_7FDE3068[], lbl_7FDE3140[];
static inline void CopySteps(FrontEndStep* to, const FrontEndStep* from, s32 count) {
    for (s32 i = 0; i < count; i++) to[i] = from[i];
}
void fn_7FD78EA0() {
    const FrontEndStep none = {0, 0, nullptr};
    CopySteps(lbl_7FDE2E04, lbl_7FDE2C48, 33);
    lbl_7FDE2E04[33] = none;
    CopySteps(&lbl_7FDE2E04[34], lbl_7FDE2DD4, 4);
    CopySteps(lbl_7FDE3170, lbl_7FDE2FCC, 13);
    lbl_7FDE3170[13] = none;
    CopySteps(&lbl_7FDE3170[14], lbl_7FDE3068, 18);
    lbl_7FDE3170[32] = none;
    lbl_7FDE3170[33] = none;
    CopySteps(&lbl_7FDE3170[34], lbl_7FDE3140, 4);
}
#endif
