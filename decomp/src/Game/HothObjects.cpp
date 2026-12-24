#include "Game/HothObjects.hpp"

#include "Engine/ModelPackage.hpp"
#include "Engine/Placement.hpp"
#include "Game/Ai.hpp"
#include "Game/AiObjects.hpp"
#include "Game/Bolts.hpp"
#include "Game/CraftParts.hpp"
#include "Game/CraftWeapons.hpp"
#include "Game/GroundMarks.hpp"
#include "Game/HeightRay.hpp"
#include "Game/Level.hpp"
#include "Game/NewObject.hpp"
#include "Game/ObjectRegistry.hpp"
#include "Game/ShotFlash.hpp"
#include "Game/Smoke.hpp"
#include "Game/Sounds.hpp"
#include "System/Random.hpp"

extern const u32 lbl_7FDD5DEC[];    // OBJhothIndestructible
extern const u32 lbl_7FDD5EA0[];    // OBJhothCrates
extern const u32 lbl_7FDD5F94[];    // OBJhothObservationTower
extern const u32 lbl_7FDD6048[];    // OBJhothTurret
extern const u32 lbl_7FDD60FC[];    // OBJhothCannon
extern const u32 lbl_7FDD61AC[];    // OBJhothIonCannon
extern const u32 lbl_7FDD6258[];    // OBJhothGenerator

extern const SmokeParams kHothTurretSmoke = {
    10, 4.0f, 0.3f, 0.0f, 0.0f, -1, 0.4f, 0.2f, 2.6f, 0.2f, 2.0f, 0.1f, 3.0f, 0.3f, 0.8f, 4.0f, 0.2f, 0.5f,
    {{0, 0, 0, 255}, {64, 64, 64, 255}}, {0, 0, 0, 0}, 0, 0, 1.0f, false, false, true, true};

ObjSimpleAi* HothGeneratorDelete(ObjSimpleAi* object, s16 how) {
    if (object) {
        SetTable(object, 0x80, lbl_7FDD6258);
        CloseSimpleAi(reinterpret_cast<ObjectFront*>(object));
        if (how > 0) WObjectFree(object);
    }
    return object;
}

void HothGeneratorDraw(ObjSimpleAi* object, s32 pass) {
    Mtx34 matrix;
    const f32 y = object->mPlace.mPos.y;
    object->mPlace.mPos.y += HeightSink(object->mPlace.mPos.x, object->mPlace.mPos.z);
    PlacementMatrix(&object->mPlace, &matrix);
    object->mPlace.mPos.y = y;
    switch (pass) {
    case 0: ModelShadow(object->mModel, &matrix, object->xdc_, 1.0f); break;
    case 1: object->xdc_ = ModelDraw(object->mModel, 0, &matrix, 0, 0.0f); break;
    case 5: ModelDraw(object->mModel, 0, &matrix, 0x4C0002, 0.0f); break;
    }
}

void HothGeneratorDeathSound(ObjSimpleAi* object, const HitInfo*) { fn_7FD50CF8(&object->mPlace, 0x188, 0xFFFF); }

HothIonCannon* HothIonCannonDelete(HothIonCannon* cannon, s16 how) {
    if (cannon) {
        SetTable(cannon, 0x80, lbl_7FDD61AC);
        fn_7FC99A08(cannon->mPose, -1);
        CloseSimpleAi(reinterpret_cast<ObjectFront*>(cannon));
        if (how > 0) WObjectFree(cannon);
    }
    return cannon;
}

void HothIonCannonUpdate(HothIonCannon* cannon) {
    AiObjectUpdate(cannon);
    if (cannon->mTime <= 0.0f) {
        if ((cannon->mWait -= gObjectDelta) <= 0.0f) {
            cannon->mWait = 5.0f;
            cannon->mTime = 0.0001f;
            cannon->mShots = 0;
        }
        return;
    }
    if ((cannon->mTime += gObjectDelta) >= 1.0f) cannon->mTime = 0.0f;
    if ((cannon->mShots == 0 && cannon->mTime > 0.0f) || (cannon->mShots == 1 && cannon->mTime > 0.5f)) {
        cannon->mShots++;
        HothIonCannonFire(cannon);
    }
    fn_7FC99AC0(cannon->mPose, 0, cannon->mTime);
    fn_7FC99AE8(cannon->mPose);
    ModelPoseFor(cannon, cannon->mModel);
}

