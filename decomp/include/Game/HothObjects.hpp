#pragma once

#include "Game/SimpleObjects.hpp"
#include "Game/Turret.hpp"
#include "types.h"

// What the Rebels have on Hoth. The class names are the game's: OBJhothGenerator, OBJhothIonCannon, OBJhothCannon,
// OBJhothTurret, OBJhothObservationTower, OBJhothCrates and OBJhothIndestructible, for all that can't be destroyed.
// All of them are ObjSimpleAi or Turret; the big ion cannon has more.

struct HothGenerator : ObjSimpleAi {
    LoopSound mSound;               // +0x140
};
CHECK_SIZEOF(HothGenerator, 0x1A8);

// It fires two shots into the sky, then waits.
struct HothIonCannon : ObjSimpleAi {
    f32 mTime;                      // +0x140: of its anim, 0 to 1; 0 while it waits
    f32 mWait;                      // +0x144: seconds
    u32 mPose[3];                   // +0x148: a BonePose
    s32 mShots;                     // +0x154: fired in this round
};
CHECK_OFFSETOF(HothIonCannon, mShots, 0x154);

// Load, called once for a kind of level object, says that the level needs nothing for it: false. Init: false: it is gone again.
WObject* HothGeneratorNew();
bool HothGeneratorInit(HothGenerator* generator, LevelObject* record);
void HothGeneratorDestroy(HothGenerator* generator);
ObjSimpleAi* HothGeneratorDelete(ObjSimpleAi* object, s16 how);
void HothGeneratorDraw(ObjSimpleAi* object, s32 pass);      // sunk into the snow as deep as the terrain is
void HothGeneratorDeathSound(ObjSimpleAi* object, const HitInfo* hit);

WObject* HothIonCannonNew();
bool HothIonCannonInit(HothIonCannon* cannon, LevelObject* record);
void HothIonCannonDestroy(HothIonCannon* cannon);
HothIonCannon* HothIonCannonDelete(HothIonCannon* cannon, s16 how);
void HothIonCannonUpdate(HothIonCannon* cannon);
void HothIonCannonDraw(HothIonCannon* cannon, s32 pass);
void HothIonCannonFire(HothIonCannon* cannon);
void HothIonCannonDeathSound(HothIonCannon* cannon, const HitInfo* hit);

bool HothCannonLoad(LevelObject* record);
WObject* HothCannonNew();
bool HothCannonInit(Turret* turret, LevelObject* record);
void HothCannonDestroy(Turret* turret);
Turret* HothCannonDelete(Turret* turret, s16 how);
void HothCannonUpdate(Turret* turret);
void HothCannonFire(WObject* object, AiGun* gun);
void HothCannonDeathSound(Turret* turret, const HitInfo* hit);

bool HothTurretLoad(LevelObject* record);
WObject* HothTurretNew();
bool HothTurretInit(Turret* turret, LevelObject* record);
void HothTurretDestroy(Turret* turret);
Turret* HothTurretDelete(Turret* turret, s16 how);
void HothTurretUpdate(Turret* turret);
void HothTurretFire(WObject* object, AiGun* gun);
void HothTurretTurning(Turret* turret, const Placement* place, f32 heading, f32 pitch);
bool HothTurretWreck(Turret* turret, const HitInfo* hit);   // true: it stays, smoking, on a burnt spot
void HothTurretDeathSound(Turret* turret, const HitInfo* hit);

bool HothTowerLoad();
WObject* HothTowerNew();
bool HothTowerInit(Turret* turret, LevelObject* record);
void HothTowerDestroy(Turret* turret);
Turret* HothTowerDelete(Turret* turret, s16 how);
void HothTowerUpdate(Turret* turret);
void HothTowerFire(WObject* object, AiGun* gun);
void HothTowerDeathSound(Turret* turret, const HitInfo* hit);

WObject* HothCratesNew();
bool HothCratesInit(ObjSimpleAi* crates, LevelObject* record);
void HothCratesDestroy(ObjSimpleAi* object);
ObjSimpleAi* HothCratesDelete(ObjSimpleAi* object, s16 how);
WObject* HothIndestructibleNew();
bool HothIndestructibleInit(ObjSimple* object, LevelObject* record);      // true
void HothIndestructibleDestroy(ObjSimple* object);
ObjSimple* HothIndestructibleDelete(ObjSimple* object, s16 how);
