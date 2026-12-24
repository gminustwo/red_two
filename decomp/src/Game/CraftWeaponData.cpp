#include "Engine/Vec.hpp"
#include "Game/Bolts.hpp"
#include "Game/Craft.hpp"
#include "Game/CraftParts.hpp"
#include "Game/CraftWeapons.hpp"
#include "Game/Game.hpp"
#include "Game/ObjectRegistry.hpp"

// The numbers of the weapons of every craft, the third part of a CraftData.

static inline void SetBolts(CraftData* data, u32 weak, u32 weakMore, u32 strong, u32 strongMore) {
    data->mBolts[0][0] = weak;
    data->mBolts[0][1] = weakMore;
    data->mBolts[1][0] = strong;
    data->mBolts[1][1] = strongMore;
}

static inline void SetMissileSpeed(CraftData* data, f32 speed) {
    data->mMissileSpeed[0] = speed;
    data->mMissileSpeed[1] = speed;
    data->mMissileSpeed[2] = speed;
    data->mMissileSpeed[3] = speed;
}

static inline void SetBombRadius(CraftData* data, f32 radius) {
    data->mBombRadius[0] = radius;
    data->mBombRadius[1] = radius;
    data->mBombRadius[2] = radius;
    data->mBombRadius[3] = radius;
}

static inline void SetMissileDamage(CraftData* data, u32 first, u32 second, u32 third, u32 fourth) {
    data->mMissileDamage[0] = first;
    data->mMissileDamage[1] = second;
    data->mMissileDamage[2] = third;
    data->mMissileDamage[3] = fourth;
}

static inline void SetMissileCounts(CraftData* data, u32 group, bool turret) {
    data->mMissileCount[0] = fn_7FC68E98(group, 0, turret);
    data->mMissileCount[1] = fn_7FC68E98(group, 0, turret);
    data->mMissileCount[2] = fn_7FC68E98(group, 0, turret);
    data->mMissileCount[3] = fn_7FC68E98(group, 0, turret);
}

static inline void SetTorpedoes(CraftData* data) {
    data->x15c_ = 2000.0f;
    SetMissileSpeed(data, 400.0f);
    SetMissileDamage(data, 150, 150, 300, 250);
}

static inline void SetBombs(CraftData* data) {
    data->x15c_ = 2000.0f;
    data->mBombSize = 1.0f;
    SetMissileSpeed(data, 60.0f);
    SetBombRadius(data, 50.0f);
    SetMissileDamage(data, 100, 30, 150, 40);
}

// The ion cannons, from no charge to a full one.
static inline void SetCharge(CraftData* data) {
    data->mChargeTime = 1.5f;
    data->mChargeWidth[0] = 10.0f;
    data->mChargeWidth[1] = 80.0f;
    data->mChargeLength[0] = 1.5f;
    data->mChargeLength[1] = 6.0f;
    data->mChargeBoltTime[0] = 400.0f;
    data->mChargeBoltTime[1] = 700.0f;
    data->mChargeKind[0] = 20;
    data->mChargeKind[1] = 100;
}

