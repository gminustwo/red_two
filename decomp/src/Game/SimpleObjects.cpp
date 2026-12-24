#include "Game/SimpleObjects.hpp"

#include "Engine/Math.hpp"
#include "Engine/ModelPackage.hpp"
#include "Engine/Placement.hpp"
#include "Engine/Renderer.hpp"
#include "Game/Ai.hpp"
#include "Game/AiObjects.hpp"
#include "Game/CameraView.hpp"
#include "Game/CraftParts.hpp"
#include "Game/CraftWeapons.hpp"
#include "Game/Debris.hpp"
#include "Game/Effects.hpp"
#include "Game/Explosion.hpp"
#include "Game/Game.hpp"
#include "Game/HitSparks.hpp"
#include "Game/Level.hpp"
#include "Game/LevelPlace.hpp"
#include "Game/NewObject.hpp"
#include "Game/ObjectRegistry.hpp"
#include "Game/RayTests.hpp"
#include "Game/Rocket.hpp"
#include "Game/Scene.hpp"
#include "Game/Sounds.hpp"
#include "Game/TargetingScreen.hpp"
#include "System/Random.hpp"
#include "System/Runtime.hpp"
#include "System/Str.hpp"

extern const u32 lbl_7FDCD8B4[];    // OBJdsExhaust
extern const u32 lbl_7FDCD96C[];    // OBJdsDeflectorTower
extern const u32 lbl_7FDCDA0C[];    // OBJdsObstacle
extern const TypeInfo lbl_80094118; // WObject
extern const TypeInfo lbl_80094128; // WPNProtonTorpedo

enum { kDrawMirrored = kDrawMode3 | kDrawLowDetail | kDrawNoShadow | 2 };     // a guess

#define SimpleFace(object) reinterpret_cast<ObjSimpleFace*>(object)

void ObjSimpleUpdate(ObjSimple*) {}

void ObjSimpleDraw(ObjSimple* object, s32 pass) {
    switch (pass) {
    case 0: ModelShadow(object->mModel, &object->mMatrix, object->xdc_, 1.0f); break;
    case 3: ModelDraw(object->mModel, 0, &object->mMatrix, 0x98, 0.0f); break;
    case 1: object->xdc_ = ModelDraw(object->mModel, 0, &object->mMatrix, 0, 0.0f); break;
    case 5: ModelDraw(object->mModel, 0, &object->mMatrix, kDrawMirrored, 0.0f); break;
    }
}

void ObjSimplePlace(ObjSimple* object) {
    PlacementMatrix(&object->mPlace, &object->mMatrix);
    object->mTable->Update(object);
    RaysMoveObject(object, object->mRays);
}

bool ObjSimpleX44(ObjSimple*) { return true; }

s32 ObjSimpleSceneCue(ObjSimple* object, u32 r4, u32 cue, u32 value, f32 time) {
    return fn_7FD56A6C(object, r4, cue, value, -1, time);
}

s32 ObjSimpleDamage(ObjSimple* object, const HitInfo* hit) {
    SimpleFace(object)->HitSound(hit);
    SimpleFace(object)->HitEffect(hit);
    return -1;
}

void ObjSimpleHitSound(ObjSimple*, const HitInfo* hit) { fn_7FD50AFC(hit); }

void ObjSimpleHitEffect(ObjSimple* object, const HitInfo* hit) {
    Placement place;
    Vec3 way;
    HIT_WAY(way, hit);
    PlacementAlong(&place, &way, &object->mPlace);
    PlacementRotateAxis(&place, kAxisX, RandomFloatRange(-5.0f, 5.0f));
    PlacementRotateAxis(&place, kAxisZ, RandomFloatRange(-5.0f, 5.0f));
    HIT_POS(at, object, hit);
    place.mPos = at;
    HitSparksStart(&place, kNoObject, 0.1f, 10.0f, 25.0f, 0.3f, 40.0f);
    ExplosionAdd(&place.mPos, false, true, 1.0f, 0.0f, 8.0f);
    if (RandomUpTo(100) < 40) {
        VecSub(&way, &gObjectCamera->mPlace.mPos, &place.mPos);
        fn_7FC90D50(&way);
        PlacementAlong(&place, &way, &object->mPlace);
        HIT_POS(from, object, hit);
        place.mPos = from;
        DebrisThrow(&place, RandomRange(1, 2), 10000.0f, 0.5f, 1.0f, 20.0f, 100.0f, 50.0f, 1.0f, 0.5f);
    }
}