void HothIonCannonDraw(HothIonCannon* cannon, s32 pass) {
    Mtx34 matrix;
    const f32 y = cannon->mPlace.mPos.y;
    cannon->mPlace.mPos.y += HeightSink(cannon->mPlace.mPos.x, cannon->mPlace.mPos.z);
    PlacementMatrix(&cannon->mPlace, &matrix);
    cannon->mPlace.mPos.y = y;
    switch (pass) {
    case 0: ModelShadow(cannon->mModel, &matrix, cannon->xdc_, 1.0f); break;
    case 1: cannon->xdc_ = ModelDraw(cannon->mModel, 0, &matrix, 0, 0.0f); break;
    case 5: ModelDraw(cannon->mModel, 0, &matrix, 0x4C0002, 0.0f); break;
    }
}

void HothIonCannonFire(HothIonCannon* cannon) {
    Placement muzzle;
    ModelBonePlace(&muzzle, cannon->mModel, &cannon->mPlace, 4);
    const WeaponData* const data = fn_7FC69078(0x14);
    WeaponFlash(GetId(cannon), 4, kBoltPinkyRed, data);
    fn_7FC6EF8C(&muzzle, data->mWidth, data->mLength, data->mSpeed, kBoltPinkyRed, data->mDamage, GetId(cannon), true, 0.0f,
                0.0f);
    fn_7FD512F8(0x185, &muzzle, 0);
    ShotFlashAdd(kShotFlashPinkRed, &muzzle.mPos, 255, 15.0f, 3000.0f);
}

void HothIonCannonDeathSound(HothIonCannon* cannon, const HitInfo*) { fn_7FD50CF8(&cannon->mPlace, 0x186, 0xFFFF); }

Turret* HothCannonDelete(Turret* turret, s16 how) {
    if (turret) {
        SetTable(turret, 0x80, lbl_7FDD60FC);
        CloseTurret(reinterpret_cast<ObjectFront*>(turret));
        if (how > 0) WObjectFree(turret);
    }
    return turret;
}

static inline void ShowPose(Turret* turret) {
    if (!turret->mPoseChanged) return;
    fn_7FC99AE8(turret->mPose);
    ModelPoseFor(turret, turret->mModel);
    TurretPlaceMuzzle(turret);
    turret->mPoseChanged = 0;
}

void HothCannonUpdate(Turret* turret) {
    TurretUpdate(turret);
    ShowPose(turret);
}

void HothCannonFire(WObject* object, AiGun* gun) {
    Turret* const turret = static_cast<Turret*>(object);
    Placement muzzle;
    ModelBonePlace(&muzzle, turret->mModel, &turret->mPlace, 0x14);
    AiGunAim(&turret->mGun, &muzzle, nullptr);
    const WeaponData* const data = fn_7FC69078(0x13);
    WeaponFlash(GetId(turret), 0x14, kBoltPinkyRed, data);
    fn_7FC6EF8C(&muzzle, data->mWidth, data->mLength, gun->mShotSpeed, kBoltPinkyRed, data->mDamage, GetId(turret), true,
                turret->mPlace.x3c_, 0.0f);
    fn_7FD512F8(0x17E, &muzzle, 0);
    if (gun->mOrdered < 1) AiGunOrder(gun, 0.15f);
}

void HothCannonDeathSound(Turret* turret, const HitInfo*) { fn_7FD50CF8(&turret->mPlace, 0x17F, 0xFFFF); }

void HothTurretDestroy(Turret* turret) {
    fn_7FD8E184(turret);
    WObject* const object = turret;
    if (object) object->mTable->Delete(object, 1);
}

Turret* HothTurretDelete(Turret* turret, s16 how) {
    if (turret) {
        SetTable(turret, 0x80, lbl_7FDD6048);
        CloseTurret(reinterpret_cast<ObjectFront*>(turret));
        if (how > 0) WObjectFree(turret);
    }
    return turret;
}

void HothTurretUpdate(Turret* turret) {
    TurretUpdate(turret);
    ShowPose(turret);
}

void HothTurretFire(WObject* object, AiGun* gun) {
    Turret* const turret = static_cast<Turret*>(object);
    Placement muzzle;
    ModelBonePlace(&muzzle, turret->mModel, &turret->mPlace, 4);
    AiGunAim(&turret->mGun, &muzzle, nullptr);
    const WeaponData* const data = fn_7FC69078(0x12);
    WeaponFlash(GetId(turret), 4, kBoltPinkyRed, data);
    fn_7FC6EF8C(&muzzle, data->mWidth, data->mLength, gun->mShotSpeed, kBoltPinkyRed, data->mDamage, GetId(turret), true,
                turret->mPlace.x3c_, 0.0f);
    fn_7FD512F8(0x17A, &muzzle, 0);
    if (gun->mOrdered < 1) AiGunOrder(gun, 0.15f);
}

