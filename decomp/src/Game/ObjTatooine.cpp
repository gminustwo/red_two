#include "Game/ObjTatooine.hpp"

#include "Engine/Math.hpp"
#include "Engine/ModelPackage.hpp"
#include "Engine/Placement.hpp"
#include "Game/Ai.hpp"
#include "Game/AiMover.hpp"
#include "Game/AiObjects.hpp"
#include "Game/CameraView.hpp"
#include "Game/CraftParts.hpp"
#include "Game/Debris.hpp"
#include "Game/Effects.hpp"
#include "Game/Explosion.hpp"
#include "Game/Game.hpp"
#include "Game/HeightRay.hpp"
#include "Game/HitSparks.hpp"
#include "Game/Level.hpp"
#include "Game/NewObject.hpp"
#include "Game/ObjShips.hpp"
#include "Game/ObjectRegistry.hpp"
#include "Game/RayTests.hpp"
#include "Game/Scene.hpp"
#include "Game/Sounds.hpp"
#include "Game/Turret.hpp"
#include "System/Random.hpp"

extern const u32 lbl_7FDD0034[];    // OBJtatooineBuildings
extern const u32 lbl_7FDCFF68[];    // OBJtatooineMovingThing
extern const u32 lbl_7FDCFEF0[];    // OBJjabbasBarge
extern const u32 lbl_7FDCFE44[];    // OBJtatooineBantha
extern const u32 lbl_7FDCFD94[];    // OBJtatooineDewback
extern const u32 lbl_7FDCFCE4[];    // OBJtatooineSandcrawler
extern const u32 lbl_7FDCFBF8[];    // OBJtatooineR2D2
extern const u32 lbl_7FDCFB4C[];    // OBJtatooineC3PO

enum { kDrawMirrored = kDrawMode3 | kDrawLowDetail | kDrawNoShadow | 2 };     // a guess

// The compiler's form of destructors: how > 0 frees the memory as well.
static inline void CloseThing(ObjSimpleAi* object) {
    if (object) {
        SetTable(object, 0x80, lbl_7FDCFF68);
        CloseAi(reinterpret_cast<ObjectFront*>(object));
    }
}

ObjSimpleAi* TatooineBuildingsDelete(ObjSimpleAi* building, s16 how) {
    if (building) {
        SetTable(building, 0x80, lbl_7FDD0034);
        CloseSimpleAi(reinterpret_cast<ObjectFront*>(building));
        if (how > 0) WObjectFree(building);
    }
    return building;
}

// The ground bends down far away, and what stands on it goes with it.
void TatooineBuildingsDraw(ObjSimpleAi* building, s32 pass) {
    Mtx34 matrix;
    const f32 y = building->mPlace.mPos.y;
    building->mPlace.mPos.y += HeightSink(building->mPlace.mPos.x, building->mPlace.mPos.z);
    PlacementMatrix(&building->mPlace, &matrix);
    building->mPlace.mPos.y = y;
    switch (pass) {
    case 0: ModelShadow(building->mModel, &matrix, building->xdc_, 1.0f); break;
    case 3: ModelDraw(building->mModel, 0, &matrix, 0x98, 0.0f); break;
    case 1: building->xdc_ = ModelDraw(building->mModel, 0, &matrix, 0, 0.0f); break;
    case 5: ModelDraw(building->mModel, 0, &matrix, kDrawMirrored, 0.0f); break;
    }
}

bool TatooineBuildingsWreck(ObjSimpleAi* building, const HitInfo* hit) {
    reinterpret_cast<ObjSimpleAiFace*>(building)->DeathSound(hit);
    SetRecordFlag(building, 0x200000);
    ObjectBlowUp(building);
    return false;
}

void TatooineBuildingsDeathSound(ObjSimpleAi* building, const HitInfo*) { fn_7FD512F8(0x117, &building->mPlace, 0); }

void TatooineThingUpdate(TatooineThing* thing) {
    AiObjectUpdate(thing);
    AiMoveUpdate(&thing->mMoving, gObjectDelta);
    RaysMoveObject(thing, thing->mRays);
}

