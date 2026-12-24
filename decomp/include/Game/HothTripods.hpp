#pragma once

#include "Game/Turret.hpp"
#include "types.h"

// The guns on three legs that the soldiers on Hoth fire: OBJhothTripod in the game's type information, with a class for each
// place in a mission: OBJhothTripodRebel, OBJhothTripodImperial, OBJimperialTripod and OBJrebelTripod.
struct HothTripod : Turret {
    u32 x348_;
    s8 mPlane;                      // +0x34C: the plane of gAiShared it stands on, -1 for none
};
CHECK_OFFSETOF(HothTripod, mPlane, 0x34C);

// The level's object for the imperial one.
struct LevelHothTripod : LevelObject {
    u8 x80_[0x28];
    s32 mPlane;                     // +0xA8
};
CHECK_OFFSETOF(LevelHothTripod, mPlane, 0xA8);

// The four classes, with what is different in their models.
enum { kTripodHothRebel, kTripodHothImperial, kTripodRebel, kTripodImperial };
struct TripodKinds {
    enum { kCount = 4 };

    s32 mHeadingAnim[kCount];
    s32 mPitchAnim[kCount];         // +0x10
    s32 mMuzzleBone[kCount];        // +0x20
    s32 mSide[kCount];              // +0x30
};
CHECK_SIZEOF(TripodKinds, 0x40);

void HothTripodUpdate(HothTripod* turret);
void HothTripodFire(WObject* object, AiGun* gun);
void HothTripodDeathSound(HothTripod* turret, const HitInfo* hit);

bool HothTripodLoad();   // false: the level needs nothing for them
bool HothTripodInit(HothTripod* turret, LevelObject* record, s32 kind, s32 plane);      // false: it is gone again

HothTripod* HothTripodDelete(HothTripod* turret, s16 how);
WObject* HothTripodRebelNew();
bool HothTripodRebelInit(HothTripod* turret, LevelObject* record);
void HothTripodRebelDestroy(HothTripod* turret);
HothTripod* HothTripodRebelDelete(HothTripod* turret, s16 how);

WObject* HothTripodImperialNew();
void HothTripodImperialDestroy(HothTripod* turret);
HothTripod* HothTripodImperialDelete(HothTripod* turret, s16 how);
bool HothTripodImperialInit(HothTripod* turret, LevelObject* record);

WObject* ImperialTripodNew();
bool ImperialTripodInit(HothTripod* turret, LevelObject* record);
void ImperialTripodDestroy(HothTripod* turret);
HothTripod* ImperialTripodDelete(HothTripod* turret, s16 how);
WObject* RebelTripodNew();
void RebelTripodDestroy(HothTripod* turret);
HothTripod* RebelTripodDelete(HothTripod* turret, s16 how);
bool RebelTripodInit(HothTripod* turret, LevelObject* record);