void ObjSimpleAiUpdate(ObjSimpleAi* object) { AiObjectUpdate(object); }

void ObjSimpleAiPlace(ObjSimpleAi* object) {
    PlacementMatrix(&object->mPlace, &object->mMatrix);
    object->mTable->Update(object);
    RaysMoveObject(object, object->mRays);
}

bool ObjSimpleAiX44(ObjSimpleAi*) { return true; }

s32 ObjSimpleAiSceneCue(ObjSimpleAi* object, u32 r4, u32 cue, u32 value, f32 time) {
    return fn_7FD56A6C(object, r4, cue, value, -1, time);
}

void ObjSimpleAiDraw(ObjSimpleAi* object, s32 pass) {
    switch (pass) {
    case 0:
        ModelShadow(object->mModel, &object->mMatrix, object->xdc_, 1.0f);
        ModelReflect(object->mModel, &object->mMatrix);
        break;
    case 3: ModelDraw(object->mModel, 0, &object->mMatrix, 0x98, 0.0f); break;
    case 1: object->xdc_ = ModelDraw(object->mModel, 0, &object->mMatrix, 0, 0.0f); break;
    case 5: ModelDraw(object->mModel, 0, &object->mMatrix, kDrawMirrored, 0.0f); break;
    }
}

s32 ObjSimpleAiDamage(ObjSimpleAi* object, HitInfo* hit) {
    s32 left;
    if (object->mHealth > 0)
        left = ObjectDamage(object, hit);
    else
        left = -1;
    AiFace(object)->HitEffect(hit);
    if (left == 0) {
        AiFace(object)->DeathSound(hit);
        if (!AiFace(object)->Wreck(hit)) {
            SetRecordFlag(object, 0x200000);
            ObjectDelete(object);
            return 0;
        }
    } else {
        AiFace(object)->HitSound(hit);
    }
    return left;
}

bool ObjSimpleAiRuin(ObjSimpleAi* object, const char* model) {
    char name[80];
    object->mWrecked = 1;
    MarkWrecked(&const_cast<LevelObject*>(object->mRecord)->mFlags);
    if (!model) {
        if (RandomUpTo(100) > 50) {
            StrCopy(name, object->mRecord->mModel);
            StrAppend(name, "dest02");
            if (PackageExists(name)) model = name;
        }
        if (!model) {
            StrCopy(name, object->mRecord->mModel);
            StrAppend(name, "dest");
            model = name;
        }
    }
    if (!PackageExists(model)) return false;
    if (object->mModel) ModelDelete(object->mModel);
    object->mModel = ModelNew(model, 0);
    ModelPoseFor(object, object->mModel);
    ModelSetShadow(object->mModel, 0, kShadowDetailed | kShadowShared);
    AiObjectRemoveKinds(object);
    return true;
}

bool ObjSimpleAiWreck(ObjSimpleAi* object, const HitInfo* hit) {
    AiFace(object)->DeathEffect(hit);
    SetRecordFlag(object, 0x200000);
    return false;
}

void ObjSimpleAiHitSound(ObjSimpleAi*, const HitInfo* hit) { fn_7FD50AFC(hit); }

void ObjSimpleAiDeathSound(ObjSimpleAi* object, const HitInfo*) { fn_7FD50CF8(&object->mPlace, 0x92, 0xFFFF); }

