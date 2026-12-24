#include "Game/Progress.hpp"

#include "Game/MemoryCard.hpp"
#include "Game/Scene.hpp"
#include "Game/SoundGroups.hpp"
#include "Sdk/OS.hpp"
#include "System/Memory.hpp"
#include "System/System.hpp"

extern const u8 lbl_8005DF20[];         // mission numbers: the main ones in order, then the bonus ones
extern const HighScores lbl_8005DE80;   // the high scores the game comes with

static inline void ApplyVolumes(const Progress* progress) {
    VolumeSetOptions(f32(progress->mSound.mVolumes[0]) / 127.0f, f32(progress->mSound.mVolumes[1]) / 127.0f,
                f32(progress->mSound.mVolumes[2]) / 127.0f);
}

void ProgressInit(Progress* progress) {
    HighScores scores = lbl_8005DE80;

    ProgressResetSettings(progress);
    progress->x001_ = 0;
    progress->mDirty = 0;
    for (int i = 0; i < Progress::kNumPilots; i++) {
        ProgressSetPilot(progress, i);
        ProgressClearPilot(progress);
    }
    MemCopy(&progress->mScores, &scores, sizeof(scores));
    progress->mNextId = 0;
    progress->mCheats = 0;
    progress->mUnlocks = 0;
    progress->mSavedPilot = 0xFF;
    progress->mDirty = 0;
    ProgressSetPilot(progress, 0);
    ProgressWrite(progress);
}

int fn_7FD57624(Progress*) { return 0; }

void ProgressLoad(Progress* progress) { CardLoad(reinterpret_cast<CardLoaded>(ProgressLoaded), progress); }

bool ProgressSave(Progress* progress) {
    ProgressWrite(progress);
    CardStartSave();
    progress->mDirty = 0;
    return true;
}

void ProgressWrite(Progress* progress) {
    SaveData save;
    save.x000_ = 0x90;
    save.x002_ = 0x17;
    MemCopy(save.mPilots, progress->mPilots, sizeof(save.mPilots));
    MemCopy(&save.mScores, &progress->mScores, sizeof(save.mScores));
    save.mNextId = progress->mNextId;
    save.mOptions = progress->mOptions;
    save.mSound = progress->mSound;
    save.mPilot = progress->mPilot;
    save.mUnlocks = progress->mUnlocks & ~Progress::kUnsavedUnlocks;
    save.mCheats = progress->mCheats & ~Progress::kUnsavedCheats;
    CardSetData(&save, sizeof(save), 0x17);
}

void ProgressLoaded(const SaveData* save, Progress* progress) {
    MemCopy(progress->mPilots, save->mPilots, sizeof(progress->mPilots));
    MemCopy(&progress->mScores, &save->mScores, sizeof(progress->mScores));
    progress->mNextId = save->mNextId;
    progress->mOptions = save->mOptions;
    progress->mSound = save->mSound;
    progress->mPilot = save->mPilot;
    progress->mSavedPilot = progress->mPilot;
    progress->mUnlocks = save->mUnlocks;
    progress->mCheats = save->mCheats;
    ProgressApplyVolumes(progress);
}

void ProgressResetSettings(Progress* progress) {
    progress->mOptions = 0;
    ProgressResetOptions(progress);
    fn_7FD578A8(progress);
    ProgressResetSound(progress);
}

void ProgressResetOptions(Progress* progress) {
    ProgressSetOption(progress, true, 0x01);
    ProgressSetOption(progress, true, 0x02);
    ProgressSetOption(progress, true, 0x04);
    ProgressSetOption(progress, true, 0x08);
    ProgressSetOption(progress, true, 0x10);
    ProgressSetOption(progress, true, 0x20);
}

void fn_7FD578A8(Progress*) {}