void TatooineThingDraw(TatooineThing* thing, s32 pass) {
    Mtx34 matrix;
    const f32 y = thing->mPlace.mPos.y;
    thing->mPlace.mPos.y += HeightSink(thing->mPlace.mPos.x, thing->mPlace.mPos.z);
    PlacementMatrix(&thing->mPlace, &matrix);
    thing->mPlace.mPos.y = y;
    switch (pass) {
    case 0: ModelShadow(thing->mModel, &matrix, thing->xdc_, 1.0f); break;
    case 1: thing->xdc_ = ModelDraw(thing->mModel, 0, &matrix, 0, 0.0f); break;
    case 5: ModelDraw(thing->mModel, 0, &matrix, kDrawMirrored, 0.0f); break;
    }
}

#define Face(thing) reinterpret_cast<TatooineThingFace*>(thing)

s32 TatooineThingDamage(TatooineThing* thing, HitInfo* hit) {
    s32 left;
    if (thing->mHealth > 0)
        left = ObjectDamage(thing, hit);
    else
        left = -1;
    Face(thing)->HitEffect(hit);
    Face(thing)->HitSound(hit);
    if (left == 0) {
        Face(thing)->DeathSound(hit);
        if (!Face(thing)->Wreck(hit)) {
            ObjectDelete(thing);
            return 0;
        }
    }
    return left;
}

bool TatooineThingWreck(TatooineThing* thing, const HitInfo*) {
    SetRecordFlag(thing, 0x200000);
    const f32 radius = thing->GetSphere()->mRadius;
    fn_7FC7C910(kNoObject, &thing->mPlace.mPos, 20, 40, true, false, 0.5f * radius, 1.5f * radius, 1.5f * radius, 4.0f * radius,
                0.8f);
    return false;
}

void TatooineThingHitEffect(TatooineThing* thing, const HitInfo* hit) {
    Placement place;
    Vec3 way;
    if (hit && hit->mWhere)     // the game asks twice
        if (hit->mWhere) {
            const Placement* shooter = ObjectPlace(hit->x00_);
            if (shooter)
                VecNeg(&way, &shooter->mAxis.z);
            else if (hit->mWhere)
                way = hit->mWhere->mNormal;
            else
                way = gGame.x1d4_.mAxis.y;
            PlacementAlong(&place, &way, &thing->mPlace);
            PlacementRotateAxis(&place, kAxisX, RandomFloatRange(-5.0f, 5.0f));
            PlacementRotateAxis(&place, kAxisZ, RandomFloatRange(-5.0f, 5.0f));
            place.mPos = hit->mWhere->mSpot;
            HitSparksStart(&place, kNoObject, 0.1f, 10.0f, 25.0f, 0.3f, 40.0f);
            ExplosionAdd(&hit->mWhere->mSpot, true, true, 1.0f, 0.0f, 8.0f);
            fn_7FD50AFC(hit);
            if (RandomUpTo(100) < 40) {
                VecSub(&way, &gObjectCamera->mPlace.mPos, &place.mPos);
                fn_7FC90D50(&way);
                PlacementAlong(&place, &way, &thing->mPlace);
                place.mPos = hit->mWhere->mSpot;
                DebrisThrow(&place, RandomRange(1, 2), 10000.0f, 0.5f, 1.0f, 20.0f, 100.0f, 50.0f, 1.0f, 0.5f);
            }
        }
}

void TatooineThingHitSound(TatooineThing*, const HitInfo* hit) { fn_7FD50AFC(hit); }

void TatooineThingDeathSound(TatooineThing*, const HitInfo*) {}

TatooineThing* TatooineThingDelete(TatooineThing* thing, s16 how) {
    if (thing) {
        SetTable(thing, 0x80, lbl_7FDCFF68);
        CloseAi(reinterpret_cast<ObjectFront*>(thing));
        if (how > 0) WObjectFree(thing);
    }
    return thing;
}

#define DELETE_THING(table)                                                                             \
    if (thing) {                                                                                        \
        SetTable(thing, 0x80, table);                                                                   \
        CloseThing(reinterpret_cast<ObjSimpleAi*>(reinterpret_cast<ObjectFront*>(thing)));              \
        if (how > 0) WObjectFree(thing);                                                                \
    }                                                                                                   \
    return thing

TatooineThing* TatooineBargeDelete(TatooineThing* thing, s16 how) { DELETE_THING(lbl_7FDCFEF0); }

void TatooineBargeDeathSound(TatooineThing* thing, const HitInfo*) { fn_7FD512F8(0x116, &thing->mPlace, 0); }