void ObjSimpleAiHitEffect(ObjSimpleAi* object, const HitInfo* hit) {
    Placement place;
    Vec3 way;
    HIT_WAY(way, hit);
    PlacementAlong(&place, &way, &object->mPlace);
    PlacementRotateAxis(&place, kAxisX, RandomFloatRange(-5.0f, 5.0f));
    PlacementRotateAxis(&place, kAxisZ, RandomFloatRange(-5.0f, 5.0f));
    HIT_POS(at, object, hit);
    place.mPos = at;
    HitSparksStart(&place, kNoObject, 0.1f, 2.0f, 25.0f, 0.2f, 40.0f);
    HitSparksStart(&place, kNoObject, 0.1f, 10.0f, 25.0f, 0.3f, 40.0f);
    ExplosionAdd(&place.mPos, false, true, 1.0f, 0.0f, 8.0f);
    if (RandomUpTo(100) < 40) {
        VecSub(&way, &gObjectCamera->mPlace.mPos, &place.mPos);
        fn_7FC90D50(&way);
        PlacementAlong(&place, &way, &object->mPlace);
        HIT_POS(from, object, hit);
        place.mPos = from;
        DebrisThrow(&place, RandomRange(1, 2), 10000.0f, 0.5f, 1.0f, 20.0f, 100.0f, 50.0f, 1.0f, 0.5f);
    }
}

void ObjSimpleAiDeathEffect(ObjSimpleAi* object, const HitInfo* hit) {
    Placement place;
    Vec3 way;
    ObjectSphere sphere;
    object->mTable->FindSphere(object, &sphere);
    fn_7FC7C718(GetId(object), &object->mPlace.mPos, true, true, 2.0f * sphere.mRadius, 0.1f * sphere.mRadius,
                2.0f + RandomFloatUpTo(0.5f));
    fn_7FC7C910(object->mId, &object->mPlace.mPos, 5, 10, true, true, 0.5f * sphere.mRadius, sphere.mRadius,
                1.5f * sphere.mRadius, 0.4f * sphere.mRadius, 1.5f);
    const Vec3* const at = HitSpot(hit->mWhere, object);
    VecSub(&way, &gObjectCamera->mPlace.mPos, at);
    fn_7FC90D50(&way);
    PlacementAlong(&place, &way, &object->mPlace);
    DebrisThrow(&place, RandomRange(20, 30), 10000.0f, 1.0f, 2.0f, 20.0f, 100.0f, 50.0f, 1.0f, 0.5f);
}

// The compiler's form of destructors: how > 0 frees the memory as well.
ObjSimple* ObjSimpleDelete(ObjSimple* object, s16 how) {
    if (object) {
        SetTable(object, 0x80, lbl_7FDCDAE4);
        WObjectDelete(object, 0);
        if (how > 0) WObjectFree(object);
    }
    return object;
}

ObjSimple* ObjObstacleDelete(ObjSimple* object, s16 how) {
    if (object) {
        SetTable(object, 0x80, lbl_7FDCDA0C);
        CloseSimple(reinterpret_cast<ObjectFront*>(object));
        if (how > 0) WObjectFree(object);
    }
    return object;
}

ObjSimpleAi* ObjSimpleAiDelete(ObjSimpleAi* object, s16 how) {
    if (object) {
        SetTable(object, 0x80, lbl_7FDCDA68);
        CloseAi(reinterpret_cast<ObjectFront*>(object));
        if (how > 0) WObjectFree(object);
    }
    return object;
}

ObjSimpleAi* ObjTowerDelete(ObjSimpleAi* tower, s16 how) {
    if (tower) {
        SetTable(tower, 0x80, lbl_7FDCD96C);
        CloseSimpleAi(reinterpret_cast<ObjectFront*>(tower));
        if (how > 0) WObjectFree(tower);
    }
    return tower;
}

void ObjTowerDraw(ObjSimpleAi* tower, s32 pass) {
    switch (pass) {
    case 0: ModelShadow(tower->mModel, &tower->mMatrix, tower->xdc_, 0.75f); break;
    default: ObjSimpleAiDraw(tower, pass); break;
    }
}

