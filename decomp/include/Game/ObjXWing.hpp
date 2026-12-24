#pragma once

#include "Engine/ModelPackage.hpp"
#include "Game/AiMoving.hpp"
#include "Game/ObjShips.hpp"
#include "Game/Sounds.hpp"
#include "types.h"

// The X-wing that others fly (OBJxWing).
struct ObjXWing : AiWingedObject {
    enum { kNumGuns = 4 };

    EngineSound mEngine;            // +0x1F4
    u8 mGun;                        // +0x2C8: 0 to 3, the one that fires next
    u8 mGunSet;                     // +0x2C9: 0; the list of bones has room for a second set
    ShipGlow mGlow;                 // +0x2CC
    ShipFlames mFlames;             // +0x524
    ModelHandle mDetailed;          // +0x558: drawn in place of the other one if it isn't 0
    ModelHandle mPilot;             // +0x55C
    bool mCalamari;                 // +0x560: who flies it
    BonePose* mDetailedPose;        // +0x564
    const ModelAnim* mDetailedAnim; // +0x568
};
CHECK_OFFSETOF(ObjXWing, mGlow, 0x2CC);
CHECK_OFFSETOF(ObjXWing, mDetailed, 0x558);
CHECK_SIZEOF(ObjXWing, 0x56C);

void ObjXWingUpdate(ObjXWing* ship);
void ObjXWingDraw(ObjXWing* ship, s32 pass);
void ObjXWingDrawPilot(ObjXWing* ship, s32 pass);
void ObjXWingUpdateAsleep(ObjXWing* ship);
s32 ObjXWingSceneCue(ObjXWing* ship, u32 r4, u32 cue, u32 value, f32 time);
void ObjXWingPoseDetailed(ObjXWing* ship);                      // the second model's wings as the first one's
bool ObjXWingSetDetailed(ObjXWing* ship, s32 r4, const char* model);    // for a scene that comes close to it
void ObjXWingDrawCallback(ObjXWing* ship, ModelDrawPart* part);
void ObjXWingOpenSound(ObjXWing* ship);
void ObjXWingCloseSound(ObjXWing* ship);
void ObjXWingFire(ObjXWing* ship, AiGun* gun);
void ObjXWingGlowStart(ShipGlow* glow, const WObject* ship, u8 kind);
const u32* ObjXWingGlowBones(ShipGlow* glow);
const u32* ObjXWingFlamesBones(ShipFlames* flames);
void ObjXWingFlamesStart(ShipFlames* flames, const WObject* ship, u8 kind);
ObjXWing* ObjXWingDelete(ObjXWing* ship, s16 how);

WObject* ObjXWingNew();
bool ObjXWingInit(ObjXWing* ship, const LevelObject* record);           // true
bool ObjXWingInitWingman(ObjXWing* ship, const LevelObject* record);    // the same for those that join the player's side
bool ObjXWingSetUp(ObjXWing* ship, const AiModelInfo* info, const LevelObject* record);     // info: the record's
void ObjXWingDestroy(ObjXWing* ship);
