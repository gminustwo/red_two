#pragma once

#include "Game/GlowLights.hpp"
#include "Game/SimpleObjects.hpp"
#include "Game/Sounds.hpp"
#include "types.h"

// What stands and floats at Cloud City, src/Game/ObjBespin.cpp. The names are the game's: OBJbespinBridge, OBJbespinBalloon,
// OBJbespinBalloonEngine, OBJbespinGasPlatform, OBJbespinGasContainer, OBJbespinPowerGenerator.

// The bridge: explosions break it, and the soldiers' plane lies on it.
struct LevelBridge : LevelObject {
    u8 x80_[4];
    u32 mUnder;                     // +0x84: number of the object that goes down with it
    s32 mPlane;                     // +0x88: AiSharedSetPlane's, -1 for none
};
CHECK_OFFSETOF(LevelBridge, mPlane, 0x88);

// The balloon with its turrets and, below it, the engine.
struct LevelBalloon : LevelObject {
    u8 x80_[4];
    u32 mEngine;                    // +0x84: numbers of the objects that are made with it
    u32 mTurret;                    // +0x88
};
CHECK_OFFSETOF(LevelBalloon, mTurret, 0x88);

struct ObjBalloon : ObjSimpleAi {
    enum { kNumTurrets = 6, kNumFarTurrets = 3 };

    ObjectId mEngine;               // +0x140
    ObjectId mTurrets[kNumTurrets]; // +0x144
    bool mTurretGone[kNumTurrets];  // +0x15C: shot, it doesn't come back
    s32 mNumTurrets;                // +0x164: half of them are there only while the player is near
};
CHECK_OFFSETOF(ObjBalloon, mTurretGone, 0x15C);
CHECK_SIZEOF(ObjBalloon, 0x168);

struct ObjBalloonEngine : ObjSimpleAi {
    enum { kNumFires = 3 };

    ObjectId mFires[kNumFires];     // +0x140
    Vec3 mFirePos;                  // +0x14C: where the first one is
};
CHECK_SIZEOF(ObjBalloonEngine, 0x158);

struct LevelGasPlatform {
    u8 x00_[0x50];
    u32 mGuns;                      // +0x50: numbers of the objects that are made with it
    u32 mContainers;                // +0x54
};
struct ObjGasPlatform : ObjSimple {
    enum { kNumGuns = 8, kNumContainers = 32 };

    GlowLights mLights;             // +0x11C
    ObjectId mGuns[kNumGuns];       // +0x1AC: a guess, as the next ones; the level's record names both
    ObjectId mContainers[kNumContainers];   // +0x1CC
};
CHECK_OFFSETOF(ObjGasPlatform, mLights, 0x11C);
CHECK_SIZEOF(ObjGasPlatform, 0x24C);

struct ObjPowerGenerator : ObjSimpleAi {
    LoopSound mSound;               // +0x140
};
CHECK_SIZEOF(ObjPowerGenerator, 0x1A8);

ObjSimpleAi* ObjBridgeDelete(ObjSimpleAi* bridge, s16 how);
s32 ObjBridgeDamage(ObjSimpleAi* bridge, HitInfo* hit);
bool ObjBridgeWreck(ObjSimpleAi* bridge, const HitInfo* hit);
void ObjBridgeDeathSound(ObjSimpleAi* bridge, const HitInfo* hit);
void ObjBridgeSetPlane(ObjSimpleAi* bridge, const LevelBridge* record);

ObjBalloon* ObjBalloonDelete(ObjBalloon* balloon, s16 how);
void ObjBalloonUpdate(ObjBalloon* balloon);
bool ObjBalloonWreck(ObjBalloon* balloon, const HitInfo* hit);      // the balloon is a piece of cloth from now on
void ObjBalloonDeathSound(ObjBalloon* balloon, const HitInfo* hit);

ObjBalloonEngine* ObjBalloonEngineDelete(ObjBalloonEngine* engine, s16 how);
bool ObjBalloonEngineInit(ObjBalloonEngine* engine, const LevelObject* record);
void ObjBalloonEngineLight(ObjBalloonEngine* engine);       // starts the fires that don't burn
void ObjBalloonEngineUpdate(ObjBalloonEngine* engine);      // they burn while the camera can see them

const GlowGroup* ObjGasPlatformGlowGroups(ObjGasPlatform* platform, u32* count);
const u32* ObjGasPlatformGlowBones(ObjGasPlatform* platform, u32 group);
ObjGasPlatform* ObjGasPlatformDelete(ObjGasPlatform* platform, s16 how);
void ObjGasPlatformUpdate(ObjGasPlatform* platform);
void ObjGasPlatformPlace(ObjGasPlatform* platform);
const u32* ObjGasPlatformLightsBones(GlowLights* lights, u32 group);
const GlowGroup* ObjGasPlatformLightsGroups(GlowLights* lights, u32* count);

ObjSimpleAi* ObjGasContainerDelete(ObjSimpleAi* container, s16 how);
void ObjGasContainerDeathSound(ObjSimpleAi* container, const HitInfo* hit);

ObjPowerGenerator* ObjPowerGeneratorDelete(ObjPowerGenerator* generator, s16 how);
bool ObjPowerGeneratorWreck(ObjPowerGenerator* generator, const HitInfo* hit);
void ObjPowerGeneratorDeathSound(ObjPowerGenerator* generator, const HitInfo* hit);

// For each: whether the level makes them (all false: not yet), the memory, before the destructor, and the set-up from the
// level's record (false: it is gone).
WObject* ObjBridgeNew();
void ObjBridgeDestroy(ObjSimpleAi* bridge);
bool ObjBridgeInit(ObjSimpleAi* bridge, const LevelBridge* record);
bool ObjBalloonLoad(LevelBalloon* record);
WObject* ObjBalloonNew();
void ObjBalloonDestroy(ObjBalloon* balloon);
bool ObjBalloonInit(ObjBalloon* balloon, const LevelBalloon* record);
bool ObjBalloonEngineLoad(LevelObject* record);
WObject* ObjBalloonEngineNew();
void ObjBalloonEngineDestroy(ObjBalloonEngine* engine);
WObject* ObjGasPlatformNew();
void ObjGasPlatformDestroy(ObjGasPlatform* platform);
bool ObjGasPlatformInit(ObjGasPlatform* platform, LevelObject* record);       // true
bool ObjGasContainerLoad(LevelObject* record);
WObject* ObjGasContainerNew();
void ObjGasContainerDestroy(ObjSimpleAi* container);
bool ObjGasContainerInit(ObjSimpleAi* container, const LevelObject* record);
WObject* ObjPowerGeneratorNew();
void ObjPowerGeneratorDestroy(ObjPowerGenerator* generator);
bool ObjPowerGeneratorInit(ObjPowerGenerator* generator, const LevelObject* record);