bool ObjTowerWreck(ObjSimpleAi* tower, const HitInfo* hit) {
    AiFace(tower)->DeathSound(hit);
    AiFace(tower)->DeathEffect(hit);
    if (!ObjSimpleAiRuin(tower, nullptr)) return false;
    WObjectRemoveKind(tower, 0x29);
    FireParams fire;
    FireParamsReset(&fire);
    fire.mSpeed = 120.0f;
    fire.mRate = 2.0f;
    fire.mRingFrom = 5.0f;
    fire.mRingTo = 20.0f;
    fire.mLife = 2.0f;
    fire.mSize = 80.0f;
    fire.mSpread = 10.0f;
    Placement place = tower->mPlace;
    VecAddScaled(&place.mPos, &tower->mPlace.mPos, &tower->mPlace.mAxis.y, 60.0f);
    FireStop(FireStart(&fire, &place, kNoObject, -1, false), 1.0f);
    const s32 count = RandomUpTo(20) * 20 + 240;
    ShrapnelThrow(&place, count, 0.0f, 30.0f, 50.0f, 5000.0f, 5.0f, 18.0f, 120.0f, 150.0f, 200.0f, 1.5f,
                  0.5f);
    Color color;
    color.r = 255;
    color.g = 255;
    color.b = 180;
    EffectsAddLight(lbl_8009611C, 0, &color, &place.mPos, 250.0f, 1.0f, 0.3f);
    color.r = 255;
    color.g = 140;
    color.b = 0;
    VecAddScaled(&place.mPos, &place.mPos, &place.mAxis.y, 120.0f);
    EffectsAddLight(lbl_8009611C, 0, &color, &place.mPos, 500.0f, 1.0f, 0.3f);
    return true;
}

void ObjTowerDeathSound(ObjSimpleAi* tower, const HitInfo*) { fn_7FD50CF8(&tower->mPlace, 0x134, 0x135); }

ObjExhaust* ObjExhaustDelete(ObjExhaust* exhaust, s16 how) {
    if (exhaust) {
        SetTable(exhaust, 0x80, lbl_7FDCD8B4);
        CloseSimple(reinterpret_cast<ObjectFront*>(exhaust));
        if (how > 0) WObjectFree(exhaust);
    }
    return exhaust;
}

bool ObjExhaustGetPoint(ObjExhaust* exhaust, s32, Vec3* out) {
    VecAddScaled(out, &exhaust->mPlace.mPos, &exhaust->mPlace.mAxis.y, 10.0f);
    return true;
}

// The record of the exhaust port in the level.
struct LevelExhaust : LevelObject {
    u8 x80_[4];
    StateRef mHitFlag;              // +0x84: set once a torpedo went in
};
CHECK_OFFSETOF(LevelExhaust, mHitFlag, 0x84);

static inline s32 FlagNumber(StateRef ref) {
    if ((ref & 0xFFFF) == 0 || (ref & 0xFFFF) == 0xFFFF) return 0;
    if ((ref >> 16 & 0xFF) == 3) return ref & 0xFFFF;
    if ((ref >> 16 & 0xFF) == 1) return (ref & 0xFFFF) + 0x80;
    return 0;
}

