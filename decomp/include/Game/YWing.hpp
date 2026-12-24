#pragma once

#include "Game/CraftParts.hpp"

struct YWingData : CraftData {
    YWingData();
};

struct YWingLasers : CraftLasers {
    u8 mSide;                       // +0x20: 0 or 1, the gun that fires next
};
CHECK_SIZEOF(YWingLasers, 0x24);

struct YWingMissiles : CraftMissiles {
    u8 mSide;                       // +0x528: 0 or 1, the tube the next one leaves from
    bool mTorpedoes;                // +0x529: not the bombs, which are dropped through a sight; so in kMissionDs1
};
CHECK_SIZEOF(YWingMissiles, 0x52C);
CHECK_OFFSETOF(YWingMissiles, mTorpedoes, 0x529);

struct YWing : Craft {
    CraftGlow mGlow;                // +0x764
    CraftPlasma mPlasma;            // +0x9B8
    YWingLasers mLasers;            // +0x9F0
    YWingMissiles mMissiles;        // +0xA14
    u32 mChargeSound;               // +0xF40: the sound of the ion cannons' charge, or -1
};
CHECK_OFFSETOF(YWing, mLasers, 0x9F0);
CHECK_OFFSETOF(YWing, mMissiles, 0xA14);
CHECK_SIZEOF(YWing, 0xF44);

extern const u32 lbl_7FDC8598[];    // the cockpit's table of virtual functions
struct YWingCockpit : Cockpit {
    YWing* mCraft;                  // +0x1CC

    YWingCockpit() {
#ifndef __MWERKS__                  // that one does it by itself
        SetTable(this, 0x80, lbl_7FDC8598);
#endif
        mClass = kCraftYWing;
    }
};
CHECK_SIZEOF(YWingCockpit, 0x1D0);

// Game/YWing.cpp
YWingData* fn_7FC6622C(YWingData* data, s16 kind);
void YWingLoadData(YWingData* data);
Craft* YWingCreate();
YWing* fn_7FC665BC(YWing* craft, s16 kind);

// Game/YWingEffects.cpp
bool YWingEffectsInit(YWing* craft);
void YWingEffectsClose(YWing* craft);
void YWingEffectsReset(YWing* craft);
void YWingEffectsUpdate(YWing* craft);
void YWingEffectsDraw(YWing* craft, u32 r4);

// Game/YWingWeapons.cpp
void YWingFire(YWingLasers* lasers, s32 shot);
s32 YWingMissileMuzzle(YWingMissiles* missiles, Placement* out, Craft* craft, bool stay);
void YWingFireIons(YWingMissiles* missiles, Craft* craft);
void YWingMissileSound(YWingMissiles* missiles, const Placement* place);
bool YWingHasBombs(YWing* craft);
bool YWingIsAiming(YWing* craft);
Placement* YWingBombPlace(YWing* craft, Placement* out);
void YWingWeaponsLoad(YWing* craft, u32 slot, u8 link);
void YWingWeaponsReset(YWing* craft, u32 slot, u8 link);
void YWingWeaponsDrop(YWing* craft);
void YWingWeaponsUnlock(YWing* craft);
void YWingWeaponsLock(YWing* craft);
bool YWingWeaponsDisable(YWing* craft);
bool YWingWeaponsEnable(YWing* craft);
f32 YWingLaserCharge(YWing* craft);
void YWingSetMissiles(YWing* craft, s32 count);
void YWingSetMissilesLeft(YWing* craft, s32 count);
s32 YWingMissilesLeft(YWing* craft);
void YWingSetMissileSlot(YWing* craft, u32 slot);
s32 YWingMissileSlot(YWing* craft);
f32 YWingIonCharge(YWing* craft);
bool YWingTargets(YWing* craft, u32* targets, u32* count);
void YWingForgetTargets(YWing* craft);
void YWingWeaponsDraw(YWing* craft, u32 pass);
void YWingWeaponsDrawAt(YWing* craft, u32 pass, void* r5, f32 f1, f32 f2);
void YWingWeaponsUpdate(YWing* craft, f32 dt);
void YWingHoldStart(YWing* craft);
void YWingHoldEnd(YWing* craft, bool fired);
void YWingHold(YWing* craft, f32 time);
