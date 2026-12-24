#pragma once

#include "Engine/ModelPackage.hpp"
#include "Game/CraftParts.hpp"
#include "Game/Sounds.hpp"
#include "Game/TowCable.hpp"
#include "Game/WObject.hpp"
#include "types.h"

// (0x7FD67C88 to 0x7FD685E0) A ship of a cutscene, OBJcutsceneCraft: the scene moves it, and fires its guns. The model with a
// cockpit that is drawn may be another one than the one that moves.

struct QuadItem;
struct SceneActorData;

struct ObjCutsceneCraft : WObject {
    enum { kNumPilots = 2 };

    EngineSound mEngine;            // +0x0E0
    ModelHandle mSceneModel;        // +0x1B4: the one that moves it
    ModelHandle mDetailed;          // +0x1B8: 0 for none
    ModelHandle mPilots[kNumPilots];    // +0x1BC
    s16 mPilotBones[kNumPilots];    // +0x1C4: of the detailed model
    const SceneActorData* mActor;   // +0x1C8
    bool mCalamari;                 // +0x1CC: with another pilot's seat
    u8 x1cd_[3];
    ModelAnim* mPlainAnim;          // +0x1D0: the plain model's
    ModelAnim* mAnim;               // +0x1D4: the detailed model's, or null
    QuadItem* mRays;                // +0x1D8
    ObjectId mCable;                // +0x1DC: a MiniTowCable
    s32 mShip;                      // +0x1E0: numbered like the ships of fn_7FD61330
    CraftGlow* mGlows[2];           // +0x1E4: may be null, like the flames
    CraftFlames* mFlames[2];        // +0x1EC
    bool x1f4_;                     // true
    bool x1f5_;                     // false; nothing here reads the two
    u8 x1f6_[2];
};
CHECK_OFFSETOF(ObjCutsceneCraft, mDetailed, 0x1B8);
CHECK_OFFSETOF(ObjCutsceneCraft, mCalamari, 0x1CC);
CHECK_OFFSETOF(ObjCutsceneCraft, mRays, 0x1D8);
CHECK_SIZEOF(ObjCutsceneCraft, 0x1F8);

ObjCutsceneCraft* ObjCutsceneCraftNew();
// sceneModel moves it, by the bone of the actor; ship: a SceneShip. true
bool ObjCutsceneCraftInit(ObjCutsceneCraft* craft, const SceneActorData* actor, ModelHandle sceneModel, s32 ship, const Mtx34* place);
void ObjCutsceneCraftDestroy(ObjCutsceneCraft* craft);
ObjCutsceneCraft* ObjCutsceneCraftDelete(ObjCutsceneCraft* craft, s16 how);
bool ObjCutsceneCraftFire(ObjCutsceneCraft* craft, s32 gun);        // false: a ship without guns here
void ObjCutsceneCraftUpdate(ObjCutsceneCraft* craft);               // nothing
void ObjCutsceneCraftUpdateAsleep(ObjCutsceneCraft* craft);
void ObjCutsceneCraftDraw(ObjCutsceneCraft* craft, s32 pass);
void ObjCutsceneCraftDrawPilots(ObjCutsceneCraft* craft, s32 pass);
s32 ObjCutsceneCraftDamage(ObjCutsceneCraft* craft, HitInfo* hit);  // -1
bool ObjCutsceneCraftX44(ObjCutsceneCraft* craft);                  // true
s32 ObjCutsceneCraftSceneCue(ObjCutsceneCraft* craft, u32 r4, u32 cue, u32 value, f32 time);
bool ObjCutsceneCraftSetDetailed(ObjCutsceneCraft* craft, s32 r4, const char* model);
void ObjCutsceneCraftPoseDetailed(ObjCutsceneCraft* craft);         // moves its parts like the plain model's
void ObjCutsceneCraftCallback(ObjCutsceneCraft* craft, ModelDrawPart* part);
void ObjCutsceneCraftDrawPart(ObjCutsceneCraft* craft, ModelDrawPart* part);
