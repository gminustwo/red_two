#include "Game/FrontEnd.hpp"

#include "Engine/MoviePlayer.hpp"
#include "Engine/TextBox.hpp"
#include "Game/CraftUpgrades.hpp"
#include "Game/Game.hpp"
#include "Game/Music.hpp"
#include "Game/Progress.hpp"
#include "Game/SelectGame.hpp"
#include "Game/Sounds.hpp"
#include "Game/Stats.hpp"
#include "Game/Text.hpp"
#include "Sdk/Printf.hpp"
#include "System/Log.hpp"
#include "System/Runtime.hpp"

// (0x7FD7381C to 0x7FD7646B) More of the menus' source file: what is shown after a mission.

extern const char* const lbl_7FDE2A1C[18];      // the missions' names, for TextGetByName
#ifdef __MWERKS__
u8 lbl_7FDE22C8[0x754] = {0};           // the data of the file's start; what is in it doesn't matter here
const char* const lbl_7FDE2A1C[18] = {0};
u8 lbl_7FDE2A64[0x2C20] = {0};
static const u8 lbl_80060BC0[0x7AC] = {0};
#endif

extern u8 lbl_800962EC;             // the mission and part before the menus
extern u8 lbl_800962ED;

// Pictures of the font in place of letters: FrontEnd::mTextures. The marks beside the results are in colors 1 and 2.
enum {
    kMarkReached = 2,
    kMarkMissed = 3
};

// What counts for a medal.
enum {
    kGoalTime,
    kGoalDestroyed,
    kGoalAccuracy,
    kGoalFriendlies,
    kGoalLives,
    kGoalTargeting,
    kNumGoals
};

enum {
    kNoMedal = 5                    // nothing new, FrontEnd::x08_ and MedalRank
};

// The text that is being set up.
#define TEXT (&frontEnd->mTexts[frontEnd->mNumTexts])

// The next text of the page.
static inline void AddText(FrontEnd* frontEnd, const char* name, bool mirrored, f32 x, f32 y) {
    TextSetUpBox(TextGetByName(name), &frontEnd->mTexts[frontEnd->mNumTexts], mirrored, x, y);
}

static inline s32 PilotNow() { return gProgress.mPilot; }

// The results come by themselves after a while.
static inline void ResultsNext(FrontEnd* frontEnd, s32 from) {
    frontEnd->mDelay = 4.0f;
    frontEnd->mNextRow = 0;
    frontEnd->mNextScreen = kScreenResults;
    frontEnd->x04_ = from;
}

static inline u32 WholeMinutes(f32 minutes) { return fn_8004F5DC(minutes); }
static inline u32 SecondsLeft(f32 minutes) { return fn_8004F5DC(60.0f * (minutes - fn_8004F5DC(minutes))); }
static inline u32 Seconds(f32 minutes) {
    const u32 whole = fn_8004F5DC(minutes) * 60;
    u32 seconds = SecondsLeft(minutes);
    seconds += whole;
    return seconds;
}

void WonSetup(FrontEnd* frontEnd) {
    if (gProgress.mUnlocks & 0x200) {
        FrontEndShowScreen(frontEnd, kScreenWonAce, 0);
        return;
    }
    SelectGameClearLogoFlags(&frontEnd->mSelectGame);
    MusicPlay(0x7A, 0x77, 0x7F, 0, 0.0f);
    fn_7FD3E418(TEXT, "\x16\n\x13");
    fn_7FD3E9C0(TEXT, 2);
    fn_7FD3E9A4(TEXT, 320.0f, 170.0f);
    fn_7FD3E998(TEXT, 0.0f, 40.0f);
    frontEnd->mNumTexts++;
    for (int i = 0; i < frontEnd->mNumTexts; i++) {
        fn_7FD3E9B8(&frontEnd->mTexts[i], true);
        fn_7FD3EA1C(&frontEnd->mTexts[i], 0.8f);
        fn_7FD3EA00(&frontEnd->mTexts[i], 0, 0xEB, 0xD7, 0x7D, 0xFF);
    }
    FrontEndSetObjects(frontEnd, 30, 10, 24, true);
    ResultsNext(frontEnd, kScreenWon);
    frontEnd->mTextsFade = true;
    NewUpgradesKeep();
    if (lbl_800962EC == 7 && gStats.x36_) {
        if (lbl_800962ED == 0) {
            ProgressAddFlags(&gProgress, gProgress.mPilot, 2);
        } else {
            ProgressAddFlags(&gProgress, gProgress.mPilot, 1);
        }
    }
    ResultsKeep(frontEnd);
    fn_7FD7695C(frontEnd, 21);
}

static inline s32 PilotFlags(s32 pilot) { return gProgress.mPilots[pilot].mFlags; }

static inline void EnterScore() {
    lbl_800962F2 = ProgressEnterScore(&gProgress);
    if (gProgress.mDirty && lbl_800962F0) ProgressSave(&gProgress);
}

