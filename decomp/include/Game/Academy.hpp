#pragma once

#include "Game/CraftParts.hpp"
#include "Game/GlowLights.hpp"
#include "Game/SimpleObjects.hpp"
#include "Game/Turret.hpp"
#include "Game/WObject.hpp"
#include "types.h"

// The Imperial Academy: its buildings with their lights, 7FCFF4B0 to 7FD00CB4. The game's names for the classes:
// OBJacademyBuilding, OBJacademyRadar, OBJacademyRadioTower, OBJacademySearchLight, OBJacademyPlatform,
// OBJacademyShuttlePlatform, OBJacademyAABuilding and OBJaaSlaveGun. All but the last are OBJsimpleAI.

struct AcademyBuilding : ObjSimpleAi {
    GlowLights* mLights;            // +0x140: of the tower or the hangar, by the model; may be null
};
CHECK_OFFSETOF(AcademyBuilding, mLights, 0x140);

struct AcademyRadar : ObjSimpleAi {
    GlowLights mLights;             // +0x140
    bool mAlarm;                    // +0x1D0: the player's craft came near
    f32 mTurn;                      // +0x1D4: 0 to 1
    f32 mSpeed;                     // +0x1D8: turns a second
    u32 mPose[3];                   // +0x1DC: a BonePose
};
CHECK_OFFSETOF(AcademyRadar, mAlarm, 0x1D0);
CHECK_OFFSETOF(AcademyRadar, mPose, 0x1DC);
CHECK_SIZEOF(AcademyRadar, 0x1E8);

struct AcademySearchLight : ObjSimpleAi {
    GlowLights mLights;             // +0x140
    u8 x1d0_[4];
    f32 mTurn;                      // +0x1D4: radians
    f32 mNod;                       // +0x1D8: radians, of the wave it goes up and down with
    f32 mPower;                     // +0x1DC: 0 to 1
    bool mOn;                       // +0x1E0
    u32 mPose[3];                   // +0x1E4
};
CHECK_OFFSETOF(AcademySearchLight, mPose, 0x1E4);
CHECK_SIZEOF(AcademySearchLight, 0x1F0);

struct AcademyPlatform : ObjSimpleAi {
    GlowLights mLights;             // +0x140
};
CHECK_SIZEOF(AcademyPlatform, 0x1D0);

// Named after the shuttle that lands there. It comes up when its flag is set.
struct AcademyShuttlePlatform : AcademyPlatform {
    bool mRaised;                   // +0x1D0
    u32 mPose[3];                   // +0x1D4
};
CHECK_OFFSETOF(AcademyShuttlePlatform, mPose, 0x1D4);
CHECK_SIZEOF(AcademyShuttlePlatform, 0x1E0);

struct AcademyAaBuilding : ObjSimpleAi {
    enum { kNumGuns = 2 };

    ObjectId mGuns[kNumGuns];       // +0x140: two OBJaaSlaveGun on its roof
};
CHECK_SIZEOF(AcademyAaBuilding, 0x148);

struct AaSlaveGun : Turret {
    enum { kNumBarrels = 2 };

    u8 mRecoiling;                  // +0x348: a bit for each barrel
    f32 mRecoil[kNumBarrels];       // +0x34C: 0 to 1
    s32 mVariant;                   // +0x354: 0 or 1, which bones its barrels are
    ObjectId mOwner;                // +0x358: whom its bolts belong to, the building
};
CHECK_OFFSETOF(AaSlaveGun, mVariant, 0x354);
CHECK_SIZEOF(AaSlaveGun, 0x35C);

WObject* AcademyBuildingNew();
void AcademyBuildingDestroy(AcademyBuilding* building);
bool AcademyBuildingInit(AcademyBuilding* building, LevelObject* record);
AcademyBuilding* AcademyBuildingDelete(AcademyBuilding* building, s16 how);
const GlowGroup* AcademyTowerGroups(GlowLights* lights, u32* count);
const u32* AcademyTowerBones(GlowLights* lights, u32 group);
const GlowGroup* AcademyHangarGroups(GlowLights* lights, u32* count);
const u32* AcademyHangarBones(GlowLights* lights, u32 group);
void AcademyBuildingUpdate(AcademyBuilding* building);
void AcademyBuildingUpdateAsleep(AcademyBuilding* building);
bool AcademyBuildingWreck(AcademyBuilding* building, const HitInfo* hit);
void AcademyBuildingDeathSound(AcademyBuilding* building, const HitInfo* hit);

WObject* AcademyRadarNew();
void AcademyRadarDestroy(AcademyRadar* radar);
bool AcademyRadarInit(AcademyRadar* radar, LevelObject* record);
const GlowGroup* AcademyRadarGroups(AcademyRadar* radar, u32* count);
const u32* AcademyRadarBones(AcademyRadar* radar, u32 group);
AcademyRadar* AcademyRadarDelete(AcademyRadar* radar, s16 how);
void AcademyRadarUpdate(AcademyRadar* radar);
bool AcademyRadarStunned(AcademyRadar* radar, HitInfo* hit);
bool AcademyRadarWreck(AcademyRadar* radar, const HitInfo* hit);
void AcademyRadarDeathSound(AcademyRadar* radar, const HitInfo* hit);