void ObjExhaustUpdate(ObjExhaust* exhaust) {
    ObjectId near[ObjExhaust::kMost];
    const s32 kinds[] = {0x15, kNumObjectKinds};
    Vec3 way;
    int i;
    for (i = 0; i < ObjExhaust::kMost; i++) {
        if (exhaust->mCaught[i] == kNoObject) continue;
        WObject* const torpedo = ObjectById(exhaust->mCaught[i]);
        if (!torpedo) {
            ObjExhaustForget(exhaust, exhaust->mCaught[i]);
            continue;
        }
        if ((exhaust->mTurned[i] += 20.0f * gObjectDelta) > 1.0f) exhaust->mTurned[i] = 1.0f;
        VecSub(&way, &exhaust->mPlace.mPos, &torpedo->mPlace.mPos);
        way.y = 0.0f;
        const f32 distance = fn_7FC90D50(&way);
        torpedo->mPlace.mAxis.z.x = 0.5f * (torpedo->mPlace.mAxis.z.x * (1.0f - exhaust->mTurned[i]) + way.x * exhaust->mTurned[i]);
        torpedo->mPlace.mAxis.z.y = 0.5f * (torpedo->mPlace.mAxis.z.y * (1.0f - exhaust->mTurned[i]) + way.y * exhaust->mTurned[i]);
        torpedo->mPlace.mAxis.z.z = 0.5f * (torpedo->mPlace.mAxis.z.z * (1.0f - exhaust->mTurned[i]) + way.z * exhaust->mTurned[i]);
        if (distance < 7.0f) {              // over it: down
            const f32 level = distance / 10.0f;
            torpedo->mPlace.mAxis.z.x *= level;
            torpedo->mPlace.mAxis.z.z *= level;
            torpedo->mPlace.mAxis.z.y = -1.0f * (1.0f - level);
        }
        PlacementSquare(&torpedo->mPlace);
        if (exhaust->mPlace.mPos.y - torpedo->mPlace.mPos.y > 100.0f) {
            const s32 flag = FlagNumber(static_cast<LevelExhaust*>(exhaust->mRecord)->mHitFlag);
            if (flag > 0) lbl_7FDE8294[flag >> 5 & 3] |= 1 << (flag & 31);
            ObjExhaustHit(exhaust);
            ObjectDeleteById(exhaust->mCaught[i]);
            ObjExhaustForget(exhaust, exhaust->mCaught[i]);
            ObjExhaustRemoveNear(exhaust, exhaust->mCaught[i]);
        } else {
            VecScale(&torpedo->mPlace.x30_, &torpedo->mPlace.mAxis.z, torpedo->mPlace.x3c_);
            VecAddScaled(&torpedo->mPlace.mPos, &torpedo->mPlace.mPos, &torpedo->mPlace.x30_, gObjectDelta);
        }
    }
    for (i = 0; i < ObjExhaust::kMost; i++) {
        if (exhaust->mNear[i] == kNoObject) continue;
        const WObject* const torpedo = ObjectById(exhaust->mNear[i]);
        if (!torpedo) {
            ObjExhaustRemoveNear(exhaust, exhaust->mNear[i]);
            ObjExhaustMissed(exhaust, &exhaust->mLast[i]);
        } else {
            exhaust->mLast[i] = torpedo->mPlace.mPos;
        }
    }
    const s32 count = ObjectsByDistance(near, ObjExhaust::kMost, &exhaust->mPlace, kinds);
    if (count <= 0) return;
    for (i = 0; i < count; i++) {
        WObject* const object = ObjectById(near[i]);
        if (!object) continue;
        Rocket* const torpedo = static_cast<Rocket*>(fn_8004DDF8(object, 0x80, &lbl_80094128, &lbl_80094118, 0));
        if (!torpedo) continue;
        VecSub(&way, &exhaust->mPlace.mPos, &torpedo->mPlace.mPos);
        const f32 distance = fn_7FC90D50(&way);
        if (distance > exhaust->mNearRange) {
            ObjExhaustRemoveNear(exhaust, near[i]);
        } else {
            ObjExhaustAddNear(exhaust, near[i]);
            const f32 range = fn_7FCD84A4(true) ? exhaust->mCatchRangeAided : exhaust->mCatchRange;
            if (distance > range) continue;
            if (!ObjExhaustCatch(exhaust, near[i])) RocketSetHeld(torpedo, true);
        }
    }
}

bool ObjExhaustAddNear(ObjExhaust* exhaust, ObjectId torpedo) {
    int free = -1;
    for (int i = 0; i < ObjExhaust::kMost; i++) {
        if (exhaust->mNear[i] == torpedo) return true;
        if (free < 0 && exhaust->mNear[i] == kNoObject) free = i;
    }
    if (free >= 0) exhaust->mNear[free] = torpedo;
    return false;
}

bool ObjExhaustRemoveNear(ObjExhaust* exhaust, ObjectId torpedo) {
    for (int i = 0; i < ObjExhaust::kMost; i++) {
        if (exhaust->mNear[i] == torpedo) {
            exhaust->mNear[i] = kNoObject;
            return true;
        }
    }
    return false;
}

bool ObjExhaustCatch(ObjExhaust* exhaust, ObjectId torpedo) {
    int free = -1;
    for (int i = 0; i < ObjExhaust::kMost; i++) {
        if (exhaust->mCaught[i] == torpedo) return true;
        if (free < 0 && exhaust->mCaught[i] == kNoObject) free = i;
    }
    if (free >= 0) {
        exhaust->mCaught[free] = torpedo;
        exhaust->mTurned[free] = 0.0f;
    }
    return false;
}

bool ObjExhaustForget(ObjExhaust* exhaust, ObjectId torpedo) {
    for (int i = 0; i < ObjExhaust::kMost; i++) {
        if (exhaust->mCaught[i] == torpedo) {
            exhaust->mCaught[i] = kNoObject;
            return true;
        }
    }
    return false;
}

