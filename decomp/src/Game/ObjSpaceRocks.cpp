#include "Game/ObjSpaceRocks.hpp"

#include "Engine/Math.hpp"
#include "Engine/ModelPackage.hpp"
#include "Engine/Placement.hpp"
#include "Game/Ai.hpp"
#include "Game/AiMover.hpp"
#include "Game/AiObjects.hpp"
#include "Game/CameraView.hpp"
#include "Game/CraftWeapons.hpp"
#include "Game/Effects.hpp"
#include "Game/HitSparks.hpp"
#include "Game/NewObject.hpp"
#include "Game/ObjectRegistry.hpp"
#include "Game/RayTests.hpp"
#include "Game/Sounds.hpp"
#include "System/Random.hpp"

extern const u32 lbl_7FDD23E8[];    // OBJspaceDebris
extern const u32 lbl_7FDD2450[];    // OBJasteroid

struct NewAsteroid : NewAi {
    TABLE(NewAsteroid)
    u8 x10c_[0x2C];

    NewAsteroid() { SET_TABLE(lbl_7FDD2450); }
};
CHECK_SIZEOF(NewAsteroid, sizeof(ObjAsteroid));
struct NewSpaceDebris : NewAsteroid {
    TABLE(NewSpaceDebris)

    NewSpaceDebris() { SET_TABLE(lbl_7FDD23E8); }
};

WObject* ObjAsteroidNew() { return reinterpret_cast<WObject*>(new NewAsteroid); }

void ObjAsteroidDestroy(ObjAsteroid* rock) {
    RaysRemoveObject(rock->mRays);
    if (rock->mModel) {
        ModelDelete(rock->mModel);
        rock->mModel = 0;
    }
    AiObjectDestroy(rock);
    AiMoveDestroy(&rock->mMoving);
    DeleteObject(rock);
}

bool ObjAsteroidInit(ObjAsteroid* rock, const LevelAsteroid* record) {
    rock->mSide = 0;
    WObjectAddKind(rock, 9);
    WObjectAddKind(rock, 0);
    WObjectAddKind(rock, 8);
    WObjectAddKind(rock, 0x22);
    WObjectAddKind(rock, RangeKind(record->mFlags));
    PlacementReset(&rock->mPlace);
    rock->mModel = ModelNew(record->mModel, 0);
    AiObjectInit(rock, rock, record);
    AiMoveInit(&rock->mMoving, rock, record);
    ModelPoseFor(rock, rock->mModel);
    rock->mAngleX = rock->mAngleZ = 0.0f;
    rock->mRateX = record->mRateX;
    rock->mRateZ = record->mRateZ;
    Vec3 to;
    Vec3 way;
    to.x = 0.0f;
    to.y = 0.0f;
    to.z = -5000.0f;
    VecSub(&way, &to, &rock->mPlace.mPos);
    const f32 length = fn_7FC90A9C(&way);
    rock->mPlace.x3c_ = record->mSpeed;
    VecScale(&rock->mPlace.x30_, &way, rock->mPlace.x3c_ / length);
    rock->mRays = RaysAddObject(rock);
    return true;
}

WObject* ObjSpaceDebrisNew() {
    NewSpaceDebris* const rock = new NewSpaceDebris;
    return reinterpret_cast<WObject*>(rock);
}

void ObjSpaceDebrisDestroy(ObjAsteroid* rock) {
    RaysRemoveObject(rock->mRays);
    if (rock->mModel) {
        ModelDelete(rock->mModel);
        rock->mModel = 0;
    }
    AiObjectDestroy(rock);
    AiMoveDestroy(&rock->mMoving);
    DeleteObject(rock);
}

