#pragma once

#include "Engine/ModelPackage.hpp"
#include "Game/AiMoving.hpp"
#include "Game/ObjShips.hpp"
#include "Game/Sounds.hpp"
#include "types.h"

// The Falcon that others fly (OBJfalcon).

struct ObjFalcon : AiFiringObject {
    EngineSound mEngine;            // +0x1DC
    u8 mGun;                        // +0x2B0: 0 to 15, the barrel that fires next
    u8 mGunSet;                     // +0x2B1: 0 or 1, of the lists of their bones
    ShipGlow mGlow;                 // +0x2B4
    ShipFlames mFlames;             // +0x50C
    ModelHandle mDetailed;          // +0x540: drawn in place of the other one if it isn't 0
    ModelHandle mPilot;             // +0x544
    bool mCalamari;                 // +0x548: false
};
CHECK_OFFSETOF(ObjFalcon, mGlow, 0x2B4);
CHECK_OFFSETOF(ObjFalcon, mDetailed, 0x540);
CHECK_SIZEOF(ObjFalcon, 0x54C);

void ObjFalconUpdate(ObjFalcon* ship);
void ObjFalconDraw(ObjFalcon* ship, s32 pass);
void ObjFalconDrawPilot(ObjFalcon* ship, s32 pass);
void ObjFalconUpdateAsleep(ObjFalcon* ship);
s32 ObjFalconSceneCue(ObjFalcon* ship, u32 r4, u32 cue, u32 value, f32 time);
void ObjFalconPoseDetailed(ObjFalcon* ship);                      // nothing here
bool ObjFalconSetDetailed(ObjFalcon* ship, u32 r4, const char* model);    // for a scene that comes close to it
void ObjFalconDrawCallback(void* ship, ModelDrawPart* part);
void ObjFalconFire(ObjFalcon* ship, AiGun* gun);                  // what its gun calls
void ObjFalconGlowStart(ShipGlow* glow, const WObject* ship, u8 kind);
const u32* ObjFalconGlowBones(ShipGlow* glow);
const u32* ObjFalconFlamesBones(ShipFlames* flames);
void ObjFalconFlamesStart(ShipFlames* flames, const WObject* ship, u8 kind);
ObjFalcon* ObjFalconDelete(ObjFalcon* ship, s16 how);

WObject* ObjFalconNew();
bool ObjFalconSetUp(ObjFalcon* ship, const AiModelInfo* info, const LevelObject* record);     // info: the record's
void ObjFalconDestroy(ObjFalcon* ship);
