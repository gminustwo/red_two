#pragma once

#include "Game/AiMoving.hpp"
#include "Game/CameraView.hpp"
#include "Game/Sounds.hpp"
#include "Game/Stats.hpp"
#include "types.h"

// The probe droids of the empire. The class name is the game's: OBJprobeDroid.

// ObjProbeDroid::mDying
enum ProbeDroidDying {
    kDroidThrown,                   // away from the shot, turning around its own axis
    kDroidFalls,
    kDroidSpins                     // down while it turns around any axis
};

struct ObjProbeDroid : AiFiringObject {
    EngineSound mEngine;            // +0x1DC
    LoopSound mChatter;             // +0x2B0: now and then, a guess at what is heard
    u8 mChatters;                   // +0x318
    f32 x31c_;                      // +0x31C: the random number that a flock gives it
    s32 mDying;                     // +0x320: a ProbeDroidDying
    Vec3 mSpinAxis;                 // +0x324
    f32 mSpin;                      // +0x330: degrees a second
    f32 mTimeLeft;                  // +0x334: seconds until it blows up
};
CHECK_OFFSETOF(ObjProbeDroid, mChatter, 0x2B0);
CHECK_OFFSETOF(ObjProbeDroid, mDying, 0x320);
CHECK_SIZEOF(ObjProbeDroid, 0x338);

// The functions its table has after AiMovingFaceTable's.
struct ProbeDroidFace;
struct ProbeDroidFaceTable {
    const TypeInfo* mType;
    s32 mOffset;
    u8 x08_[0x94];
    void (*HitSound)(ProbeDroidFace*, const HitInfo* hit);      // +0x9C
    void (*DeathSound)(ProbeDroidFace*, const HitInfo* hit);    // +0xA0: hit may be null
    void (*HitEffect)(ProbeDroidFace*, const HitInfo* hit);
    void (*xa8_)(ProbeDroidFace*, const HitInfo* hit);          // +0xA8: these two are never called
    bool (*Wreck)(ProbeDroidFace*, const HitInfo* hit);
};
CHECK_OFFSETOF(ProbeDroidFaceTable, HitSound, 0x9C);
struct ProbeDroidFace {
    u8 x00_[0x80];
    ProbeDroidFaceTable* mTable;
    u8 x84_[0x2B4];

    void HitSound(const HitInfo* hit) { mTable->HitSound(this, hit); }
    void DeathSound(const HitInfo* hit) { mTable->DeathSound(this, hit); }
    void HitEffect(const HitInfo* hit) { mTable->HitEffect(this, hit); }
};
CHECK_SIZEOF(ProbeDroidFace, sizeof(ObjProbeDroid));

WObject* ObjProbeDroidNew();
bool ObjProbeDroidInit(ObjProbeDroid* droid, const LevelObject* record);        // true
void ObjProbeDroidDestroy(ObjProbeDroid* droid);
void ObjProbeDroidFireGun(ObjProbeDroid* droid, AiGun* gun);    // the gun's function: Fire
void ObjProbeDroidUpdate(ObjProbeDroid* droid);
void ObjProbeDroidUpdateDying(ObjProbeDroid* droid);
void ObjProbeDroidExplode(ObjProbeDroid* droid);
void ObjProbeDroidDebris(ObjProbeDroid* droid, s32 least, s32 most);
void ObjProbeDroidHitGround(ObjProbeDroid* droid, const RayHit* hit);       // the mark that it leaves
s32 ObjProbeDroidDamage(ObjProbeDroid* droid, HitInfo* hit);
void ObjProbeDroidDraw(ObjProbeDroid* droid, s32 pass);
void ObjProbeDroidUpdateAsleep(ObjProbeDroid* droid);
s32 ObjProbeDroidSceneCue(ObjProbeDroid* droid, u32 r4, u32 cue, u32 value, f32 time);
void ObjProbeDroidFire(ObjProbeDroid* droid);
void ObjProbeDroidHitSound(ObjProbeDroid* droid, const HitInfo* hit);
void ObjProbeDroidDeathSound(ObjProbeDroid* droid, const HitInfo* hit);
void ObjProbeDroidHitEffect(ObjProbeDroid* droid, const HitInfo* hit);
void ObjProbeDroidXa8(ObjProbeDroid* droid, const HitInfo* hit);
bool ObjProbeDroidWreck(ObjProbeDroid* droid, const HitInfo* hit);
void ObjProbeDroidX7c(ObjProbeDroid* droid, f32 value);
f32 ObjProbeDroidX80(ObjProbeDroid* droid);
ObjProbeDroid* ObjProbeDroidDelete(ObjProbeDroid* droid, s16 how);
