#ifndef __MWERKS__
#define OWN_CALL [[clang::noinline]]    // the game's compiler expands three levels of constructors and calls the fourth
#define AI_CALLED OWN_CALL
#define SOUND_CALLED OWN_CALL
#endif
#include "Game/HothTripods.hpp"

#include "Engine/ModelPackage.hpp"
#include "Engine/Placement.hpp"
#include "Game/AiShared.hpp"
#include "Game/Bolts.hpp"
#include "Game/CraftWeapons.hpp"
#include "Game/Level.hpp"
#include "Game/NewObject.hpp"
#include "Game/ObjectRegistry.hpp"
#include "Game/ShotFlash.hpp"

extern const u32 lbl_7FDD6690[];    // OBJrebelTripod
extern const u32 lbl_7FDD6750[];    // OBJimperialTripod
extern const u32 lbl_7FDD6814[];    // OBJhothTripodImperial
extern const u32 lbl_7FDD68D4[];    // OBJhothTripodRebel
extern const u32 lbl_7FDD6954[];    // OBJhothTripod

static inline void CloseTripod(AiMovingObject* turret) {
    if (turret) {
        SetTable(turret, 0x80, lbl_7FDD6954);
        CloseTurret(reinterpret_cast<ObjectFront*>(turret));
    }
}

void HothTripodUpdate(HothTripod* turret) {
    TurretUpdate(turret);
    if (!turret->mPoseChanged) return;
    fn_7FC99AE8(turret->mPose);
    f32 height;
    if (AiSharedHeight(&gAiShared, turret->mPlane, &turret->mPlace.mPos, &height)) turret->mPlace.mPos.y = height;
    ModelPoseFor(turret, turret->mModel);
    TurretPlaceMuzzle(turret);
    turret->mPoseChanged = 0;
}

static inline s32 SideOf(const WObject* object) { return object->mSide; }

void HothTripodFire(WObject* object, AiGun* gun) {
    Turret* const turret = static_cast<Turret*>(object);
    const WeaponData* const data = fn_7FC69078(0x15);
    if (SideOf(turret) == 2) {
        Placement muzzle;
        ModelBonePlace(&muzzle, turret->mModel, &turret->mPlace, turret->mMuzzleBone);
        AiGunAim(&turret->mGun, &muzzle, nullptr);
        WeaponFlash(GetId(turret), turret->mMuzzleBone, kBoltRed, data);
        fn_7FC6EF8C(&muzzle, data->mWidth, data->mLength, gun->mShotSpeed, kBoltRed, data->mDamage, GetId(turret), true,
                    turret->mPlace.x3c_, 0.0f);
        fn_7FD512F8(0x11C, &muzzle, 0);
    } else {
        return;
    }
    if (gun->mOrdered < 1) AiGunOrder(gun, 0.15f);
}

void HothTripodDeathSound(HothTripod* turret, const HitInfo*) { fn_7FD50CF8(&turret->mPlace, 0x17B, 0xFFFF); }

HothTripod* HothTripodDelete(HothTripod* turret, s16 how) {
    if (turret) {
        SetTable(turret, 0x80, lbl_7FDD6954);
        CloseTurret(reinterpret_cast<ObjectFront*>(turret));
        if (how > 0) WObjectFree(turret);
    }
    return turret;
}

HothTripod* HothTripodRebelDelete(HothTripod* turret, s16 how) {
    if (turret) {
        SetTable(turret, 0x80, lbl_7FDD68D4);
        CloseTripod(reinterpret_cast<AiMovingObject*>(turret));
        if (how > 0) WObjectFree(turret);
    }
    return turret;
}

void HothTripodImperialDestroy(HothTripod* turret) {
    fn_7FD8E184(turret);
    WObject* const object = turret;
    if (object) object->mTable->Delete(object, 1);
}

HothTripod* HothTripodImperialDelete(HothTripod* turret, s16 how) {
    if (turret) {
        SetTable(turret, 0x80, lbl_7FDD6814);
        CloseTripod(reinterpret_cast<AiMovingObject*>(turret));
        if (how > 0) WObjectFree(turret);
    }
    return turret;
}

bool HothTripodImperialInit(HothTripod* turret, LevelObject* record) {
    return HothTripodInit(turret, record, kTripodHothImperial, static_cast<LevelHothTripod*>(record)->mPlane);
}

HothTripod* ImperialTripodDelete(HothTripod* turret, s16 how) {
    if (turret) {
        SetTable(turret, 0x80, lbl_7FDD6750);
        CloseTripod(reinterpret_cast<AiMovingObject*>(turret));
        if (how > 0) WObjectFree(turret);
    }
    return turret;
}

HothTripod* RebelTripodDelete(HothTripod* turret, s16 how) {
    if (turret) {
        SetTable(turret, 0x80, lbl_7FDD6690);
        CloseTripod(reinterpret_cast<AiMovingObject*>(turret));
        if (how > 0) WObjectFree(turret);
    }
    return turret;
}

bool RebelTripodInit(HothTripod* turret, LevelObject* record) { return HothTripodInit(turret, record, kTripodRebel, -1); }