void ObjExhaustHit(ObjExhaust* exhaust) {
    fn_7FD50CF8(&exhaust->mPlace, 0x137, 0xFFFF);
    ObjectSphere sphere;
    exhaust->mTable->FindSphere(exhaust, &sphere);
    const ObjectId id = exhaust->mId;
    const f32 size = sphere.mRadius;
    fn_7FC7C718(id, &exhaust->mPlace.mPos, true, true, 2.0f * size, 0.1f * size, 2.0f + RandomFloatUpTo(0.5f));
    fn_7FC7C910(exhaust->mId, &exhaust->mPlace.mPos, 50, 80, true, true, 5.0f, 50.0f, 50.0f, 20.0f, 0.8f);
    DebrisThrow(&exhaust->mPlace, RandomRange(30, 50), 1000.0f, 1.0f, 10.0f, 20.0f, 70.0f, 50.0f, 1.0f, 0.5f);
}

void ObjExhaustMissed(ObjExhaust* exhaust, const Vec3* where) {
    fn_7FD51370(0x138, &exhaust->mPlace.mPos, 0);
    ExplosionAddOn(exhaust->mId, where, true, false, 5.0f);
    fn_7FC7C910(exhaust->mId, where, 5, 10, true, true, 10.0f, 20.0f, 20.0f, 5.0f, 1.5f);
    Placement place;
    Vec3 way;
    VecSub(&way, &gObjectCamera->mPlace.mPos, where);
    fn_7FC90D50(&way);
    PlacementAlong(&place, &way, &exhaust->mPlace);
    DebrisThrow(&place, RandomRange(20, 30), 10000.0f, 1.0f, 2.0f, 20.0f, 100.0f, 50.0f, 1.0f, 0.5f);
}

void ObjExhaustDraw(ObjExhaust* exhaust, s32 pass) {
    switch (pass) {
    case 0: ModelShadow(exhaust->mModel, &exhaust->mMatrix, exhaust->xdc_, 1.0f); break;
    case 3: ModelDraw(exhaust->mModel, 0, &exhaust->mMatrix, 0x98, 0.0f); break;
    case 1: exhaust->xdc_ = ModelDraw(exhaust->mModel, 0, &exhaust->mMatrix, 0, 0.0f); break;
    case 5: ModelDraw(exhaust->mModel, 0, &exhaust->mMatrix, kDrawMirrored, 0.0f); break;
    }
}

s32 ObjExhaustFindPoint(ObjExhaust*, const Vec3*, const Vec3*) { return 0; }

// Making and deleting them
static inline bool AlwaysAwake(const u32* flags) { return (*flags & 0x10000) != 0; }

void fn_7FD8B2F0(ObjSimple* object) {
    LevelObjectSleep(object->mMadeFrom, object, nullptr);
    LevelObjectRemoveInstance(object->mMadeFrom, GetId(object));
    if (object->mRays) RaysRemoveObject(object->mRays);
    if (object->mModel) {
        ModelDelete(object->mModel);
        object->mModel = 0;
    }
}

bool fn_7FD8B35C(ObjSimple* object, LevelObject* record, const char* model) {
    object->mSide = 0;
    object->mRecord = record;
    WObjectAddKind(object, 9);
    WObjectAddKind(object, 0);
    WObjectAddKind(object, RangeKind(record->mFlags));
    fn_7FC22824(&object->mPlace, record);
    PlacementMatrix(&object->mPlace, &object->mMatrix);
    object->mMadeFrom = record;
    object->mModel = ModelNew(model ? model : record->mModel, 0);
    ModelPoseFor(object, object->mModel);
    object->mRays = RaysAddObject(object);
    if (AlwaysAwake(&record->mFlags)) return true;
    return LevelObjectAwake(record, object, 0.0f);
}

void fn_7FD8B464(ObjSimpleAi* object) {
    LevelObjectSleep(const_cast<LevelObject*>(object->mRecord), object, nullptr);
    RaysRemoveObject(object->mRays);
    AiObjectDestroy(object);
    if (object->mModel) {
        ModelDelete(object->mModel);
        object->mModel = 0;
    }
}