WObject* AcademyRadioTowerNew();
void AcademyRadioTowerDestroy(ObjSimpleAi* tower);
bool AcademyRadioTowerInit(ObjSimpleAi* tower, LevelObject* record);
ObjSimpleAi* AcademyRadioTowerDelete(ObjSimpleAi* tower, s16 how);
bool AcademyRadioTowerStunned(ObjSimpleAi* tower, HitInfo* hit);
bool AcademyRadioTowerWreck(ObjSimpleAi* tower, const HitInfo* hit);
void AcademyRadioTowerDeathSound(ObjSimpleAi* tower, const HitInfo* hit);

WObject* AcademySearchLightNew();
void AcademySearchLightDestroy(AcademySearchLight* light);
bool AcademySearchLightInit(AcademySearchLight* light, LevelObject* record);
const GlowGroup* AcademySearchLightGroups(AcademySearchLight* light, u32* count);
const u32* AcademySearchLightBones(AcademySearchLight* light, u32 group);
AcademySearchLight* AcademySearchLightDelete(AcademySearchLight* light, s16 how);
void AcademySearchLightUpdate(AcademySearchLight* light);
bool AcademySearchLightStunned(AcademySearchLight* light, HitInfo* hit);
bool AcademySearchLightWreck(AcademySearchLight* light, const HitInfo* hit);
void AcademySearchLightDeathSound(AcademySearchLight* light, const HitInfo* hit);

WObject* AcademyPlatformNew();
void AcademyPlatformDestroy(AcademyPlatform* platform);
bool AcademyPlatformInit(AcademyPlatform* platform, LevelObject* record);
const GlowGroup* AcademyPlatformGroups(AcademyPlatform* platform, u32* count);
const u32* AcademyPlatformBones(AcademyPlatform* platform, u32 group);
AcademyPlatform* AcademyPlatformDelete(AcademyPlatform* platform, s16 how);
void AcademyPlatformUpdate(AcademyPlatform* platform);
void AcademyPlatformUpdateAsleep(AcademyPlatform* platform);
bool AcademyPlatformWreck(AcademyPlatform* platform, const HitInfo* hit);
void AcademyPlatformDeathSound(AcademyPlatform* platform, const HitInfo* hit);

WObject* AcademyShuttlePlatformNew();
void AcademyShuttlePlatformDestroy(AcademyShuttlePlatform* platform);
const GlowGroup* AcademyShuttlePlatformGroups(AcademyShuttlePlatform* platform, u32* count);
const u32* AcademyShuttlePlatformBones(AcademyShuttlePlatform* platform, u32 group);
AcademyShuttlePlatform* AcademyShuttlePlatformDelete(AcademyShuttlePlatform* platform, s16 how);
bool AcademyShuttlePlatformInit(WObject* object, LevelObject* record);     // true
void AcademyShuttlePlatformUpdate(AcademyShuttlePlatform* platform);
void AcademyShuttlePlatformUpdateAsleep(AcademyShuttlePlatform* platform);
bool AcademyShuttlePlatformWreck(AcademyShuttlePlatform* platform, const HitInfo* hit);
void AcademyShuttlePlatformDeathSound(AcademyShuttlePlatform* platform, const HitInfo* hit);

WObject* AcademyAaBuildingNew();
void AcademyAaBuildingDestroy(AcademyAaBuilding* building);
bool AcademyAaBuildingInit(AcademyAaBuilding* building, LevelObject* record);
AcademyAaBuilding* AcademyAaBuildingDelete(AcademyAaBuilding* building, s16 how);
void AcademyAaBuildingUpdate(AcademyAaBuilding* building);
void AcademyAaBuildingDraw(AcademyAaBuilding* building, s32 pass);
void AcademyAaBuildingAddTarget(AcademyAaBuilding* building, s32 more, ObjectId target);  // these three pass it on to the guns
void AcademyAaBuildingAddTargetKind(AcademyAaBuilding* building, s32 more, s32 kind);
void AcademyAaBuildingSetSight(AcademyAaBuilding* building, s32 more, u32 kinds);
bool AcademyAaBuildingWreck(AcademyAaBuilding* building, const HitInfo* hit);
void AcademyAaBuildingDeathSound(AcademyAaBuilding* building, const HitInfo* hit);
bool fn_7FD0051C();                 // the slave guns' AaSlaveGunLoad; false

bool AaSlaveGunLoad();              // false
WObject* AaSlaveGunNew();
void AaSlaveGunDestroy(AaSlaveGun* gun);
// variant: 0 or 1, which of the two on the building's roof
bool AaSlaveGunInit(AaSlaveGun* gun, LevelObject* record, const WObject* building, s32 variant);
AaSlaveGun* AaSlaveGunDelete(AaSlaveGun* gun, s16 how);
bool AaSlaveGunUpdate(AaSlaveGun* gun);                     // true: the model has to be posed again, by the building
void AaSlaveGunFire(WObject* object, AiGun* which);
void AaSlaveGunTurning(AaSlaveGun* gun, const Placement* place, f32 heading, f32 pitch);