static inline s32 MedalOf(s32 mission) { return gProgress.mPilots[gProgress.mPilot].mMedals[mission]; }

// How many of the story's ten missions have at least a bronze medal.
static inline u8 StoryMedals() {
    u8 count = 0;
    for (s32 i = 1; i < 11; i++) {
        if (MedalOf(i) >= 2) count++;
    }
    return count;
}

// The camera's flight for a medal, FrontEnd::mFlights.
static inline s32 FlightOf(s32 medal) {
    if (medal >= 2 && medal <= 4) return medal - 2;
    return 3;
}

static inline void OpenMission(s32 mission) { ProgressOpenMission(&gProgress, gProgress.mPilot, mission); }

void ResultsKeep(FrontEnd* frontEnd) {
    if (lbl_800962EC < 10) OpenMission(lbl_800962EC + 1);
    if (gProgress.mUnlocks & 0x200) {
        if (lbl_800962EF != kScreenWonAce) fn_7FD79DCC(frontEnd->mFlights[3]);
        EnterScore();
        return;
    }
    s32 before;
    MissionRecord record;
    MissionResults(frontEnd, &record);
    before = MedalOf(lbl_800962EC);
    const s32 medal = MedalRank(frontEnd, &record);
    frontEnd->x08_ = medal;
    if (medal != kNoMedal) {
        ProgressSetMedal(&gProgress, lbl_800962EC, medal);
        if (StoryMedals() == 10) SetUnlockFlag(&gProgress, 8, true);
        FrontEndCheckAce(frontEnd);
    }
    fn_7FD79DCC(frontEnd->mFlights[FlightOf(MedalOf(lbl_800962EC))]);
    long tier = medal - 2;          // 0 to 2; long, or the compiler works it out twice
    s32 points;
    if (tier == 0) {
        points = 3;
    } else if (tier == 1) {
        points = 6;
    } else if (tier == 2) {
        points = 10;
    } else {
        points = 0;
    }
    if (points != 0) {
        s32 had;
        if (before == 2) {
            had = 3;
        } else if (before == 3) {
            had = 6;
        } else {
            had = 0;
        }
        gProgress.mPilots[gProgress.mPilot].mPoints = points + gProgress.mPilots[gProgress.mPilot].mPoints - had;
        gProgress.mDirty = 1;
    }
    EnterScore();
}

// (FrontEndCheckAce again, in place in TrainingSetup)
static inline void CheckAce() {
    u8 bronze, silver, gold;
    ProgressCountMedals(&gProgress, &bronze, &silver, &gold, gProgress.mPilot);
    if (gold == 15 && (PilotFlags(PilotNow()) & 0x3C) == 0x3C) {
        SetUnlockFlag(&gProgress, 0x40, true);
    }
}

void FrontEndCheckAce(FrontEnd*) {
    u8 bronze, silver, gold;
    ProgressCountMedals(&gProgress, &bronze, &silver, &gold, gProgress.mPilot);
    if (gold == 15 && (PilotFlags(PilotNow()) & 0x3C) == 0x3C) {
        SetUnlockFlag(&gProgress, 0x40, true);
    }
}

void WonUpdate(FrontEnd*) {}