bool fn_7FD8B4C4(ObjSimpleAi* object, const LevelObject* record, s32 side, bool behaves, const char* model) {
    char name[80];
    const char* used;
    if (record->mFlags & 0x80000) {
        object->mWrecked = 1;
        if (!model) {
            StrCopy(name, record->mModel);
            StrAppend(name, "dest");
            used = name;
        } else {
            used = model;
        }
    } else {
        object->mWrecked = 0;
        used = record->mModel;
    }
    s32 behavior;
    if (behaves && !object->mWrecked) {
        if (side == 2)
            behavior = 0;
        else if (side == 1)
            behavior = 1;
        else
            behavior = 2;
    } else {
        behavior = 4;
    }
    if (side == 0)
        AiObjectAddKinds(object, nullptr, 3, behavior, side, false);
    else
        AiObjectAddKinds(object, record, 2, behavior, side, false);
    object->mFlags |= 0x10000;
    WObjectAddKind(object, 8);
    WObjectAddKind(object, 9);
    WObjectAddKind(object, RangeKind(record->mFlags));
    AiObjectInit(object, object, record);
    if (object->mWrecked) object->mHealth = 0;
    PlacementMatrix(&object->mPlace, &object->mMatrix);
    object->mModel = ModelNew(used, 0);
    ModelPoseFor(object, object->mModel);
    object->mRays = RaysAddObject(object);
    if (AlwaysAwake(&record->mFlags)) return true;
    return LevelObjectAwake(const_cast<LevelObject*>(record), object, 0.0f);
}

struct NewObstacle : NewSimple {
    TABLE(NewObstacle)

    NewObstacle() { SET_TABLE(lbl_7FDCDA0C); }
};
struct NewTower : NewSimpleAi {
    TABLE(NewTower)

    NewTower() { SET_TABLE(lbl_7FDCD96C); }
};
struct NewExhaust : NewSimple {
    TABLE(NewExhaust)
    u8 x11c_[0xCC];

    NewExhaust() { SET_TABLE(lbl_7FDCD8B4); }
};
CHECK_SIZEOF(NewObstacle, sizeof(ObjSimple));
CHECK_SIZEOF(NewTower, sizeof(ObjSimpleAi));
CHECK_SIZEOF(NewExhaust, sizeof(ObjExhaust));

WObject* ObjObstacleNew() { return reinterpret_cast<WObject*>(new NewObstacle); }

void ObjObstacleDestroy(ObjSimple* obstacle) {
    fn_7FD8B2F0(obstacle);
    DeleteObject(obstacle);
}

bool ObjObstacleInit(ObjSimple* obstacle, const LevelObject* record) {
    fn_7FD8B35C(obstacle, const_cast<LevelObject*>(record), nullptr);
    return true;
}

WObject* ObjTowerNew() {
    NewTower* const tower = new NewTower;
    return reinterpret_cast<WObject*>(tower);
}

void ObjTowerDestroy(ObjSimpleAi* tower) {
    fn_7FD8B464(tower);
    DeleteObject(tower);
}

bool ObjTowerInit(WObject* object, LevelObject* record) {
    ObjSimpleAi* const tower = static_cast<ObjSimpleAi*>(object);
    if (!fn_7FD8B4C4(tower, record, 2, true, nullptr)) return false;
    WObjectAddKind(tower, 0x22);
    WObjectAddKind(tower, 0x34);
    WObjectAddKind(tower, 0x29);
    ModelSetShadow(tower->mModel, 0, kShadowDetailed | kShadowShared);
    return true;
}

WObject* ObjExhaustNew() { return reinterpret_cast<WObject*>(new NewExhaust); }

void ObjExhaustDestroy(ObjExhaust* exhaust) {
    fn_7FD8B2F0(exhaust);
    DeleteObject(exhaust);
}

bool ObjExhaustInit(ObjExhaust* exhaust, const LevelObject* record) {
    for (int i = 0; i < ObjExhaust::kMost; i++) {
        exhaust->mNear[i] = kNoObject;
        exhaust->mCaught[i] = kNoObject;
    }
    exhaust->mCatchRange = 25.0f;
    exhaust->mCatchRangeAided = 13.0f;
    exhaust->mNearRange = 100.0f;
    WObjectAddKind(exhaust, 0x29);
    return fn_7FD8B35C(exhaust, const_cast<LevelObject*>(record), nullptr);
}
