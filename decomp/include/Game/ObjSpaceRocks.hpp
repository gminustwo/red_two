#pragma once

#include "Game/WObject.hpp"
#include "types.h"

// Rocks that fly along a path and tumble (OBJasteroid), and the wreckage that does the same (OBJspaceDebris).
struct ObjAsteroid : AiObject {
    AiMove mMoving;                 // +0x10C
    f32 mAngleX;                    // +0x128: degrees
    f32 mAngleZ;
    f32 mRateX;                     // +0x130: degrees a second
    f32 mRateZ;
};
CHECK_OFFSETOF(ObjAsteroid, mAngleX, 0x128);
CHECK_SIZEOF(ObjAsteroid, 0x138);

struct LevelAsteroid : LevelObject {
    u8 x80_[0x3C];
    f32 mRateX;                     // +0xBC
    f32 mRateZ;
    f32 mSpeed;                     // +0xC4
};
CHECK_OFFSETOF(LevelAsteroid, mRateX, 0xBC);
struct LevelSpaceDebris : LevelObject {
    u8 x80_[0x34];
    f32 mRateX;                     // +0xB4
    f32 mRateZ;
    f32 mSpeed;                     // +0xBC
};
CHECK_OFFSETOF(LevelSpaceDebris, mRateX, 0xB4);

ObjAsteroid* ObjAsteroidDelete(ObjAsteroid* rock, s16 how);
void ObjAsteroidUpdate(ObjAsteroid* rock);
void ObjAsteroidUpdateAsleep(ObjAsteroid* rock);
s32 ObjAsteroidDamage(ObjAsteroid* rock, HitInfo* hit);     // what is left of its health; 0 deletes nothing here
void ObjAsteroidDraw(ObjAsteroid* rock, s32 pass);
ObjAsteroid* ObjSpaceDebrisDelete(ObjAsteroid* rock, s16 how);
WObject* ObjAsteroidNew();
void ObjAsteroidDestroy(ObjAsteroid* rock);
bool ObjAsteroidInit(ObjAsteroid* rock, const LevelAsteroid* record);       // true; it flies to a point 5000 below the middle of the level
WObject* ObjSpaceDebrisNew();
void ObjSpaceDebrisDestroy(ObjAsteroid* rock);
bool ObjSpaceDebrisInit(ObjAsteroid* rock, const LevelSpaceDebris* record);