// FrontEnd::x04_: the screen before this one, x08_: the medal, see MedalRank.
void ResultsSetup(FrontEnd* frontEnd) {
    char text[256];
    MissionRecord record;
    if (frontEnd->x04_ == kScreenLost) {
        AddText(frontEnd, "FrntEnd_missionFailed_replayLevel", false, 200.0f, 360.0f);
        frontEnd->mNumTexts++;
        AddText(frontEnd, "FrntEnd_missionFailed_backToLevelSelect", false, 200.0f, 385.0f);
        frontEnd->mNumTexts++;
        for (int i = 0; i < frontEnd->mNumTexts; i++) {
            fn_7FD3E9B8(&frontEnd->mTexts[i], true);
            fn_7FD3EA1C(&frontEnd->mTexts[i], 0.8f * 0.8f);
        }
        frontEnd->mNumRows = 2;
        FrontEndMarkRow(frontEnd);
    }
    AddText(frontEnd, lbl_7FDE2A1C[lbl_800962EC], false, 320.0f, 400.0f);
    fn_7FD3E9B8(TEXT, true);
    fn_7FD3EA1C(TEXT, 0.8f);
    fn_7FD3E9A4(TEXT, 320.0f, 80.0f);
    fn_7FD3EA00(TEXT, 0, 0xEB, 0xD7, 0x7D, 0xFF);
    fn_7FD3E9C0(TEXT, 2);
    frontEnd->mNumTexts++;
    if (frontEnd->x04_ == kScreenWon || frontEnd->x04_ == kScreenWonAce) {
        AddText(frontEnd, "FrntEnd_missionSuccessful_missionSuccessful", false, 320.0f, 400.0f);
    } else if (frontEnd->x04_ == kScreenGameOver) {
        AddText(frontEnd, "FrntEnd_gameOver_gameOver", false, 320.0f, 400.0f);
    } else {
        AddText(frontEnd, "FrntEnd_missionFailed_missionFailed", false, 320.0f, 400.0f);
    }
    fn_7FD3EA2C(TEXT, frontEnd->mFont);
    fn_7FD3E9B8(TEXT, true);
    fn_7FD3EA1C(TEXT, 0.6f);
    fn_7FD3E9A4(TEXT, 320.0f, 110.0f);
    fn_7FD3E9C0(TEXT, 2);
    frontEnd->mNumTexts++;

    MissionResults(frontEnd, &record);
    if (frontEnd->x04_ != kScreenLost || lbl_800962EC == 15) {
        if (lbl_800962EC != 15) {
            AddText(frontEnd, "FrntEnd_missionSuccessful_parameters", false, 110.0f, 271.0f);
        } else {
            AddText(frontEnd, "FrntEnd_missionSuccessful_paramtersDS2", false, 110.0f, 271.0f);
        }
        fn_7FD3E9B8(TEXT, true);
        fn_7FD3EA1C(TEXT, 0.5f);
        fn_7FD3E9A4(TEXT, 110.0f, 180.0f);
        fn_7FD3E9C0(TEXT, 0);
        frontEnd->mNumTexts++;
    }

    // What was enough for the next medal
    const u8 mission = lbl_800962EC;
    long rank = frontEnd->x08_;
    const s32 has = MedalOf(mission);
    if (rank == 1) rank = kNoMedal;
    const s32 medal = rank - 2;
    const MissionRecord* wanted;
    u8 marks[kNumGoals];
    if (has != 4 && !(gProgress.mUnlocks & 0x200)) {
        s32 next;
        if (rank != kNoMedal) {
            next = medal + 1;
        } else if (has < 2) {
            next = 0;
        } else if (has < 4) {
            next = has - 1;
        } else {
            goto all;
        }
        wanted = &frontEnd->mMedals[next + mission * 3];
        const f32 wantedMinutes = wanted->mMinutes;
        u32 wantedTime = WholeMinutes(wantedMinutes);
        const f32 minutes = record.mMinutes;
        u32 time = WholeMinutes(minutes);
        u32 wantedSeconds = SecondsLeft(wantedMinutes);
        wantedSeconds += wantedTime * 60;
        u32 seconds = SecondsLeft(minutes);
        seconds += time * 60;
        if (seconds <= wantedSeconds) {
            marks[kGoalTime] = kMarkReached;
        } else {
            marks[kGoalTime] = kMarkMissed;
        }
        if (record.mDestroyed >= wanted->mDestroyed) {
            marks[kGoalDestroyed] = kMarkReached;
        } else {
            marks[kGoalDestroyed] = kMarkMissed;
        }
        if (record.mAccuracy >= wanted->mAccuracy) {
            marks[kGoalAccuracy] = kMarkReached;
        } else {
            marks[kGoalAccuracy] = kMarkMissed;
        }
        if ((mission != 15 && record.mFriendliesLost <= wanted->mFriendliesLost) ||
            (mission == 15 && record.mFriendliesLost >= wanted->mFriendliesLost)) {
            marks[kGoalFriendlies] = kMarkReached;
        } else {
            marks[kGoalFriendlies] = kMarkMissed;
        }
        if (record.mLivesLost <= wanted->mLivesLost) {
            marks[kGoalLives] = kMarkReached;
        } else {
            marks[kGoalLives] = kMarkMissed;
        }
        if (record.mTargeting >= wanted->mTargeting) {
            marks[kGoalTargeting] = kMarkReached;
        } else {
            marks[kGoalTargeting] = kMarkMissed;
        }
    } else {
    all:
        for (s32 i = 0; i < kNumGoals; i++) marks[i] = kMarkReached;
    }

    if (frontEnd->x04_ != kScreenLost || mission == 15) {
        const f32 minutes = record.mMinutes;
        const u32 left = SecondsLeft(minutes);
        fn_80051498(text, "%c%d:%02d\n%c%d\n%c%d%%\n%c%d\n%c%d\n%c%d%%\n", marks[kGoalTime], WholeMinutes(minutes),
                    left, marks[kGoalDestroyed], record.mDestroyed, marks[kGoalAccuracy], record.mAccuracy,
                    marks[kGoalFriendlies], record.mFriendliesLost, marks[kGoalLives], record.mLivesLost, marks[kGoalTargeting], s32(record.mTargeting));
        fn_7FD3E418(TEXT, text);
        fn_7FD3E9F8(TEXT, 1.0f);
        fn_7FD3E9B8(TEXT, true);
        fn_7FD3EA2C(TEXT, frontEnd->mFont);
        fn_7FD3E9C0(TEXT, 3);
        fn_7FD3E9A4(TEXT, 420.0f, 180.0f);
        fn_7FD3EA1C(TEXT, 0.5f);
        fn_7FD3EA00(TEXT, 1, 0x64, 0xFF, 0x64, 0xFF);
        fn_7FD3EA00(TEXT, 2, 0xFF, 0x64, 0x78, 0xFF);
        frontEnd->mNumTexts++;
        if (rank != 4 && has != 4 && !(gProgress.mUnlocks & 0x200)) {
            const f32 minutes = wanted->mMinutes;
            const u32 left = SecondsLeft(minutes);
            fn_80051498(text, "\x02%d:%02d\n%d\n%d%%\n%d\n%d\n%d%%\n", WholeMinutes(minutes), left,
                        wanted->mDestroyed, wanted->mAccuracy, wanted->mFriendliesLost,
                        wanted->mLivesLost, s32(wanted->mTargeting));
            fn_7FD3E418(TEXT, text);
            fn_7FD3E9F8(TEXT, 1.0f);
            fn_7FD3E9B8(TEXT, true);
            fn_7FD3EA2C(TEXT, frontEnd->mFont);
            fn_7FD3E9C0(TEXT, 3);
            fn_7FD3E9A4(TEXT, 535.0f, 180.0f);
            fn_7FD3EA1C(TEXT, 0.5f);
            fn_7FD3EA00(TEXT, 1, 0x64, 0xFF, 0x64, 0xFF);
            frontEnd->mNumTexts++;
            AddText(frontEnd, "FrntEnd_missionSuccessful_forNextMedal", false, 448.0f, 140.0f);
            fn_7FD3EA1C(TEXT, 0.5f);
            fn_7FD3E9B8(TEXT, true);
            fn_7FD3E998(TEXT, 0.0f, -10.0f);
            frontEnd->mNumTexts++;
        } else {
            fn_7FD3E9A4(&frontEnd->mTexts[frontEnd->mNumTexts - 1], 480.0f, 180.0f);
        }
    } else {
        // Why it was lost
        s32 kind;
        s32 number = mission;
        char name[256];
        const char* const kinds[2] = {"level", "bonus"};
        if (mission <= 10) {
            kind = 0;
        } else {
            kind = 1;
            if (number >= 14) number--;
            if (number >= 13) number--;
            number -= 10;
        }
        fn_80051498(name, "FrntEnd_missionFailed_%s%d_%d", kinds[kind], number, gGame.mLostReason);
        LogPrintf("fail str %d %d %s\n", kind, number, name);
        AddText(frontEnd, name, false, 320.0f, 240.0f);
        fn_7FD3E9C0(TEXT, 2);
        fn_7FD3E9B8(TEXT, true);
        fn_7FD3EA1C(TEXT, 0.6f);
    }

    if (frontEnd->x04_ == kScreenWon || lbl_800962EC == 15 || frontEnd->x04_ == kScreenWonAce) {
        if (!(gProgress.mUnlocks & 0x200)) {
            const char* const awarded[4] = {"FrntEnd_missionSuccessful_bronzeMedalAwarded",
                                            "FrntEnd_missionSuccessful_silverMedalAwarded",
                                            "FrntEnd_missionSuccessful_goldMedalAwarded",
                                            "FrntEnd_missionSuccessful_noMedalAwarded"};
            AddText(frontEnd, awarded[medal], false, 320.0f, 340.0f);
            fn_7FD3E9C0(TEXT, 2);
            fn_7FD3E9B8(TEXT, true);
            fn_7FD3EA1C(TEXT, 0.5f);
            frontEnd->mNumTexts++;
            u16 line[256];
            if (medal != 3) {
                const u8 points[3] = {3, 6, 10};
                AddText(frontEnd, "FrntEnd_missionSuccessful_pointsEarned", false, 320.0f, 370.0f);
                fn_7FD3FE64(line, TextGetByName("FrntEnd_missionSuccessful_pointsEarned")->mText, points[medal]);
                fn_7FD3E454(TEXT, line);
                fn_7FD3E9C0(TEXT, 2);
                fn_7FD3E9B8(TEXT, true);
                fn_7FD3EA1C(TEXT, 0.5f);
                frontEnd->mNumTexts++;
            }
            AddText(frontEnd, "FrntEnd_missionSuccessful_youHavePoints", false, 320.0f, 410.0f);
            const u16 points = gProgress.mPilots[gProgress.mPilot].mPoints;
            if (points != 1) {
                fn_7FD3FE64(line, TextGetByName("FrntEnd_missionSuccessful_youHavePoints")->mText, points);
            } else {
                fn_7FD3FE64(line, TextGetByName("FrntEnd_missionSuccessful_youHavePoint")->mText, points);
            }
            fn_7FD3E454(TEXT, line);
            fn_7FD3E9C0(TEXT, 2);
            fn_7FD3EA1C(TEXT, 0.5f);
            fn_7FD3E9B8(TEXT, true);
            frontEnd->mNumTexts++;
        }
        // The upgrade that was found
        for (s32 i = 0; i < 7; i++) {
            const u8 found = NewUpgradesGet(i);
            if (found) {
                long level;
                if (u32(i - 4) <= 2) {          // these have only one
                    level = 1;
                } else {
                    level = found;
                }
                const char* const levels[4] = {"", "Adv", "Seek", "AdvSeek"};
                const char* const upgrades[7] = {"conMissiles", "clustMissiles", "torps", "bombs", "lasers", "shields",
                                                 "targettingComputer"};
                fn_80051498(text, "FrntEnd_missionSuccessful_upgrades_%s%s", upgrades[i], levels[level]);
                LogPrintf("%s\n", text);
                AddText(frontEnd, text, false, 320.0f, 315.0f);
                fn_7FD3E9B8(TEXT, true);
                fn_7FD3E9C0(TEXT, 2);
                frontEnd->mNumTexts++;
                break;
            }
        }
    }
    frontEnd->x33_ = 1;
}

