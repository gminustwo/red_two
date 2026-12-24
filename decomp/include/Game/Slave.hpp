#pragma once

#include "Engine/Glide.hpp"
#include "Game/CraftParts.hpp"

struct SlaveData : CraftData {
    SlaveData();
};

struct SlaveLasers : CraftLasers {
    u8 mSide;                       // +0x20: 0 or 1, the gun that fires next
    f32 mAngle;                     // +0x24: the guns turn towards what is in front of them
    f32 mWantedAngle;               // +0x28
};
CHECK_SIZEOF(SlaveLasers, 0x2C);

// What every craft has comes last here, as in the A-wing: it is a virtual base class.
struct SlaveMissiles {
    CraftMissiles* mWeapon;         // &mBase
    u8 mSide;                       // +0x04: 0 or 1, the tube that fires next
    const void* mTable;             // +0x08
    CraftMissiles mBase;            // +0x0C
    s32 mOffset;                    // +0x534: what the compiler moves the pointer by in calls through mBase.mTable
};
CHECK_OFFSETOF(SlaveMissiles, mBase, 0xC);
CHECK_SIZEOF(SlaveMissiles, 0x538);

// Boba Fett's ship. It flies upright and lies down to land; its "wings" are that turn, and without them it can't fire.
struct Slave : Craft {
    CraftGlow mGlow;                // +0x764
    CraftGlow mWideGlow;            // +0x9B8
    CraftFlames mFlames;            // +0xC0C
    CraftPlasma mWideFlames;        // +0xC3C
    Glide mLeft;                    // +0xC74: two parts that follow the stick, 0 to -1
    Glide mRight;                   // +0xC94
    bool mWingsOpen;                // +0xCB4: or about to be
    f32 mWingTime;                  // +0xCB8: seconds left until they are
    f32 mWingPosition;              // +0xCBC: 0 closed to 1 open
    Glide mTilt;                    // +0xCC0: the wings, 0 to 1; less while the nose points up or down
    SlaveLasers mLasers;            // +0xCE0
    SlaveMissiles mMissiles;        // +0xD0C

    Slave();

    f32 GetWingPosition() const { return mWingPosition; }
    f32 GetLeft() const { return mLeft.mValue; }
    f32 GetRight() const { return mRight.mValue; }
    f32 GetTilt() const { return mTilt.mValue; }
};
CHECK_OFFSETOF(Slave, mFlames, 0xC0C);
CHECK_OFFSETOF(Slave, mLeft, 0xC74);
CHECK_OFFSETOF(Slave, mWingsOpen, 0xCB4);
CHECK_OFFSETOF(Slave, mTilt, 0xCC0);
CHECK_OFFSETOF(Slave, mLasers, 0xCE0);
CHECK_OFFSETOF(Slave, mMissiles, 0xD0C);
CHECK_SIZEOF(Slave, 0x1244);

extern const u32 lbl_7FDC50F8[];    // the cockpit's table of virtual functions
struct SlaveCockpit : Cockpit {
    f32 mWings;                     // +0x1CC: what its model shows: the wings' position
    f32 mLeft;                      // +0x1D0: and the two parts that follow the stick
    f32 mRight;                     // +0x1D4
    Slave* mCraft;                  // +0x1D8

    SlaveCockpit() {
#ifndef __MWERKS__                  // that one does it by itself
        SetTable(this, 0x80, lbl_7FDC50F8);
#endif
        mClass = kCraftSlave;
    }
};
CHECK_SIZEOF(SlaveCockpit, 0x1DC);

// Game/Slave.cpp
Craft* SlaveCreate();
void SlaveLoadData(SlaveData* data);
void SlaveMoveWings(Slave* craft);

// Game/SlaveEffects.cpp
bool SlaveEffectsInit(Slave* craft);
void SlaveEffectsClose(Slave* craft);
void SlaveEffectsReset(Slave* craft);
void SlaveEffectsUpdate(Slave* craft);
void SlaveEffectsDraw(Slave* craft, u32 r4);

// Game/SlaveWeapons.cpp
void SlaveFire(SlaveLasers* lasers, s32 how);
s32 SlaveMissileMuzzle(SlaveMissiles* missiles, Placement* out, Craft* craft, bool stay);
void SlaveWeaponsInit(Slave* craft, u32 slot, u8 link);
void SlaveWeaponsReset(Slave* craft, u32 slot, u8 link);
void SlaveWeaponsClose(Slave* craft);
void SlaveWeaponsUnlock(Slave* craft);
void SlaveWeaponsLock(Slave* craft);
bool SlaveWeaponsDisable(Slave* craft);
bool SlaveWeaponsEnable(Slave* craft);
f32 SlaveLaserCharge(Slave* craft);
void SlaveFillAmmo(Slave* craft, s32 count);
void SlaveSetAmmo(Slave* craft, s32 count);
s32 SlaveGetAmmo(Slave* craft);
void SlaveSetSlot(Slave* craft, u32 slot);
s32 SlaveGetSlot(Slave* craft);
bool SlaveTargets(Slave* craft, u32* targets, u32* count);
void SlaveForgetTargets(Slave* craft);
void SlaveDrawMarks(Slave* craft, u32 r4);
void SlaveWeaponsUpdate(Slave* craft, f32 dt);
void SlaveMissileSound(SlaveMissiles* missiles, const Placement* place);
