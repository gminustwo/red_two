#pragma once

#include "Game/Ai.hpp"
#include "Game/AiObjects.hpp"
#include "Game/CraftParts.hpp"
#include "Game/FalconGun.hpp"
#include "Game/Sounds.hpp"
#include "Game/WObject.hpp"
#include "types.h"

// Turrets that turn after their target. The class names are the game's: OBJturret is the part they all have; OBJsdIonCannon
// and OBJsdSmallGun stand on star destroyers, OBJdeathStarTurret and OBJdeathStar2Turret on the Death Stars, and
// OBJturboLaserTurret anywhere else, also on other objects.
//
// One anim turns the turret, another raises its barrels: the angles are the anims' times.

struct Turret : AiObject {
    TurnSound mTurnSound;           // +0x10C
    AiGun mGun;                     // +0x184: it shoots from mMuzzle
    u32 mPose[3];                   // +0x238: a BonePose
    f32 mHeading;                   // +0x244: radians
    f32 mPitch;                     // +0x248
    f32 mTurnRate;                  // +0x24C: how much of the heading in a second
    f32 mLeastHeading;              // +0x250: both 0 for all around
    f32 mMostHeading;
    f32 mLeastPitch;                // +0x258: both 0 for 0 to pi / 2
    f32 mMostPitch;
    f32 mPitchFactor;               // +0x260: from the angle to the anim's time
    f32 mHeadingFactor;             // +0x264
    Vec3 mPivot;                    // +0x268: what the barrels turn around, in the turret's own space
    Vec3 mPivotPos;                 // +0x274: the same in the level
    s32 mHeadingAnim;               // +0x280: these three are -1 until the class sets them
    s32 mPitchAnim;                 // +0x284
    s32 mMuzzleBone;                // +0x288
    Placement mMuzzle;              // +0x28C: at the pivot, along the barrels
    u8 mDestroyed;                  // +0x2D0: it is a wreck, some of them from the start
    f32 mLastHeading;               // +0x2D4: what the model shows
    f32 mLastPitch;                 // +0x2D8
    u8 mPoseChanged;                // +0x2DC
    u8 mPart;                       // +0x2DD: it belongs to another object and has no model of its own
    LoopSound mWreckSound;          // +0x2E0
};
CHECK_OFFSETOF(Turret, mGun, 0x184);
CHECK_OFFSETOF(Turret, mHeading, 0x244);
CHECK_OFFSETOF(Turret, mPivot, 0x268);
CHECK_OFFSETOF(Turret, mMuzzle, 0x28C);
CHECK_OFFSETOF(Turret, mLastHeading, 0x2D4);
CHECK_OFFSETOF(Turret, mWreckSound, 0x2E0);
CHECK_SIZEOF(Turret, 0x348);

// What the level has for a turret.
struct LevelTurret : LevelObject {
    u8 x80_[4];
    LevelSight mSight;              // +0x84: without the ammunition at its end

    LevelBehavior* GetBehavior() { return reinterpret_cast<LevelBehavior*>(x50_); }
};
CHECK_OFFSETOF(LevelTurret, mSight, 0x84);

// The guns of the star destroyers and OBJturboLaserTurret have more of their own behind the sight,
struct LevelGun : LevelObject {
    u8 x80_[0x28];
    f32 mTurnRate;                  // +0xA8: degrees a second
    f32 mShotSpeed;                 // +0xAC
};
CHECK_SIZEOF(LevelGun, 0xB0);
// and those of the Death Stars too.
struct LevelDeathStarTurret : LevelObject {
    u8 x80_[0x28];
    s32 mVariant;                   // +0xA8
    f32 mTurnRate;
    f32 mShotSpeed;                 // +0xB0
};
CHECK_SIZEOF(LevelDeathStarTurret, 0xB4);

// The functions its table has where WObjectTable has others.
struct TurretFace;
struct TurretFaceTable {
    const TypeInfo* mType;
    s32 mOffset;
    u8 x08_[0x60];
    bool (*Wreck)(TurretFace*, const HitInfo* hit);         // +0x68: its health is gone; true: it stays, as a wreck
    void (*HitSound)(TurretFace*, const HitInfo* hit);
    void (*DeathSound)(TurretFace*, const HitInfo* hit);    // +0x70
    void (*HitEffect)(TurretFace*, const HitInfo* hit);
    void (*BlowUp)(TurretFace*, const HitInfo* hit, const Vec3* pos);       // +0x78: pos: null for its middle
    void (*Turning)(TurretFace*, const Placement* place, f32 heading, f32 pitch);   // +0x7C: each frame, for the sound
};
CHECK_OFFSETOF(TurretFaceTable, Turning, 0x7C);
struct TurretFace {
    u8 x00_[0x80];
    TurretFaceTable* mTable;
    u8 x84_[0x2C4];