void ProgressResetSound(Progress* progress) {
    progress->mSound.mMode = OSGetSoundMode() == 0 ? 0 : 1;
    progress->mSound.mVolumes[0] = 115;
    progress->mSound.mVolumes[1] = 103;
    progress->mSound.mVolumes[2] = 100;
    ApplyVolumes(progress);
}

void ProgressSetPilot(Progress* progress, int pilot) { progress->mPilot = pilot; }

void ProgressCheckPilot(Progress* progress) {
    if (progress->mPilot != progress->mSavedPilot) progress->mDirty = 1;
}

static inline void ClearMission(Progress* progress, u32 mission) {
    progress->mPilots[progress->mPilot].mMedals[mission] = 0;
    progress->mPilots[progress->mPilot].x22_[mission] = 0;
}

static inline void ClearMissions(Progress* progress) {
    for (u32 i = 0; i < PilotRecord::kNumMissions; i++) ClearMission(progress, i);
}

void ProgressClearPilot(Progress* progress) {
    progress->mPilots[progress->mPilot].mName[0] = '-';
    progress->mPilots[progress->mPilot].mName[1] = '-';
    progress->mPilots[progress->mPilot].mName[2] = '-';
    progress->mPilots[progress->mPilot].mUsed = 0;
    ClearMissions(progress);
    progress->mPilots[progress->mPilot].mOpen = 0;
    progress->mPilots[progress->mPilot].mForSale = 0x1D0A0000;
    ProgressOpenMission(progress, progress->mPilot, 0);
    ProgressOpenMission(progress, progress->mPilot, 1);

    progress->mPilots[progress->mPilot].mPoints = 0;
    progress->mPilots[progress->mPilot].mLastOpened = 0xFF;
    progress->mPilots[progress->mPilot].mUpgrades[0] = 0;
    progress->mPilots[progress->mPilot].mUpgrades[1] = 0;
    progress->mPilots[progress->mPilot].mUpgrades[2] = 0;
    progress->mPilots[progress->mPilot].mUpgrades[3] = 0;
    progress->mPilots[progress->mPilot].mUpgrades[4] = 0;
    progress->mPilots[progress->mPilot].mUpgrades[5] = 0;
    progress->mPilots[progress->mPilot].mUpgrades[6] = 0;
    progress->mPilots[progress->mPilot].mFlags = 0;
    fn_7FD52824();
    progress->mPilots[progress->mPilot].x118_[0] = progress->mPilots[progress->mPilot].x118_[1] = 0;
    progress->mDirty = 1;
}

void ProgressNewPilot(Progress* progress, const char* name) {
    ProgressClearPilot(progress);
    progress->mPilots[progress->mPilot].mName[0] = name[0];
    progress->mPilots[progress->mPilot].mName[1] = name[1];
    progress->mPilots[progress->mPilot].mName[2] = name[2];
    progress->mPilots[progress->mPilot].mUsed = 1;
    progress->mPilots[progress->mPilot].mId = progress->mNextId++;
    progress->mDirty = 1;
}

void ProgressSetMedal(Progress* progress, int mission, int medal) {
    if (progress->mPilots[progress->mPilot].mMedals[mission] == medal) return;
    progress->mPilots[progress->mPilot].mMedals[mission] = medal;
    progress->mDirty = 1;
}

void ProgressSetOption(Progress* progress, bool on, u32 option) {
    if (on == ((progress->mOptions & option) != 0)) return;
    progress->mOptions = on ? progress->mOptions | option : progress->mOptions & ~option;
    progress->mDirty = 1;
}

void ProgressSetProgressive(Progress*, bool on) { SysSetProgressive(on); }

void ProgressSetSoundMode(Progress* progress, s32 mode) {
    if (progress->mSound.mMode == mode) return;
    progress->mSound.mMode = mode;
    progress->mDirty = 1;
    SoundSetOutput(mode);
}

void ProgressSetVolume(Progress* progress, int which, u8 level) {
    if (progress->mSound.mVolumes[which] == level) return;
    progress->mSound.mVolumes[which] = level;
    progress->mDirty = 1;
    ApplyVolumes(progress);
}

