#include "Game/ObjCutsceneGeneric.hpp"

#include "Engine/ModelPackage.hpp"
#include "Engine/Placement.hpp"
#include "Game/AiObjects.hpp"
#include "Game/CraftParts.hpp"
#include "Game/LevelPlace.hpp"
#include "Game/NewObject.hpp"
#include "Game/ObjectRegistry.hpp"
#include "Game/RayTests.hpp"
#include "Game/Scene.hpp"

extern const u32 lbl_7FDE20CC[];    // OBJcutsceneGenericObj
extern const u32 lbl_7FDE2148[];    // OBJcutsceneMine

// The compiler's form of destructors: how > 0 frees the memory as well.
ObjCutsceneModel* ObjCutsceneGenericDelete(ObjCutsceneModel* object, s16 how) {
    if (object) {
        SetTable(object, 0x80, lbl_7FDE20CC);
        WObjectDelete(object, 0);
        if (how > 0) WObjectFree(object);
    }
    return object;
}

void ObjCutsceneGenericUpdate(ObjCutsceneModel*) {}

void ObjCutsceneGenericDraw(ObjCutsceneModel* object, s32 pass) {
    if (object->mModel) {
        Mtx34 matrix;
        PlacementMatrix(&object->mPlace, &matrix);
        switch (pass) {
        case 1: object->xdc_ = ModelDraw(object->mModel, 0, &matrix, 0, 0.0f); break;
        }
    }
}

bool ObjCutsceneGenericSetModel(ObjCutsceneModel* object, const char* model) {
    object->mModel = ModelNew(model, 0);
    if (object->mModel) {
        object->mRays = RaysAddObject(object);
        return true;
    }
    return false;
}

void ObjCutsceneGenericUpdateAsleep(ObjCutsceneModel* object) {
    if (object->mModel) {
        ModelPoseFor(object, object->mModel);
        RaysMoveObject(object, object->mRays);
    }
}

bool ObjCutsceneGenericX44(ObjCutsceneModel*) { return true; }

s32 ObjCutsceneGenericSceneCue(ObjCutsceneModel*, u32, u32, u32, f32) { return 0; }

ObjCutsceneModel* ObjCutsceneMineDelete(ObjCutsceneModel* mine, s16 how) {
    if (mine) {
        SetTable(mine, 0x80, lbl_7FDE2148);
        WObjectDelete(mine, 0);
        if (how > 0) WObjectFree(mine);
    }
    return mine;
}

void ObjCutsceneMineUpdate(ObjCutsceneModel* mine) { RaysMoveObject(mine, mine->mRays); }

void ObjCutsceneMineDraw(ObjCutsceneModel* mine, s32 pass) {
    Mtx34 matrix;
    PlacementMatrix(&mine->mPlace, &matrix);
    switch (pass) {
    case 1: mine->xdc_ = ModelDraw(mine->mModel, 0, &matrix, 0, 0.0f); break;
    }
}

s32 ObjCutsceneMineDamage(ObjCutsceneModel*, HitInfo*) { return -1; }

void ObjCutsceneMineUpdateAsleep(ObjCutsceneModel* mine) { mine->mTable->Update(mine); }

bool ObjCutsceneMineX44(ObjCutsceneModel*) { return true; }

s32 ObjCutsceneMineSceneCue(ObjCutsceneModel* mine, u32 r4, u32 cue, u32 value, f32 time) {
    return fn_7FD56A6C(mine, r4, cue, value, -1, time);
}

// ---- What makes them and takes them away

struct NewCutsceneGeneric : NewObject {
    TABLE(NewCutsceneGeneric)
    QuadItem* mRays;

    NewCutsceneGeneric() { SET_TABLE(lbl_7FDE20CC); }
};
CHECK_SIZEOF(NewCutsceneGeneric, sizeof(ObjCutsceneModel));

WObject* ObjCutsceneGenericNew() {
    NewCutsceneGeneric* const object = new NewCutsceneGeneric;
    return reinterpret_cast<WObject*>(object);
}

void ObjCutsceneGenericDestroy(ObjCutsceneModel* object) {
    if (object->mRays) RaysRemoveObject(object->mRays);
    if (object->mModel) ModelDelete(object->mModel);
    DeleteObject(object);
}

bool ObjCutsceneGenericInit(ObjCutsceneModel* object, const LevelObject*) {
    WObjectAddKind(object, 9);
    WObjectAddKind(object, 6);
    WObjectAddKind(object, 0x33);
    PlacementReset(&object->mPlace);
    object->mRays = nullptr;
    return true;
}

struct NewCutsceneMine : NewObject {
    TABLE(NewCutsceneMine)
    QuadItem* mRays;

    NewCutsceneMine() { SET_TABLE(lbl_7FDE2148); }
};
CHECK_SIZEOF(NewCutsceneMine, sizeof(ObjCutsceneModel));

WObject* ObjCutsceneMineNew() {
    NewCutsceneMine* const mine = new NewCutsceneMine;
    return reinterpret_cast<WObject*>(mine);
}

void ObjCutsceneMineDestroy(ObjCutsceneModel* mine) {
    RaysRemoveObject(mine->mRays);
    ModelDelete(mine->mModel);
    DeleteObject(mine);
}

bool ObjCutsceneMineInit(ObjCutsceneModel* mine, const LevelObject* record) {
    WObjectAddKind(mine, 0);
    WObjectAddKind(mine, 0x33);
    PlacementReset(&mine->mPlace);
    mine->mModel = ModelNew("gfxminemid", 0);
    fn_7FC22824(&mine->mPlace, record);
    ModelPoseFor(mine, mine->mModel);
    mine->mRays = RaysAddObject(mine);
    return true;
}
