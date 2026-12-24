#pragma once

#include "Game/CraftParts.hpp"
#include "Game/ShotFlash.hpp"
#include "types.h"

// The triggers of the player's lasers, and the ways to fire missiles. Each class of craft picks from these.
enum LaserShot {
    kShotNone,
    kShotFirst,             // as the button goes down
    kShotPair,              // while it is held
    kShotCharged            // after long enough without a shot
};

enum MissileTrigger {
    kTriggerNone,
    kTriggerPressed,        // and let go again
    kTriggerHeld            // for long enough to need no targets, a guess
};

const u32 kNoTarget = 0xFFFFFFFF;

// What a missile is told as it is fired.
struct MissileOrder {
    s32 mKind;
    MissileTarget mTarget;  // +0x04
    f32 mTurnRate;          // +0x0C: degrees a second
    f32 x10_;
    f32 x14_;
    f32 mRange;             // +0x18: how far ahead a cluster looks for more targets
    f32 x1c_;
    f32 x20_;
};
CHECK_SIZEOF(MissileOrder, 0x24);

s32 LasersTrigger(CraftLasers* lasers, const CraftInput* input, f32 dt);        // a LaserShot
void MissilesReset(CraftMissiles* missiles, Craft* craft);
s32 WeaponTrigger(CraftMissiles* missiles, const CraftInput* input);            // these return a MissileTrigger
s32 MissilesFireAtOne(CraftMissiles* missiles, Craft* craft);                   // at the target that is locked on to
s32 WeaponUpdate(CraftMissiles* missiles, Craft* craft);                        // straight ahead
s32 MissilesFirePairs(CraftMissiles* missiles, Craft* craft);                   // four, in two pairs
s32 MissilesFireBomb(CraftMissiles* missiles, Craft* craft);
s32 MissilesFireAtFour(CraftMissiles* missiles, Craft* craft);
s32 MissilesFireMine(CraftMissiles* missiles, Craft* craft);
s32 MissilesTurret(CraftMissiles* missiles, Craft* craft);                      // the first press only looks through the sight
void TurretStop(CraftMissiles* missiles);
s32 MissilesFireGun(CraftMissiles* missiles, Craft* craft);

inline CraftHealth* PlayerWeapons() { return &gCraftManager.GetCraft()->mHealth; }
void fn_7FC38FC0(CraftHealth* weapons);                             // HoldStart and HoldEnd
void fn_7FC38FEC(CraftHealth* weapons, bool fired);

// The numbers of the weapons, in Game/CraftWeaponData.cpp. fn_7FC684C0 is in CraftParts.hpp.
void fn_7FC68D78(CraftData* data, bool turret);                     // for the skyhopper: its turret or its other missiles
s32 fn_7FC68E98(u32 group, u32 slot, bool turret);                  // how many missiles a craft starts with
void fn_7FC68F4C(u32 slot, MissileOrder* order);                    // an order without a target

// The numbers of the weapons of everybody else.
struct MissileData {
    f32 mSpeed;
    s32 mDamage;
    f32 mTurnRate;          // +0x08: from here on like MissileOrder
    f32 x0c_;
    f32 x10_;
    f32 mRange;             // +0x14
    f32 x18_;
    f32 x1c_;
};
CHECK_SIZEOF(MissileData, 0x20);
struct WeaponData;          // in Game/Bolts.hpp
const WeaponData* fn_7FC69078(u32 which);       // one of 26, for WeaponFire
const MissileData* fn_7FC6908C(u32 which);      // one of 2

// What the weapons fire, in the files of the shots.
void fn_7FC68F98(f32 charge, f32* length, f32* width, f32* time, s32* kind);        // what the charge makes of a shot
bool fn_7FC6D310(Placement* muzzle, const Placement* aim, u32 kind, f32 range, f32 cosine, f32 turn);      // turns it to a target
bool fn_7FC6D4A4(const Placement* place, u32 kind, f32* sideways, f32* up, f32 range, f32 cosine);  // the angles to one
// Bolts, in Game/Bolts.cpp. kind: a BoltColor. ownSpeed: the shooter's. late: see Bolt. The first is not only the player's.
void fn_7FC6EF8C(const Placement* muzzle, f32 width, f32 length, f32 speed, s32 kind, s32 damage, u32 owner, bool glows,
                 f32 ownSpeed, f32 late);
void BoltFire(const Placement* muzzle, s32 kind, u32 damage, u32 owner, bool glows, f32 width, f32 length, f32 speed,
              f32 ownSpeed, f32 late, f32 speedUp, f32 speedUpFrom);        // the player's, counted
struct LaserNozzle;
LaserNozzle* MuzzleFlash(u32 owner, s32 bone, s32 kind, f32 size, f32 length, f32 offset);
void PlayerReticleDraw();