void fn_7FC684C0(CraftData* data, u32 group) {
    switch (group) {
    case kCraftXWing:
        data->mBoltLength = 0.6f;
        data->mBoltTime = 600.0f;
        data->x134_ = 6000.0f;
        data->x138_ = 50.0f;
        data->mLaserPause = 0.05f;
        data->mLaserWait = 0.025f;
        SetBolts(data, 10, 15, 20, 30);
        SetTorpedoes(data);
        break;
    case kCraftBWing:
        data->mBoltLength = 0.6f;
        data->mBoltTime = 600.0f;
        data->x134_ = 6000.0f;
        data->x138_ = 50.0f;
        data->mLaserPause = 0.05f;
        data->mLaserWait = 0.025f;
        SetBolts(data, 10, 15, 20, 30);
        SetTorpedoes(data);
        SetCharge(data);
        break;
    case kCraftAWing:
        data->mBoltTime = 750.0f;
        data->x134_ = 6000.0f;
        data->x138_ = 50.0f;
        data->mLaserPause = 0.06f;
        data->mLaserWait = 0.03f;
        SetBolts(data, 10, 15, 20, 30);
        data->x170_ = 4;
        data->x15c_ = 2000.0f;
        SetMissileSpeed(data, 500.0f);
        SetMissileDamage(data, 50, 50, 100, 100);
        break;
    case kCraftCloudCar:
        data->mBoltLength = 0.25f;
        data->mBoltTime = 600.0f;
        data->x134_ = 6000.0f;
        data->x138_ = 50.0f;
        data->mLaserPause = 0.06f;
        data->mLaserWait = 0.03f;
        SetBolts(data, 10, 15, 20, 30);
        break;
    case kCraftSnowspeeder:
        data->mBoltLength = 0.25f;
        data->mBoltTime = 600.0f;
        data->x134_ = 6000.0f;
        data->x138_ = 50.0f;
        data->mLaserPause = 0.06f;
        data->mLaserWait = 0.03f;
        SetBolts(data, 10, 15, 20, 30);
        break;
    case kCraftYWing:
        data->mBoltLength = 0.45f;
        data->mBoltTime = 600.0f;
        data->x134_ = 6000.0f;
        data->x138_ = 50.0f;
        data->mLaserPause = 0.075f;
        data->mLaserWait = 0.05f;
        SetBolts(data, 10, 15, 20, 30);
        if (gGame.mMission == kMissionDs1) {
            SetTorpedoes(data);
        } else {
            SetBombs(data);
        }
        SetCharge(data);
        break;
    case kCraftFalcon:
        data->mBoltTime = 750.0f;
        data->x134_ = 6000.0f;
        data->x138_ = 50.0f;
        data->mLaserPause = 0.06f;
        data->mLaserWait = 0.03f;
        SetBolts(data, 10, 15, 20, 30);
        data->x15c_ = 2000.0f;
        SetMissileSpeed(data, 400.0f);
        SetMissileDamage(data, 50, 50, 100, 100);
        break;
    case kCraftFalconGun:
        data->mBoltTime = 750.0f;
        data->x134_ = 6000.0f;
        data->x138_ = 50.0f;
        data->mLaserPause = 0.06f;
        data->mLaserWait = 0.03f;
        SetBolts(data, 10, 15, 20, 30);
        break;
    case kCraftVader:
        data->mBoltLength = 0.6f;
        data->mBoltTime = 600.0f;
        data->x134_ = 6000.0f;
        data->x138_ = 50.0f;
        data->mLaserPause = 0.1f;
        data->mLaserWait = 0.05f;
        data->mBolts[0][1] = 10;                // the other way around
        data->mBolts[0][0] = 15;
        data->mBolts[1][0] = 20;
        data->mBolts[1][1] = 30;
        data->x170_ = 4;
        data->x15c_ = 2000.0f;
        SetMissileSpeed(data, 500.0f);
        SetMissileDamage(data, 25, 25, 50, 50);
        break;
    case kCraftTie:
        data->mBoltLength = 0.6f;
        data->mBoltTime = 600.0f;
        data->x134_ = 6000.0f;
        data->x138_ = 50.0f;
        data->mLaserPause = 0.1f;
        data->mLaserWait = 0.05f;
        SetBolts(data, 10, 15, 20, 30);
        data->x15c_ = 2000.0f;
        break;
    case kCraftSkyhopper:
        data->mBoltLength = 0.22f;
        data->mBoltWidth = 25.0f;
        data->mBoltTime = 600.0f;
        data->x134_ = 6000.0f;
        data->x138_ = 50.0f;
        data->mLaserPause = 0.0325f;
        data->mLaserWait = 0.025f;
        SetBolts(data, 10, 15, 20, 30);
        fn_7FC68D78(data, 0);
        SetCharge(data);
        break;
    case kCraftShuttle:
        data->mBoltLength = 0.6f;
        data->mBoltTime = 600.0f;
        data->x134_ = 6000.0f;
        data->x138_ = 50.0f;
        data->mLaserPause = 0.03f;
        data->mLaserWait = 0.015f;
        SetBolts(data, 10, 15, 20, 30);
        break;
    case kCraftSlave:
        data->mBoltTime = 750.0f;
        data->x134_ = 6000.0f;
        data->x138_ = 50.0f;
        data->mLaserPause = 0.06f;
        data->mLaserWait = 0.03f;
        SetBolts(data, 10, 15, 20, 30);
        data->x170_ = 4;
        data->x15c_ = 2000.0f;
        SetMissileSpeed(data, 500.0f);
        SetMissileDamage(data, 25, 25, 50, 50);
        break;
    case kCraftNsf:
        data->mBoltLength = 0.35f;
        data->mBoltTime = 600.0f;
        data->x134_ = 6000.0f;
        data->x138_ = 50.0f;
        data->mLaserPause = 0.05f;
        data->mLaserWait = 0.025f;
        SetBolts(data, 10, 15, 20, 30);
        data->x15c_ = 2000.0f;
        SetMissileSpeed(data, 400.0f);
        SetMissileDamage(data, 200, 200, 350, 350);
        break;
    case kCraftRudi:
        data->mBoltLength = 0.45f;
        data->mBoltTime = 600.0f;
        data->x134_ = 6000.0f;
        data->x138_ = 50.0f;
        data->mLaserPause = 0.05f;
        data->mLaserWait = 0.025f;
        SetBolts(data, 10, 15, 20, 30);
        data->x170_ = 4;
        data->x15c_ = 2000.0f;
        SetMissileSpeed(data, 500.0f);
        SetMissileDamage(data, 25, 25, 50, 50);
        break;
    }
    SetMissileCounts(data, group, false);
}

void fn_7FC68D78(CraftData* data, bool turret) {
    if (!turret) {
        SetTorpedoes(data);
    } else {
        SetBombs(data);
    }
    SetMissileCounts(data, kCraftSkyhopper, turret);
}

