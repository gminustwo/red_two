#pragma once

#include "Game/CraftParts.hpp"

struct BWingData : CraftData {
    BWingData();
};

struct BWingLasers : CraftLasers {
    u8 mGun;                        // +0x20: the one that fires next
};
CHECK_SIZEOF(BWingLasers, 0x24);

struct BWingMissiles : CraftMissiles {
    u8 mSide;                       // +0x528: 0 or 1, the tube the next one leaves from
};
CHECK_SIZEOF(BWingMissiles, 0x52C);

struct BWing : Craft {
    CraftGlow mGlow;                // +0x764
    CraftPlasma mPlasma;            // +0x9B8
    bool mWingsOpen;                // +0x9F0: or about to be
    f32 mWingTime;                  // +0x9F4: seconds left until they are
    f32 mWingPosition;              // +0x9F8: 0 closed to 1 open
    BWingLasers mLasers;            // +0x9FC
    BWingMissiles mMissiles;        // +0xA20
    u32 mChargeSound;                 // +0xF4C: the sound of the charge, or -1

    f32 GetWingPosition() const { return mWingPosition; }
};
CHECK_OFFSETOF(BWing, mWingsOpen, 0x9F0);
CHECK_OFFSETOF(BWing, mLasers, 0x9FC);
CHECK_OFFSETOF(BWing, mMissiles, 0xA20);
CHECK_SIZEOF(BWing, 0xF50);

extern const u32 lbl_7FDBFF48[];    // the cockpit's table of virtual functions
struct BWingCockpit : Cockpit {
    f32 mWings;                     // +0x1CC: the wings' position its model shows
    BWing* mCraft;                  // +0x1D0

    BWingCockpit() {
#ifndef __MWERKS__                  // that one does it by itself
        SetTable(this, 0x80, lbl_7FDBFF48);
#endif
        mClass = kCraftBWing;
    }
};
CHECK_SIZEOF(BWingCockpit, 0x1D4);

// Game/BWing.cpp
Craft* BWingCreate();
BWingData* fn_7FC4BFEC(BWingData* data, s16 kind);
void BWingLoadData(BWingData* data);
BWing* fn_7FC4C428(BWing* craft, s16 kind);
void BWingMoveWings(BWing* craft);

// Game/BWingEffects.cpp
bool BWingEffectsInit(BWing* craft);
void BWingEffectsClose(BWing* craft);
void BWingEffectsReset(BWing* craft);
void BWingEffectsUpdate(BWing* craft);
void BWingEffectsDraw(BWing* craft, u32 r4);

// Game/BWingWeapons.cpp
void BWingFire(BWingLasers* lasers, s32 shot);
void BWingFireIons(BWingMissiles* missiles, Craft* craft);
void BWingWeaponsLoad(BWing* craft, u32 slot, bool link);
void BWingWeaponsReset(BWing* craft, u32 slot, bool link);
void BWingWeaponsDrop(BWing* craft);
void BWingWeaponsUnlock(BWing* craft);
void BWingWeaponsLock(BWing* craft);
bool BWingWeaponsDisable(BWing* craft);
bool BWingWeaponsEnable(BWing* craft);
f32 BWingLaserCharge(BWing* craft);
void BWingSetMissiles(BWing* craft, s32 count);
void BWingSetMissilesLeft(BWing* craft, s32 count);
s32 BWingMissilesLeft(BWing* craft);
void BWingSetMissileSlot(BWing* craft, u32 slot);
s32 BWingMissileSlot(BWing* craft);
f32 BWingIonCharge(BWing* craft);
bool BWingTargets(BWing* craft, u32* targets, u32* count);
void BWingForgetTargets(BWing* craft);
void BWingWeaponsDraw(BWing* craft, u32 pass);
void BWingWeaponsUpdate(BWing* craft, f32 dt);
void BWingHoldStart(BWing* craft);
void BWingHoldEnd(BWing* craft, bool fired);
void BWingHold(BWing* craft, f32 time);
