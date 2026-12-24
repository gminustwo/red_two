#include "Game/ObjFurniture.hpp"

#include "Engine/Math.hpp"
#include "Engine/ModelPackage.hpp"
#include "Engine/Placement.hpp"
#include "Engine/Vec.hpp"
#include "Game/CraftParts.hpp"
#include "Game/NewObject.hpp"
#include "Game/ObjectRegistry.hpp"
#include "Game/Packages.hpp"

extern const u32 lbl_7FDE7674[];        // OBJFurniture

enum { kNumQuarters = 4, kMostFurniture = 8 };

// The middle of each quarter
static const Vec3 kFurnitureQuarters[kNumQuarters] = {
    {0.70717f, 0.0f, 0.70717f}, {0.70717f, 0.0f, -0.70717f}, {-0.70717f, 0.0f, -0.70717f}, {-0.70717f, 0.0f, 0.70717f}};

ObjectId gFurniture[kMostFurniture];
ModelAnim* gFurnitureAnim;
u8 gNumFurniture;
FurnitureTimer gFurnitureLight;

struct NewObjFurniture : NewObject {
    TABLE(NewObjFurniture)
    u8 xe0_[0x18];

    NewObjFurniture() { SET_TABLE(lbl_7FDE7674); }
};
CHECK_SIZEOF(NewObjFurniture, sizeof(ObjFurniture));

static inline void Drop(WObject* object) {
    WObject* const it = object;
    if (it) it->mTable->Delete(it, 1);
}

static inline ObjectId IdOf(const ObjFurniture* furniture) { return furniture->mId; }
static inline f32 StartOf(const ObjFurniture* furniture) { return furniture->mAnim.mStart; }
static inline void SetTime(ObjFurniture* furniture, f32 time) { furniture->mTime = time; }

static inline bool Init(ObjFurniture* furniture, s32 kind, const char* model) {
    WObjectAddKind(furniture, 4);
    furniture->mKind = kind;
    PlacementReset(&furniture->mPlace);
    if (furniture->mKind >= 0) PlacementSet(&furniture->mPlace, nullptr, 0.0f, furniture->mKind * 90, 0.0f);
    furniture->mModel = ModelNew(model, 0);
    ModelSetFlags(furniture->mModel, 4, 0);
    if (furniture->mKind >= 0) {
        ModelPrepareAnim(furniture->mModel, gFurnitureAnim, &furniture->mAnim);
        ModelAnimRange(furniture->mModel, furniture->mAnim.mAnim, &furniture->mAnim);
        ModelStartAnim(furniture->mModel, &furniture->mAnim, 0);
        SetTime(furniture, StartOf(furniture));
        furniture->mWait = 1.0f;
    }
    return true;
}

void FurnitureDestroy(ObjFurniture* furniture) {
    ModelDelete(furniture->mModel);
    Drop(furniture);
}

// The compiler's form of the destructor: how > 0 frees the memory as well.
ObjFurniture* FurnitureDelete(ObjFurniture* furniture, s16 how) {
    if (furniture) {
        SetTable(furniture, 0x80, lbl_7FDE7674);
        WObjectDelete(furniture, 0);
        if (how > 0) WObjectFree(furniture);
    }
    return furniture;
}

void FurnitureUpdate(ObjFurniture* furniture) {
    if (furniture->mKind >= 0) {
        ModelSetAnimTime(furniture->mModel, furniture->mTime, 0);
        ModelPose(furniture->mModel);
        if (furniture->mWait <= 0.0f) {
            furniture->mTime += 0.8f * (24.0f * gObjectDelta);
            if (furniture->mTime >= furniture->mAnim.mEnd) furniture->mTime = furniture->mAnim.mEnd;
        } else {
            furniture->mWait -= gObjectDelta;
        }
    }
}

static inline bool IsOff(const FurnitureTimer& t) { return t.mOn == false; }
static inline bool InView(ObjFurniture* furniture) {
    bool visible;
    switch (furniture->mKind) {
    case kFurnitureAlways: visible = true; break;
    case kFurnitureTableLit: visible = gFurnitureLight.mOn; break;
    case kFurnitureTableDark: visible = IsOff(gFurnitureLight); break;
    default:
        visible = true;
        if (fn_7FC90A9C(&gObjectCamera->mPlace.mPos) < 6.0f
            && VecDot(&gObjectCamera->mPlace.mPos, &gObjectCamera->mPlace.mAxis.z) < -0.996f) {
            Vec3 way;
            way.x = gObjectCamera->mPlace.mAxis.z.x;
            way.y = 0.0f;
            way.z = gObjectCamera->mPlace.mAxis.z.z;
            fn_7FC90D50(&way);
            if (VecDot(&way, &kFurnitureQuarters[furniture->mKind]) > 0.64279f) visible = false;
        }
        break;
    }
    return visible;
}

// A quarter that the camera looks away from is left out while the camera is near the middle.
void FurnitureDraw(ObjFurniture* furniture, s32 pass) {
    Mtx34 matrix;
    switch (pass) {
    case 1:
        if (InView(furniture)) {
            PlacementMatrix(&furniture->mPlace, &matrix);
            furniture->xdc_ = ModelDraw(furniture->mModel, 0, &matrix, 0, 0.0f);
        }
        break;
    }
}

void FurnitureLoad() { gFurnitureAnim = static_cast<ModelAnim*>(fn_7FD5A8A4("briefing_room/rbr_quat_an", nullptr)); }

static inline void Make(s32 kind, const char* model) {
    gObjectPriority = 15;
    ObjFurniture* const furniture = reinterpret_cast<ObjFurniture*>(new NewObjFurniture);
    Init(furniture, kind, model);
    gFurniture[gNumFurniture++] = IdOf(furniture);
}

void FurnitureMakeAll() {
    gNumFurniture = 0;
    for (s32 i = 0; i < kNumQuarters; i++) {
        gObjectPriority = 15;
        ObjFurniture* const furniture = reinterpret_cast<ObjFurniture*>(new NewObjFurniture);
        Init(furniture, i, "rbr_quat");
        gFurniture[gNumFurniture++] = IdOf(furniture);
    }
    Make(kFurnitureAlways, "rbr_center");
    Make(kFurnitureAlways, "rbr_table");
    Make(kFurnitureTableLit, "rbr_tablel");
    Make(kFurnitureTableDark, "rbr_tabled");
    FurnitureTimerStart(&gFurnitureLight);
}

void FurnitureDeleteAll() {
    for (u32 i = 0; i < gNumFurniture; i++) ObjectDeleteById(gFurniture[i]);
}

void FurnitureUpdateLight() { FurnitureTimerUpdate(&gFurnitureLight); }

void FurnitureTimerStart(FurnitureTimer* timer) {
    timer->mOn = true;
    timer->mTime = 2.5f;
}

void FurnitureTimerUpdate(FurnitureTimer* timer) {
    if (timer->mTime > 0.0f) {
        timer->mTime -= gObjectDelta;
        if (timer->mTime <= 0.0f) timer->mOn = false;
    }
}