    bool Wreck(const HitInfo* hit) { return mTable->Wreck(this, hit); }
    void HitSound(const HitInfo* hit) { mTable->HitSound(this, hit); }
    void DeathSound(const HitInfo* hit) { mTable->DeathSound(this, hit); }
    void HitEffect(const HitInfo* hit) { mTable->HitEffect(this, hit); }
    void BlowUp(const HitInfo* hit, const Vec3* pos) { mTable->BlowUp(this, hit, pos); }
    void Turning(const Placement* place, f32 heading, f32 pitch) { mTable->Turning(this, place, heading, pitch); }
};
CHECK_SIZEOF(TurretFace, sizeof(Turret));

extern const u32 lbl_7FDCEFD0[];    // OBJturret's table
// Its destructor as those of the classes derived from it have it.
static inline void CloseTurret(ObjectFront* object) {
    if (object) {
        SetTable(object, 0x80, lbl_7FDCEFD0);
        fn_7FC99A08(reinterpret_cast<Turret*>(object)->mPose, -1);
        CloseAi(object);
    }
}

// The turret as its constructor sees it, for the classes derived from it
#ifndef SOUND_CALLED
#define SOUND_CALLED                    // a file whose copy of the game calls NewLoopSound's defines it for clang
#endif
struct NewLoopSound : LoopSound {
    SOUND_CALLED NewLoopSound() {           // Init, written out: one level less
        mParameters.mCount = 2;
        mParameters.mList = &mVolumeControl;
        mVolumeControl.mControl = kControlVolume;
        mPitchControl.mControl = kControlPitch;
        mPitchControl.mValue14 = 0x2000;
        mFlags = 0;
    }
};
struct NewTurret : NewAi, TurnSound {       // the sound is a base class: it comes before the table
    TABLE(NewTurret)
    u8 x184_[0x15C];
    NewLoopSound mWreckSound;       // +0x2E0

    NewTurret() { SET_TABLE(lbl_7FDCEFD0); }
};
CHECK_SIZEOF(NewTurret, sizeof(Turret));

// A shot throws its barrel back. An anim for each barrel brings it to its place again.
struct IonCannon : Turret {
    enum { kMostBarrels = 8 };

    u8 mRecoiling;                  // +0x348: a bit for each barrel
    f32 mRecoil[kMostBarrels];      // +0x34C: 0 to 1
    s32 mVariant;                   // +0x36C: of two models
};
CHECK_OFFSETOF(IonCannon, mVariant, 0x36C);
CHECK_SIZEOF(IonCannon, 0x370);

struct SmallGun : Turret {          // the same with one barrel
    u8 mRecoiling;                  // +0x348
    f32 mRecoil[1];                 // +0x34C
    u8 x350_[0x1C];
    s32 mVariant;                   // +0x36C
};
CHECK_OFFSETOF(SmallGun, mVariant, 0x36C);

struct DeathStarTurret : Turret {   // OBJdeathStar2Turret is the same
    enum { kNumBarrels = 2 };

    u8 mRecoiling;                  // +0x348
    f32 mRecoil[kNumBarrels];       // +0x34C
    s32 mVariant;                   // +0x354: small, medium and large
};
CHECK_OFFSETOF(DeathStarTurret, mVariant, 0x354);
CHECK_SIZEOF(DeathStarTurret, 0x358);

struct TurboLaserTurret : Turret {
    enum { kNumBarrels = 1 };

    u8 mRecoiling;                  // +0x348
    f32 mRecoil[kNumBarrels];       // +0x34C
    u8 mSilent;                     // +0x350
};
CHECK_OFFSETOF(TurboLaserTurret, mSilent, 0x350);

struct DeathStarTurretInfo {
    const char* mModel;
    const char* mWreck;
    s32 mBarrels[2];                // +0x08: bones
    s32 mHeadingAnim;               // +0x10: a guess, as the next one
    s32 mPitchAnim;
    s32 mRecoilAnims[2];            // +0x18
};
CHECK_SIZEOF(DeathStarTurretInfo, 0x20);

void TurretTurning(TurretFace* turret, const Placement* place, f32 heading, f32 pitch);     // nothing
void TurretUpdate(Turret* turret);
void TurretUpdateAsleep(Turret* turret);
bool TurretX44(Turret* turret);                             // true
s32 TurretSceneCue(Turret* turret, u32 r4, u32 cue, u32 value, f32 time);
void TurretPlaceMuzzle(Turret* turret);
void TurretDraw(Turret* turret, s32 pass);
void TurretFire(WObject* object, AiGun* gun);               // nothing, each class sets its own
bool TurretStunned(Turret* turret, HitInfo* hit);           // true
void TurretRecover(Turret* turret);                         // nothing
// Where three planes meet; each has a point and its normal.
void PlanesMeet(Vec3* out, const Vec3* pointA, const Vec3* pointB, const Vec3* pointC, const Vec3* normalA,
                const Vec3* normalB, const Vec3* normalC);
// For mPivot: from where the bone is with both anims at 0 and at pi / 2.
void TurretFindPivot(Turret* turret, Vec3* out, s32 bone, s32 headingAnim, s32 pitchAnim);
s32 TurretDamage(Turret* turret, HitInfo* hit);             // -> the health that is left, -1 for one that has none
bool TurretRuin(Turret* turret, const char* model);         // null for the model's name with "dest"; false: there is none
bool TurretWreck(Turret* turret, const HitInfo* hit);       // false: it goes away
void TurretHitSound(Turret* turret, const HitInfo* hit);
void TurretDeathSound(Turret* turret, const HitInfo* hit);
void TurretHitEffect(Turret* turret, const HitInfo* hit);
void TurretBlowUp(Turret* turret, const HitInfo* hit, const Vec3* pos);
Turret* TurretDelete(Turret* turret, s16 how);

