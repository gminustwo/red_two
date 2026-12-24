#pragma once

#include "Engine/ModelPackage.hpp"
#include "Game/AiMoving.hpp"
#include "Game/ObjShips.hpp"
#include "Game/Sounds.hpp"
#include "types.h"

// The A-wing that others fly (OBJaWing).
struct ObjAWing : AiFiringObject {
    enum { kNumGuns = 2 };

    EngineSound mEngine;            // +0x1DC
    u8 mGun;                        // +0x2B0: 0 or 1, the one that fires next
    u8 mGunSet;                     // +0x2B1: 0; the list of bones has room for a second set
    ShipGlow mGlow;                 // +0x2B4
    ShipFlames mFlames;             // +0x50C
    ModelHandle mDetailed;          // +0x540: drawn in place of the other one if it isn't 0
    ModelHandle mPilot;             // +0x544
    bool mCalamari;                 // +0x548: who flies it
};
CHECK_OFFSETOF(ObjAWing, mGlow, 0x2B4);
CHECK_OFFSETOF(ObjAWing, mDetailed, 0x540);
CHECK_SIZEOF(ObjAWing, 0x54C);

void ObjAWingUpdate(ObjAWing* ship);
void ObjAWingDraw(ObjAWing* ship, s32 pass);
void ObjAWingDrawPilot(ObjAWing* ship, s32 pass);
void ObjAWingUpdateAsleep(ObjAWing* ship);
s32 ObjAWingSceneCue(ObjAWing* ship, u32 r4, u32 cue, u32 value, f32 time);
void ObjAWingPoseDetailed(ObjAWing* ship);                      // nothing: the second model has no moving parts
bool ObjAWingSetDetailed(ObjAWing* ship, s32 r4, const char* model);    // for a scene that comes close to it
void ObjAWingDrawCallback(ObjAWing* ship, ModelDrawPart* part);
void ObjAWingFire(ObjAWing* ship, AiGun* gun);
void ObjAWingGlowStart(ShipGlow* glow, const WObject* ship, u8 kind);
const u32* ObjAWingGlowBones(ShipGlow* glow);
const u32* ObjAWingFlamesBones(ShipFlames* flames);
void ObjAWingFlamesStart(ShipFlames* flames, const WObject* ship, u8 kind);
ObjAWing* ObjAWingDelete(ObjAWing* ship, s16 how);

WObject* ObjAWingNew();
bool ObjAWingInit(ObjAWing* ship, const LevelObject* record);     // true
bool ObjAWingInitWingman(ObjAWing* ship, const LevelObject* record);     // the same for those that join the player's side
bool ObjAWingSetUp(ObjAWing* ship, const AiModelInfo* info, const LevelObject* record);     // info: the record's
void ObjAWingDestroy(ObjAWing* ship);
