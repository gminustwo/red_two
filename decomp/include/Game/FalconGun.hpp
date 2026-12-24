#pragma once

#include "Engine/Turn.hpp"
#include "Game/CraftParts.hpp"
#include "Game/Tie.hpp"

struct FalconGunData : CraftData {
    FalconGunData();
};

struct FalconGunLasers : CraftLasers {
    u8 mGun;                        // +0x20: 0 to 7, the one that fires next
};
CHECK_SIZEOF(FalconGunLasers, 0x24);

// As in Falcon.hpp. The gunner has no missiles: only the part every craft has is in use.
struct FalconGunMissiles {
    CraftMissiles* mWeapon;         // &mBase
    u8 mSide;                       // +0x04
    const void* mTable;             // +0x08
    CraftMissiles mBase;            // +0x0C
    s32 mOffset;                    // +0x534: what the compiler moves the pointer by in calls through mBase.mTable
};
CHECK_OFFSETOF(FalconGunMissiles, mBase, 0xC);
CHECK_SIZEOF(FalconGunMissiles, 0x538);

// Its table has a function more than those of the other craft, and the weapons' come one later for it than CraftTable says.
// This is the start of a FalconGun, only for these calls.
struct FalconGunCalls;
struct FalconGunCallsTable {
    u8 x000_[0x364];
    void (*WeaponsReset)(FalconGunCalls*, u32 slot, u8 link);       // +0x364
    void (*WeaponsUnlock)(FalconGunCalls*);
    void (*WeaponsLock)(FalconGunCalls*);                           // +0x36C
};
CHECK_OFFSETOF(FalconGunCallsTable, WeaponsLock, 0x36C);
struct FalconGunCalls {
    u8 x000_[0x80];
    FalconGunCallsTable* mTable;

    void WeaponsReset(u32 slot, u8 link) { mTable->WeaponsReset(this, slot, link); }
    void WeaponsUnlock() { mTable->WeaponsUnlock(this); }
    void WeaponsLock() { mTable->WeaponsLock(this); }
};

// The gunner's place in the Millennium Falcon: the craft stays where the camera is, only the turret turns.
struct FalconGun : Craft {
    FalconGunLasers mLasers;        // +0x764
    FalconGunMissiles mMissiles;    // +0x788
};
CHECK_OFFSETOF(FalconGun, mLasers, 0x764);
CHECK_OFFSETOF(FalconGun, mMissiles, 0x788);
CHECK_SIZEOF(FalconGun, 0xCC0);

extern const u32 lbl_7FDC1B80[];    // the cockpit's table of virtual functions
struct FalconGunCockpit : Cockpit {
    FalconGun* mCraft;              // +0x1CC
    u32 mCurves[4];                 // +0x1D0: of the left stick's x and y, then the other's; numbers of fn_7FC68038
    Vec3 mAim;                      // +0x1E0: degrees, no z: where the guns point
    Turn mAimTurn;                  // +0x1EC
    Vec3 mSeat;                     // +0x26C: only y: how far the seat is turned
    Turn mSeatTurn;                 // +0x278
    f32 mAimYaw;                    // +0x2F8: how far each of them goes, degrees
    f32 mAimUp;                     // +0x2FC
    f32 mAimDown;                   // +0x300
    f32 mSeatYaw;                   // +0x304
    f32 mAimSpeed;                  // +0x308: times what is left to turn
    f32 mSeatSpeed;                 // +0x30C
    f32 mMaxX;                      // +0x310: how much of the left stick's way is enough
    f32 mMaxY;                      // +0x314
    TurnSound mSound;               // +0x318
    f32 mSoundWait;                 // +0x390: seconds until sound 0x47

    FalconGunCockpit() {
#ifndef __MWERKS__                  // that one does it by itself
        SetTable(this, 0x80, lbl_7FDC1B80);
#endif
        mClass = kCraftFalconGun;
        mSoundWait = 1.0f;
    }
};
CHECK_OFFSETOF(FalconGunCockpit, mAimTurn, 0x1EC);
CHECK_OFFSETOF(FalconGunCockpit, mSeat, 0x26C);
CHECK_OFFSETOF(FalconGunCockpit, mSound, 0x318);
CHECK_SIZEOF(FalconGunCockpit, 0x394);

// Game/FalconGun.cpp
FalconGunData* fn_7FC528F8(FalconGunData* data, s16 kind);
void FalconGunLoadData(FalconGunData* data);
void FalconGunCockpitAim(Cockpit* base);
FalconGun* fn_7FC52D58(FalconGun* craft, s16 kind);
Craft* FalconGunCreate();

// Game/FalconGunWeapons.cpp
void FalconGunFire(FalconGunLasers* lasers, s32 how);
s32 FalconGunMissileMuzzle(FalconGunMissiles* missiles, Placement* out, Craft* craft, bool stay);
void FalconGunWeaponsInit(FalconGun* craft, u32 slot, u8 link);
void FalconGunWeaponsReset(FalconGun* craft, u32 slot, u8 link);
void FalconGunWeaponsClose(FalconGun* craft);
void FalconGunWeaponsUnlock(FalconGun* craft);
void FalconGunWeaponsLock(FalconGun* craft);
bool FalconGunWeaponsDisable(FalconGun* craft);
bool FalconGunWeaponsEnable(FalconGun* craft);
f32 fn_7FC546E0(FalconGun* craft);
void FalconGunSetSlot(FalconGun* craft, u32 slot);
s32 FalconGunGetSlot(FalconGun* craft);
bool FalconGunTargets(FalconGun* craft, u32* targets, u32* count);
void FalconGunForgetTargets(FalconGun* craft);
void FalconGunDrawMarks(FalconGun* craft, u32 r4);
void FalconGunWeaponsUpdate(FalconGun* craft, f32 dt);
void FalconGunMissileSound(FalconGunMissiles* missiles, const Placement* place);
