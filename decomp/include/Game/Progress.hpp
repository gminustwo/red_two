#pragma once

#include "types.h"

// What one pilot has done.
struct PilotRecord {
    enum { kNumMissions = 26 };

    u32 mId;                        // +0x000: counts up with every new pilot, so that equal names stay apart
    char mName[3];                    // +0x004: "---" for none
    u8 mUsed;                        // +0x007
    u8 mMedals[kNumMissions];       // +0x008: 0 never flown, 1 done, 2 bronze, 3 silver, 4 gold
    u8 x22_[kNumMissions];          // +0x022: 1 once fn_7FD7627C was there after the mission (the results, most likely)
    u32 mOpen;                      // +0x03C: missions that can be flown, a bit for each
    u32 mForSale;                   // +0x040: missions that can be bought with points
    u16 mPoints;                    // +0x044
    u8 mLastOpened;                 // +0x046: index into lbl_8005DF20, 0xFF for none
    u8 mUpgrades[7];                // +0x047: levels
    u16 mFlags;                     // +0x04E
    u8 x50_[200];                   // +0x050: cleared by fn_7FD52824
    u32 x118_[2];                   // +0x118: 64 flags
};
CHECK_OFFSETOF(PilotRecord, mOpen, 0x3C);
CHECK_OFFSETOF(PilotRecord, x118_, 0x118);
CHECK_SIZEOF(PilotRecord, 0x120);

struct HighScore {
    u32 mId;                        // +0x00: of the pilot; -1 for the names the game comes with
    char mName[3];                    // +0x04
    u8 mRank;                       // +0x07: the last main mission that is open
    u8 mBronze;                     // +0x08: numbers of medals
    u8 mSilver;
    u8 mGold;
    u8 x0b_;                        // +0x0B: how many of the pilot's x22_ are set
    u8 mFlags;                      // +0x0C: the lower half of the pilot's
    u8 x0d_[3];
};
CHECK_SIZEOF(HighScore, 0x10);

struct HighScores {
    HighScore mEntries[10];
};

struct SoundSettings {
    s32 mMode;                      // +0x00: 1 stereo, 0 not
    u8 mVolumes[3];                 // +0x04: 0 to 127
};
CHECK_SIZEOF(SoundSettings, 8);

// The game's progress and settings, one for all pilots.
struct Progress {
    enum {
        kNumPilots = 5,
        kUnsavedCheats = 0x8008,        // black and white, infinite lives
        kUnsavedUnlocks = 0x200000,     // one of the craft codes
    };

    u8 mDirty;                      // +0x000: something is to be saved
    u8 x001_;
    u8 mPilot;                      // +0x002: the current one
    u8 mSavedPilot;                 // +0x003: the one on the card
    PilotRecord mPilots[kNumPilots];    // +0x004
    HighScores mScores;             // +0x5A4
    u32 mNextId;                    // +0x644
    u8 mOptions;                    // +0x648: six switches of the options
    SoundSettings mSound;           // +0x64C
    u32 mCheats;                    // +0x654
    u32 mUnlocks;                   // +0x658
};
CHECK_OFFSETOF(Progress, mScores, 0x5A4);
CHECK_OFFSETOF(Progress, mSound, 0x64C);
CHECK_SIZEOF(Progress, 0x65C);

// What goes on the memory card.
struct SaveData {
    u16 x000_;                      // +0x000: always 0x90
    u16 x002_;                      // +0x002: always 0x17
    PilotRecord mPilots[Progress::kNumPilots];  // +0x004
    HighScores mScores;             // +0x5A4
    u8 mOptions;                    // +0x644
    SoundSettings mSound;           // +0x648
    u8 x650_[200];                  // never set
    u32 mNextId;                    // +0x718
    u8 mPilot;                      // +0x71C
    u32 mUnlocks;                   // +0x720
    u32 mCheats;                    // +0x724
};
CHECK_OFFSETOF(SaveData, mNextId, 0x718);
CHECK_SIZEOF(SaveData, 0x728);

extern Progress gProgress;

void ProgressInit(Progress* progress);
int fn_7FD57624(Progress* progress);
void ProgressLoad(Progress* progress);
bool ProgressSave(Progress* progress);
void ProgressWrite(Progress* progress);
void ProgressLoaded(const SaveData* save, Progress* progress);
void ProgressResetSettings(Progress* progress);
void ProgressResetOptions(Progress* progress);
void fn_7FD578A8(Progress* progress);
void ProgressResetSound(Progress* progress);
void ProgressSetPilot(Progress* progress, int pilot);
void ProgressCheckPilot(Progress* progress);
void ProgressClearPilot(Progress* progress);
void ProgressNewPilot(Progress* progress, const char* name);
void ProgressSetMedal(Progress* progress, int mission, int medal);
void ProgressSetOption(Progress* progress, bool on, u32 option);
void ProgressSetProgressive(Progress* progress, bool on);
void ProgressSetSoundMode(Progress* progress, s32 mode);
void ProgressSetVolume(Progress* progress, int which, u8 level);
void ProgressApplyVolumes(const Progress* progress);
void ProgressOpenMission(Progress* progress, int pilot, int index);
void ProgressSetMissions(Progress* progress, int pilot, u32 open, u32 forSale);
void ProgressAddUpgrade(Progress* progress, int pilot, u8 upgrade, u8 level);
int UpgradeLevel(const Progress* progress, int pilot, u8 upgrade);
void ProgressAddFlags(Progress* progress, int pilot, u16 flags);
bool fn_7FD581AC(const Progress* progress, int flag);
void fn_7FD581E8(Progress* progress, int flag, bool on);
void ProgressCountMedals(const Progress* progress, u8* bronze, u8* silver, u8* gold, int pilot);
int ProgressEnterScore(Progress* progress);
void SetUnlockFlag(Progress* progress, u32 flag, bool on);
void SetCheatFlag(Progress* progress, u32 flag, bool on);
void fn_7FD58970(Progress* progress, int pilot, int mission);
int fn_7FD58998(const Progress* progress, int pilot);
