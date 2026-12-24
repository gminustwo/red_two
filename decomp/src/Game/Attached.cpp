#include "Game/Attached.hpp"

#include "Engine/Math.hpp"
#include "Engine/ModelPackage.hpp"
#include "Engine/Placement.hpp"
#include "Game/AiObjects.hpp"
#include "Game/Level.hpp"
#include "Game/LevelPlace.hpp"
#include "Game/NewObject.hpp"
#include "Game/ObjectRegistry.hpp"
#include "Game/RayTests.hpp"
#include "Game/Script.hpp"

extern const u32 lbl_7FDD5AB8[];    // OBJattached

Attached* AttachedDelete(Attached* object, s16 how) {
    if (object) {
        SetTable(object, 0x80, lbl_7FDD5AB8);
        WObjectDelete(object, 0);
        if (how > 0) WObjectFree(object);
    }
    return object;
}

void AttachedUpdate(Attached* object) {
    if (object->mParent == kNoObject) {
        fn_7FC96CFC(&object->mParent, 1, object->mNumber, 0);
    } else if (const WObject* const parent = ObjectById(object->mParent)) {
        Mtx34 matrix;
        PlacementMatrix(&parent->mPlace, &matrix);
        object->mPlace = object->mOffset;
        PlacementTransform(&object->mPlace, &matrix, false);
    }
    RaysMoveObject(object, object->mRays);
}

void AttachedDraw(Attached* object, s32 pass) {
    if (!object->mModel) return;
    Mtx34 matrix;
    PlacementMatrix(&object->mPlace, &matrix);
    switch (pass) {
    case 3: ModelDraw(object->mModel, 0, &matrix, 0x98, 0.0f); break;
    case 1: object->xdc_ = ModelDraw(object->mModel, 0, &matrix, 0, 0.0f); break;
    case 5: ModelDraw(object->mModel, 0, &matrix, 0x4C0002, 0.0f); break;
    case 0: ModelShadow(object->mModel, &matrix, object->xdc_, 1.0f); break;
    }
}

void AttachedUpdateAsleep(Attached* object) {
    if (!object->mModel) return;
    ModelPoseFor(object, object->mModel);
    RaysMoveObject(object, object->mRays);
}

// ---- What makes it and takes it away

struct NewAttached : NewObject {
    TABLE(NewAttached)
    u8 xe0_[0x50];

    NewAttached() { SET_TABLE(lbl_7FDD5AB8); }
};
CHECK_SIZEOF(NewAttached, sizeof(Attached));

WObject* AttachedNew() {
    return reinterpret_cast<WObject*>(new NewAttached);
}

static inline LevelObject* LevelObjectOf(u32 number) {
    if ((number & 0xFFFF) == 0 || (number & 0xFFFF) == 0xFFFF || (number >> 16 & 0xFF)) return nullptr;
    LevelObject* const object = gLevel.mData->mObjects[(number & 0xFFFF) - 1];
    return object->mClass == 0 ? object : nullptr;
}

bool AttachedInit(Attached* object, const LevelObject* record) {
    object->mParent = kNoObject;
    object->mNumber = *reinterpret_cast<const u32*>(record->x50_);
    object->mModel = ModelNew(record->mModel, 0);
    fn_7FC22824(&object->mOffset, record);
    Placement parent;
    Mtx34 matrix;
    const LevelObject* const on = LevelObjectOf(object->mNumber);
    fn_7FC22824(&parent, on);
    PlacementMatrix(&parent, &matrix);
    fn_7FC9025C(&matrix, &matrix);
    PlacementTransform(&object->mOffset, &matrix, false);
    object->mRays = RaysAddObject(object);
    WObjectAddKind(object, 0x34);
    WObjectAddKind(object, 0x24);
    WObjectAddKind(object, 0x33);
    WObjectAddKind(object, 0x35);
    ModelSetShadow(object->mModel, 0, kShadowDetailed | kShadowShared);
    return true;
}

void AttachedDestroy(Attached* object) {
    if (object->mModel) RaysRemoveObject(object->mRays);
    if (object->mModel) ModelDelete(object->mModel);
    DeleteObject(object);
}