void ResultsInput(FrontEnd* frontEnd) {
    if (frontEnd->x04_ == kScreenWon || frontEnd->x04_ == kScreenWonAce) {
        if (frontEnd->mPressed & kButtonA) {
            fn_7FD5123C(kSoundAccept, 0x40);
            FrontEndGoTo(frontEnd, kScreenLeave, 0);
        }
    } else if (frontEnd->x04_ == kScreenLost) {
        if (frontEnd->mPressed & kButtonA) {
            fn_7FD5123C(kSoundAccept, 0x40);
            fn_7FD77158(&frontEnd->mLaser, frontEnd->mRow, 1, frontEnd->mPage);
            FrontEndGoTo(frontEnd, kScreenLeave, frontEnd->mRow ^ 1);
        }
    } else if (frontEnd->x04_ == kScreenGameOver) {
        if (frontEnd->mPressed & kButtonA) {
            fn_7FD5123C(kSoundAccept, 0x40);
            FrontEndGoTo(frontEnd, kScreenLeaders, 0);
        }
    }
}

void LostSetup(FrontEnd* frontEnd) {
    SelectGameClearLogoFlags(&frontEnd->mSelectGame);
    frontEnd->x3f_ = true;
    MusicPlay(0x7C, 0x79, 0x7F, 0, 0.0f);
    fn_7FD3E418(TEXT, "\x16\n\x14");
    fn_7FD3E9A4(TEXT, 320.0f, 170.0f);
    fn_7FD3E998(TEXT, 0.0f, 40.0f);
    fn_7FD3E9C0(TEXT, 2);
    fn_7FD3EA1C(TEXT, 0.8f);
    fn_7FD3E9B8(TEXT, true);
    fn_7FD3EA00(TEXT, 0, 0xEB, 0xD7, 0x7D, 0xFF);
    frontEnd->mNumTexts++;
    FrontEndSetObjects(frontEnd, 30, 10, 24, true);
    ResultsNext(frontEnd, kScreenLost);
    frontEnd->x08_ = kNoMedal;
    frontEnd->mTextsFade = true;
    if (lbl_800962EC != 15) {
        fn_7FD79DCC(frontEnd->mFlights[3]);
    } else {
        ResultsKeep(frontEnd);
        if (gProgress.mDirty && lbl_800962F0) ProgressSave(&gProgress);
    }
    fn_7FD7695C(frontEnd, 21);
}

