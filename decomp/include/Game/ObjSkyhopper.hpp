#pragma once

#include "Game/AiMoving.hpp"
#include "Game/ObjShips.hpp"
#include "Game/Sounds.hpp"
#include "types.h"

// The T-16 skyhopper that others fly (OBJskyhopper).

struct ObjSkyhopper : AiFiringObject {
    EngineSound mEngine;            // +0x1DC
    u8 mGun;                        // +0x2B0: there is only one
    u8 mGunSet;                     // +0x2B1: which bone it is, a guess: by the model
    ShipGlow mGlow;                 // +0x2B4
    ShipFlames mFlames;             // +0x50C
};
CHECK_OFFSETOF(ObjSkyhopper, mGun, 0x2B0);
CHECK_OFFSETOF(ObjSkyhopper, mGlow, 0x2B4);
CHECK_OFFSETOF(ObjSkyhopper, mFlames, 0x50C);
CHECK_SIZEOF(ObjSkyhopper, 0x540);

WObject* ObjSkyhopperNew();
bool ObjSkyhopperInit(ObjSkyhopper* hopper, const AiModelInfo* info, const LevelObject* record);
void ObjSkyhopperDestroy(ObjSkyhopper* hopper);
void ObjSkyhopperUpdate(ObjSkyhopper* hopper);
void ObjSkyhopperDraw(ObjSkyhopper* hopper, s32 pass);
void ObjSkyhopperUpdateAsleep(ObjSkyhopper* hopper);
s32 ObjSkyhopperSceneCue(ObjSkyhopper* hopper, u32 r4, u32 cue, u32 value, f32 time);
void ObjSkyhopperFire(ObjSkyhopper* hopper, AiGun* gun);
void ObjSkyhopperGlowStart(ShipGlow* glow, const WObject* object, u8 kind);
const u32* ObjSkyhopperGlowBones(ShipGlow* glow);
const u32* ObjSkyhopperFlamesBones(ShipFlames* flames);
void ObjSkyhopperFlamesStart(ShipFlames* flames, const WObject* object, u8 kind);
ObjSkyhopper* ObjSkyhopperDelete(ObjSkyhopper* hopper, s16 how);
