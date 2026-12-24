#pragma once

#include "Engine/ModelPackage.hpp"
#include "Game/AiMoving.hpp"
#include "Game/ObjShips.hpp"
#include "Game/Sounds.hpp"
#include "types.h"

// The snowspeeder that others fly (OBJsnowSpeeder), src/Game/ObjSnowspeeder.cpp.
struct ObjSnowspeeder : AiFiringObject {
    enum { kNumGuns = 2, kShotsAtOnce = 1, kNumPilots = 2 };

    EngineSound mEngine;            // +0x1DC
    AiHover mHover;                 // +0x2B0
    ObjectId mCable;                // +0x2BC: a guess; goes away with it
    u8 mGun;                        // +0x2C0: 0 or 1, the one that fires next
    BonePose* mPose;                // +0x2C4: of the flaps
    const ModelAnim* mAnim;         // +0x2C8
    f32 mFlaps[2];                  // +0x2CC: -1 to 0; which side is a guess, as all about these
    f32 mBrakes[2];                 // +0x2D4
    f32 mFlapsTo[2];                // +0x2DC: by its turn
    f32 mBrakesTo;                  // +0x2E4: by its speed, the flaps get it as well
    ModelHandle mDetailed;          // +0x2E8: drawn in place of the other one if it isn't 0
    ModelHandle mPilots[kNumPilots];        // +0x2EC
    BonePose* mDetailedPose;        // +0x2F4
    const ModelAnim* mDetailedAnim; // +0x2F8
};
CHECK_OFFSETOF(ObjSnowspeeder, mHover, 0x2B0);
CHECK_OFFSETOF(ObjSnowspeeder, mFlaps, 0x2CC);
CHECK_OFFSETOF(ObjSnowspeeder, mDetailed, 0x2E8);
CHECK_SIZEOF(ObjSnowspeeder, 0x2FC);

WObject* ObjSnowspeederNew();
bool ObjSnowspeederInit(ObjSnowspeeder* ship, const AiModelInfo* info, const LevelObject* record);       // true
void ObjSnowspeederDestroy(ObjSnowspeeder* ship);
void ObjSnowspeederUpdate(ObjSnowspeeder* ship);
void ObjSnowspeederDraw(ObjSnowspeeder* ship, s32 pass);
void ObjSnowspeederDrawPilots(ObjSnowspeeder* ship, s32 pass);
void ObjSnowspeederUpdateAsleep(ObjSnowspeeder* ship);
s32 ObjSnowspeederSceneCue(ObjSnowspeeder* ship, u32 r4, u32 cue, u32 value, f32 time);
void ObjSnowspeederPoseDetailed(ObjSnowspeeder* ship);                      // the second model's flaps as the first one's
bool ObjSnowspeederSetDetailed(ObjSnowspeeder* ship, s32 r4, const char* model);    // for a scene that comes close to it
void ObjSnowspeederFire(ObjSnowspeeder* ship, AiGun* gun);
void ObjSnowspeederTurning(ObjSnowspeeder* ship, f32 turn);
void ObjSnowspeederFaster(ObjSnowspeeder* ship, f32 faster);
ObjSnowspeeder* ObjSnowspeederDelete(ObjSnowspeeder* ship, s16 how);
