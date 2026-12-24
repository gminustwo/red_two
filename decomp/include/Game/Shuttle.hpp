#pragma once

#include "Game/GlowLights.hpp"
#include "Game/CraftParts.hpp"
#include "Game/Tie.hpp"

struct ShuttleData : CraftData {
    ShuttleData();
};

struct ShuttleLasers : CraftLasers {
    u8 mGun;                        // +0x20: 0 to 7, the one that fires next
};
CHECK_SIZEOF(ShuttleLasers, 0x24);

struct ShuttleMissiles : CraftMissiles {
    u8 mTube;                       // +0x528: 0 or 1, the one the next missile leaves from
};
CHECK_SIZEOF(ShuttleMissiles, 0x52C);

struct Shuttle : Craft {
    CraftGlow mGlow;                // +0x764
    CraftFlames mPlasma;            // +0x9B8
    GlowLights mLights;             // +0x9E8: on the hull
    f32 xa78_;                      // these two are what the others have in CraftPlasma
    f32 xa7c_;
    LoopSound mSound;               // +0xA80
    bool mWingsOpen;                // +0xAE8: or about to be
    f32 mWingTime;                  // +0xAEC: seconds left until they are
    f32 mWingPosition;              // +0xAF0: 0 closed to 1 open
    ShuttleLasers mLasers;          // +0xAF4
    ShuttleMissiles mMissiles;      // +0xB18

    f32 GetWingPosition() const { return mWingPosition; }
};
CHECK_OFFSETOF(Shuttle, mLights, 0x9E8);
CHECK_OFFSETOF(Shuttle, mSound, 0xA80);
CHECK_OFFSETOF(Shuttle, mWingsOpen, 0xAE8);
CHECK_OFFSETOF(Shuttle, mLasers, 0xAF4);
CHECK_OFFSETOF(Shuttle, mMissiles, 0xB18);
CHECK_SIZEOF(Shuttle, 0x1044);

extern const u32 lbl_7FDC3BA0[];    // the cockpit's table of virtual functions
struct ShuttleCockpit : Cockpit {
    f32 mWings;                     // +0x1CC: what its model shows: the wings' position
    f32 mTurretYaw;                 // +0x1D0: and where the turret points, in radians
    f32 mTurretPitch;               // +0x1D4
    Shuttle* mCraft;                // +0x1D8

    ShuttleCockpit() {
#ifndef __MWERKS__                  // that one does it by itself
        SetTable(this, 0x80, lbl_7FDC3BA0);
#endif
        mClass = kCraftShuttle;
    }
};
CHECK_SIZEOF(ShuttleCockpit, 0x1DC);

// Game/Shuttle.cpp
Craft* ShuttleCreate();
void ShuttleLoadData(ShuttleData* data);
void ShuttleMoveWings(Shuttle* craft);
bool ShuttleTurnTurret(Shuttle* craft, const Vec3* angles, CraftTurret* turret);

// Game/ShuttleEffects.cpp
bool ShuttleEffectsInit(Shuttle* craft);
void ShuttleEffectsClose(Shuttle* craft);
void ShuttleEffectsReset(Shuttle* craft);
void ShuttleEffectsUpdate(Shuttle* craft);
void ShuttleEffectsDraw(Shuttle* craft, u32 r4);

// Game/ShuttleWeapons.cpp
void ShuttleFire(ShuttleLasers* lasers, s32 how);
s32 ShuttleMissileMuzzle(ShuttleMissiles* missiles, Placement* out, Craft* craft, bool stay);
void ShuttleWeaponsInit(Shuttle* craft, u32 slot, u8 link);
void ShuttleWeaponsReset(Shuttle* craft, u32 slot, u8 link);
void ShuttleWeaponsClose(Shuttle* craft);
void ShuttleWeaponsUnlock(Shuttle* craft);
void ShuttleWeaponsLock(Shuttle* craft);
bool ShuttleWeaponsDisable(Shuttle* craft);
bool ShuttleWeaponsEnable(Shuttle* craft);
f32 ShuttleLaserCharge(Shuttle* craft);
void ShuttleSetSlot(Shuttle* craft, u32 slot);
s32 ShuttleGetSlot(Shuttle* craft);
bool ShuttleTargets(Shuttle* craft, u32* targets, u32* count);
void ShuttleForgetTargets(Shuttle* craft);
void ShuttleDrawMarks(Shuttle* craft, u32 r4);
void ShuttleWeaponsUpdate(Shuttle* craft, f32 dt);
void ShuttleMissileSound(ShuttleMissiles* missiles, const Placement* place);