IonCannon* IonCannonDelete(IonCannon* turret, s16 how);
void IonCannonTurning(IonCannon* turret, const Placement* place, f32 heading, f32 pitch);
void IonCannonDraw(IonCannon* turret, s32 pass);
void IonCannonUpdate(IonCannon* turret);
void IonCannonFire(WObject* object, AiGun* gun);
void IonCannonDeathSound(IonCannon* turret, const HitInfo* hit);
bool IonCannonWreck(IonCannon* turret, const HitInfo* hit); // true: it burns

SmallGun* SmallGunDelete(SmallGun* turret, s16 how);
void SmallGunUpdate(SmallGun* turret);
void SmallGunFire(WObject* object, AiGun* gun);
void SmallGunDeathSound(SmallGun* turret, const HitInfo* hit);

bool DeathStarTurretGetPoint(DeathStarTurret* turret, s32 which, Vec3* out);
void DeathStarTurretTurning(DeathStarTurret* turret, const Placement* place, f32 heading, f32 pitch);
DeathStarTurret* DeathStarTurretDelete(DeathStarTurret* turret, s16 how);
void DeathStarTurretUpdate(DeathStarTurret* turret);
void DeathStarTurretFire(WObject* object, AiGun* gun);
bool DeathStarTurretWreck(DeathStarTurret* turret, const HitInfo* hit);
void DeathStarTurretDeathSound(DeathStarTurret* turret, const HitInfo* hit);
s32 DeathStarTurretFindPoint(DeathStarTurret* turret, const Vec3* from, const Vec3* dir);       // 0

bool DeathStar2TurretGetPoint(DeathStarTurret* turret, s32 which, Vec3* out);
void DeathStar2TurretTurning(DeathStarTurret* turret, const Placement* place, f32 heading, f32 pitch);
DeathStarTurret* DeathStar2TurretDelete(DeathStarTurret* turret, s16 how);
void DeathStar2TurretUpdate(DeathStarTurret* turret);
void DeathStar2TurretFire(WObject* object, AiGun* gun);
bool DeathStar2TurretWreck(DeathStarTurret* turret, const HitInfo* hit);
void DeathStar2TurretDeathSound(DeathStarTurret* turret, const HitInfo* hit);
s32 DeathStar2TurretFindPoint(DeathStarTurret* turret, const Vec3* from, const Vec3* dir);      // 0

TurboLaserTurret* TurboLaserTurretDelete(TurboLaserTurret* turret, s16 how);
void TurboLaserTurretTurning(TurboLaserTurret* turret, const Placement* place, f32 heading, f32 pitch);
void TurboLaserTurretUpdate(TurboLaserTurret* turret);
void TurboLaserTurretFire(WObject* object, AiGun* gun);
void TurboLaserTurretDeathSound(TurboLaserTurret* turret, const HitInfo* hit);

// What makes each class. Load comes first of all in a level, it returns false: there is nothing to wait for. A turret whose
// Init returns false is gone.
bool IonCannonLoad(LevelObject* record);
WObject* IonCannonNew();
void IonCannonDestroy(IonCannon* turret);
bool IonCannonInit(IonCannon* turret, LevelObject* record, s32 variant);
bool IonCannonInit1(IonCannon* turret, LevelObject* record);        // variant 1
bool SmallGunLoad(LevelObject* record);
WObject* SmallGunNew();
void SmallGunDestroy(SmallGun* turret);
bool SmallGunInit(SmallGun* turret, LevelObject* record, s32 variant);
bool SmallGunInit1(SmallGun* turret, LevelObject* record);          // variant 1
bool DeathStarTurretLoad(LevelObject* record);
WObject* DeathStarTurretNew();
void DeathStarTurretDestroy(DeathStarTurret* turret);
bool DeathStarTurretInit(DeathStarTurret* turret, LevelObject* record);
bool DeathStar2TurretLoad(LevelObject* record);
WObject* DeathStar2TurretNew();
void DeathStar2TurretDestroy(DeathStarTurret* turret);
bool DeathStar2TurretInit(DeathStarTurret* turret, LevelObject* record);
bool TurboLaserTurretLoad(LevelObject* record);
WObject* TurboLaserTurretNew();
void TurboLaserTurretDestroy(TurboLaserTurret* turret);
bool TurboLaserTurretInit(TurboLaserTurret* turret, LevelObject* record);

// Both for the classes made from it. wreck: the model it has if the level wants it destroyed. part: it belongs to another
// object and has no model of its own; solid: things can run into it, and it has a shadow.
void fn_7FD8E184(Turret* turret);                           // before its destructor
bool fn_7FD8E1F0(Turret* turret, LevelObject* record, const char* model, const char* wreck, bool part, bool solid);