void HothTurretTurning(Turret* turret, const Placement* place, f32 heading, f32 pitch) {
    fn_7FD4E278(&turret->mTurnSound, 0x17D, place, heading, pitch, 0.002f, 0.002f);
}

bool HothTurretWreck(Turret* turret, const HitInfo* hit) {
    reinterpret_cast<TurretFace*>(turret)->BlowUp(hit, nullptr);
    TurretRuin(turret, nullptr);
    Placement place;
    PlacementReset(&place);
    place.mPos = turret->GetSphere()->mCenter;
    SmokeForcesAdd(SmokeStart(&kHothTurretSmoke, &place, kNoObject, -1));
    Color color;
    color.r = Random() & 15;
    color.g = Random() & 15;
    color.b = Random() & 15;
    color.a = (Random() & 31) + 120;
    const f32 width = 7.5f + 7.5f * RandomFloat();
    const f32 length = width + 2.0f * RandomFloat() - 1.0f;
    MarkAdd(kMarkExplosion, 0, &place, &color, nullptr, 0, width, length, 300.0f);
    fn_7FD4DFC8(&turret->mWreckSound, 0x17C, 127, false, true);
    turret->mDestroyed = 1;
    return true;
}

void HothTurretDeathSound(Turret* turret, const HitInfo*) { fn_7FD50CF8(&turret->mPlace, 0x17B, 0xFFFF); }

Turret* HothTowerDelete(Turret* turret, s16 how) {
    if (turret) {
        SetTable(turret, 0x80, lbl_7FDD5F94);
        CloseTurret(reinterpret_cast<ObjectFront*>(turret));
        if (how > 0) WObjectFree(turret);
    }
    return turret;
}

void HothTowerUpdate(Turret* turret) {
    TurretUpdate(turret);
    ShowPose(turret);
}

void HothTowerFire(WObject* object, AiGun* gun) {
    Turret* const turret = static_cast<Turret*>(object);
    Placement muzzle;
    ModelBonePlace(&muzzle, turret->mModel, &turret->mPlace, turret->mMuzzleBone);
    AiGunAim(&turret->mGun, &muzzle, nullptr);
    const WeaponData* const data = fn_7FC69078(0x12);
    WeaponFlash(GetId(turret), turret->mMuzzleBone, kBoltPinkyRed, data);
    fn_7FC6EF8C(&muzzle, data->mWidth, data->mLength, gun->mShotSpeed, kBoltPinkyRed, data->mDamage, GetId(turret), true,
                turret->mPlace.x3c_, 0.0f);
    fn_7FD512F8(0x180, &muzzle, 0);
    if (gun->mOrdered < 1) AiGunOrder(gun, 0.15f);
}

void HothTowerDeathSound(Turret* turret, const HitInfo*) { fn_7FD50CF8(&turret->mPlace, 0x181, 0xFFFF); }

ObjSimpleAi* HothCratesDelete(ObjSimpleAi* object, s16 how) {
    if (object) {
        SetTable(object, 0x80, lbl_7FDD5EA0);
        CloseSimpleAi(reinterpret_cast<ObjectFront*>(object));
        if (how > 0) WObjectFree(object);
    }
    return object;
}

ObjSimple* HothIndestructibleDelete(ObjSimple* object, s16 how) {
    if (object) {
        SetTable(object, 0x80, lbl_7FDD5DEC);
        CloseSimple(reinterpret_cast<ObjectFront*>(object));
        if (how > 0) WObjectFree(object);
    }
    return object;
}

// ---- What makes them and takes them away

bool gHothCannonPivotKnown;         // worked out once for all of a kind
bool gHothTurretPivotKnown;
bool gHothTowerPivotKnown;
Vec3 gHothCannonPivot;
Vec3 gHothTurretPivot;
Vec3 gHothTowerPivot;

struct NewHothGenerator : NewSimpleAi {
    TABLE(NewHothGenerator)
    NewLoopSound mSound;

    NewHothGenerator() { SET_TABLE(lbl_7FDD6258); }
};
CHECK_SIZEOF(NewHothGenerator, sizeof(HothGenerator));