void LostUpdate(FrontEnd*) {}

// How the training went: of the four times each is -1 without one.
struct TrainingResults {
    s32 x00_;
    s32 x04_;
    f32 x08_[4];                    // minutes
    s32 mShot[3];                   // +0x18: all three the same
    s32 mBonus;                     // +0x24
};

// What was reached, the times in minutes.
static inline void TrainingGet(TrainingResults* results) {
    results->x00_ = gStats.x4c_[0];
    results->x04_ = gStats.x4c_[1];
    results->x08_[0] = gStats.x5c_[1];
    if (-1.0f != results->x08_[0]) results->x08_[0] /= 60.0f;
    results->x08_[1] = gStats.x5c_[0];
    if (-1.0f != results->x08_[1]) results->x08_[1] /= 60.0f;
    results->x08_[2] = gStats.x5c_[2];
    if (-1.0f != results->x08_[2]) results->x08_[2] /= 60.0f;
    results->x08_[3] = gStats.x5c_[3];
    if (-1.0f != results->x08_[3]) results->x08_[3] /= 60.0f;
    const s32 shots = gStats.x4c_[2];
    results->mShot[0] = shots;
    results->mShot[1] = shots;
    results->mShot[2] = shots;
    results->mBonus = gStats.x4c_[3];
}

static inline bool InTime(f32 minutes, f32 limit) {
    const u32 most = Seconds(limit);
    return Seconds(minutes) <= most;
}

