#pragma once

#include "Game/AiMoving.hpp"
#include "Game/ObjShips.hpp"
#include "Game/Sounds.hpp"
#include "types.h"

// The cloud car that others fly (OBJcloudCar). It has no guns.
struct ObjCloudCar : AiFiringObject {
    EngineSound mEngine;            // +0x1DC
    u8 mGun;                        // +0x2B0: 0, as in the others
    u8 mGunSet;                     // +0x2B1: 0; the list of bones has room for a second set
    u8 x2b2_[2];
    ShipGlow mGlow;                 // +0x2B4
    ShipFlames mFlames;             // +0x50C
};
CHECK_OFFSETOF(ObjCloudCar, mGlow, 0x2B4);
CHECK_SIZEOF(ObjCloudCar, 0x540);

void ObjCloudCarUpdate(ObjCloudCar* ship);
void ObjCloudCarDraw(ObjCloudCar* ship, s32 pass);
void ObjCloudCarUpdateAsleep(ObjCloudCar* ship);
s32 ObjCloudCarSceneCue(ObjCloudCar* ship, u32 r4, u32 cue, u32 value, f32 time);
void ObjCloudCarFire(ObjCloudCar* ship, AiGun* gun);       // nothing
void ObjCloudCarGlowStart(ShipGlow* glow, const WObject* ship, u8 kind);
const u32* ObjCloudCarGlowBones(ShipGlow* glow);
const u32* ObjCloudCarFlamesBones(ShipFlames* flames);
void ObjCloudCarFlamesStart(ShipFlames* flames, const WObject* ship, u8 kind);
ObjCloudCar* ObjCloudCarDelete(ObjCloudCar* ship, s16 how);

WObject* ObjCloudCarNew();
bool ObjCloudCarInit(ObjCloudCar* ship, const LevelObject* record);     // true
bool ObjCloudCarSetUp(ObjCloudCar* ship, const AiModelInfo* info, const LevelObject* record);     // info: the record's
void ObjCloudCarDestroy(ObjCloudCar* ship);
