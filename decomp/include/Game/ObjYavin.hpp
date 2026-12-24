#pragma once

#include "Game/CraftParts.hpp"
#include "Game/Level.hpp"
#include "Game/SimpleObjects.hpp"
#include "Game/Turret.hpp"
#include "types.h"

// What stands on Yavin's moon in the bonus missions: the temples, the hangar's door and two kinds of turrets.
// src/Game/ObjYavin.cpp

struct LevelTempleDoor : LevelObject {
    u8 x80_[4];
    StateRef mFlag;                 // +0x84: open while it is set
};
CHECK_OFFSETOF(LevelTempleDoor, mFlag, 0x84);

struct ObjTempleDoor : ObjSimpleAi {
    u8 mOpened;                     // +0x140
    f32 mOpen;                      // +0x144: 0 to 1, the time of its anim
    u32 mPose[3];                   // +0x148: a BonePose
    u32 mSound;                     // +0x154
};
CHECK_OFFSETOF(ObjTempleDoor, mPose, 0x148);
CHECK_SIZEOF(ObjTempleDoor, 0x158);

struct YavinTurret : Turret {       // OBJyavinRebelTurret and OBJyavinScoutTower
    s32 mShot;                      // +0x348: 0 to 3; nothing here reads it
};
CHECK_SIZEOF(YavinTurret, 0x34C);

WObject* ObjTempleNew();
bool ObjTempleInit(ObjSimple* temple, LevelObject* record);
void ObjTempleDestroy(ObjSimple* temple);
ObjSimple* ObjTempleDelete(ObjSimple* temple, s16 how);

WObject* ObjTempleDoorNew();
bool ObjTempleDoorInit(ObjTempleDoor* door, const LevelObject* record);
void ObjTempleDoorDestroy(ObjTempleDoor* door);
ObjTempleDoor* ObjTempleDoorDelete(ObjTempleDoor* door, s16 how);
void ObjTempleDoorUpdate(ObjTempleDoor* door);
bool ObjTempleDoorWreck(ObjTempleDoor* door, const HitInfo* hit);       // true, though it goes away
void ObjTempleDoorDeathSound(ObjTempleDoor* door, const HitInfo* hit);

bool RebelTurretLoad();     // false: the level needs nothing for it
WObject* RebelTurretNew();
bool RebelTurretInit(YavinTurret* turret, LevelObject* record);
void RebelTurretDestroy(YavinTurret* turret);
YavinTurret* RebelTurretDelete(YavinTurret* turret, s16 how);
void RebelTurretUpdate(YavinTurret* turret);
void RebelTurretFire(WObject* object, AiGun* gun);
void RebelTurretTurning(YavinTurret* turret, const Placement* place, f32 heading, f32 pitch);
void RebelTurretDeathSound(YavinTurret* turret, const HitInfo* hit);

bool ScoutTowerLoad();     // false: the level needs nothing for it
WObject* ScoutTowerNew();
bool ScoutTowerInit(YavinTurret* turret, LevelObject* record);
void ScoutTowerDestroy(YavinTurret* turret);
YavinTurret* ScoutTowerDelete(YavinTurret* turret, s16 how);
void ScoutTowerUpdate(YavinTurret* turret);
void ScoutTowerFire(WObject* object, AiGun* gun);
void ScoutTowerTurning(YavinTurret* turret, const Placement* place, f32 heading, f32 pitch);
void ScoutTowerDeathSound(YavinTurret* turret, const HitInfo* hit);