void TrainingSetup(FrontEnd* frontEnd) {
    char text[256];
    u16 line[256];
    s32 wanted[3];
    TrainingResults results;
    u8 mark0, mark1, mark2, mark3, mark4, mark5, mark6, mark7, mark8;
    MusicPlay(0x6E, 0x65, 0x79, 0, 0.0f);
    frontEnd->x3f_ = true;
    AddText(frontEnd, "FrntEnd_training_restartTraining", false, 200.0f, 408.0f);
    fn_7FD3E9B8(TEXT, true);
    fn_7FD3EA1C(TEXT, 0.8f * 0.8f);
    fn_7FD3E9C0(TEXT, 0);
    frontEnd->mNumTexts++;
    AddText(frontEnd, "FrntEnd_training_backToMissionSelect", false, 200.0f, 435.0f);
    fn_7FD3E9B8(TEXT, true);
    fn_7FD3EA1C(TEXT, 0.8f * 0.8f);
    fn_7FD3E9C0(TEXT, 0);
    frontEnd->mNumTexts++;

    s32 done = 0;
    TrainingResults* const reached = &results;
    TrainingGet(reached);
    wanted[0] = 20;
    wanted[1] = 40;
    wanted[2] = 60;

    AddText(frontEnd, lbl_7FDE2A1C[lbl_800962EC], false, 320.0f, 30.0f);
    fn_7FD3E9A4(TEXT, 320.0f, 55.0f);
    fn_7FD3E9B8(TEXT, true);
    fn_7FD3EA1C(TEXT, 0.8f);
    fn_7FD3E9C0(TEXT, 2);
    fn_7FD3EA00(TEXT, 0, 0xEB, 0xD7, 0x7D, 0xFF);
    frontEnd->mNumTexts++;
    AddText(frontEnd, "FrntEnd_training_parameters", false, 0.0f, 0.0f);
    fn_7FD3E9A4(TEXT, 100.0f, 110.0f);
    fn_7FD3E9B8(TEXT, true);
    fn_7FD3EA1C(TEXT, 0.5f);
    frontEnd->mNumTexts++;

    const long hits = results.x00_;
    if (hits >= 12) {
        done++;
        mark0 = kMarkReached;
    } else {
        mark0 = kMarkMissed;
    }
    const long passes = results.x04_;
    if (passes >= 12) {
        mark1 = kMarkReached;
        done++;
    } else {
        mark1 = kMarkMissed;
    }
    f32 time0;
    if (-1.0f != (time0 = results.x08_[0]) && InTime(time0, 0.8333333f)) {
        mark2 = kMarkReached;
        done++;
    } else {
        mark2 = kMarkMissed;
    }
    f32 time1;
    if (-1.0f != (time1 = results.x08_[1]) && InTime(time1, 0.6666667f)) {
        mark3 = kMarkReached;
        done++;
    } else {
        mark3 = kMarkMissed;
    }
    f32 time2;
    if (-1.0f != (time2 = results.x08_[2]) && InTime(time2, 1.0f)) {
        mark4 = kMarkReached;
        done++;
    } else {
        mark4 = kMarkMissed;
    }
    f32 time3;
    if (-1.0f != (time3 = results.x08_[3]) && InTime(time3, 0.95f)) {
        mark5 = kMarkReached;
        done++;
    } else {
        mark5 = kMarkMissed;
    }
    const long shot0 = results.mShot[0];
    if (shot0 >= wanted[0]) {
        mark6 = kMarkReached;
        done++;
    } else {
        mark6 = kMarkMissed;
    }
    const long shot1 = results.mShot[1];
    if (shot1 >= wanted[1]) {
        mark7 = kMarkReached;
        done++;
    } else {
        mark7 = kMarkMissed;
    }
    const long shot2 = results.mShot[2];
    if (shot2 >= wanted[2]) {
        mark8 = kMarkReached;
        done++;
    } else {
        mark8 = kMarkMissed;
    }

    const s32 first = frontEnd->mNumTexts;
    if (results.x00_ != -1) {
        fn_80051498(text, "%c%d", mark0, hits);
        fn_7FD3E418(TEXT, text);
        frontEnd->mNumTexts++;
    }
    if (results.x04_ != -1) {
        fn_80051498(text, "\n%c%d", mark1, passes);
        fn_7FD3E418(TEXT, text);
        frontEnd->mNumTexts++;
    }
    if (-1.0f != time0) {
        const u32 left = SecondsLeft(time0);
        fn_80051498(text, "\n\n\n%c%d:%02d", mark2, WholeMinutes(time0), left);
        fn_7FD3E418(TEXT, text);
        frontEnd->mNumTexts++;
    }
    if (-1.0f != time1) {
        const u32 left = SecondsLeft(time1);
        fn_80051498(text, "\n\n\n\n%c%d:%02d", mark3, WholeMinutes(time1), left);
        fn_7FD3E418(TEXT, text);
        frontEnd->mNumTexts++;
    }
    if (-1.0f != time2) {
        const u32 left = SecondsLeft(time2);
        fn_80051498(text, "\n\n\n\n\n\n%c%d:%02d", mark4, WholeMinutes(time2), left);
        fn_7FD3E418(TEXT, text);
        frontEnd->mNumTexts++;
    }
    if (-1.0f != time3) {
        const u32 left = SecondsLeft(time3);
        fn_80051498(text, "\n\n\n\n\n\n\n%c%d:%02d", mark5, WholeMinutes(time3), left);
        fn_7FD3E418(TEXT, text);
        frontEnd->mNumTexts++;
    }
    if (results.mShot[0] != -1) {
        if (shot0 > 40) {
            fn_80051498(text, "\n\n\n\n\n\n\n\n\n%c%d\n%c%d\n%c%d", mark6, shot0, mark7, shot1,
                        mark8, shot2);
        } else if (shot0 > 20) {
            fn_80051498(text, "\n\n\n\n\n\n\n\n\n%c%d\n%c%d", mark6, shot0, mark7, shot1);
        } else {
            fn_80051498(text, "\n\n\n\n\n\n\n\n\n%c%d", mark6, shot0);
        }
        fn_7FD3E418(TEXT, text);
        frontEnd->mNumTexts++;
    }
    for (s32 i = first; i < frontEnd->mNumTexts; i++) {
        fn_7FD3E9B8(&frontEnd->mTexts[i], true);
        fn_7FD3E9C0(&frontEnd->mTexts[i], 3);
        fn_7FD3E9A4(&frontEnd->mTexts[i], 400.0f, 110.0f);
        fn_7FD3EA1C(&frontEnd->mTexts[i], 0.5f);
        fn_7FD3EA00(&frontEnd->mTexts[i], 1, 0x64, 0xFF, 0x64, 0xFF);
        fn_7FD3EA00(&frontEnd->mTexts[i], 2, 0xFF, 0x64, 0x78, 0xFF);
    }

    // What it takes
    const u32 left3 = SecondsLeft(0.95f);
    const u32 whole3 = WholeMinutes(0.95f);
    const u32 left2 = SecondsLeft(1.0f);
    const u32 whole2 = WholeMinutes(1.0f);
    const u32 left1 = SecondsLeft(0.6666667f);
    const u32 whole1 = WholeMinutes(0.6666667f);
    const u32 left0 = SecondsLeft(0.8333333f);
    fn_80051498(text, "\x02%d\n%d\n\n%d:%02d\n%d:%02d\n\n%d:%02d\n%d:%02d\n\n%d\n%d\n%d", 12, 12, WholeMinutes(0.8333333f),
                left0, whole1, left1, whole2, left2, whole3, left3, wanted[0], wanted[1], wanted[2]);
    fn_7FD3E418(TEXT, text);
    fn_7FD3E9F8(TEXT, 1.0f);
    fn_7FD3E9B8(TEXT, true);
    fn_7FD3EA2C(TEXT, frontEnd->mFont);
    fn_7FD3E9C0(TEXT, 3);
    fn_7FD3E9A4(TEXT, 535.0f, 110.0f);
    fn_7FD3EA1C(TEXT, 0.5f);
    fn_7FD3EA00(TEXT, 1, 0x64, 0xFF, 0x64, 0xFF);
    frontEnd->mNumTexts++;
    if (results.mBonus >= 2) done++;
    if (reached->mBonus > 0) {
        const s32 bonus = gStats.x4c_[3];
        fn_7FD3FE64(line, TextGetByName("FrntEnd_training_bonusItemsFound")->mText, bonus);
        fn_7FD3E454(TEXT, line);
        fn_7FD3E9C0(TEXT, 2);
        fn_7FD3E9B8(TEXT, true);
        fn_7FD3E9A4(TEXT, 320.0f, 382.0f);
        fn_7FD3EA1C(TEXT, 0.5f);
        frontEnd->mNumTexts++;
    }

    u16 flag;                       // of this part of the training
    if (gGame.mNextPart == 0) {
        flag = 4;
    } else if (gGame.mNextPart == 1) {
        flag = 8;
    } else if (gGame.mNextPart == 2) {
        flag = 0x10;
    } else if (gGame.mNextPart == 3) {
        flag = 0x20;
    }
    if (done == 10) ProgressAddFlags(&gProgress, gProgress.mPilot, flag);
    if (PilotFlags(gProgress.mPilot) & flag) {
        AddText(frontEnd, "FrntEnd_training_areaComplete", false, 320.0f, 80.0f);
        fn_7FD3E9B8(TEXT, true);
        fn_7FD3EA1C(TEXT, 0.8f * 0.8f);
        frontEnd->mNumTexts++;
    }
    frontEnd->mNumRows = 2;
    FrontEndMarkRow(frontEnd);
    FrontEndSetObjects(frontEnd, 7, 10, 24, true);
    fn_7FD7695C(frontEnd, 21);
    fn_7FD7A344(frontEnd->mMenuObjects[frontEnd->mPage ^ 1][7 - 5], 0.0f);
    CheckAce();
    EnterScore();
}

