#pragma once

#include "types.h"

struct HitInfo {
    s32 x00_;               // -1 for none, like the shooter
    u32 mShooter;           // +0x04: an object's id
    s32 mSide;              // +0x08: the shooter's
    s32 mKind;              // +0x0C
    s32 mAmount;            // +0x10
    const void* mDirection; // +0x14
    const struct RayHit* mWhere;    // +0x18: may be null
};
CHECK_SIZEOF(HitInfo, 0x1C);

// A level object's side, as far as the statistics look.
struct ObjectBase {
    u8 x00_[8];
    s32 mSide;              // +0x08: 1 or 2
};

// An object's record in the level data.
struct LevelRecord {
    u8 x00_[2];
    u8 mSide;               // +0x02: 0 for friendlies
    u8 x03_[0x39];
    u32 mFlags;             // +0x3C
};
CHECK_OFFSETOF(LevelRecord, mFlags, 0x3C);

struct Stats {
    enum { kCountsAsFriendly = 0x40000 };

    s32 mShots[2];          // +0x00: two kinds of shots fired
    s32 x08_;
    s32 mHits;              // +0x0C
    s32 mEnemies;           // +0x10
    s32 mEnemiesDestroyed;  // +0x14: by the player
    s32 mFriendlies;        // +0x18
    s32 mFriendliesLost;    // +0x1C
    s32 mLivesLost;         // +0x20
    f32 mTime;              // +0x24: seconds
    u32 mTargetingUses;     // +0x28
    f32 mTargetingTime;     // +0x2C: seconds
    f32 x30_;
    bool x34_;
    bool x35_;              // the craft was at full health and no longer is
    u8 x36_;
    f32 x38_;               // runs down to 0
    f32 x3c_;
    s32 x40_;               // frame numbers
    s32 x44_;
    f32 mLastHealth;        // +0x48
    s32 x4c_[4];
    f32 x5c_[4];
    s32 x6c_;
};
CHECK_SIZEOF(Stats, 0x70);

extern Stats gStats;

void StatsReset(Stats* stats);
void fn_7FC4653C(Stats* stats);
void fn_7FC46540(Stats* stats);
void StatsTick(Stats* stats, f32 dt);
f32 StatsAccuracy(const Stats* stats, u32* shots, u32* hits);
f32 StatsEnemies(const Stats* stats, u32* appeared, u32* destroyed);
f32 StatsFriendlies(const Stats* stats, u32* friendlies, u32* lost);
f32 StatsTargeting(const Stats* stats, u32* uses, f32* seconds);
void StatsObjectDestroyed(Stats* stats, const ObjectBase* object, const LevelRecord* record, const HitInfo* hit);
void StatsObjectAdded(Stats* stats, const ObjectBase* object, const LevelRecord* record);
bool fn_7FC46940(const Stats* stats);
bool fn_7FC4696C(const Stats* stats);
bool fn_7FC469A4(const Stats* stats);
bool fn_7FC469DC(const Stats* stats);
bool fn_7FC46A08(const Stats* stats);
bool fn_7FC46A24(const Stats* stats);
s32 StatsRecordMost(Stats* stats, u32 which, s32 value);
f32 StatsRecordLeast(Stats* stats, u32 which, f32 value);
