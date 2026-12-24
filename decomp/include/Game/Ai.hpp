#pragma once

#include "Engine/ModelPackage.hpp"
#include "Game/CraftParts.hpp"
#include "Game/Level.hpp"
#include "Game/Stats.hpp"
#include "Game/WObject.hpp"
#include "types.h"

// What all objects with health and a side have in common (AiObject in Game/WObject.hpp), and their guns.

// Kinds of objects, the lists in the registry that these are in
enum AiKinds {
    kKindSide1Air = 0x19,           // by side and target class; the player's craft is one of the first
    kKindSide1Ground = 0x1A,
    kKindSide1Third = 0x1B,
    kKindSide2Air = 0x1C,
    kKindSide2Ground = 0x1D,
    kKindSide2Third = 0x1E,
    kKindSide3 = 0x1F,
    kKindBehavior1 = 0x25,
    kKindBehavior0 = 0x26,
    kKindBehavior2 = 0x27,
    kKindBehavior3 = 0x28,
    kKind29 = 0x29
};

// What a gun may shoot at, as the level's data has it; the classes are those of AiObjectAddKinds
enum SightKinds {
    kSightNothing,
    kSightAll,
    kSightAllAndSide3,
    kSightClass0,
    kSightClass1,
    kSightClass2,
    kSightClasses01,
    kSightClasses02,
    kSightClasses12,
    kSightSide3
};

struct LevelSight {
    u32 mKinds;                     // SightKinds
    f32 mAngle;                     // +0x04: degrees to each side
    f32 mRange;                     // +0x08
    f32 mFireAngle;                 // +0x0C: the target has to be this close to the middle
    f32 mFireRange;                 // +0x10
    s32 mBurst;                     // +0x14: shots in a row
    f32 mShotWait;                  // +0x18: seconds between them
    f32 mBurstWait;                 // +0x1C: and after them
    f32 mMostTurn;                  // +0x20: degrees that a shot may leave the gun's own direction
    s32 mAmmo;                      // +0x24: only those of the second kind (fn_7FC21BF8) have it
};

// Another part of its data: what fn_7FC21C18 finds.
struct LevelBehavior {
    s32 mSide;                      // 0 to 2 for sides 2, 1 and 3
    s32 mBehavior;                  // 0 to 4; those of kKindBehavior0 to 3, and none
};

// Finds something to shoot at. Homing missiles have one too.
struct AiSeeker {
    enum { kMostKinds = 8, kMostTargets = 4 };

    f32 mWait;                      // seconds until it looks again
    bool mPlayerFirst;              // +0x04
    u8 mTurn;                       // +0x05: they take turns, this is its frame out of 8
    MissileTarget mTarget;          // +0x08: mPoint is -1 for its middle
    s32 mKinds[kMostKinds + 1];     // +0x10: what it may turn to; ends with kNumObjectKinds
    MissileTarget mTargets[kMostTargets + 1];       // +0x34: the ones it has to begin with; ends with -1
    f32 mWidth;                     // +0x5C: the cosines of ObjectSearch
    f32 mCosine;                    // +0x60
    f32 mRange;                     // +0x64
    WObject* mObject;               // +0x68: whose it is
    const Placement* mPlace;        // +0x6C: null for the object's or its bone's
    s16 mBone;                      // +0x70: -1 for none
    bool mOnPlayer;                 // +0x72: it found the player's craft with mPlayerFirst
    f32 mMostWait;                  // +0x74: for a target that is very near
    f32 mLeastWait;                 // +0x78
    const LevelSight* mSight;       // +0x7C: one of these is null
    const LevelSight* mSecondSight; // +0x80
};
CHECK_OFFSETOF(AiSeeker, mTargets, 0x34);
CHECK_OFFSETOF(AiSeeker, mMostWait, 0x74);
CHECK_SIZEOF(AiSeeker, 0x84);

struct AiGun;
typedef void (*AiGunFire)(WObject* object, AiGun* gun);

