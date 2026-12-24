#pragma once

#include "Engine/ModelPackage.hpp"
#include "Game/AiMoving.hpp"
#include "Game/ObjShips.hpp"
#include "Game/Sounds.hpp"
#include "types.h"

// The B-wing that others fly (OBJbWing).

struct ObjBWing : AiWingedObject {
    EngineSound mEngine;            // +0x1F4
    u8 mGun;                        // +0x2C8: all three fire together, so nothing uses it
    u8 mGunSet;                     // +0x2C9: 0; the list of bones has room for a second set
    ShipGlow mGlow;                 // +0x2CC
    ShipFlames mFlames;             // +0x524
    ModelHandle mDetailed;          // +0x558: drawn in place of the other one if it isn't 0
    ModelHandle mPilot;             // +0x55C
    bool mCalamari;                 // +0x560: who flies it
    BonePose* mPose;                // +0x564: of the detailed model's wings
    const ModelAnim* mAnim;         // +0x568
};
CHECK_OFFSETOF(ObjBWing, mGlow, 0x2CC);
CHECK_OFFSETOF(ObjBWing, mDetailed, 0x558);
CHECK_SIZEOF(ObjBWing, 0x56C);

void ObjBWingUpdate(ObjBWing* ship);
void ObjBWingWingsOpened(ObjBWing* ship);
void ObjBWingWingsClosed(ObjBWing* ship);
void ObjBWingDraw(ObjBWing* ship, s32 pass);
void ObjBWingDrawPilot(ObjBWing* ship, s32 pass);
void ObjBWingUpdateAsleep(ObjBWing* ship);
s32 ObjBWingSceneCue(ObjBWing* ship, u32 r4, u32 cue, u32 value, f32 time);
void ObjBWingPoseDetailed(ObjBWing* ship);                      // its wings like those of the other model
bool ObjBWingSetDetailed(ObjBWing* ship, u32 r4, const char* model);    // for a scene that comes close to it
void ObjBWingDrawCallback(void* ship, ModelDrawPart* part);
void ObjBWingFire(ObjBWing* ship, AiGun* gun);                  // what its gun calls
void ObjBWingGlowStart(ShipGlow* glow, const WObject* ship, u8 kind);
const u32* ObjBWingGlowBones(ShipGlow* glow);
const u32* ObjBWingFlamesBones(ShipFlames* flames);
void ObjBWingFlamesStart(ShipFlames* flames, const WObject* ship, u8 kind);
ObjBWing* ObjBWingDelete(ObjBWing* ship, s16 how);

WObject* ObjBWingNew();
bool ObjBWingInit(ObjBWing* ship, const LevelObject* record);     // true
bool ObjBWingInitWingman(ObjBWing* ship, const LevelObject* record);     // the same for those that join the player's side
bool ObjBWingSetUp(ObjBWing* ship, const AiModelInfo* info, const LevelObject* record);     // info: the record's
void ObjBWingDestroy(ObjBWing* ship);
