#include "Game/Stats.hpp"

#include "Game/Craft.hpp"
#include "Game/Game.hpp"

void StatsReset(Stats* stats) {
    stats->mShots[0] = 0;
    stats->mShots[1] = 0;
    stats->x08_ = 0;
    stats->mHits = 0;
    stats->mEnemies = 0;
    stats->mEnemiesDestroyed = 0;
    stats->mFriendlies = 0;
    stats->mFriendliesLost = 0;
    stats->mTime = 0.0f;
    stats->mLivesLost = 0;
    stats->mTargetingUses = 0;
    stats->mTargetingTime = 0.0f;
    stats->x6c_ = 0;
    stats->x30_ = 0.0f;
    stats->x34_ = false;
    stats->x38_ = 0.0f;
    stats->x3c_ = 0.0f;
    stats->x40_ = 0;
    stats->x44_ = 0;
    stats->x35_ = false;
    stats->mLastHealth = 0.0f;
    stats->x36_ = 0;
    for (int i = 0; i < 4; i++) stats->x4c_[i] = -1;
    for (int i = 0; i < 4; i++) stats->x5c_[i] = -1.0f;
}

void fn_7FC4653C(Stats*) {}

void fn_7FC46540(Stats*) {}

void StatsTick(Stats* stats, f32 dt) {
    stats->mTime += dt;
    if (stats->x34_) {
        stats->x30_ += dt;
        stats->x34_ = false;
    } else {
        stats->x30_ = 0.0f;
    }

    CraftHealth* health = &gCraftManager.mCraft->mHealth;
    bool damaged = false;
    if (health->mTable->GetHealth(health) < stats->mLastHealth && stats->mLastHealth == 1.0f) damaged = true;
    stats->x35_ = damaged;
    health = &gCraftManager.mCraft->mHealth;
    stats->mLastHealth = health->mTable->GetHealth(health);

    if (stats->x38_ > 0.0f) {
        if ((stats->x38_ -= dt) < 0.0f) stats->x38_ = 0.0f;
    }
}

f32 StatsAccuracy(const Stats* stats, u32* shots, u32* hits) {
    if (shots) *shots = stats->mShots[0] + stats->mShots[1];
    if (hits) *hits = stats->mHits;
    // the game only asks about the first kind of shots here
    if (u32(stats->mShots[0]) == 0) return 100.0f;
    return 100.0f * (f32(u32(stats->mHits)) / f32(u32(stats->mShots[0] + stats->mShots[1])));
}

f32 StatsEnemies(const Stats* stats, u32* appeared, u32* destroyed) {
    if (appeared) *appeared = stats->mEnemies;
    if (destroyed) *destroyed = stats->mEnemiesDestroyed;
    if (u32(stats->mEnemies) == 0) return 100.0f;
    return 100.0f * (f32(u32(stats->mEnemiesDestroyed)) / f32(u32(stats->mEnemies)));
}

f32 StatsFriendlies(const Stats* stats, u32* friendlies, u32* lost) {
    if (friendlies) *friendlies = stats->mFriendlies;
    if (lost) *lost = stats->mFriendliesLost;
    if (u32(stats->mFriendlies) == 0) return 100.0f;
    return 100.0f - 100.0f * (f32(u32(stats->mFriendliesLost)) / f32(u32(stats->mFriendlies)));
}

f32 StatsTargeting(const Stats* stats, u32* uses, f32* seconds) {
    f32 score = 100.0f;
    score -= 0.5f * f32(stats->mTargetingUses);
    score -= 100.0f * (stats->mTargetingTime / 60.0f);
    if (uses) *uses = stats->mTargetingUses;
    if (seconds) *seconds = stats->mTargetingTime;
    return score < 0.0f ? 0.0f : score;
}

void StatsObjectDestroyed(Stats* stats, const ObjectBase* object, const LevelRecord* record, const HitInfo* hit) {
    if (hit) {
        if (gCraftManager.mCraft->GetId() == hit->mShooter &&
            (gCraftManager.mCraft->mSide == 1 && object->mSide == 2 || gCraftManager.mCraft->mSide == 2 && object->mSide == 1)) {
            stats->mEnemiesDestroyed++;
        }
    }
    if (record && record->mSide == 0 && record->mFlags & Stats::kCountsAsFriendly) stats->mFriendliesLost++;
}

void StatsObjectAdded(Stats* stats, const ObjectBase* object, const LevelRecord* record) {
    if (record && record->mSide == 0 && record->mFlags & Stats::kCountsAsFriendly) {
        stats->mFriendlies++;
        return;
    }
    const s32 side = gCraftManager.mCraft->mSide;
    if (side == 1 && object->mSide == 2 || side == 2 && object->mSide == 1) stats->mEnemies++;
}

// These four are asked by the mission scripts: whether something was noted this frame or the one before.
bool fn_7FC46940(const Stats* stats) {
    if (u32(gGame.mFrame - stats->x40_) > 1) return false;
    return true;
}

bool fn_7FC4696C(const Stats* stats) {
    if (u32(gGame.mFrame - stats->x40_) > 1 || stats->x6c_ != 1) return false;
    return true;
}

bool fn_7FC469A4(const Stats* stats) {
    if (u32(gGame.mFrame - stats->x40_) > 1 || stats->x6c_ != 3) return false;
    return true;
}

bool fn_7FC469DC(const Stats* stats) {
    if (u32(gGame.mFrame - stats->x44_) > 1) return false;
    return true;
}

// For the scripts too.
bool fn_7FC46A08(const Stats* stats) { return stats->x38_ >= 0.9f; }

bool fn_7FC46A24(const Stats* stats) { return stats->x30_ >= 0.75f; }

// Two kinds of records, the first the higher the better, the second the lower; -1 for none yet. Both return the record.
s32 StatsRecordMost(Stats* stats, u32 which, s32 value) {
    if (stats->x4c_[which] < value) stats->x4c_[which] = value;
    return stats->x4c_[which];
}

f32 StatsRecordLeast(Stats* stats, u32 which, f32 value) {
    if (stats->x5c_[which] < 0.0f || stats->x5c_[which] > value) stats->x5c_[which] = value;
    return stats->x5c_[which];
}