void ProgressApplyVolumes(const Progress* progress) { ApplyVolumes(progress); }

void ProgressOpenMission(Progress* progress, int pilot, int index) {
    const u32 bit = 1 << lbl_8005DF20[index];
    if (progress->mPilots[pilot].mOpen & bit) return;
    progress->mPilots[pilot].mOpen |= bit;
    progress->mPilots[pilot].mForSale &= ~bit;
    progress->mPilots[pilot].mLastOpened = index;
    progress->mDirty = 1;
}

void ProgressSetMissions(Progress* progress, int pilot, u32 open, u32 forSale) {
    if (progress->mPilots[pilot].mOpen == open && progress->mPilots[pilot].mForSale == forSale) return;
    progress->mPilots[pilot].mOpen = open;
    progress->mPilots[pilot].mForSale = forSale;
    progress->mDirty = 1;
}

void ProgressAddUpgrade(Progress* progress, int pilot, u8 upgrade, u8 level) {
    if ((level & progress->mPilots[pilot].mUpgrades[upgrade]) == level) return;
    progress->mPilots[pilot].mUpgrades[upgrade] |= level;
    progress->mDirty = 1;
}

int UpgradeLevel(const Progress* progress, int pilot, u8 upgrade) {
    int cheat = 0;
    switch (upgrade) {
    case 0:
        cheat = progress->mCheats & 0x100 ? 1 : 0;
        cheat |= progress->mCheats & 0x200 ? 2 : 0;
        break;
    case 1:
        cheat = progress->mCheats & 0x40 ? 1 : 0;
        cheat |= progress->mCheats & 0x80 ? 2 : 0;
        break;
    case 2:
        cheat = progress->mCheats & 0x2000 ? 1 : 0;
        cheat |= progress->mCheats & 0x4000 ? 2 : 0;
        break;
    case 3:
        cheat = progress->mCheats & 0x10 ? 1 : 0;
        cheat |= progress->mCheats & 0x20 ? 2 : 0;
        break;
    case 4:
        cheat = progress->mCheats & 0x400 ? 1 : 0;
        break;
    case 5:
        cheat = progress->mCheats & 0x400 ? 1 : 0;      // the same bit as the one before
        break;
    case 6:
        cheat = progress->mCheats & 0x1000 ? 1 : 0;
        break;
    }
    cheat |= progress->mCheats & 2 ? 3 : 0;
    return progress->mPilots[pilot].mUpgrades[upgrade] | cheat;
}

void ProgressAddFlags(Progress* progress, int pilot, u16 flags) {
    if ((flags & progress->mPilots[pilot].mFlags) == flags) return;
    progress->mPilots[pilot].mFlags |= flags;
    progress->mDirty = 1;
}

bool fn_7FD581AC(const Progress* progress, int flag) {
    return (progress->mPilots[progress->mPilot].x118_[flag >> 5] & 1 << (flag & 31)) != 0;
}

void fn_7FD581E8(Progress* progress, int flag, bool on) {
    const u32 old = progress->mPilots[progress->mPilot].x118_[flag >> 5];
    if (on) {
        progress->mPilots[progress->mPilot].x118_[flag >> 5] |= 1 << (flag & 31);
    } else {
        progress->mPilots[progress->mPilot].x118_[flag >> 5] &= ~(1 << (flag & 31));
    }
    if (old != progress->mPilots[progress->mPilot].x118_[flag >> 5]) progress->mDirty = 1;
}

void ProgressCountMedals(const Progress* progress, u8* bronze, u8* silver, u8* gold, int pilot) {
    *bronze = 0;
    *silver = 0;
    *gold = 0;
    for (int i = 0; i < PilotRecord::kNumMissions; i++) {
        const int medal = progress->mPilots[pilot].mMedals[i];
        if (medal == 2) {
            ++*bronze;
        } else if (medal == 3) {
            ++*silver;
        } else if (medal == 4) {
            ++*gold;
        }
    }
}