void TatooineBargeUpdate(TatooineLoudThing* thing) {
    TatooineThingUpdate(thing);
    fn_7FD4E088(&thing->mSound, &thing->mPlace, 0x7F);
}

TatooineThing* TatooineBanthaDelete(TatooineThing* thing, s16 how) { DELETE_THING(lbl_7FDCFE44); }

void TatooineBanthaUpdate(TatooineLoudThing* thing) {
    TatooineThingUpdate(thing);
    fn_7FD4E088(&thing->mSound, &thing->mPlace, 0x7F);
}

TatooineThing* TatooineDewbackDelete(TatooineThing* thing, s16 how) { DELETE_THING(lbl_7FDCFD94); }

TatooineThing* TatooineSandcrawlerDelete(TatooineThing* thing, s16 how) { DELETE_THING(lbl_7FDCFCE4); }

void TatooineSandcrawlerUpdate(TatooineSandcrawler* thing) {
    TatooineThingUpdate(thing);
    fn_7FD4F0B8(&thing->mEngine, &thing->mPlace, 0x7F);
}

void TatooineSandcrawlerDeathSound(TatooineThing* thing, const HitInfo*) { fn_7FD512F8(0x113, &thing->mPlace, 0); }

TatooineThing* TatooineR2D2Delete(TatooineThing* thing, s16 how) { DELETE_THING(lbl_7FDCFBF8); }

TatooineThing* TatooineC3PODelete(TatooineThing* thing, s16 how) { DELETE_THING(lbl_7FDCFB4C); }

// ---- What makes them and takes them away

struct NewBuildings : NewSimpleAi {
    TABLE(NewBuildings)

    NewBuildings() { SET_TABLE(lbl_7FDD0034); }
};
WObject* TatooineBuildingsNew() {
    NewBuildings* const building = new NewBuildings;
    return reinterpret_cast<WObject*>(building);
}

void TatooineBuildingsDestroy(ObjSimpleAi* building) {
    fn_7FD8B464(building);
    DeleteObject(building);
}

bool TatooineBuildingsInit(ObjSimpleAi* building, LevelObject* record) {
    if (!fn_7FD8B4C4(building, record, 3, true, nullptr)) return false;
    WObjectAddKind(building, 0x34);
    ModelSetShadow(building->mModel, 0, kShadowDetailed | kShadowShared);
    return true;
}

bool TatooineThingInit(TatooineThing* thing, LevelObject* record, s32 side) {
    if (side == 2) {
        AiObjectAddKinds(thing, record, 1, 0, 2, false);
        WObjectAddKind(thing, 0x29);
    } else if (side == 1) {
        AiObjectAddKinds(thing, record, 1, 1, 1, false);
    } else {
        AiObjectAddKinds(thing, record, 1, 4, 3, false);
    }
    WObjectAddKind(thing, 8);
    WObjectAddKind(thing, 9);
    WObjectAddKind(thing, 0x22);
    WObjectAddKind(thing, 0x34);
    WObjectAddKind(thing, RangeKind(record->mFlags));
    PlacementReset(&thing->mPlace);
    thing->mModel = ModelNew(record->mModel, 0);
    AiObjectInit(thing, thing, record);
    AiMoveInit(&thing->mMoving, thing, record);
    ModelPoseFor(thing, thing->mModel);
    ModelSetShadow(thing->mModel, 0, kShadowDetailed | kShadowShared);
    thing->mRays = RaysAddObject(thing);
    return true;
}

struct NewThing : NewAi {
    TABLE(NewThing)
    u8 x10c_[0x1C];

    NewThing() { SET_TABLE(lbl_7FDCFF68); }
};
CHECK_SIZEOF(NewThing, sizeof(TatooineThing));

struct NewBarge : NewThing {
    TABLE(NewBarge)
    NewLoopSound mSound;

    NewBarge() { SET_TABLE(lbl_7FDCFEF0); }
};
WObject* TatooineBargeNew() {
    NewBarge* const thing = new NewBarge;
    return reinterpret_cast<WObject*>(thing);
}

void TatooineBargeDestroy(TatooineLoudThing* thing) {
    fn_7FD4E02C(&thing->mSound);
    RaysRemoveObject(thing->mRays);
    AiMoveDestroy(&thing->mMoving);
    AiObjectDestroy(thing);
    ModelDelete(thing->mModel);
    DeleteObject(thing);
}

