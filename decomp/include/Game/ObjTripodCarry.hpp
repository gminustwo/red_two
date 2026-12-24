#pragma once

#include "Engine/ModelPackage.hpp"
#include "Game/AiMover.hpp"
#include "Game/AiObjects.hpp"
#include "Game/Level.hpp"
#include "types.h"

// Soldiers who carry a gun on three legs along a path: at its end they put it down, the gun's own object (Game/HothTripods.hpp)
// may be made and they are gone. The game's names are OBJtripodCarry and, for each place in a mission, OBJhothTripodImperialCarry,
// OBJimperialTripodCarry and OBJrebelTripodCarry.
struct TripodCarry : AiObject {
    AiMove mMoving;                 // +0x10C
    u8 mSlows;                      // +0x128: close to the end of the path
    u8 mStands;                     // +0x129: there
    AnimRange mWalk;                // +0x12C
    f32 mWalkSpeed;                 // +0x138: seconds of the animation for each meter
    f32 mWalkTime;
    u32 mTripod;                    // +0x140: number of the gun's level object
};
CHECK_OFFSETOF(TripodCarry, mMoving, 0x10C);
CHECK_OFFSETOF(TripodCarry, mWalkSpeed, 0x138);
CHECK_SIZEOF(TripodCarry, 0x144);

// What the level has for them.
struct LevelTripodCarry : LevelObject {
    u8 x80_[4];
    LevelMovement mMovement;        // +0x84
    u8 xa4_[0x18];
    u32 mTripod;                    // +0xBC: number of the gun's level object
};
CHECK_OFFSETOF(LevelTripodCarry, mTripod, 0xBC);

// The functions its table has after WObjectTable's.
struct TripodCarryFace;
struct TripodCarryFaceTable {
    const TypeInfo* mType;
    s32 mOffset;
    u8 x08_[0x60];
    bool (*Wreck)(TripodCarryFace*, const HitInfo* hit);        // +0x68: false: it is deleted
    void (*HitEffect)(TripodCarryFace*, const HitInfo* hit);
    void (*HitSound)(TripodCarryFace*, const HitInfo* hit);     // +0x70
    void (*DeathSound)(TripodCarryFace*, const HitInfo* hit);
};
CHECK_SIZEOF(TripodCarryFaceTable, 0x78);
struct TripodCarryFace {
    u8 x00_[0x80];
    TripodCarryFaceTable* mTable;
    u8 x84_[0xC0];

    bool Wreck(const HitInfo* hit) { return mTable->Wreck(this, hit); }
    void HitEffect(const HitInfo* hit) { mTable->HitEffect(this, hit); }
    void HitSound(const HitInfo* hit) { mTable->HitSound(this, hit); }
    void DeathSound(const HitInfo* hit) { mTable->DeathSound(this, hit); }
};
CHECK_SIZEOF(TripodCarryFace, sizeof(TripodCarry));

void TripodCarryUpdate(TripodCarry* carry);
void TripodCarryDraw(TripodCarry* carry, s32 pass);
s32 TripodCarryDamage(TripodCarry* carry, HitInfo* hit);
bool TripodCarryWreck(TripodCarry* carry, const HitInfo* hit);
void TripodCarryHitEffect(TripodCarry* carry, const HitInfo* hit);
void TripodCarryHitSound(TripodCarry* carry, const HitInfo* hit);
void TripodCarryDeathSound(TripodCarry* carry, const HitInfo* hit);
// Load, called once for a level object, keeps the gun from being made with the level; false: nothing else to load.
bool TripodCarryInit(TripodCarry* carry, LevelObject* record, u32 tripod, bool imperial);      // true
TripodCarry* TripodCarryDelete(TripodCarry* carry, s16 how);
bool HothTripodImperialCarryLoad(LevelObject* record);
WObject* HothTripodImperialCarryNew();
bool HothTripodImperialCarryInit(TripodCarry* carry, LevelObject* record);
void HothTripodImperialCarryDestroy(TripodCarry* carry);
TripodCarry* HothTripodImperialCarryDelete(TripodCarry* carry, s16 how);
bool ImperialTripodCarryLoad(LevelObject* record);
WObject* ImperialTripodCarryNew();
bool ImperialTripodCarryInit(TripodCarry* carry, LevelObject* record);
void ImperialTripodCarryDestroy(TripodCarry* carry);
TripodCarry* ImperialTripodCarryDelete(TripodCarry* carry, s16 how);
bool RebelTripodCarryLoad(LevelObject* record);
WObject* RebelTripodCarryNew();
bool RebelTripodCarryInit(TripodCarry* carry, LevelObject* record);
void RebelTripodCarryDestroy(TripodCarry* carry);
TripodCarry* RebelTripodCarryDelete(TripodCarry* carry, s16 how);