s32 fn_7FC68E98(u32 group, u32 slot, bool turret) {
    switch (group) {
    case kCraftXWing:
        return 6;
    case kCraftBWing:
        return 12;
    case kCraftAWing:
        return 20;
    case kCraftYWing:
        if (gGame.mMission == kMissionDs1) return 6;
        return 20;
    case kCraftFalcon:
        return 20;
    case kCraftCloudCar:
    case kCraftSnowspeeder:
    case kCraftFalconGun:
    case kCraftTie:
        return 0;
    case kCraftVader:
        return 20;
    case kCraftSkyhopper:
        if (turret) return 20;
        return 5;
    case kCraftShuttle:
        return -1;
    case kCraftSlave:
        return 20;
    case kCraftNsf:
        return 6;
    case kCraftRudi:
        return 20;
    }
    return 0;
}

void fn_7FC68F4C(u32 slot, MissileOrder* order) {
    order->mKind = kNumObjectKinds;
    order->mRange = gCraftManager.mCraft->GetData()->x15c_;
    order->x10_ = 1.0f;
    order->x14_ = -1.0f;
    order->x20_ = 0.25f;
    order->x1c_ = 2.0f;
    order->mTurnRate = 180.0f;
}

void fn_7FC68F98(f32 charge, f32* length, f32* width, f32* time, s32* kind) {
    const f32 part = FAtMost(charge / gCraftManager.mCraft->GetData()->GetChargeTime(), 1.0f);
    *width = FMix(gCraftManager.mCraft->GetData()->GetChargeWidth(0), gCraftManager.mCraft->GetData()->GetChargeWidth(1), part);
    *length = FMix(gCraftManager.mCraft->GetData()->GetChargeLength(0), gCraftManager.mCraft->GetData()->GetChargeLength(1), part);
    *time = FMix(gCraftManager.mCraft->GetData()->GetChargeBoltTime(0), gCraftManager.mCraft->GetData()->GetChargeBoltTime(1), part);
    *kind = static_cast<s32>(FMix(gCraftManager.mCraft->GetData()->GetChargeKind(0), gCraftManager.mCraft->GetData()->GetChargeKind(1), part));
}

const WeaponData kWeapons[26] = {
    {0.4f, 40.0f, 600.0f, 10, 0.4f, 1.25f, -0.5f},
    {0.45f, 40.0f, 600.0f, 10, 0.4f, 1.25f, -0.5f},
    {0.4f, 40.0f, 600.0f, 10, 0.4f, 1.25f, -0.5f},
    {0.4f, 40.0f, 600.0f, 10, 0.4f, 1.25f, -0.5f},
    {0.4f, 40.0f, 600.0f, 10, 0.4f, 1.25f, -0.5f},
    {0.4f, 40.0f, 600.0f, 10, 0.4f, 1.25f, -0.5f},
    {0.4f, 40.0f, 600.0f, 10, 0.4f, 1.25f, -0.5f},
    {0.4f, 40.0f, 600.0f, 10, 0.4f, 1.25f, -0.5f},
    {0.45f, 40.0f, 600.0f, 10, 0.4f, 1.25f, -0.5f},
    {4.0f, 400.0f, 1000.0f, 10, 0.4f, 1.25f, -0.5f},
    {0.675f, 100.0f, 600.0f, 10, 0.4f, 0.5f, -0.5f},
    {0.675f, 100.0f, 600.0f, 10, 1.0f, 0.5f, 0.0f},
    {0.675f, 100.0f, 600.0f, 10, 1.0f, 0.5f, 0.0f},
    {0.45f, 40.0f, 600.0f, 10, 1.0f, 2.5f, -0.5f},
    {0.45f, 40.0f, 600.0f, 10, 0.4f, 1.25f, -0.5f},
    {0.45f, 40.0f, 600.0f, 10, 0.4f, 1.25f, -0.5f},
    {0.25f, 7.0f, 200.0f, 10, 0.4f, 1.25f, -0.5f},
    {0.15f, 4.0f, 100.0f, 10, 0.4f, 1.25f, -0.5f},
    {0.45f, 40.0f, 400.0f, 10, 0.4f, 1.2f, 0.0f},
    {0.45f, 40.0f, 400.0f, 10, 0.4f, 1.2f, 0.0f},
    {4.0f, 400.0f, 1000.0f, 10, 4.0f, 8.0f, 0.0f},
    {0.35f, 30.0f, 400.0f, 10, 0.25f, 1.0f, 0.0f},
    {0.45f, 60.0f, 600.0f, 10, 0.4f, 1.2f, 0.0f},
    {3.0f, 400.0f, 2000.0f, 10, 0.4f, 1.25f, 0.0f},
    {0.45f, 40.0f, 400.0f, 10, 0.4f, 1.2f, 0.0f},
    {0.45f, 40.0f, 400.0f, 10, 0.4f, 1.2f, 0.0f},
};
const MissileData kMissiles[2] = {
    {200.0f, 100, 90.0f, 1.0f, 0.70710677f, 500.0f, 2.0f, 1.0f},
    {200.0f, 100, 150.0f, 1.0f, 0.0f, 1000.0f, 1.0f, 0.2f},
};

const WeaponData* fn_7FC69078(u32 which) { return &kWeapons[which]; }
const MissileData* fn_7FC6908C(u32 which) { return &kMissiles[which]; }
