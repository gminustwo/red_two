#pragma once

#include "Game/AiMoving.hpp"
#include "Game/CraftParts.hpp"
#include "Game/ObjShips.hpp"
#include "Game/GlowLights.hpp"
#include "Game/Sounds.hpp"
#include "types.h"

// The imperial shuttle that others fly (OBJimperialShuttle).

struct ObjShuttle : AiWingedObject {
    enum { kNumGuns = 4 };

    EngineSound mEngine;            // +0x1F4
    GlowLights mLights;             // +0x2C8
    u8 mGun;                        // +0x358: 0 to 3, the one that fires next
    u8 mGunSet;                     // +0x359: which row of the bones it uses, a guess: by the model
    ShipGlow mGlow;            // +0x35C
    ShipFlames mFlames;        // +0x5B4
    ModelHandle mDetailed;                // +0x5E8: drawn in place of the other one if it isn't 0
    bool mCalamari;                 // +0x5EC: for the draw callback, as the Y-wing's; false
    BonePose* mDetailedPose;            // +0x5F0
    const ModelAnim* mDetailedAnim;     // +0x5F4
};
CHECK_OFFSETOF(ObjShuttle, mLights, 0x2C8);
CHECK_OFFSETOF(ObjShuttle, mGlow, 0x35C);
CHECK_OFFSETOF(ObjShuttle, mDetailed, 0x5E8);
CHECK_SIZEOF(ObjShuttle, 0x5F8);

WObject* ObjShuttleNew();
bool ObjShuttleInit(ObjShuttle* shuttle, const LevelObject* record);
void ObjShuttleDestroy(ObjShuttle* shuttle);
const GlowGroup* ObjShuttleLightGroups(GlowLights* lights, u32* count);
const u32* ObjShuttleLightBones(GlowLights* lights, u32 group);
void ObjShuttleUpdate(ObjShuttle* shuttle);
void ObjShuttleDraw(ObjShuttle* shuttle, s32 pass);
void ObjShuttleUpdateAsleep(ObjShuttle* shuttle);
void ObjShuttlePoseDetailed(ObjShuttle* shuttle);               // the second model as the first
bool ObjShuttleSetDetailed(ObjShuttle* shuttle, s32 r4, const char* model);    // for a scene that comes close to it
void ObjShuttleDrawCallback(ObjShuttle* shuttle, ModelDrawPart* part);
void ObjShuttleOpenSound(ObjShuttle* shuttle);
void ObjShuttleCloseSound(ObjShuttle* shuttle);
void ObjShuttleFire(ObjShuttle* shuttle, AiGun* gun);
void ObjShuttleGlowStart(ShipGlow* glow, const WObject* object, u8 kind);
const u32* ObjShuttleGlowBones(ShipGlow* glow);
const u32* ObjShuttleFlamesBones(ShipFlames* flames);
void ObjShuttleFlamesStart(ShipFlames* flames, const WObject* object, u8 kind);
ObjShuttle* ObjShuttleDelete(ObjShuttle* shuttle, s16 how);

// The lights as their constructor sees them, with the tables of the base classes first
extern const u32 lbl_7FDC3AAC[], lbl_7FDD15D0[];
struct NewShuttleLights : NewGlowLights {
    NewShuttleLights() {
        mTable = lbl_7FDC3AAC;
        mReady = false;
        mTable = lbl_7FDD15D0;
    }
};
