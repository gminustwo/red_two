#pragma once

#include "Game/WObject.hpp"
#include "types.h"

// (0x7FD685E0 to 0x7FD688C0) Two things of cutscenes that only the scene moves: any model (OBJcutsceneGenericObj) and a mine
// (OBJcutsceneMine).

struct LevelObject;
struct QuadItem;

struct ObjCutsceneModel : WObject {
    QuadItem* mRays;                // +0xE0
};
CHECK_SIZEOF(ObjCutsceneModel, 0xE4);

WObject* ObjCutsceneGenericNew();
bool ObjCutsceneGenericInit(ObjCutsceneModel* object, const LevelObject* record);       // true; without a model yet
void ObjCutsceneGenericDestroy(ObjCutsceneModel* object);
ObjCutsceneModel* ObjCutsceneGenericDelete(ObjCutsceneModel* object, s16 how);
void ObjCutsceneGenericUpdate(ObjCutsceneModel* object);            // nothing
void ObjCutsceneGenericDraw(ObjCutsceneModel* object, s32 pass);
bool ObjCutsceneGenericSetModel(ObjCutsceneModel* object, const char* model);       // false if there is none
void ObjCutsceneGenericUpdateAsleep(ObjCutsceneModel* object);
bool ObjCutsceneGenericX44(ObjCutsceneModel* object);               // true
s32 ObjCutsceneGenericSceneCue(ObjCutsceneModel* object, u32 r4, u32 cue, u32 value, f32 time);     // 0

WObject* ObjCutsceneMineNew();
bool ObjCutsceneMineInit(ObjCutsceneModel* mine, const LevelObject* record);        // true
void ObjCutsceneMineDestroy(ObjCutsceneModel* mine);
ObjCutsceneModel* ObjCutsceneMineDelete(ObjCutsceneModel* mine, s16 how);
void ObjCutsceneMineUpdate(ObjCutsceneModel* mine);
void ObjCutsceneMineDraw(ObjCutsceneModel* mine, s32 pass);
s32 ObjCutsceneMineDamage(ObjCutsceneModel* mine, HitInfo* hit);    // -1
void ObjCutsceneMineUpdateAsleep(ObjCutsceneModel* mine);
bool ObjCutsceneMineX44(ObjCutsceneModel* mine);                    // true
s32 ObjCutsceneMineSceneCue(ObjCutsceneModel* mine, u32 r4, u32 cue, u32 value, f32 time);
