#include "Game/ObjSpaceSlug.hpp"

#include "Engine/ModelPackage.hpp"
#include "Engine/Placement.hpp"
#include "Game/Ai.hpp"
#include "Game/AiMover.hpp"
#include "Game/AiObjects.hpp"
#include "Game/NewObject.hpp"
#include "Game/ObjectRegistry.hpp"
#include "Game/RayTests.hpp"

extern const u32 lbl_7FDD24F0[];    // OBJspaceSlug

struct NewSlug : NewAi {
    TABLE(NewSlug)
    AiMove mMoving;

    NewSlug() { SET_TABLE(lbl_7FDD24F0); }
};
CHECK_SIZEOF(NewSlug, sizeof(AiMovingObject));

WObject* ObjSlugNew() { return reinterpret_cast<WObject*>(new NewSlug); }

void ObjSlugDestroy(AiMovingObject* slug) {
    RaysRemoveObject(slug->mRays);
    ModelStopAnim(slug->mModel, 0);
    ModelDelete(slug->mModel);
    AiObjectDestroy(slug);
    AiMoveDestroy(&slug->mMoving);
    DeleteObject(slug);
}

bool ObjSlugInit(AiMovingObject* slug, const LevelObject* record) {
    slug->mSide = 0;
    WObjectAddKind(slug, 9);
    WObjectAddKind(slug, 0);
    WObjectAddKind(slug, 8);
    WObjectAddKind(slug, 0x22);
    WObjectAddKind(slug, RangeKind(record->mFlags));
    PlacementReset(&slug->mPlace);
    slug->mModel = ModelNew(record->mModel, 0);
    AnimRange range;
    range.mAnim = 0;
    range.mStart = 0.0f;
    range.mEnd = 0.0f;
    ModelStartAnim(slug->mModel, &range, 0);
    AiObjectInit(slug, slug, record);
    AiMoveInit(&slug->mMoving, slug, record);
    ModelPoseFor(slug, slug->mModel);
    slug->mRays = RaysAddObject(slug);
    return true;
}

AiMovingObject* ObjSlugDelete(AiMovingObject* slug, s16 how) {
    if (slug) {
        SetTable(slug, 0x80, lbl_7FDD24F0);
        CloseAi(reinterpret_cast<ObjectFront*>(slug));
        if (how > 0) WObjectFree(slug);
    }
    return slug;
}

void ObjSlugUpdate(AiMovingObject* slug) {
    AiObjectUpdate(slug);
    AiMoveUpdate(&slug->mMoving, gObjectDelta);
    RaysMoveObject(slug, slug->mRays);
}

void ObjSlugUpdateAsleep(AiMovingObject* slug) {
    ModelPoseFor(slug, slug->mModel);
    RaysMoveObject(slug, slug->mRays);
}

s32 ObjSlugDamage(AiMovingObject*, HitInfo*) { return -1; }

void ObjSlugDraw(AiMovingObject* slug, s32 pass) {
    Mtx34 matrix;
    PlacementMatrix(&slug->mPlace, &matrix);
    switch (pass) {
    case 1: slug->xdc_ = ModelDraw(slug->mModel, 0, &matrix, 0, 0.0f); break;
    }
}