void TrainingInput(FrontEnd* frontEnd) {
    if (frontEnd->mPressed & kButtonA) {
        fn_7FD5123C(kSoundAccept, 0x40);
        fn_7FD77158(&frontEnd->mLaser, frontEnd->mRow, 1, frontEnd->mPage);
        FrontEndGoTo(frontEnd, kScreenLeave, frontEnd->mRow ^ 1);
    }
}

void GameOverSetup(FrontEnd* frontEnd) {
    SelectGameClearLogoFlags(&frontEnd->mSelectGame);
    MusicPlay(0x7C, 0x79, 0x7F, 0, 0.0f);
    fn_7FD3E418(TEXT, "\x15\n\x17");
    fn_7FD3EA00(TEXT, 0, 0xEB, 0xD7, 0x7D, 0xFF);
    fn_7FD3E9A4(TEXT, 320.0f, 170.0f);
    fn_7FD3E998(TEXT, 0.0f, 40.0f);
    fn_7FD3E9C0(TEXT, 2);
    frontEnd->mNumTexts++;
    for (int i = 0; i < frontEnd->mNumTexts; i++) {
        fn_7FD3E9B8(&frontEnd->mTexts[i], true);
        fn_7FD3E9C0(&frontEnd->mTexts[i], 2);
    }
    FrontEndSetObjects(frontEnd, 30, 10, 24, true);
    ResultsNext(frontEnd, kScreenGameOver);
    frontEnd->x08_ = kNoMedal;
    frontEnd->mTextsFade = true;
    if (lbl_800962EC != 15) {
        fn_7FD79DCC(frontEnd->mFlights[3]);
    } else {
        ResultsKeep(frontEnd);
        if (gProgress.mDirty && lbl_800962F0) ProgressSave(&gProgress);
    }
    fn_7FD7695C(frontEnd, 21);
}

