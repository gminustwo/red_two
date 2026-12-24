#pragma once

#include "Game/CraftParts.hpp"

struct CloudCarData : CraftData {
    CloudCarData();
};

struct CloudCarLasers : CraftLasers {
    u8 mSide;                       // +0x20: 0 or 1, the gun that fires next
};
CHECK_SIZEOF(CloudCarLasers, 0x24);

// It has none to fire, but the parts are there. What it adds comes before the part every craft has: that one is a virtual
// base class, as in Game/AWing.hpp.
struct CloudCarMissiles {
    CraftMissiles* mWeapon;         // &mBase
    u8 mSide;                       // +0x04: 0 or 1, the tube the next one would leave from
    const void* mTable;             // +0x08
    CraftMissiles mBase;            // +0x0C
    s32 mOffset;                    // +0x534: what the compiler moves the pointer by in calls through mBase.mTable
};
CHECK_OFFSETOF(CloudCarMissiles, mBase, 0xC);
CHECK_SIZEOF(CloudCarMissiles, 0x538);

struct CloudCar : Craft {
    CraftGlow mGlow;                // +0x764
    CraftPlasma mPlasma;            // +0x9B8
    CloudCarLasers mLasers;         // +0x9F0
    CloudCarMissiles mMissiles;     // +0xA14
};
CHECK_OFFSETOF(CloudCar, mLasers, 0x9F0);
CHECK_OFFSETOF(CloudCar, mMissiles, 0xA14);
CHECK_SIZEOF(CloudCar, 0xF4C);

extern const u32 lbl_7FDC0924[];    // the cockpit's table of virtual functions
struct CloudCarCockpit : Cockpit {
    CloudCar* mCraft;               // +0x1CC

    CloudCarCockpit() {
#ifndef __MWERKS__                  // that one does it by itself
        SetTable(this, 0x80, lbl_7FDC0924);
#endif
        mClass = kCraftCloudCar;
    }
};
CHECK_SIZEOF(CloudCarCockpit, 0x1D0);

// Game/CloudCar.cpp
CloudCarData* fn_7FC4EAE8(CloudCarData* data, s16 kind);
void CloudCarLoadData(CloudCarData* data);
CloudCar* fn_7FC4EE1C(CloudCar* craft, s16 kind);
Craft* CloudCarCreate();

// Game/CloudCarEffects.cpp
bool CloudCarEffectsInit(CloudCar* craft);
void CloudCarEffectsClose(CloudCar* craft);
void CloudCarEffectsReset(CloudCar* craft);
void CloudCarEffectsUpdate(CloudCar* craft);
void CloudCarEffectsDraw(CloudCar* craft, u32 r4);

// Game/CloudCarWeapons.cpp
void CloudCarFire(CloudCarLasers* lasers, s32 shot);
s32 CloudCarMissileMuzzle(CloudCarMissiles* missiles, Placement* out, Craft* craft, bool stay);
void CloudCarWeaponsLoad(CloudCar* craft, u32 slot, u8 link);
void CloudCarWeaponsReset(CloudCar* craft, u32 slot, u8 link);
void CloudCarWeaponsDrop(CloudCar* craft);
void CloudCarWeaponsUnlock(CloudCar* craft);
void CloudCarWeaponsLock(CloudCar* craft);
bool CloudCarWeaponsDisable(CloudCar* craft);
bool CloudCarWeaponsEnable(CloudCar* craft);
f32 CloudCarLaserCharge(CloudCar* craft);
void CloudCarSetMissileSlot(CloudCar* craft, u32 slot);
s32 CloudCarMissileSlot(CloudCar* craft);
bool CloudCarTargets(CloudCar* craft, u32* targets, u32* count);
void CloudCarForgetTargets(CloudCar* craft);
void CloudCarWeaponsDraw(CloudCar* craft, u32 pass);
void CloudCarWeaponsUpdate(CloudCar* craft, f32 dt);