WObject* HothGeneratorNew() {
    NewHothGenerator* const generator = new NewHothGenerator;
    return reinterpret_cast<WObject*>(generator);
}

void HothGeneratorDestroy(HothGenerator* generator) {
    fn_7FD4E02C(&generator->mSound);
    fn_7FD8B464(generator);
    DeleteObject(generator);
}

bool HothGeneratorInit(HothGenerator* generator, LevelObject* record) {
    if (!fn_7FD8B4C4(generator, record, 1, true, nullptr)) return false;
    fn_7FD4DFC8(&generator->mSound, 0x187, 0x7F, false, true);
    fn_7FD4E088(&generator->mSound, &generator->mPlace, 0x7F);
    WObjectAddKind(generator, 0x34);
    ModelSetShadow(generator->mModel, 0, kShadowDetailed | kShadowShared);
    return true;
}

struct NewHothIonCannon : NewSimpleAi {
    TABLE(NewHothIonCannon)
    u8 x140_[0x18];

    NewHothIonCannon() { SET_TABLE(lbl_7FDD61AC); }
};
CHECK_SIZEOF(NewHothIonCannon, sizeof(HothIonCannon));

WObject* HothIonCannonNew() {
    NewHothIonCannon* const cannon = new NewHothIonCannon;
    return reinterpret_cast<WObject*>(cannon);
}

void HothIonCannonDestroy(HothIonCannon* cannon) {
    fn_7FD8B464(cannon);
    DeleteObject(cannon);
}

static inline bool IsHighUp(const WObject* object) {
    f32 ground;
    if (HeightGround(&ground, nullptr, object->mPlace.mPos.x, object->mPlace.mPos.z))
        return object->mPlace.mPos.y - ground > 50.0f;
    return true;
}

bool HothIonCannonInit(HothIonCannon* cannon, LevelObject* record) {
    if (!fn_7FD8B4C4(cannon, record, 1, true, nullptr)) return false;
    BonePoseInit(cannon->mPose, cannon, cannon->mModel, static_cast<const ModelAnim*>(LevelFindAnimation(record->mModel, nullptr)));
    cannon->mTime = -1.0f;
    cannon->mWait = 1.0f;
    cannon->mShots = 0;
    if (IsHighUp(cannon)) {
        WObjectAddKind(cannon, 0x34);
        ModelSetShadow(cannon->mModel, 0, kShadowDetailed | kShadowShared);
    }
    return true;
}

struct NewHothCannon : NewTurret {
    TABLE(NewHothCannon)

    NewHothCannon() { SET_TABLE(lbl_7FDD60FC); }
};

bool HothCannonLoad(LevelObject*) {
    gHothCannonPivotKnown = false;
    return false;
}

WObject* HothCannonNew() {
    NewHothCannon* const turret = new NewHothCannon;
    return reinterpret_cast<WObject*>(turret);
}

void HothCannonDestroy(Turret* turret) {
    fn_7FD8E184(turret);
    DeleteObject(turret);
}

bool HothCannonInit(Turret* turret, LevelObject* record) {
    turret->mSide = 1;
    static_cast<LevelTurret*>(record)->mSight.mAngle = 180.0f;
    reinterpret_cast<LevelBehavior*>(record->x50_)->mSide = 1;
    if (!fn_7FD8E1F0(turret, record, record->mModel, nullptr, false, true)) {
        ObjectDelete(turret);
        return false;
    }
    if (!gHothCannonPivotKnown) {
        gHothCannonPivotKnown = true;
        TurretFindPivot(turret, &gHothCannonPivot, 0x14, 4, 8);
    }
    turret->mPivot = gHothCannonPivot;
    turret->mHeadingAnim = 4;
    turret->mPitchAnim = 8;
    turret->mMuzzleBone = 0x14;
    turret->mGun.mFire = HothCannonFire;
    turret->mGun.mShotSpeed = 400.0f;
    turret->mTurnRate = 3.1415927f;
    turret->mLeastHeading = -0.9599311f;
    turret->mMostHeading = 0.9599311f;
    turret->mLeastPitch = 0.0f;
    turret->mMostPitch = 0.2617994f;
    turret->mPitchFactor = -1.0f;
    turret->mDestroyed = 0;
    return true;
}

struct NewHothTurret : NewTurret {
    TABLE(NewHothTurret)

    NewHothTurret() { SET_TABLE(lbl_7FDD6048); }
};

bool HothTurretLoad(LevelObject*) {
    gHothTurretPivotKnown = false;
    return false;
}