void GameOverInput(FrontEnd* frontEnd) {
    if (frontEnd->mPressed & kButtonA) FrontEndGoTo(frontEnd, kScreenResults, 0);
}

void CreditsSetup(FrontEnd*) {
    gGame.mNextStep = kStepScenes;
    gGame.mNextMission = 23;
    gGame.mNextPart = 0;
    fn_7FD30A38();
}

void CreditsUpdate(FrontEnd*) {
    if (fn_7FD30AC0()) gGame.x219_ = true;
}

void AudioTestSetup(FrontEnd*) {
    gGame.mNextStep = kStepScenes;
    gGame.mNextMission = 13;
    gGame.mNextPart = 0;
    fn_7FD30A38();
}

void AudioTestUpdate(FrontEnd*) {
    if (fn_7FD30AC0()) gGame.x219_ = true;
}

void EndingSetup(FrontEnd*) {
    gGame.mNextStep = kStepScenes;
    gGame.mNextMission = 14;
    gGame.mNextPart = 0;
    fn_7FD30A38();
}

void EndingUpdate(FrontEnd*) {
    if (fn_7FD30AC0()) gGame.x219_ = true;
}

void WonAceSetup(FrontEnd* frontEnd) {
    MusicPlay(0x7A, 0x77, 0x7F, 0, 0.0f);
    fn_7FD3E418(TEXT, "\x16\n\x13");
    fn_7FD3E9C0(TEXT, 2);
    fn_7FD3E9A4(TEXT, 320.0f, 170.0f);
    fn_7FD3E998(TEXT, 0.0f, 40.0f);
    frontEnd->mNumTexts++;
    for (int i = 0; i < frontEnd->mNumTexts; i++) {
        fn_7FD3E9B8(&frontEnd->mTexts[i], true);
        fn_7FD3EA1C(&frontEnd->mTexts[i], 0.8f);
        fn_7FD3EA00(&frontEnd->mTexts[i], 0, 0xEB, 0xD7, 0x7D, 0xFF);
    }
    FrontEndSetObjects(frontEnd, 30, 10, 24, true);
    ResultsNext(frontEnd, kScreenWonAce);
    frontEnd->mTextsFade = true;
    NewUpgradesKeep();
    fn_7FD7695C(frontEnd, 21);
    fn_7FD79DCC(frontEnd->mFlights[4]);
    fn_7FD58970(&gProgress, PilotNow(), lbl_800962EC);
    if (lbl_800962EC == 7 && gStats.x36_) {
        if (lbl_800962ED == 0) {
            ProgressAddFlags(&gProgress, gProgress.mPilot, 2);
        } else {
            ProgressAddFlags(&gProgress, gProgress.mPilot, 1);
        }
    }
    ResultsKeep(frontEnd);
}
