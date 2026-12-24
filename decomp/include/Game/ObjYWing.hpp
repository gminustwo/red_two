#pragma once

#include "Engine/ModelPackage.hpp"
#include "Game/AiMoving.hpp"
#include "Game/ObjShips.hpp"
#include "Game/Sounds.hpp"
#include "types.h"

// The Y-wing that others fly (OBJyWing).

struct ObjYWing : AiFiringObject {
    enum { kMostBombs = 20 };

    EngineSound mEngine;            // +0x1DC
    AiGun mIonGun;                  // +0x2B0
    u8 mIonSide;                    // +0x364: 0 or 1, the ion cannon that fires
    u8 mGunSide;                    // +0x365: the laser that fires next
    u8 mGunSet;                     // +0x366: 0; the list of bones has room for a second set
    u8 mBombs;                      // +0x367: how many it has now
    f32 mBombWait;                  // +0x368: seconds until it can drop the next one
    f32 mBombTime;                  // +0x36C: seconds since it got one back
    ShipGlow mGlow;                 // +0x370
    ShipFlames mFlames;             // +0x5C8
    ModelHandle mDetailed;          // +0x5FC: drawn in place of the other one if it isn't 0
    ModelHandle mPilot;             // +0x600
    bool mCalamari;                 // +0x604: who flies it
};
CHECK_OFFSETOF(ObjYWing, mIonGun, 0x2B0);
CHECK_OFFSETOF(ObjYWing, mGlow, 0x370);
CHECK_OFFSETOF(ObjYWing, mDetailed, 0x5FC);
CHECK_SIZEOF(ObjYWing, 0x608);

void ObjYWingUpdate(ObjYWing* ship);
void ObjYWingDraw(ObjYWing* ship, s32 pass);
void ObjYWingDrawPilot(ObjYWing* ship, s32 pass);
void ObjYWingUpdateAsleep(ObjYWing* ship);
s32 ObjYWingSceneCue(ObjYWing* ship, u32 r4, u32 cue, u32 value, f32 time);
void ObjYWingPoseDetailed(ObjYWing* ship);                      // nothing here
bool ObjYWingSetDetailed(ObjYWing* ship, u32 r4, const char* model);    // for a scene that comes close to it
void ObjYWingDrawCallback(void* ship, ModelDrawPart* part);
void ObjYWingFireIon(ObjYWing* ship, AiGun* gun);                // these two are what the guns call
void ObjYWingFire(ObjYWing* ship, AiGun* gun);
void ObjYWingDropBomb(WObject* ship);                                // drops a bomb if it has one
void ObjYWingGlowStart(ShipGlow* glow, const WObject* ship, u8 kind);
const u32* ObjYWingGlowBones(ShipGlow* glow);
const u32* ObjYWingFlamesBones(ShipFlames* flames);
void ObjYWingFlamesStart(ShipFlames* flames, const WObject* ship, u8 kind);
ObjYWing* ObjYWingDelete(ObjYWing* ship, s16 how);

WObject* ObjYWingNew();
bool ObjYWingInit(ObjYWing* ship, const LevelObject* record);     // true
bool ObjYWingSetUp(ObjYWing* ship, const AiModelInfo* info, const LevelObject* record);     // info: the record's
void ObjYWingDestroy(ObjYWing* ship);