// ---- What makes them and takes them away

const TripodKinds kTripodKinds = {{8, 0, 8, 0}, {4, 4, 4, 4}, {18, 4, 17, 3}, {1, 2, 1, 2}};

bool gTripodPivotKnown[TripodKinds::kCount];
Vec3 gTripodPivots[TripodKinds::kCount];    // worked out once for all of a kind

struct NewHothTripod : NewTurret {
    TABLE(NewHothTripod)
    u8 x348_[8];

    NewHothTripod() { SET_TABLE(lbl_7FDD6954); }
};
CHECK_SIZEOF(NewHothTripod, sizeof(HothTripod));
struct NewHothTripodRebel : NewHothTripod {
    TABLE(NewHothTripodRebel)

    NewHothTripodRebel() { SET_TABLE(lbl_7FDD68D4); }
};
struct NewHothTripodImperial : NewHothTripod {
    TABLE(NewHothTripodImperial)

    NewHothTripodImperial() { SET_TABLE(lbl_7FDD6814); }
};
struct NewImperialTripod : NewHothTripod {
    TABLE(NewImperialTripod)

    NewImperialTripod() { SET_TABLE(lbl_7FDD6750); }
};
struct NewRebelTripod : NewHothTripod {
    TABLE(NewRebelTripod)

    NewRebelTripod() { SET_TABLE(lbl_7FDD6690); }
};

bool HothTripodLoad() {
    gTripodPivotKnown[0] = false;
    gTripodPivotKnown[1] = false;
    gTripodPivotKnown[2] = false;
    gTripodPivotKnown[3] = false;
    return false;
}

static inline void SetHeight(HothTripod* turret, f32 height) { turret->mPlace.mPos.y = height; }

bool HothTripodInit(HothTripod* turret, LevelObject* record, s32 kind, s32 plane) {
    LevelSight* const sight = LevelObjectSight(record);
    turret->mSide = kTripodKinds.mSide[kind];
    sight->mAngle = 45.0f;
    sight->mFireAngle = 45.0f;
    if (!fn_7FD8E1F0(turret, record, record->mModel, nullptr, false, true)) {
        ObjectDelete(turret);
        return false;
    }
    turret->mHeadingAnim = kTripodKinds.mHeadingAnim[kind];
    turret->mPitchAnim = kTripodKinds.mPitchAnim[kind];
    turret->mMuzzleBone = kTripodKinds.mMuzzleBone[kind];
    if (!gTripodPivotKnown[kind]) {
        gTripodPivotKnown[kind] = true;
        TurretFindPivot(turret, &gTripodPivots[kind], turret->mMuzzleBone, turret->mHeadingAnim, turret->mPitchAnim);
    }
    turret->mPivot = gTripodPivots[kind];
    turret->mGun.mFire = HothTripodFire;
    turret->mGun.mShotSpeed = 400.0f;
    turret->mTurnRate = 3.1415927f;
    turret->mLeastHeading = -0.7853982f;
    turret->mMostHeading = 0.7853982f;
    turret->mLeastPitch = 0.0f;
    turret->mMostPitch = 0.017453292f;
    turret->mDestroyed = 0;
    turret->mPlane = plane;
    f32 height;
    if (AiSharedHeight(&gAiShared, turret->mPlane, &turret->mPlace.mPos, &height)) SetHeight(turret, height);
    fn_7FC99AC0(turret->mPose, turret->mHeadingAnim, 0.0f);
    fn_7FC99AC0(turret->mPose, turret->mPitchAnim, 0.0f);
    fn_7FC99AE8(turret->mPose);
    turret->mPoseChanged = 1;
    return true;
}

WObject* HothTripodRebelNew() {
    NewHothTripodRebel* const turret = new NewHothTripodRebel;
    return reinterpret_cast<WObject*>(turret);
}

void HothTripodRebelDestroy(HothTripod* turret) {
    fn_7FD8E184(turret);
    DeleteObject(turret);
}

bool HothTripodRebelInit(HothTripod* turret, LevelObject* record) { return HothTripodInit(turret, record, kTripodHothRebel, -1); }

WObject* HothTripodImperialNew() {
    NewHothTripodImperial* const turret = new NewHothTripodImperial;
    return reinterpret_cast<WObject*>(turret);
}

WObject* ImperialTripodNew() {
    NewImperialTripod* const turret = new NewImperialTripod;
    return reinterpret_cast<WObject*>(turret);
}

void ImperialTripodDestroy(HothTripod* turret) {
    fn_7FD8E184(turret);
    DeleteObject(turret);
}

bool ImperialTripodInit(HothTripod* turret, LevelObject* record) {
    return HothTripodInit(turret, record, kTripodImperial, static_cast<LevelHothTripod*>(record)->mPlane);
}

WObject* RebelTripodNew() {
    NewRebelTripod* const turret = new NewRebelTripod;
    return reinterpret_cast<WObject*>(turret);
}

void RebelTripodDestroy(HothTripod* turret) {
    fn_7FD8E184(turret);
    DeleteObject(turret);
}
