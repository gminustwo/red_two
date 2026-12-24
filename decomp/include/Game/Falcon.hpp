#pragma once

#include "Game/CraftParts.hpp"

struct FalconData : CraftData {
    FalconData();
};

struct FalconLasers : CraftLasers {
    u8 mGun;                        // +0x20: 0 to 7, the one that fires next
    u8 mBoth;                       // +0x21: every other shot leaves from both turrets
};
CHECK_SIZEOF(FalconLasers, 0x24);

// What the missiles need here comes before the part every craft has: that one is a virtual base class. As in AWing.hpp.
struct FalconMissiles {
    CraftMissiles* mWeapon;         // &mBase
    u8 mSide;                       // +0x04: 0 or 1, the tube that fires next
    const void* mTable;             // +0x08
    CraftMissiles mBase;            // +0x0C
    s32 mOffset;                    // +0x534: what the compiler moves the pointer by in calls through mBase.mTable
};
CHECK_OFFSETOF(FalconMissiles, mBase, 0xC);
CHECK_SIZEOF(FalconMissiles, 0x538);

// The Millennium Falcon as the player flies it; its two turrets aim by themselves.
struct Falcon : Craft {
    CraftGlow mGlow;                // +0x764
    CraftPlasma mPlasma;            // +0x9B8
    f32 mDishPitch;                 // +0x9F0: degrees, these two; the radar dish, a guess: it turns all the time
    f32 mDishYaw;                   // +0x9F4
    FalconLasers mLasers;           // +0x9F8
    FalconMissiles mMissiles;       // +0xA1C
    f32 mBoost;                     // +0xF54: as in the A-wing: seconds since the last one, but nothing counts here
    f32 mBoostPart;                 // +0xF58

    f32 GetBoost() const { return mBoost; }
};
CHECK_OFFSETOF(Falcon, mDishPitch, 0x9F0);
CHECK_OFFSETOF(Falcon, mLasers, 0x9F8);
CHECK_OFFSETOF(Falcon, mMissiles, 0xA1C);
CHECK_OFFSETOF(Falcon, mBoost, 0xF54);
CHECK_SIZEOF(Falcon, 0xF5C);

extern const u32 lbl_7FDC1390[];    // the cockpit's table of virtual functions
struct FalconCockpit : Cockpit {
    f32 mPitch[2];                  // +0x1CC: what its model shows: where the turrets point
    f32 mYaw[2];                    // +0x1D4
    f32 mDishPitch;                 // +0x1DC: and the dish
    f32 mDishYaw;                   // +0x1E0
    Falcon* mCraft;                 // +0x1E4

    FalconCockpit() {
#ifndef __MWERKS__                  // that one does it by itself
        SetTable(this, 0x80, lbl_7FDC1390);
#endif
        mClass = kCraftFalcon;
    }
};
CHECK_SIZEOF(FalconCockpit, 0x1E8);

// Game/Falcon.cpp
FalconData* fn_7FC500CC(FalconData* data, s16 kind);
void FalconLoadData(FalconData* data);
Falcon* fn_7FC50700(Falcon* craft, s16 kind);
Craft* FalconCreate();
bool FalconTurnTurret(Falcon* craft, const Vec3* angles, CraftTurret* turret);

// Game/FalconEffects.cpp
bool FalconEffectsInit(Falcon* craft);
void FalconEffectsClose(Falcon* craft);
void FalconEffectsReset(Falcon* craft);
void FalconEffectsUpdate(Falcon* craft);
void FalconEffectsDraw(Falcon* craft, u32 r4);

// Game/FalconWeapons.cpp
void FalconFire(FalconLasers* lasers, s32 how);
s32 FalconMissileMuzzle(FalconMissiles* missiles, Placement* out, Craft* craft, bool stay);
void FalconWeaponsInit(Falcon* craft, u32 slot, u8 link);
void FalconWeaponsReset(Falcon* craft, u32 slot, u8 link);
void FalconWeaponsClose(Falcon* craft);
void FalconWeaponsUnlock(Falcon* craft);
void FalconWeaponsLock(Falcon* craft);
bool FalconWeaponsDisable(Falcon* craft);
bool FalconWeaponsEnable(Falcon* craft);
f32 fn_7FC52638(Falcon* craft);
void FalconFillAmmo(Falcon* craft, s32 count);
void FalconSetAmmo(Falcon* craft, s32 count);
s32 FalconGetAmmo(Falcon* craft);
void FalconSetSlot(Falcon* craft, u32 slot);
s32 FalconGetSlot(Falcon* craft);
bool FalconTargets(Falcon* craft, u32* targets, u32* count);
void FalconForgetTargets(Falcon* craft);
void FalconDrawMarks(Falcon* craft, u32 r4);
void FalconWeaponsUpdate(Falcon* craft, f32 dt);
void FalconMissileSound(FalconMissiles* missiles, const Placement* place);
