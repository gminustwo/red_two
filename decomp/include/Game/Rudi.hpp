#pragma once

#include "Engine/Glide.hpp"
#include "Game/CraftParts.hpp"

struct RudiData : CraftData {
    RudiData();
};

struct RudiLasers : CraftLasers {
    u8 mGun;                // +0x20: the one that fires next
};
CHECK_OFFSETOF(RudiLasers, mGun, 0x20);

struct RudiMissiles : CraftMissiles {
    u8 mTube;               // +0x528: the one the next missile leaves from
};
CHECK_OFFSETOF(RudiMissiles, mTube, 0x528);

// The hidden car. Its "wings" move like the S-foils of an X-wing.
struct Rudi : Craft {
    CraftGlow mGlow;        // +0x764
    CraftPlasma mPlasma;    // +0x9B8
    Glide mSteering;        // +0x9F0: -1 to 1, after the stick
    f32 mSwing;             // +0xA10: 0 to 1, up and down all the time, faster with the engine
    bool mWingsOpen;        // +0xA14: or about to be
    f32 mWingTime;          // +0xA18: seconds left until they are
    Glide mThrottle;        // +0xA1C
    f32 mSwingAngle;        // +0xA3C: radians
    f32 mWingPosition;      // +0xA40
    RudiLasers mLasers;     // +0xA44
    RudiMissiles mMissiles; // +0xA68

    f32 GetWingPosition() const { return mWingPosition; }
    f32 GetSteering() const { return mSteering.GetValue(); }
    f32 GetSwing() const { return mSwing; }
};
CHECK_OFFSETOF(Rudi, mWingsOpen, 0xA14);
CHECK_OFFSETOF(Rudi, mWingPosition, 0xA40);
CHECK_OFFSETOF(Rudi, mMissiles, 0xA68);
CHECK_SIZEOF(Rudi, 0xF94);

extern const u32 lbl_7FDC2E2C[];    // the cockpit's table of virtual functions
struct RudiCockpit : Cockpit {
    f32 mWings;             // +0x1CC: what its model shows: the wings' position
    f32 mSteering;          // +0x1D0
    f32 mSwing;             // +0x1D4
    Rudi* mCraft;           // +0x1D8

    RudiCockpit() {
#ifndef __MWERKS__          // that one does it by itself
        SetTable(this, 0x80, lbl_7FDC2E2C);
#endif
        mClass = kCraftRudi;
    }
};
CHECK_SIZEOF(RudiCockpit, 0x1DC);

// Game/Rudi.cpp
RudiData* fn_7FC55E30(RudiData* data, s16 kind);
void RudiLoadData(RudiData* data);
Craft* RudiCreate();
void RudiMoveWings(Rudi* craft);

// Game/RudiEffects.cpp
bool RudiEffectsInit(Rudi* craft);
void RudiEffectsClose(Rudi* craft);
void RudiEffectsReset(Rudi* craft);
void RudiEffectsUpdate(Rudi* craft);
void RudiEffectsDraw(Rudi* craft, u32 r4);

// Game/RudiWeapons.cpp
void RudiFire(RudiLasers* lasers, s32 shot);
s32 RudiMissileMuzzle(RudiMissiles* missiles, Placement* out, Craft* craft, bool stay);
void RudiWeaponsLoad(Rudi* craft, u32 slot, bool level);
void RudiWeaponsReset(Rudi* craft, u32 slot, bool level);
void RudiWeaponsDrop(Rudi* craft);
void RudiWeaponsUnlock(Rudi* craft);
void RudiWeaponsLock(Rudi* craft);
bool RudiWeaponsDisable(Rudi* craft);
bool RudiWeaponsEnable(Rudi* craft);
f32 RudiLaserCharge(Rudi* craft);
void RudiSetMissiles(Rudi* craft, s32 count);
void RudiSetMissilesLeft(Rudi* craft, s32 count);
s32 RudiMissilesLeft(Rudi* craft);
void RudiSetMissileSlot(Rudi* craft, u32 slot);
u32 RudiMissileSlot(Rudi* craft);
bool RudiTargets(Rudi* craft, u32* targets, u32* count);
void RudiForgetTargets(Rudi* craft);
void RudiWeaponsDraw(Rudi* craft, s32 r4);
void RudiWeaponsUpdate(Rudi* craft, f32 dt);
void RudiMissileSound(RudiMissiles* missiles, const Placement* at);