static inline int LastOpen(const Progress* progress, int pilot) {
    const u32 open = progress->mPilots[pilot].mOpen;
    int i;
    for (i = 10; i > 0; i--) {
        if (open & 1 << lbl_8005DF20[i]) break;
    }
    return i;
}

static inline int Points(const HighScore* score) {
    const int bronze = score->mBronze;
    const int silver = score->mSilver;
    int points = bronze * 2 + silver * 4 + score->mGold * 8;
    if (score->mFlags & 0x3C) points++;
    return points;
}

// Puts the current pilot into the high scores. Returns the place, or -1 when it isn't enough for one.
int ProgressEnterScore(Progress* progress) {
    HighScore score;
    ProgressCountMedals(progress, &score.mBronze, &score.mSilver, &score.mGold, progress->mPilot);
    score.x0b_ = fn_7FD58998(&gProgress, gProgress.mPilot);
    score.mFlags = progress->mPilots[progress->mPilot].mFlags;
    const int points = Points(&score);

    for (int place = 0; place < 10; place++) {
        if (points < Points(&progress->mScores.mEntries[place])) continue;

        for (int i = 0; i < 10; i++) {      // the pilot's earlier score goes
            if (progress->mScores.mEntries[i].mName[0] == progress->mPilots[progress->mPilot].mName[0] &&
                progress->mScores.mEntries[i].mName[1] == progress->mPilots[progress->mPilot].mName[1] &&
                progress->mScores.mEntries[i].mName[2] == progress->mPilots[progress->mPilot].mName[2] &&
                progress->mScores.mEntries[i].mId == progress->mPilots[progress->mPilot].mId) {
                for (; i < 9; i++) progress->mScores.mEntries[i] = progress->mScores.mEntries[i + 1];
                break;
            }
        }
        // the last one is overwritten below
        for (int i = 9; i >= place; i--) progress->mScores.mEntries[i] = progress->mScores.mEntries[i - 1];

        score.mName[0] = progress->mPilots[progress->mPilot].mName[0];
        score.mName[1] = progress->mPilots[progress->mPilot].mName[1];
        score.mName[2] = progress->mPilots[progress->mPilot].mName[2];
        score.mRank = LastOpen(progress, progress->mPilot);
        score.mId = progress->mPilots[progress->mPilot].mId;
        progress->mScores.mEntries[place] = score;
        progress->mDirty = 1;
        return place;
    }
    return -1;
}

void SetUnlockFlag(Progress* progress, u32 flag, bool on) {
    if (on == ((progress->mUnlocks & flag) != 0)) return;
    if (on) {
        progress->mUnlocks |= flag;
    } else {
        progress->mUnlocks &= ~flag;
    }
    if (flag & ~Progress::kUnsavedUnlocks) progress->mDirty = 1;
}

void SetCheatFlag(Progress* progress, u32 flag, bool on) {
    if (on == ((progress->mCheats & flag) != 0)) return;
    if (on) {
        progress->mCheats |= flag;
    } else {
        progress->mCheats &= ~flag;
    }
    if (flag & ~Progress::kUnsavedCheats) progress->mDirty = 1;
}

void fn_7FD58970(Progress* progress, int pilot, int mission) {
    if (progress->mPilots[pilot].x22_[mission] == 1) return;
    progress->mPilots[pilot].x22_[mission] = 1;
    progress->mDirty = 1;
}

// How many of a pilot's x22_ are set. It looks at the game's own progress, whichever one it is given.
int fn_7FD58998(const Progress*, int pilot) {
    int count = 0;
    for (int i = 0; i < PilotRecord::kNumMissions; i++) {
        const int there = gProgress.mPilots[pilot].x22_[i];
        if (there) count++;
    }
    return count;
}