bool TatooineBargeInit(TatooineLoudThing* thing, LevelObject* record) {
    TatooineThingInit(thing, record, 2);
    fn_7FD4DFC8(&thing->mSound, 0x115, 0x7F, true, true);
    return true;
}

struct NewBantha : NewThing {
    TABLE(NewBantha)
    NewLoopSound mSound;

    NewBantha() { SET_TABLE(lbl_7FDCFE44); }
};
WObject* TatooineBanthaNew() {
    NewBantha* const thing = new NewBantha;
    return reinterpret_cast<WObject*>(thing);
}

void TatooineBanthaDestroy(TatooineLoudThing* thing) {
    fn_7FD4E02C(&thing->mSound);
    RaysRemoveObject(thing->mRays);
    AiMoveDestroy(&thing->mMoving);
    AiObjectDestroy(thing);
    ModelDelete(thing->mModel);
    DeleteObject(thing);
}

bool TatooineBanthaInit(TatooineLoudThing* thing, LevelObject* record) {
    TatooineThingInit(thing, record, 2);
    if ((Random() & 0xFFFF) < 16000) fn_7FD4DFC8(&thing->mSound, 0x114, 0x7F, true, true);
    return true;
}

struct NewDewback : NewThing {
    TABLE(NewDewback)

    NewDewback() { SET_TABLE(lbl_7FDCFD94); }
};
WObject* TatooineDewbackNew() {
    NewDewback* const thing = new NewDewback;
    return reinterpret_cast<WObject*>(thing);
}

void TatooineDewbackDestroy(TatooineThing* thing) {
    RaysRemoveObject(thing->mRays);
    AiMoveDestroy(&thing->mMoving);
    AiObjectDestroy(thing);
    ModelDelete(thing->mModel);
    DeleteObject(thing);
}

bool TatooineDewbackInit(TatooineThing* thing, LevelObject* record) {
    TatooineThingInit(thing, record, 2);
    return true;
}

struct NewSandcrawler : NewThing, ShipEngine {
    TABLE(NewSandcrawler)

    NewSandcrawler() { SET_TABLE(lbl_7FDCFCE4); }
};
WObject* TatooineSandcrawlerNew() {
    NewSandcrawler* const thing = new NewSandcrawler;
    return reinterpret_cast<WObject*>(thing);
}

void TatooineSandcrawlerDestroy(TatooineSandcrawler* thing) {
    RaysRemoveObject(thing->mRays);
    AiMoveDestroy(&thing->mMoving);
    AiObjectDestroy(thing);
    ModelDelete(thing->mModel);
    fn_7FD4F068(&thing->mEngine);
    DeleteObject(thing);
}

bool TatooineSandcrawlerInit(TatooineSandcrawler* thing, LevelObject* record) {
    TatooineThingInit(thing, record, 2);
    fn_7FD4EFD4(&thing->mEngine, 0x112, 0xFFFF, 0x7F, true, 0.0f, 0.0f);
    return true;
}

struct NewR2D2 : NewThing {
    TABLE(NewR2D2)

    NewR2D2() { SET_TABLE(lbl_7FDCFBF8); }
};
WObject* TatooineR2D2New() {
    NewR2D2* const thing = new NewR2D2;
    return reinterpret_cast<WObject*>(thing);
}

void TatooineR2D2Destroy(TatooineThing* thing) {
    RaysRemoveObject(thing->mRays);
    AiMoveDestroy(&thing->mMoving);
    AiObjectDestroy(thing);
    ModelDelete(thing->mModel);
    DeleteObject(thing);
}

bool TatooineR2D2Init(TatooineThing* thing, LevelObject* record) {
    TatooineThingInit(thing, record, 2);
    return true;
}

struct NewC3PO : NewThing {
    TABLE(NewC3PO)

    NewC3PO() { SET_TABLE(lbl_7FDCFB4C); }
};
WObject* TatooineC3PONew() {
    NewC3PO* const thing = new NewC3PO;
    return reinterpret_cast<WObject*>(thing);
}

void TatooineC3PODestroy(TatooineThing* thing) {
    RaysRemoveObject(thing->mRays);
    AiMoveDestroy(&thing->mMoving);
    AiObjectDestroy(thing);
    ModelDelete(thing->mModel);
    DeleteObject(thing);
}

bool TatooineC3POInit(TatooineThing* thing, LevelObject* record) {
    TatooineThingInit(thing, record, 2);
    return true;
}
