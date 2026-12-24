#include "Game/HangarDecoration.hpp"

#include "Engine/ModelPackage.hpp"
#include "Engine/Placement.hpp"
#include "Game/Hangar.hpp"
#include "Game/HangarCraft.hpp"
#include "Game/Level.hpp"
#include "Game/LevelKinds.hpp"
#include "Game/LevelPlace.hpp"
#include "Game/NewObject.hpp"
#include "Game/ObjectRegistry.hpp"
#include "Game/RayTests.hpp"

extern const u32 lbl_7FDE00C0[];    // OBJhangarDecoration

struct NewHangarDecoration : NewObject {
    TABLE(NewHangarDecoration)
    u8 xe0_[8];

    NewHangarDecoration() { SET_TABLE(lbl_7FDE00C0); }
};
CHECK_SIZEOF(NewHangarDecoration, sizeof(ObjHangarDecoration));

static inline void Drop(WObject* object) {
    WObject* const it = object;
    if (it) it->mTable->Delete(it, 1);
}

WObject* HangarDecorationNew() {
    NewHangarDecoration* const object = new NewHangarDecoration;
    return reinterpret_cast<WObject*>(object);
}

void HangarDecorationDestroy(ObjHangarDecoration* object) {
    RaysRemoveObject(object->mRays);
    ModelDelete(object->mModel);
    Drop(object);
}

// The compiler's form of the destructor: how > 0 frees the memory as well.
ObjHangarDecoration* HangarDecorationDelete(ObjHangarDecoration* object, s16 how) {
    if (object) {
        SetTable(object, 0x80, lbl_7FDE00C0);
        WObjectDelete(object, 0);
        if (how > 0) WObjectFree(object);
    }
    return object;
}

#define Conditions(object) reinterpret_cast<const LevelHangarDecoration*>((object)->mRecord)

static inline LevelObject* ObjectOfRef(u32 ref) {
    if ((ref & 0xFFFF) == 0 || (ref & 0xFFFF) == 0xFFFF || (ref >> 16 & 0xFF) != 0) return nullptr;
    return gLevel.mData->mObjects[(ref & 0xFFFF) - 1];
}

bool HangarDecorationFitsCraft(ObjHangarDecoration* object) {
    if (Conditions(object)->mWhenThere != LevelHangarDecoration::kAlways) {
        const LevelHangarCraft* craft;
        for (u32 ref = LevelNextOfKind(kObjHangarCraft, 0); ref != 0xFFFF; ref = LevelNextOfKind(kObjHangarCraft, ref)) {
            if ((craft = reinterpret_cast<const LevelHangarCraft*>(ObjectOfRef(ref))) != nullptr) {
                if (craft->mCraft == Conditions(object)->mThere && craft->mNumber == Conditions(object)->mThereNumber) {
                    LevelInstance* next;
                    const ObjectId id = LevelObjectFirst(reinterpret_cast<const LevelObject*>(craft), &next);
                    if (id != kNoObject) {
                        // The other condition's field: a slip of the game's
                        if (ObjectById(id)) return Conditions(object)->mWhenUsable == LevelHangarDecoration::kWith;
                        return Conditions(object)->mWhenThere == LevelHangarDecoration::kWithout;
                    }
                    return Conditions(object)->mWhenThere == LevelHangarDecoration::kWithout;
                }
            }
        }
        return false;
    }
    return true;
}

bool HangarDecorationFitsUsable(ObjHangarDecoration* object) {
    if (Conditions(object)->mWhenUsable != LevelHangarDecoration::kAlways) {
        const LevelHangarCraft* craft;
        for (u32 ref = LevelNextOfKind(kObjHangarCraft, 0); ref != 0xFFFF; ref = LevelNextOfKind(kObjHangarCraft, ref)) {
            if ((craft = reinterpret_cast<const LevelHangarCraft*>(ObjectOfRef(ref))) != nullptr) {
                if (craft->mCraft == Conditions(object)->mUsable && craft->mNumber == Conditions(object)->mUsableNumber) {
                    LevelInstance* next;
                    const ObjectId id = LevelObjectFirst(reinterpret_cast<const LevelObject*>(craft), &next);
                    if (id != kNoObject) {
                        const ObjHangarCraft* const there = static_cast<const ObjHangarCraft*>(ObjectById(id));
                        if (there) {
                            const bool usable = there->mUsable;
                            return usable == (Conditions(object)->mWhenUsable == LevelHangarDecoration::kWith);
                        }
                    }
                }
            }
        }
        return false;
    }
    return true;
}

bool HangarDecorationInit(ObjHangarDecoration* object, LevelObject* record) {
    object->mRecord = record;
    WObjectAddKind(object, 5);
    WObjectAddKind(object, 9);
    object->mModel = ModelNew(object->mRecord->mModel, 0);
    fn_7FC22824(&object->mPlace, object->mRecord);
    ModelPoseFor(object, object->mModel);
    object->mRays = RaysAddObject(object);
    return true;
}

static inline bool Fits(ObjHangarDecoration* object) {
    if (object->mFlags & kObjectNew) {
        if (!HangarDecorationFitsCraft(object)) return false;
        return HangarDecorationFitsUsable(object);
    }
    return true;
}

void HangarDecorationUpdate(ObjHangarDecoration* object) {
    if (!Fits(object)) ObjectDelete(object);
}

void HangarDecorationDraw(ObjHangarDecoration* object, s32 pass) {
    Mtx34 matrix;
    PlacementMatrix(&object->mPlace, &matrix);
    switch (pass) {
    case 1: object->xdc_ = ModelDraw(object->mModel, 0, &matrix, 0, 0.0f); break;
    }
}

bool HangarDecorationX44(ObjHangarDecoration*) { return true; }
