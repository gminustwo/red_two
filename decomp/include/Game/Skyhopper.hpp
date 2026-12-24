#pragma once

#include "Game/CraftParts.hpp"

struct SkyhopperData : CraftData {
    SkyhopperData();
};

struct SkyhopperLasers : CraftLasers {
    u8 mGun;                        // +0x20: 0 or 1, the one that fires next
};
CHECK_SIZEOF(SkyhopperLasers, 0x24);

// What the missiles need here comes before the part every craft has: that one is a virtual base class. As in AWing.hpp.
struct SkyhopperMissiles;
struct SkyhopperMissilesTable {
    u8 x00_[8];
    s32 (*Muzzle)(SkyhopperMissiles*, Placement* out, Craft* craft, bool stay);     // +0x08 -> the bone
};
struct SkyhopperMissiles {
    CraftMissiles* mWeapon;         // &mBase
    u32 mSound;                     // +0x04: of the ion cannon as it charges
    bool mTurret;                   // +0x08: the missiles are aimed by hand
    SkyhopperMissilesTable* mTable; // +0x0C
    CraftMissiles mBase;            // +0x10
    s32 mOffset;                    // +0x538: what the compiler moves the pointer by in calls through mBase.mTable

    s32 Muzzle(Placement* out, Craft* craft, bool stay) { return mTable->Muzzle(this, out, craft, stay); }
};
CHECK_OFFSETOF(SkyhopperMissiles, mBase, 0x10);
CHECK_SIZEOF(SkyhopperMissiles, 0x53C);

// The T-16 skyhopper.
struct Skyhopper : Craft {
    CraftGlow mGlow;                // +0x764
    CraftPlasma mPlasma;            // +0x9B8
    SkyhopperLasers mLasers;        // +0x9F0
    SkyhopperMissiles mMissiles;    // +0xA14
    f32 mBoost;                     // +0xF50: seconds since the last boost, 15 when there may be another
    f32 mBoostPart;                 // +0xF54: the same in lengths of the boost

    f32 GetBoost() const { return mBoost; }
};
CHECK_OFFSETOF(Skyhopper, mLasers, 0x9F0);
CHECK_OFFSETOF(Skyhopper, mMissiles, 0xA14);
CHECK_OFFSETOF(Skyhopper, mBoost, 0xF50);
CHECK_SIZEOF(Skyhopper, 0xF58);

extern const u32 lbl_7FDC4720[];    // the cockpit's table of virtual functions
struct SkyhopperCockpit : Cockpit {
    Skyhopper* mCraft;              // +0x1CC

    SkyhopperCockpit() {
#ifndef __MWERKS__                  // that one does it by itself
        SetTable(this, 0x80, lbl_7FDC4720);
#endif
        mClass = kCraftSkyhopper;
    }
};
CHECK_SIZEOF(SkyhopperCockpit, 0x1D0);

// Game/Skyhopper.cpp
SkyhopperData* fn_7FC5AB3C(SkyhopperData* data, s16 kind);
void SkyhopperLoadData(SkyhopperData* data);
Craft* SkyhopperCreate();

// Game/SkyhopperEffects.cpp
bool SkyhopperEffectsInit(Skyhopper* craft);
void SkyhopperEffectsClose(Skyhopper* craft);
void SkyhopperEffectsReset(Skyhopper* craft);
void SkyhopperEffectsUpdate(Skyhopper* craft);
void SkyhopperEffectsDraw(Skyhopper* craft, u32 r4);

// Game/SkyhopperWeapons.cpp
void SkyhopperFire(SkyhopperLasers* lasers, s32 how);
s32 SkyhopperMissileMuzzle(SkyhopperMissiles* missiles, Placement* out, Craft* craft, bool stay);
void SkyhopperFireIon(SkyhopperMissiles* missiles, Craft* craft);
void SkyhopperWeaponsInit(Skyhopper* craft, u32 slot, u8 link);
void SkyhopperWeaponsReset(Skyhopper* craft, u32 slot, u8 link);
void SkyhopperWeaponsClose(Skyhopper* craft);
void SkyhopperWeaponsUnlock(Skyhopper* craft);
void SkyhopperWeaponsLock(Skyhopper* craft);
bool SkyhopperWeaponsDisable(Skyhopper* craft);
bool SkyhopperWeaponsEnable(Skyhopper* craft);
f32 SkyhopperIonCharge(Skyhopper* craft);
f32 SkyhopperLaserCharge(Skyhopper* craft);
void SkyhopperFillAmmo(Skyhopper* craft, s32 count);
void SkyhopperSetAmmo(Skyhopper* craft, s32 count);
s32 SkyhopperGetAmmo(Skyhopper* craft);
void SkyhopperSetSlot(Skyhopper* craft, u32 slot);
s32 SkyhopperGetSlot(Skyhopper* craft);
bool SkyhopperTargets(Skyhopper* craft, u32* targets, u32* count);
void SkyhopperForgetTargets(Skyhopper* craft);
void SkyhopperDrawMarks(Skyhopper* craft, u32 r4);
void SkyhopperDrawMarksAt(Skyhopper* craft, u32 r4, void* r5, f32 f1, f32 f2);
void SkyhopperSetTurret(Skyhopper* craft, s32 on);
void SkyhopperWeaponsUpdate(Skyhopper* craft, f32 dt);
void SkyhopperMissileSound(SkyhopperMissiles* missiles, const Placement* place);
bool SkyhopperHasTurret(Skyhopper* craft);
bool SkyhopperIsAiming(Skyhopper* craft);
Placement* SkyhopperTurretPlace(Skyhopper* craft, Placement* out);
void SkyhopperHoldStart(Skyhopper* craft);
void SkyhopperHoldEnd(Skyhopper* craft, bool fired);
void SkyhopperHold(Skyhopper* craft, f32 time);