struct AiGun : AiSeeker {
    AiGun* mNext;                   // +0x84: the object's next one
    f32 mFireCosine;                // +0x88
    f32 mFireRange;                 // +0x8C
    AiGunFire mFire;                // +0x90: null for none
    u8 mBurst;                      // +0x94: 0: it never fires
    u8 mShots;                      // +0x95: fired of this burst
    u8 mOrdered;                    // +0x96: it fires as soon as mFireWait is over
    u8 mFireTurn;                   // +0x97: as mTurn
    s16 mAmmo;                      // +0x98: -1 for no end
    u8 mWhich;                      // +0x9A: 0 or 1, the level object's sight that it uses
    u8 mFireAsleep;                 // +0x9B: fires once although the object is asleep
    f32 mShotWait;                  // +0x9C
    f32 mBurstWait;                 // +0xA0
    f32 mRandom;                    // +0xA4: part of the waits that chance adds
    f32 mFireWait;                  // +0xA8: seconds left
    f32 mShotSpeed;                 // +0xAC: it aims ahead of its target if this isn't 0
    f32 mMostTurn;                  // +0xB0: radians
};
CHECK_OFFSETOF(AiGun, mFire, 0x90);
CHECK_OFFSETOF(AiGun, mFireWait, 0xA8);
CHECK_SIZEOF(AiGun, 0xB4);

// src/Game/Ai.cpp
// Puts it into the lists by its side and by what it does. The level object says both if it can; else side and behavior do.
// targetClass: 0 to 2. noBehavior only counts with a level object.
void AiObjectAddKinds(AiObject* object, const LevelObject* record, s32 targetClass, s32 behavior, s32 side, bool noBehavior);
void AiObjectSetBehavior(AiObject* object, s32 behavior);         // 0 to 3
void AiObjectChangeSide(AiObject* object, s32 side);
void AiObjectInit(AiObject* object, WObject* self, const LevelObject* record);
void AiObjectAddGun(AiObject* object, AiGun* gun);
void AiObjectDestroy(AiObject* object);
void AiObjectUpdate(AiObject* object);
void AiObjectRemoveKinds(AiObject* object);                       // it is no target any more
s32 ObjectDamage(AiObject* object, HitInfo* hit);           // the health left; -1 if the hit doesn't count
void AiObjectAddTarget(AiObject* object, bool more, ObjectId target);     // for its guns; without `more` it is their only one
void AiObjectAddTargetKind(AiObject* object, bool more, s32 kind);
void AiObjectSetSight(AiObject* object, bool more, u32 kinds);    // SightKinds
bool AiObjectStunned(AiObject* object, HitInfo* hit);
void AiObjectRecover(AiObject* object);
void PlacementEuler(const Placement* place, f32* roll, f32* pitch, f32* heading);   // radians, 0 to 2 pi but for the pitch
// Make a level object at the bones of a model; -1 where that didn't work.
bool SpawnAtBones(ObjectId* out, u32 number, ModelHandle model, const Placement* place, const s32* bones, s32 count);
ObjectId SpawnAtBone(u32 number, ModelHandle model, const Placement* place, s32 bone);
void MoveToBones(const ObjectId* objects, ModelHandle model, const Placement* place, const s32* bones, s32 count);
void PassHit(ObjectId object, s32 amount, const HitInfo* hit);      // the same hit with another amount
void HurtObject(ObjectId object, s32 amount, ObjectId shooter);

// src/Game/AiGun.cpp
void AiSeekerInit(AiSeeker* seeker, WObject* object, s32 bone, const LevelObject* record, s32 which);
void AiSeekerNewSide(AiSeeker* seeker);                     // the object's; starts anew with the level object's kinds
bool AiSeekerAddKind(AiSeeker* seeker, s32 kind);           // false: there is no room
bool AiSeekerAddTarget(AiSeeker* seeker, const MissileTarget* target);
bool AiSeekerSetSight(AiSeeker* seeker, u32 kinds);
void AiSeekerClear(AiSeeker* seeker);                       // no kinds, no targets
void AiSeekerForget(AiSeeker* seeker);                      // the target it has
bool AiSeekerUpdate(AiSeeker* seeker, f32 dt);              // whether it has a target
bool AiSeekerNear(AiSeeker* seeker, MissileTarget* out);    // whatever is nearest, in all directions
extern u16 gSeekerTurns[8];                  // how many look in each frame, and fire
extern u16 gGunTurns[8];
void AiSeekersReset();
bool AiSeekerPoint(const AiSeeker* seeker, Vec3* out);      // false if its target has no points
void AiGunInit(AiGun* gun, WObject* object, s32 bone, const LevelObject* record, s32 which);
bool AiGunUpdate(AiGun* gun, f32 dt);                       // true when it fires
bool AiGunUpdateAsleep(AiGun* gun, f32 dt);
void AiGunShoot(AiGun* gun);
void AiGunOrder(AiGun* gun, f32 seconds);                   // to shoot after that time
void AiGunAim(const AiGun* gun, Placement* place, const Vec3* at);  // turns the shot's place there; at may be null
void AiGunsReset();