WObject* HothTurretNew() {
    NewHothTurret* const turret = new NewHothTurret;
    return reinterpret_cast<WObject*>(turret);
}

bool HothTurretInit(Turret* turret, LevelObject* record) {
    turret->mSide = 1;
    static_cast<LevelTurret*>(record)->mSight.mAngle = 180.0f;
    reinterpret_cast<LevelBehavior*>(record->x50_)->mSide = 1;
    if (!fn_7FD8E1F0(turret, record, record->mModel, nullptr, false, true)) {
        ObjectDelete(turret);
        return false;
    }
    if (!gHothTurretPivotKnown) {
        gHothTurretPivotKnown = true;
        TurretFindPivot(turret, &gHothTurretPivot, 4, 4, 8);
    }
    turret->mPivot = gHothTurretPivot;
    turret->mHeadingAnim = 4;
    turret->mPitchAnim = 8;
    turret->mMuzzleBone = 4;
    turret->mGun.mFire = HothTurretFire;
    turret->mGun.mShotSpeed = 400.0f;
    turret->mTurnRate = 3.1415927f;
    turret->mLeastHeading = -0.9599311f;
    turret->mMostHeading = 0.9599311f;
    turret->mLeastPitch = 0.0f;
    turret->mMostPitch = 0.2617994f;
    turret->mPitchFactor = -1.0f;
    turret->mDestroyed = 0;
    return true;
}

struct NewHothTower : NewTurret {
    TABLE(NewHothTower)

    NewHothTower() { SET_TABLE(lbl_7FDD5F94); }
};

bool HothTowerLoad() {
    gHothTowerPivotKnown = false;
    return false;
}

WObject* HothTowerNew() {
    NewHothTower* const turret = new NewHothTower;
    return reinterpret_cast<WObject*>(turret);
}

void HothTowerDestroy(Turret* turret) {
    fn_7FD8E184(turret);
    DeleteObject(turret);
}

bool HothTowerInit(Turret* turret, LevelObject* record) {
    turret->mSide = 1;
    static_cast<LevelTurret*>(record)->mSight.mAngle = 180.0f;
    reinterpret_cast<LevelBehavior*>(record->x50_)->mSide = 1;
    if (!fn_7FD8E1F0(turret, record, record->mModel, nullptr, false, true)) {
        ObjectDelete(turret);
        return false;
    }
    turret->mHeadingAnim = 4;
    turret->mPitchAnim = 8;
    turret->mMuzzleBone = 3;
    if (!gHothTowerPivotKnown) {
        gHothTowerPivotKnown = true;
        TurretFindPivot(turret, &gHothTowerPivot, turret->mMuzzleBone, turret->mHeadingAnim, turret->mPitchAnim);
    }
    turret->mPivot = gHothTowerPivot;
    turret->mGun.mFire = HothTowerFire;
    turret->mGun.mShotSpeed = 400.0f;
    turret->mTurnRate = 3.1415927f;
    turret->mLeastHeading = -0.9599311f;
    turret->mMostHeading = 0.9599311f;
    turret->mLeastPitch = 0.0f;
    turret->mMostPitch = 0.2617994f;
    turret->mPitchFactor = -1.0f;
    turret->mDestroyed = 0;
    return true;
}

struct NewHothCrates : NewSimpleAi {
    TABLE(NewHothCrates)

    NewHothCrates() { SET_TABLE(lbl_7FDD5EA0); }
};

WObject* HothCratesNew() {
    NewHothCrates* const crates = new NewHothCrates;
    return reinterpret_cast<WObject*>(crates);
}

void HothCratesDestroy(ObjSimpleAi* object) {
    fn_7FD8B464(object);
    DeleteObject(object);
}

bool HothCratesInit(ObjSimpleAi* crates, LevelObject* record) {
    return fn_7FD8B4C4(crates, record, 1, true, nullptr);
}

struct NewHothIndestructible : NewSimple {
    TABLE(NewHothIndestructible)

    NewHothIndestructible() { SET_TABLE(lbl_7FDD5DEC); }
};

WObject* HothIndestructibleNew() {
    NewHothIndestructible* const object = new NewHothIndestructible;
    return reinterpret_cast<WObject*>(object);
}

void HothIndestructibleDestroy(ObjSimple* object) {
    fn_7FD8B2F0(object);
    DeleteObject(object);
}

bool HothIndestructibleInit(ObjSimple* object, LevelObject* record) {
    fn_7FD8B35C(object, record, nullptr);
    return true;
}