bool ObjSpaceDebrisInit(ObjAsteroid* rock, const LevelSpaceDebris* record) {
    rock->mSide = 0;
    WObjectAddKind(rock, 9);
    WObjectAddKind(rock, 0);
    WObjectAddKind(rock, 8);
    WObjectAddKind(rock, 0x22);
    WObjectAddKind(rock, RangeKind(record->mFlags));
    PlacementReset(&rock->mPlace);
    rock->mModel = ModelNew(record->mModel, 0);
    AiObjectInit(rock, rock, record);
    AiMoveInit(&rock->mMoving, rock, record);
    ModelPoseFor(rock, rock->mModel);
    rock->mAngleX = rock->mAngleZ = 0.0f;
    rock->mRateX = record->mRateX;
    rock->mRateZ = record->mRateZ;
    Vec3 to;
    Vec3 way;
    to.x = 0.0f;
    to.y = 0.0f;
    to.z = -5000.0f;
    VecSub(&way, &to, &rock->mPlace.mPos);
    const f32 length = fn_7FC90A9C(&way);
    rock->mPlace.x3c_ = record->mSpeed;
    VecScale(&rock->mPlace.x30_, &way, rock->mPlace.x3c_ / length);
    rock->mRays = RaysAddObject(rock);
    return true;
}

static inline void CloseAsteroid(ObjectFront* object) {
    if (object) {
        SetTable(object, 0x80, lbl_7FDD2450);
        CloseAi(object);
    }
}

ObjAsteroid* ObjAsteroidDelete(ObjAsteroid* rock, s16 how) {
    if (rock) {
        SetTable(rock, 0x80, lbl_7FDD2450);
        CloseAi(reinterpret_cast<ObjectFront*>(rock));
        if (how > 0) WObjectFree(rock);
    }
    return rock;
}

void ObjAsteroidUpdate(ObjAsteroid* rock) {
    AiObjectUpdate(rock);
    AiMoveUpdate(&rock->mMoving, gObjectDelta);
    rock->mAngleX = fn_7FC8E90C(rock->mAngleX + gObjectDelta * rock->mRateX, 360.0f);
    rock->mAngleZ = fn_7FC8E90C(rock->mAngleZ + gObjectDelta * rock->mRateZ, 360.0f);
    PlacementSet(&rock->mPlace, nullptr, rock->mAngleX, 0.0f, rock->mAngleZ);
    rock->mTable->Move(rock);
    RaysMoveObject(rock, rock->mRays);
}

void ObjAsteroidUpdateAsleep(ObjAsteroid* rock) { RaysMoveObject(rock, rock->mRays); }

s32 ObjAsteroidDamage(ObjAsteroid* rock, HitInfo* hit) {
    const s32 left = rock->mHealth > 0 ? ObjectDamage(rock, hit) : 0;
    Placement place;
    Vec3 way;
    const Placement* shooter = ObjectPlace(hit->x00_);
    if (shooter)
        VecNeg(&way, &shooter->mAxis.z);
    else if (hit->mWhere)
        way = hit->mWhere->mNormal;
    else
        VecNeg(&way, &rock->mPlace.mAxis.z);
    PlacementAlong(&place, &way, &rock->mPlace);
    PlacementRotateAxis(&place, kAxisX, RandomFloatRange(-5.0f, 5.0f));
    PlacementRotateAxis(&place, kAxisZ, RandomFloatRange(-5.0f, 5.0f));
    if (hit->mWhere) place.mPos = hit->mWhere->mSpot;
    HitSparksStart(&place, rock->mId, 0.1f, 10.0f, 25.0f, 0.3f, 40.0f);
    fn_7FD50AFC(hit);
    return left;
}

void ObjAsteroidDraw(ObjAsteroid* rock, s32 pass) {
    Mtx34 matrix;
    PlacementMatrix(&rock->mPlace, &matrix);
    switch (pass) {
    case 1: rock->xdc_ = ModelDraw(rock->mModel, 0, &matrix, 0, 0.0f); break;
    }
}

ObjAsteroid* ObjSpaceDebrisDelete(ObjAsteroid* rock, s16 how) {
    if (rock) {
        SetTable(rock, 0x80, lbl_7FDD23E8);
        CloseAsteroid(reinterpret_cast<ObjectFront*>(rock));
        if (how > 0) WObjectFree(rock);
    }
    return rock;
}
