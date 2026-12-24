#pragma once

#include "Engine/Glide.hpp"
#include "Game/CraftParts.hpp"

const u32 kNoAnim = 0xFFFFFFFF;

struct AWingData : CraftData {
    AWingData();
};

struct AWingLasers : CraftLasers {
    u8 mSide;               // +0x20: 0 or 1, the gun that fires next
    f32 mAngle;             // +0x24: the guns turn towards what is in front of them
    f32 mWantedAngle;       // +0x28
};
CHECK_SIZEOF(AWingLasers, 0x2C);

// What the missiles need here comes before the part every craft has: that one is a virtual base class.
struct AWingMissiles {
    CraftMissiles* mWeapon;         // &mBase
    u8 mSide;                       // +0x04: 0 or 1, the tube that fires next
    const void* mTable;             // +0x08
    CraftMissiles mBase;            // +0x0C
    s32 mOffset;                    // +0x534: what the compiler moves the pointer by in calls through mBase.mTable
};
CHECK_OFFSETOF(AWingMissiles, mBase, 0xC);
CHECK_SIZEOF(AWingMissiles, 0x538);

struct AWing : Craft {
    CraftGlow mGlow;                // +0x764
    CraftPlasma mPlasma;            // +0x9B8
    f32 mBoost;                     // +0x9F0: seconds since the last boost, kBoostTime when there may be another
    f32 mBoostPart;                 // +0x9F4: the same in lengths of the boost
    AWingLasers mLasers;            // +0x9F8
    AWingMissiles mMissiles;        // +0xA24
    Glide mFlaps;                   // +0xF5C: the pose of the flaps, 0 to 1
    Glide mPull;                    // +0xF7C: how hard the craft turns
    f32 mWantedFlaps;               // +0xF9C

    f32 GetBoost() const { return mBoost; }
};
CHECK_OFFSETOF(AWing, mBoost, 0x9F0);
CHECK_OFFSETOF(AWing, mLasers, 0x9F8);
CHECK_OFFSETOF(AWing, mMissiles, 0xA24);
CHECK_OFFSETOF(AWing, mFlaps, 0xF5C);
CHECK_SIZEOF(AWing, 0xFA0);

extern const u32 lbl_7FDBF460[];    // the cockpit's table of virtual functions
struct AWingCockpit : Cockpit {
    s32 mAnim;                      // +0x1CC: -1 for none
    f32 mTime;                      // +0x1D0
    AWing* mCraft;                  // +0x1D4

    AWingCockpit() {
#ifndef __MWERKS__                  // that one does it by itself
        SetTable(this, 0x80, lbl_7FDBF460);
#endif
        mClass = kCraftAWing;
    }

    void SetAnim(s32 anim, f32 time) {
        mAnim = anim;
        mTime = time;
    }
};
CHECK_SIZEOF(AWingCockpit, 0x1D8);

// Game/AWing.cpp
AWingData* fn_7FC49F18(AWingData* data, s16 kind);
void AWingLoadData(AWingData* data);
Craft* AWingCreate();
AWing* fn_7FC4A2D0(AWing* craft, s16 kind);
void AWingEngineSound(AWing* craft);
void AWingReset(AWing* craft, u32 what);
void AWingMakeCockpit(AWing* craft);
f32 AWingBoostReady(AWing* craft);
void AWingPoseModel(AWing* craft);
void AWingBoost(AWing* craft);
void AWingUpdate(AWing* craft);

// Game/AWingEffects.cpp
bool AWingEffectsInit(AWing* craft);
void AWingEffectsClose(AWing* craft);
void AWingEffectsReset(AWing* craft);
void AWingEffectsUpdate(AWing* craft);
void AWingEffectsDraw(AWing* craft, u32 r4);

// Game/AWingWeapons.cpp
void AWingFire(AWingLasers* lasers, s32 how);
s32 AWingMissileMuzzle(AWingMissiles* missiles, Placement* out, Craft* craft, bool stay);
void AWingWeaponsInit(AWing* craft, u32 slot, u8 link);
void AWingWeaponsReset(AWing* craft, u32 slot, u8 link);
void AWingWeaponsClose(AWing* craft);
void AWingWeaponsUnlock(AWing* craft);
void AWingWeaponsLock(AWing* craft);
bool AWingWeaponsDisable(AWing* craft);
bool AWingWeaponsEnable(AWing* craft);
f32 fn_7FC4BCC8(AWing* craft);
void AWingFillAmmo(AWing* craft, s32 count);
void AWingSetAmmo(AWing* craft, s32 count);
s32 AWingGetAmmo(AWing* craft);
void AWingSetSlot(AWing* craft, u32 slot);
s32 AWingGetSlot(AWing* craft);
bool AWingTargets(AWing* craft, u32* targets, u32* count);
void AWingForgetTargets(AWing* craft);
void AWingDrawMarks(AWing* craft, u32 r4);
void AWingWeaponsUpdate(AWing* craft, f32 dt);
void AWingMissileSound(AWingMissiles* missiles, const Placement* place);
