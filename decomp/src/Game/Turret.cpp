#include "Game/Turret.hpp"

#include "Engine/Math.hpp"
#include "Engine/ModelPackage.hpp"
#include "Engine/Placement.hpp"
#include "Game/AiObjects.hpp"
#include "Game/Bolts.hpp"
#include "Game/CameraView.hpp"
#include "Game/CraftSend.hpp"
#include "Game/CraftWeapons.hpp"
#include "Game/Debris.hpp"
#include "Game/Effects.hpp"
#include "Game/Explosion.hpp"
#include "Game/Game.hpp"
#include "Game/HitSparks.hpp"
#include "Game/IonSparks.hpp"
#include "Game/Level.hpp"
#include "Game/NewObject.hpp"
#include "Game/ObjectRegistry.hpp"
#include "Game/RayTests.hpp"
#include "Game/ShotFlash.hpp"
#include "Sdk/Printf.hpp"
#include "System/Random.hpp"
#include "System/Str.hpp"

extern const u32 lbl_7FDCEC78[];    // OBJturboLaserTurret
extern const u32 lbl_7FDCED30[];    // OBJdeathStar2Turret
extern const u32 lbl_7FDCEDE8[];    // OBJdeathStarTurret
extern const u32 lbl_7FDCEE9C[];    // OBJsdSmallGun
extern const u32 lbl_7FDCEF50[];    // OBJsdIonCannon

extern const DeathStarTurretInfo kDeathStarTurrets[3] = {
    {"dsTurret", "dsTurDest", {5, 7}, 0, 4, {8, 12}},
    {"dsTurretM", "dsTurMDest", {6, 8}, 0, 4, {8, 12}},
    {"dsTurretL", "dsTurLDest", {6, 8}, 0, 4, {8, 12}},
};
extern const DeathStarTurretInfo kDeathStar2Turrets[3] = {
    {"ds2Turret01", "gfxDS2Turret01Destroyed01", {4, 7}, 4, 8, {12, 16}},
    {"ds2Turret02", "gfxDS2Turret02Destroyed01", {4, 7}, 4, 8, {12, 16}},
    {"ds2Turret03", "gfxDS2Turret03Destroyed01", {4, 7}, 4, 8, {12, 16}},
};
extern const s32 kIonRecoilAnims[2][IonCannon::kMostBarrels] = {
    {0x18, 0x1C, 0x14, 0x20, 0x10, 0x24, 0xC, 0x28},
    {0x18, 0x1C, 0x14, 0x20, 0x10, 0x24, 0xC, 0x28},
};
extern const s32 kIonBarrels[2][IonCannon::kMostBarrels] = {
    {10, 12, 8, 14, 6, 16, 4, 18},
    {10, 12, 8, 14, 6, 16, 4, 18},
};
extern const s32 kSmallGunRecoilAnims[2][1] = {{8}, {8}};
extern const s32 kSmallGunBarrels[2][1] = {{3}, {3}};
extern const s32 kDeathStarTurretPoints[3] = {8, 9, 9};
extern const s32 kDeathStar2TurretPoints[3] = {4, 4, 4};
extern const s32 kTurboLaserRecoilAnims[TurboLaserTurret::kNumBarrels] = {12};
extern const s32 kTurboLaserBarrels[TurboLaserTurret::kNumBarrels] = {3};

#define Face(turret) reinterpret_cast<TurretFace*>(turret)

const f32 kPi = 3.1415927f;
const f32 kDegree = 0.017453292f;

void TurretTurning(TurretFace*, const Placement*, f32, f32) {}

// As much of a turn as fits in this frame; rate is for a second.
#define LIMIT_TURN(turn, rate) \
    if (FAbs(turn) > rate * gObjectDelta) turn = turn < 0.0f ? -rate * gObjectDelta : rate * gObjectDelta

// The part of v that leans along `way` taken out.
#define FLATTEN(out, v, way)                \
    VecScale(out, way, VecDot(way, v));     \
    VecSub(out, v, out)

// The muzzle's place: the pivot's, turned like the bone.
#define PLACE_MUZZLE(turret, ahead)                                                                                  \
    ModelBonePlace(&turret->mMuzzle, turret->mModel, &turret->mPlace, turret->mMuzzleBone);                          \
    turret->mMuzzle.mPos = turret->mPlace.mPos;                                                                      \
    FLATTEN(&ahead, &turret->mMuzzle.mAxis.z, &turret->mPlace.mAxis.y);                                              \
    VecAddScaled(&turret->mMuzzle.mPos, &turret->mMuzzle.mPos, &ahead, turret->mPivot.z);                            \
    VecAddScaled(&turret->mMuzzle.mPos, &turret->mMuzzle.mPos, &turret->mPlace.mAxis.x, turret->mPivot.x);           \
    VecAddScaled(&turret->mMuzzle.mPos, &turret->mMuzzle.mPos, &turret->mPlace.mAxis.y, turret->mPivot.y)

void TurretUpdate(Turret* turret) {
    if (turret->mDestroyed) {
        AiObjectUpdate(turret);
        fn_7FD4E088(&turret->mWreckSound, &turret->mPlace, 0x7F);
        return;
    }
    f32 turn;
    const bool stunned = turret->mStunTime > 0.0f;
    if (stunned) {
        turn = 57.29578f * -turret->mPitch;
        LIMIT_TURN(turn, 20.0f);
        turret->mPitch += kDegree * turn;
    } else if (ObjectById(turret->mGun.mTarget.mObject)) {
        Vec3 ahead;
        PLACE_MUZZLE(turret, ahead);
        const WObject* const target = ObjectById(turret->mGun.mTarget.mObject);
        Vec3 to, flat, flatTo;
        if (turret->mGun.mShotSpeed > 0.0f) {
            PlacementLead(&target->mPlace, &turret->mMuzzle, &to, turret->mGun.mShotSpeed);
            VecSub(&to, &to, &turret->mMuzzle.mPos);
        } else {
            VecSub(&to, &target->mPlace.mPos, &turret->mMuzzle.mPos);
        }
        FLATTEN(&flat, &turret->mMuzzle.mAxis.z, &turret->mPlace.mAxis.y);
        fn_7FC90D50(&flat);
        FLATTEN(&flatTo, &to, &turret->mPlace.mAxis.y);
        fn_7FC90D50(&flatTo);
        turn = 0.5f * kPi * (1.0f - VecDot(&flat, &flatTo));
        fn_7FC8FC40(&flat, &flat, &flatTo);
        if (VecDot(&flat, &turret->mPlace.mAxis.y) < 0.0f) turn = -turn;
        LIMIT_TURN(turn, turret->mTurnRate);
        if (0.0f == turret->mLeastHeading && 0.0f == turret->mMostHeading) {
            if (turn > 0.0f && (turret->mHeading += turn) > kPi)
                turret->mHeading -= 2.0f * kPi;
            else if (turn < 0.0f && (turret->mHeading += turn) < -kPi)
                turret->mHeading += 2.0f * kPi;
        } else {
            if (turn > 0.0f && (turret->mHeading += turn) > turret->mMostHeading)
                turret->mHeading = turret->mMostHeading;
            else if (turn < 0.0f && (turret->mHeading += turn) < turret->mLeastHeading)
                turret->mHeading = turret->mLeastHeading;
        }

        FLATTEN(&flatTo, &to, &turret->mMuzzle.mAxis.x);
        fn_7FC90D50(&flatTo);
        turn = 90.0f * (1.0f - VecDot(&turret->mMuzzle.mAxis.z, &flatTo));
        fn_7FC8FC40(&flat, &turret->mMuzzle.mAxis.z, &flatTo);
        if (VecDot(&flat, &turret->mMuzzle.mAxis.x) > 0.0f) turn = -turn;
        LIMIT_TURN(turn, 90.0f);
        turn *= kDegree;
        if (0.0f == turret->mLeastPitch && 0.0f == turret->mMostPitch) {
            if (turn > 0.0f && (turret->mPitch += turn) > 0.5f * kPi)
                turret->mPitch = 0.5f * kPi;
            else if (turn < 0.0f && (turret->mPitch += turn) < 0.0f)
                turret->mPitch = 0.0f;
        } else {
            if (turn > 0.0f && (turret->mPitch += turn) > turret->mMostPitch)
                turret->mPitch = turret->mMostPitch;
            else if (turn < 0.0f && (turret->mPitch += turn) < turret->mLeastPitch)
                turret->mPitch = turret->mLeastPitch;
        }
    }

    Placement place = turret->mPlace;
    place.mPos = turret->mPivotPos;
    Face(turret)->Turning(&place, turret->mHeading, turret->mPitch);
    if (FAbs(turret->mHeading - turret->mLastHeading) > 0.5f * kDegree ||
        FAbs(turret->mPitch - turret->mLastPitch) > 0.5f * kDegree) {
        turret->mLastHeading = turret->mHeading;
        turret->mLastPitch = turret->mPitch;
        turret->mPoseChanged = 1;
        turn = turret->mHeading * turret->mHeadingFactor;
        fn_7FC99AC0(turret->mPose, turret->mHeadingAnim, turn < 0.0f ? 2.0f * kPi + turn : turn);
        turn = turret->mPitch * turret->mPitchFactor;
        fn_7FC99AC0(turret->mPose, turret->mPitchAnim, turn < 0.0f ? 2.0f * kPi + turn : turn);
    }
    AiObjectUpdate(turret);
}

void TurretUpdateAsleep(Turret* turret) {
    RaysMoveObject(turret, turret->mRays);
    if (turret->mDestroyed)
        fn_7FD4E088(&turret->mWreckSound, &turret->mPlace, 0x7F);
    else
        AiObjectUpdate(turret);
}

bool TurretX44(Turret*) { return true; }

s32 TurretSceneCue(Turret* turret, u32, u32 cue, u32, f32) {
    switch (s32(cue)) {
    case 0xFFFF:
        turret->mGun.mFireAsleep = 1;
        turret->mGun.mFireWait = 0.0f;
        break;
    }
    return 0;
}

void TurretPlaceMuzzle(Turret* turret) {
    Vec3 ahead;
    PLACE_MUZZLE(turret, ahead);
}

void TurretDraw(Turret* turret, s32 pass) {
    Mtx34 matrix;
    PlacementMatrix(&turret->mPlace, &matrix);
    fn_7FC8F9F0(&turret->mPivotPos, &matrix, &turret->mPivot);
    switch (pass) {
    case 0: ModelShadow(turret->mModel, &matrix, turret->xdc_, 1.0f); break;
    case 1: turret->xdc_ = ModelDraw(turret->mModel, 0, &matrix, 0, 0.0f); break;
    case 5: ModelDraw(turret->mModel, 0, &matrix, 0x4C0002, 0.0f); break;
    }
}

void TurretFire(WObject*, AiGun*) {}

bool TurretStunned(Turret* turret, HitInfo*) {
    AiSeekerForget(&turret->mGun);
    IonSparksAdd(turret->mId, 0, true);
    return true;
}

void TurretRecover(Turret*) {}

void PlanesMeet(Vec3* out, const Vec3* pointA, const Vec3* pointB, const Vec3* pointC, const Vec3* normalA,
                const Vec3* normalB, const Vec3* normalC) {
    f32 volume = normalA->x * normalB->y * normalC->z;
    volume += normalA->y * normalB->z * normalC->x;
    volume += normalA->z * normalB->x * normalC->y;
    volume -= normalC->x * normalB->y * normalA->z;
    volume -= normalC->y * normalB->z * normalA->x;
    volume -= normalC->z * normalB->x * normalA->y;
    const f32 a = VecDot(pointA, normalA);
    const f32 b = VecDot(pointB, normalB);
    const f32 c = VecDot(pointC, normalC);
    Vec3 bc, ca, ab;
    fn_7FC8FC40(&bc, normalB, normalC);
    fn_7FC8FC40(&ca, normalC, normalA);
    fn_7FC8FC40(&ab, normalA, normalB);
    VecScale(&bc, &bc, a);
    VecScale(&ca, &ca, b);
    VecScale(&ab, &ab, c);
    *out = bc;
    VecAdd(out, out, &ca);
    VecAdd(out, out, &ab);
    VecScale(out, out, 1.0f / volume);
}

static inline void BoneAt(Turret* turret, Placement* out, const Placement* origin, s32 bone) {
    fn_7FC99AE8(turret->mPose);
    ModelPoseFor(turret, turret->mModel);
    ModelBonePlace(out, turret->mModel, origin, bone);
}

void TurretFindPivot(Turret* turret, Vec3* out, s32 bone, s32 headingAnim, s32 pitchAnim) {
    Placement origin, front, side, up, sideUp;
    Vec3 flat, across, acrossSide;
    PlacementReset(&origin);
    fn_7FC99AC0(turret->mPose, headingAnim, 0.0f);
    fn_7FC99AC0(turret->mPose, pitchAnim, 0.0f);
    BoneAt(turret, &front, &origin, bone);
    fn_7FC99AC0(turret->mPose, headingAnim, 0.5f * kPi);
    fn_7FC99AC0(turret->mPose, pitchAnim, 0.0f);
    BoneAt(turret, &side, &origin, bone);
    fn_7FC99AC0(turret->mPose, headingAnim, 0.0f);
    fn_7FC99AC0(turret->mPose, pitchAnim, 0.5f * kPi * turret->mPitchFactor);
    BoneAt(turret, &up, &origin, bone);
    fn_7FC99AC0(turret->mPose, headingAnim, 0.5f * kPi);
    fn_7FC99AC0(turret->mPose, pitchAnim, 0.5f * kPi * turret->mPitchFactor);
    BoneAt(turret, &sideUp, &origin, bone);
    fn_7FC8FC40(&flat, &front.mAxis.z, &side.mAxis.z);
    fn_7FC90D50(&flat);
    fn_7FC8FC40(&across, &front.mAxis.z, &up.mAxis.z);
    fn_7FC90D50(&across);
    fn_7FC8FC40(&acrossSide, &side.mAxis.z, &sideUp.mAxis.z);
    fn_7FC90D50(&acrossSide);
    PlanesMeet(out, &front.mPos, &front.mPos, &sideUp.mPos, &flat, &across, &acrossSide);
}

s32 TurretDamage(Turret* turret, HitInfo* hit) {
    s32 left;
    if (turret->mHealth > 0)
        left = ObjectDamage(turret, hit);
    else
        left = -1;
    Face(turret)->HitEffect(hit);
    if (left == 0) {
        fn_7FD4E02C(&turret->mTurnSound);
        Face(turret)->DeathSound(hit);
        if (!Face(turret)->Wreck(hit)) {
            ObjectDelete(turret);
            return 0;
        }
        if (WObjectIs(turret, 0x29)) WObjectRemoveKind(turret, 0x29);
    } else {
        Face(turret)->HitSound(hit);
    }
    return left;
}

bool TurretRuin(Turret* turret, const char* model) {
    char name[80];
    turret->mDestroyed = 1;
    MarkWrecked(&const_cast<LevelObject*>(turret->mRecord)->mFlags);
    fn_7FD4E02C(&turret->mTurnSound);
    if (!model) {
        StrCopy(name, turret->mRecord->mModel);
        StrAppend(name, "dest");
        model = name;
    }
    if (!PackageExists(model)) return false;
    if (turret->mModel) ModelDelete(turret->mModel);
    turret->mModel = ModelNew(model, 0);
    ModelPoseFor(turret, turret->mModel);
    ModelSetShadow(turret->mModel, 0, kShadowDetailed | kShadowShared);
    AiObjectRemoveKinds(turret);
    turret->mGun.mBurst = 0;
    return true;
}

bool TurretWreck(Turret* turret, const HitInfo* hit) {
    Face(turret)->BlowUp(hit, nullptr);
    SetRecordFlag(turret, 0x200000);
    return false;
}

void TurretHitSound(Turret*, const HitInfo* hit) { fn_7FD50AFC(hit); }

void TurretDeathSound(Turret* turret, const HitInfo*) { fn_7FD50CF8(&turret->mPlace, 0x119, 0xFFFF); }

void TurretHitEffect(Turret* turret, const HitInfo* hit) {
    Placement place;
    Vec3 way;
    HIT_WAY(way, hit);
    PlacementAlong(&place, &way, &turret->mPlace);
    PlacementRotateAxis(&place, kAxisX, RandomFloatRange(-5.0f, 5.0f));
    PlacementRotateAxis(&place, kAxisZ, RandomFloatRange(-5.0f, 5.0f));
    HIT_POS(at, turret, hit);
    place.mPos = at;
    HitSparksStart(&place, kNoObject, 0.1f, 10.0f, 25.0f, 0.3f, 40.0f);
    ExplosionAdd(&place.mPos, false, true, 1.0f, 0.0f, 8.0f);
    if (RandomUpTo(100) < 40) {
        VecSub(&way, &gObjectCamera->mPlace.mPos, &place.mPos);
        fn_7FC90D50(&way);
        PlacementAlong(&place, &way, &turret->mPlace);
        HIT_POS(from, turret, hit);
        place.mPos = from;
        DebrisThrow(&place, RandomRange(1, 2), 10000.0f, 0.5f, 1.0f, 20.0f, 100.0f, 50.0f, 1.0f, 0.5f);
    }
}

static inline const Vec3* HitSpot(const RayHit* where, const Vec3* pos) { return where ? &where->mSpot : pos; }

void TurretBlowUp(Turret* turret, const HitInfo* hit, const Vec3* pos) {
    Placement place;
    Vec3 way;
    ObjectSphere sphere;
    turret->mTable->FindSphere(turret, &sphere);
    if (!pos) pos = &sphere.mCenter;
    fn_7FC7C718(GetId(turret), pos, true, true, 2.0f * sphere.mRadius, 0.1f * sphere.mRadius, 2.0f + RandomFloatUpTo(0.5f));
    fn_7FC7C910(turret->mId, pos, 5, 10, true, true, 0.5f * sphere.mRadius, sphere.mRadius, 1.5f * sphere.mRadius,
                0.4f * sphere.mRadius, 1.5f);
    const Vec3* const at = HitSpot(hit->mWhere, pos);
    VecSub(&way, &gObjectCamera->mPlace.mPos, at);
    fn_7FC90D50(&way);
    PlacementAlong(&place, &way, &turret->mPlace);
    DebrisThrow(&place, RandomRange(20, 30), 10000.0f, 1.0f, 2.0f, 20.0f, 100.0f, 50.0f, 1.0f, 0.5f);
}

// The compiler's form of destructors: how > 0 frees the memory as well.

Turret* TurretDelete(Turret* turret, s16 how) {
    if (turret) {
        SetTable(turret, 0x80, lbl_7FDCEFD0);
        fn_7FC99A08(turret->mPose, -1);
        CloseAi(reinterpret_cast<ObjectFront*>(turret));
        if (how > 0) WObjectFree(turret);
    }
    return turret;
}

IonCannon* IonCannonDelete(IonCannon* turret, s16 how) {
    if (turret) {
        SetTable(turret, 0x80, lbl_7FDCEF50);
        CloseTurret(reinterpret_cast<ObjectFront*>(turret));
        if (how > 0) WObjectFree(turret);
    }
    return turret;
}

bool IonCannonInit1(IonCannon* turret, LevelObject* record) { return IonCannonInit(turret, record, 1); }

void IonCannonTurning(IonCannon* turret, const Placement* place, f32 heading, f32 pitch) {
    fn_7FD4E278(&turret->mTurnSound, 0x11A, place, heading, pitch, 0.002f, 0.002f);
}

void IonCannonDraw(IonCannon* turret, s32 pass) {
    if (turret->mDestroyed) return;
    Mtx34 matrix;
    PlacementMatrix(&turret->mPlace, &matrix);
    fn_7FC8F9F0(&turret->mPivotPos, &matrix, &turret->mPivot);
    switch (pass) {
    case 0: ModelShadow(turret->mModel, &matrix, turret->xdc_, 1.0f); break;
    case 1: turret->xdc_ = ModelDraw(turret->mModel, 0, &matrix, 0, 0.0f); break;
    case 5: ModelDraw(turret->mModel, 0, &matrix, 0x4C0002, 0.0f); break;
    }
}

// Like PLACE_MUZZLE, with a call for the dot product.
static inline void ShowPose(Turret* turret) {
    if (!turret->mPoseChanged) return;
    fn_7FC99AE8(turret->mPose);
    ModelPoseFor(turret, turret->mModel);
    ModelBonePlace(&turret->mMuzzle, turret->mModel, &turret->mPlace, turret->mMuzzleBone);
    turret->mMuzzle.mPos = turret->mPlace.mPos;
    Vec3 ahead;
    VecScale(&ahead, &turret->mPlace.mAxis.y, fn_7FC35CE4(&turret->mPlace.mAxis.y, &turret->mMuzzle.mAxis.z));
    VecSub(&ahead, &turret->mMuzzle.mAxis.z, &ahead);
    VecAddScaled(&turret->mMuzzle.mPos, &turret->mMuzzle.mPos, &ahead, turret->mPivot.z);
    VecAddScaled(&turret->mMuzzle.mPos, &turret->mMuzzle.mPos, &turret->mPlace.mAxis.x, turret->mPivot.x);
    VecAddScaled(&turret->mMuzzle.mPos, &turret->mMuzzle.mPos, &turret->mPlace.mAxis.y, turret->mPivot.y);
    turret->mPoseChanged = 0;
}

void IonCannonUpdate(IonCannon* turret) {
    TurretUpdate(turret);
    s32 i;
    u32 recoiling = turret->mRecoiling;
    for (i = 0; recoiling; recoiling >>= 1, i++) {
        if (!(recoiling & 1)) continue;
        turret->mPoseChanged = 1;
        if ((turret->mRecoil[i] += 2.5f * gObjectDelta) >= 1.0f) {
            fn_7FC99AC0(turret->mPose, kIonRecoilAnims[turret->mVariant][i], 0.0f);
            turret->mRecoiling &= ~(1 << i);
        } else {
            fn_7FC99AC0(turret->mPose, kIonRecoilAnims[turret->mVariant][i], turret->mRecoil[i]);
        }
    }
    ShowPose(turret);
}

void IonCannonFire(WObject* object, AiGun* gun) {
    IonCannon* const turret = static_cast<IonCannon*>(object);
    s32 barrel = gun->mOrdered;
    if (gun->mShots & 1) barrel += 4;
    Placement muzzle;
    ModelBonePlace(&muzzle, turret->mModel, &turret->mPlace, kIonBarrels[turret->mVariant][barrel]);
    AiGunAim(&turret->mGun, &muzzle, nullptr);
    const WeaponData* const data = fn_7FC69078(9);
    WeaponFlash(GetId(turret), kIonBarrels[turret->mVariant][barrel], kBoltBlue, data);
    fn_7FC6EF8C(&muzzle, data->mWidth, data->mLength, gun->mShotSpeed, kBoltBlue, data->mDamage, GetId(turret), true,
                turret->mPlace.x3c_, 0.0f);
    fn_7FD512F8(0x118, &muzzle, 0);
    ShotFlashAdd(kBoltBlue, &muzzle.mPos, 255, 25.0f, 3000.0f);
    if (gun->mOrdered < 3) AiGunOrder(gun, 0.15f);
    turret->mRecoiling |= 1 << barrel;
    turret->mRecoil[barrel] = 0.0f;
}

void IonCannonDeathSound(IonCannon* turret, const HitInfo*) { fn_7FD50CF8(&turret->mPlace, 0x119, 0xFFFF); }

bool IonCannonWreck(IonCannon* turret, const HitInfo* hit) {
    Face(turret)->BlowUp(hit, nullptr);
    SetRecordFlag(turret, 0x200000);
    FireParams fire;
    FireParamsReset(&fire);
    fire.mSpeed = 16.0f;
    fire.mRate = 0.5f;
    fire.mRingFrom = 2.0f;
    fire.mRingTo = 17.0f;
    fire.mLife = 1.6f;
    fire.mSize = 22.0f;
    fire.mSpread = 6.0f;
    FireStart(&fire, &turret->mPlace, turret->mId, -1, false);
    fn_7FD4DFC8(&turret->mWreckSound, 0x11B, 0x7F, false, true);
    turret->mDestroyed = 1;
    return true;
}

SmallGun* SmallGunDelete(SmallGun* turret, s16 how) {
    if (turret) {
        SetTable(turret, 0x80, lbl_7FDCEE9C);
        CloseTurret(reinterpret_cast<ObjectFront*>(turret));
        if (how > 0) WObjectFree(turret);
    }
    return turret;
}

void SmallGunUpdate(SmallGun* turret) {
    TurretUpdate(turret);
    s32 i;
    u32 recoiling = turret->mRecoiling;
    for (i = 0; recoiling; recoiling >>= 1, i++) {
        if (!(recoiling & 1)) continue;
        turret->mPoseChanged = 1;
        if ((turret->mRecoil[i] += 2.5f * gObjectDelta) >= 1.0f) {
            fn_7FC99AC0(turret->mPose, kSmallGunRecoilAnims[turret->mVariant][i], 0.0f);
            turret->mRecoiling &= ~(1 << i);
        } else {
            fn_7FC99AC0(turret->mPose, kSmallGunRecoilAnims[turret->mVariant][i], turret->mRecoil[i]);
        }
    }
    ShowPose(turret);
}

void SmallGunFire(WObject* object, AiGun* gun) {
    SmallGun* const turret = static_cast<SmallGun*>(object);
    s32 barrel = 0;
    Placement muzzle;
    ModelBonePlace(&muzzle, turret->mModel, &turret->mPlace, kSmallGunBarrels[turret->mVariant][barrel]);
    AiGunAim(&turret->mGun, &muzzle, nullptr);
    const WeaponData* const data = fn_7FC69078(10);
    WeaponFlash(GetId(turret), kSmallGunBarrels[turret->mVariant][barrel], kBoltGreen, data);
    fn_7FC6EF8C(&muzzle, data->mWidth, data->mLength, gun->mShotSpeed, kBoltGreen, data->mDamage, GetId(turret), true,
                turret->mPlace.x3c_, 0.0f);
    fn_7FD512F8(0x11C, &muzzle, 0);
    ShotFlashAdd(kBoltGreen, &muzzle.mPos, 255, 15.0f, 3000.0f);
    if (gun->mOrdered < 1) AiGunOrder(gun, 0.15f);
    turret->mRecoiling |= 1 << barrel;
    turret->mRecoil[barrel] = 0.0f;
}

void SmallGunDeathSound(SmallGun* turret, const HitInfo*) { fn_7FD50CF8(&turret->mPlace, 0x11D, 0xFFFF); }

bool DeathStarTurretGetPoint(DeathStarTurret* turret, s32, Vec3* out) {
    if (turret->mDestroyed) return false;
    ModelBonePos(out, turret->mModel, &turret->mPlace, kDeathStarTurretPoints[turret->mVariant]);
    return true;
}

void DeathStarTurretTurning(DeathStarTurret* turret, const Placement* place, f32 heading, f32 pitch) {
    fn_7FD4E278(&turret->mTurnSound, 0x133, place, heading, pitch, 0.002f, 0.002f);
}

DeathStarTurret* DeathStarTurretDelete(DeathStarTurret* turret, s16 how) {
    if (turret) {
        SetTable(turret, 0x80, lbl_7FDCEDE8);
        CloseTurret(reinterpret_cast<ObjectFront*>(turret));
        if (how > 0) WObjectFree(turret);
    }
    return turret;
}

void DeathStarTurretUpdate(DeathStarTurret* turret) {
    TurretUpdate(turret);
    if (turret->mDestroyed) return;
    s32 i;
    u32 recoiling = turret->mRecoiling;
    for (i = 0; recoiling; recoiling >>= 1, i++) {
        if (!(recoiling & 1)) continue;
        turret->mPoseChanged = 1;
        if ((turret->mRecoil[i] += 2.5f * gObjectDelta) >= 1.0f) {
            turret->mRecoil[i] = 0.0f;
            turret->mRecoiling &= ~(1 << i);
        }
        fn_7FC99AC0(turret->mPose, kDeathStarTurrets[turret->mVariant].mRecoilAnims[i], turret->mRecoil[i]);
    }
    ShowPose(turret);
}

void DeathStarTurretFire(WObject* object, AiGun* gun) {
    DeathStarTurret* const turret = static_cast<DeathStarTurret*>(object);
    const s32 barrel = gun->mOrdered & 1;
    const s32 bone = barrel == 0 ? kDeathStarTurrets[turret->mVariant].mBarrels[0] : kDeathStarTurrets[turret->mVariant].mBarrels[1];
    Placement muzzle;
    ModelBonePlace(&muzzle, turret->mModel, &turret->mPlace, bone);
    AiGunAim(&turret->mGun, &muzzle, nullptr);
    const WeaponData* const data = fn_7FC69078(11);
    WeaponFlash(GetId(turret), bone, kBoltGreen, data);
    fn_7FC6EF8C(&muzzle, data->mWidth, data->mLength, gun->mShotSpeed, kBoltGreen, data->mDamage, GetId(turret), true,
                turret->mPlace.x3c_, 0.0f);
    fn_7FD51068(&muzzle);
    ShotFlashAdd(kBoltGreen, &muzzle.mPos, 255, 8.0f, 3000.0f);
    if (gun->mOrdered < 1) AiGunOrder(gun, 0.15f);
    turret->mRecoiling |= 1 << barrel;
    turret->mRecoil[barrel] = 0.0f;
}

bool DeathStarTurretWreck(DeathStarTurret* turret, const HitInfo* hit) {
    char model[80];
    Face(turret)->BlowUp(hit, nullptr);
    fn_80051498(model, "%s01", kDeathStarTurrets[turret->mVariant].mWreck);
    if (PackageExists(model))
        TurretRuin(turret, model);
    else
        TurretRuin(turret, kDeathStarTurrets[turret->mVariant].mWreck);
    turret->mDestroyed = 1;
    return true;
}

void DeathStarTurretDeathSound(DeathStarTurret* turret, const HitInfo*) { fn_7FD50CF8(&turret->mPlace, 0x131, 0xFFFF); }

bool DeathStar2TurretGetPoint(DeathStarTurret* turret, s32, Vec3* out) {
    if (turret->mDestroyed) return false;
    ModelBonePos(out, turret->mModel, &turret->mPlace, kDeathStar2TurretPoints[turret->mVariant]);
    return true;
}

void DeathStar2TurretTurning(DeathStarTurret* turret, const Placement* place, f32 heading, f32 pitch) {
    fn_7FD4E278(&turret->mTurnSound, 0x133, place, heading, pitch, 0.002f, 0.002f);
}

DeathStarTurret* DeathStar2TurretDelete(DeathStarTurret* turret, s16 how) {
    if (turret) {
        SetTable(turret, 0x80, lbl_7FDCED30);
        CloseTurret(reinterpret_cast<ObjectFront*>(turret));
        if (how > 0) WObjectFree(turret);
    }
    return turret;
}

void DeathStar2TurretUpdate(DeathStarTurret* turret) {
    TurretUpdate(turret);
    if (turret->mDestroyed) return;
    s32 i;
    u32 recoiling = turret->mRecoiling;
    for (i = 0; recoiling; recoiling >>= 1, i++) {
        if (!(recoiling & 1)) continue;
        turret->mPoseChanged = 1;
        if ((turret->mRecoil[i] += 2.5f * gObjectDelta) >= 1.0f) {
            turret->mRecoil[i] = 0.0f;
            turret->mRecoiling &= ~(1 << i);
        }
        fn_7FC99AC0(turret->mPose, kDeathStar2Turrets[turret->mVariant].mRecoilAnims[i], turret->mRecoil[i]);
    }
    ShowPose(turret);
}

void DeathStar2TurretFire(WObject* object, AiGun* gun) {
    DeathStarTurret* const turret = static_cast<DeathStarTurret*>(object);
    const s32 barrel = gun->mOrdered & 1;
    const s32 bone = barrel == 0 ? kDeathStar2Turrets[turret->mVariant].mBarrels[0] : kDeathStar2Turrets[turret->mVariant].mBarrels[1];
    Placement muzzle;
    ModelBonePlace(&muzzle, turret->mModel, &turret->mPlace, bone);
    AiGunAim(&turret->mGun, &muzzle, nullptr);
    const WeaponData* const data = fn_7FC69078(11);
    WeaponFlash(GetId(turret), bone, kBoltGreen, data);
    fn_7FC6EF8C(&muzzle, data->mWidth, data->mLength, gun->mShotSpeed, kBoltGreen, data->mDamage, GetId(turret), true,
                turret->mPlace.x3c_, 0.0f);
    fn_7FD51068(&muzzle);
    ShotFlashAdd(kBoltGreen, &muzzle.mPos, 255, 8.0f, 3000.0f);
    if (gun->mOrdered < 1) AiGunOrder(gun, 0.15f);
    turret->mRecoiling |= 1 << barrel;
    turret->mRecoil[barrel] = 0.0f;
}

bool DeathStar2TurretWreck(DeathStarTurret* turret, const HitInfo* hit) {
    Face(turret)->BlowUp(hit, nullptr);
    TurretRuin(turret, kDeathStar2Turrets[turret->mVariant].mWreck);
    turret->mDestroyed = 1;
    return true;
}

void DeathStar2TurretDeathSound(DeathStarTurret* turret, const HitInfo*) { fn_7FD50CF8(&turret->mPlace, 0x131, 0xFFFF); }

TurboLaserTurret* TurboLaserTurretDelete(TurboLaserTurret* turret, s16 how) {
    if (turret) {
        SetTable(turret, 0x80, lbl_7FDCEC78);
        CloseTurret(reinterpret_cast<ObjectFront*>(turret));
        if (how > 0) WObjectFree(turret);
    }
    return turret;
}

void TurboLaserTurretTurning(TurboLaserTurret* turret, const Placement* place, f32 heading, f32 pitch) {
    fn_7FD4E278(&turret->mTurnSound, 0x141, place, heading, pitch, 0.002f, 0.002f);
}

void TurboLaserTurretUpdate(TurboLaserTurret* turret) {
    TurretUpdate(turret);
    if (turret->mDestroyed) return;
    s32 i;
    u32 recoiling = turret->mRecoiling;
    for (i = 0; recoiling; recoiling >>= 1, i++) {
        if (!(recoiling & 1)) continue;
        turret->mPoseChanged = 1;
        if ((turret->mRecoil[i] += 2.5f * gObjectDelta) >= 1.0f) {
            turret->mRecoil[i] = 0.0f;
            turret->mRecoiling &= ~(1 << i);
        }
        fn_7FC99AC0(turret->mPose, kTurboLaserRecoilAnims[i], turret->mRecoil[i]);
    }
    ShowPose(turret);
}

void TurboLaserTurretFire(WObject* object, AiGun* gun) {
    TurboLaserTurret* const turret = static_cast<TurboLaserTurret*>(object);
    s32 barrel = 0;
    Placement muzzle;
    ModelBonePlace(&muzzle, turret->mModel, &turret->mPlace, kTurboLaserBarrels[barrel]);
    AiGunAim(&turret->mGun, &muzzle, nullptr);
    const WeaponData* const data = fn_7FC69078(12);
    WeaponFlash(GetId(turret), kTurboLaserBarrels[barrel], kBoltGreen, data);
    fn_7FC6EF8C(&muzzle, data->mWidth, data->mLength, gun->mShotSpeed, kBoltGreen, data->mDamage, GetId(turret), true,
                turret->mPlace.x3c_, 0.0f);
    if (!turret->mSilent) fn_7FD512F8(0x13F, &muzzle, 0);
    ShotFlashAdd(kBoltGreen, &muzzle.mPos, 255, 14.0f, 3000.0f);
    turret->mRecoiling |= 1 << barrel;
    turret->mRecoil[barrel] = 0.0f;
}

void TurboLaserTurretDeathSound(TurboLaserTurret* turret, const HitInfo*) {
    if (!turret->mSilent) fn_7FD50CF8(&turret->mPlace, 0x140, 0xFFFF);
}

s32 DeathStar2TurretFindPoint(DeathStarTurret*, const Vec3*, const Vec3*) { return 0; }

s32 DeathStarTurretFindPoint(DeathStarTurret*, const Vec3*, const Vec3*) { return 0; }

// ---- What makes them and takes them away

bool gIonCannonPivotKnown;          // worked out once for all of a kind
bool gSmallGunPivotKnown;
bool gDeathStarPivotKnown[3];
bool gDeathStar2PivotKnown[3];
bool gTurboLaserPivotKnown;
Vec3 gIonCannonPivot;
Vec3 gSmallGunPivot;
Vec3 gDeathStarPivots[3];
Vec3 gDeathStar2Pivots[3];
Vec3 gTurboLaserPivot;

static inline void Destroy(Turret* turret) {
    fn_7FD4E02C(&turret->mTurnSound);
    fn_7FD4E02C(&turret->mWreckSound);
    if (!turret->mPart) {
        RaysRemoveObject(turret->mRays);
        if (turret->mModel) {
            ModelDelete(turret->mModel);
            turret->mModel = 0;
        }
    }
    AiObjectDestroy(turret);
}

void fn_7FD8E184(Turret* turret) { Destroy(turret); }

bool fn_7FD8E1F0(Turret* turret, LevelObject* record, const char* model, const char* wreck, bool part, bool solid) {
    turret->mDestroyed = (record->mFlags & 0x80000) != 0;
    turret->mPart = part;
    if (!turret->mPart) {
        WObjectAddKind(turret, 9);
        WObjectAddKind(turret, 8);
        WObjectAddKind(turret, 0x22);
        if (solid) WObjectAddKind(turret, 0x34);
        WObjectAddKind(turret, RangeKind(record->mFlags));
    }
    PlacementReset(&turret->mPlace);
    if (!turret->mPart && !turret->mDestroyed) {
        LevelHealth* const health = LevelObjectHealthPart(record);
        if (health && health->mIonShield == 0) {
            health->mIonShield = 150;
            health->mStunTime = 10.0f;
        }
    }
    AiObjectInit(turret, turret, record);
    if (turret->mDestroyed) turret->mHealth = 0;
    AiGunInit(&turret->mGun, turret, -1, record, 0);
    turret->mGun.mFire = TurretFire;
    turret->mGun.mPlace = &turret->mMuzzle;
    AiObjectAddGun(turret, &turret->mGun);
    turret->mHeading = turret->mLastHeading = 0.0f;
    turret->mPitch = turret->mLastPitch = 0.0f;
    turret->mHeadingAnim = -1;
    turret->mPitchAnim = -1;
    turret->mMuzzleBone = -1;
    turret->mTurnRate = 45.0f;
    turret->mLeastHeading = 0.0f;
    turret->mMostHeading = 0.0f;
    turret->mLeastPitch = 0.0f;
    turret->mMostPitch = 0.0f;
    turret->mPitchFactor = 1.0f;
    turret->mHeadingFactor = 1.0f;
    if (!turret->mPart) {
        if (!turret->mDestroyed) {
            switch (turret->mSide) {
            case 2:
                AiObjectAddKinds(turret, record, 1, 0, 2, false);
                WObjectAddKind(turret, 0x29);
                break;
            case 1:
                AiObjectAddKinds(turret, record, 1, 1, 1, false);
                WObjectAddKind(turret, 0x2A);
                break;
            }
            turret->mFlags |= 0x10000;
            turret->mModel = ModelNew(model, 0);
            ModelPoseFor(turret, turret->mModel);
            const ModelAnim* const anim = static_cast<const ModelAnim*>(LevelFindAnimation(model, nullptr));
            if (anim) BonePoseInit(turret->mPose, turret, turret->mModel, anim);
        } else {
            turret->mModel = ModelNew(wreck, 0);
            ModelPoseFor(turret, turret->mModel);
            turret->mGun.mBurst = 0;
        }
        turret->mRays = RaysAddObject(turret);
        if (solid) ModelSetShadow(turret->mModel, 0, kShadowDetailed | kShadowShared);
    } else {
        const ModelAnim* const anim = static_cast<const ModelAnim*>(LevelFindAnimation(model, nullptr));
        if (anim) BonePoseInit(turret->mPose, turret, turret->mModel, anim);
    }
    turret->mPivotPos = turret->mPlace.mPos;
    return true;
}

bool IonCannonLoad(LevelObject* record) {
    gIonCannonPivotKnown = false;
    record->mFlags |= 4;
    return false;
}

struct NewIonCannon : NewTurret {
    TABLE(NewIonCannon)
    u8 x348_[0x28];

    NewIonCannon() { SET_TABLE(lbl_7FDCEF50); }
};
WObject* IonCannonNew() {
    NewIonCannon* const turret = new NewIonCannon;
    return reinterpret_cast<WObject*>(turret);
}

void IonCannonDestroy(IonCannon* turret) {
    Destroy(turret);
    DeleteObject(turret);
}

bool IonCannonInit(IonCannon* turret, LevelObject* record, s32 variant) {
    turret->mSide = 2;
    static_cast<LevelTurret*>(record)->mSight.mAngle = 180.0f;
    static_cast<LevelGun*>(record)->mShotSpeed = 1000.0f;
    turret->mVariant = variant;
    if (!fn_7FD8E1F0(turret, record, record->mModel, nullptr, false, true)) {
        ObjectDelete(turret);
        return false;
    }
    if (!gIonCannonPivotKnown) {
        gIonCannonPivotKnown = true;
        Vec3 pivot, other;
        if (variant == 0) {
            TurretFindPivot(turret, &pivot, 10, 4, 8);
            TurretFindPivot(turret, &other, 12, 4, 8);
        } else {
            TurretFindPivot(turret, &pivot, 10, 4, 8);
            TurretFindPivot(turret, &other, 12, 4, 8);
        }
        VecAdd(&pivot, &pivot, &other);
        VecScale(&gIonCannonPivot, &pivot, 0.5f);
    }
    turret->mPivot = gIonCannonPivot;
    if (variant == 0) {
        turret->mHeadingAnim = 4;
        turret->mPitchAnim = 8;
        turret->mMuzzleBone = 10;
    } else {
        turret->mHeadingAnim = 4;
        turret->mPitchAnim = 8;
        turret->mMuzzleBone = 10;
    }
    turret->mGun.mFire = IonCannonFire;
    turret->mGun.mShotSpeed = static_cast<LevelGun*>(record)->mShotSpeed;
    turret->mRecoiling = 0;
    turret->mTurnRate = 0.017453292f * static_cast<LevelGun*>(record)->mTurnRate;
    turret->mLeastHeading = -0.9599311f;
    turret->mMostHeading = 0.9599311f;
    return true;
}

bool SmallGunLoad(LevelObject* record) {
    gSmallGunPivotKnown = false;
    record->mFlags |= 4;
    return false;
}

struct NewSmallGun : NewTurret {
    TABLE(NewSmallGun)
    u8 x348_[0x28];

    NewSmallGun() { SET_TABLE(lbl_7FDCEE9C); }
};
WObject* SmallGunNew() {
    NewSmallGun* const turret = new NewSmallGun;
    return reinterpret_cast<WObject*>(turret);
}

void SmallGunDestroy(SmallGun* turret) {
    Destroy(turret);
    DeleteObject(turret);
}

bool SmallGunInit(SmallGun* turret, LevelObject* record, s32 variant) {
    turret->mSide = 2;
    static_cast<LevelTurret*>(record)->mSight.mAngle = 180.0f;
    turret->mVariant = variant;
    if (!fn_7FD8E1F0(turret, record, record->mModel, nullptr, false, true)) {
        ObjectDelete(turret);
        return false;
    }
    if (variant == 0) {
        turret->mHeadingAnim = 4;
        turret->mPitchAnim = 12;
        turret->mMuzzleBone = 3;
    } else {
        turret->mHeadingAnim = 4;
        turret->mPitchAnim = 12;
        turret->mMuzzleBone = 3;
    }
    if (!gSmallGunPivotKnown) {
        gSmallGunPivotKnown = true;
        TurretFindPivot(turret, &gSmallGunPivot, turret->mMuzzleBone, turret->mHeadingAnim, turret->mPitchAnim);
    }
    turret->mPivot = gSmallGunPivot;
    turret->mGun.mFire = SmallGunFire;
    turret->mGun.mShotSpeed = static_cast<LevelGun*>(record)->mShotSpeed;
    turret->mRecoiling = 0;
    turret->mTurnRate = 0.017453292f * static_cast<LevelGun*>(record)->mTurnRate;
    return true;
}

bool SmallGunInit1(SmallGun* turret, LevelObject* record) { return SmallGunInit(turret, record, 1); }

bool DeathStarTurretLoad(LevelObject*) {
    gDeathStarPivotKnown[0] = gDeathStarPivotKnown[1] = gDeathStarPivotKnown[2] = false;
    return false;
}

struct NewDeathStarTurret : NewTurret {
    TABLE(NewDeathStarTurret)
    u8 x348_[0x10];

    NewDeathStarTurret() { SET_TABLE(lbl_7FDCEDE8); }
};
WObject* DeathStarTurretNew() {
    NewDeathStarTurret* const turret = new NewDeathStarTurret;
    return reinterpret_cast<WObject*>(turret);
}

void DeathStarTurretDestroy(DeathStarTurret* turret) {
    LevelObjectSleep(const_cast<LevelObject*>(turret->mRecord), turret, nullptr);
    Destroy(turret);
    DeleteObject(turret);
}

bool DeathStarTurretInit(DeathStarTurret* turret, LevelObject* record) {
    turret->mSide = 2;
    static_cast<LevelTurret*>(record)->mSight.mAngle = 180.0f;
    turret->mVariant = static_cast<LevelDeathStarTurret*>(record)->mVariant;
    if (!fn_7FD8E1F0(turret, record, kDeathStarTurrets[turret->mVariant].mModel, kDeathStarTurrets[turret->mVariant].mWreck, false, true)) {
        ObjectDelete(turret);
        return false;
    }
    if (!gDeathStarPivotKnown[turret->mVariant]) {
        gDeathStarPivotKnown[turret->mVariant] = true;
        Vec3 pivot, other;
        TurretFindPivot(turret, &pivot, kDeathStarTurrets[turret->mVariant].mBarrels[0], kDeathStarTurrets[turret->mVariant].mHeadingAnim,
                        kDeathStarTurrets[turret->mVariant].mPitchAnim);
        TurretFindPivot(turret, &other, kDeathStarTurrets[turret->mVariant].mBarrels[1], kDeathStarTurrets[turret->mVariant].mHeadingAnim,
                        kDeathStarTurrets[turret->mVariant].mPitchAnim);
        VecAdd(&pivot, &pivot, &other);
        VecScale(&gDeathStarPivots[turret->mVariant], &pivot, 0.5f);
    }
    turret->mPivot = gDeathStarPivots[turret->mVariant];
    turret->mHeadingAnim = kDeathStarTurrets[turret->mVariant].mHeadingAnim;
    turret->mPitchAnim = kDeathStarTurrets[turret->mVariant].mPitchAnim;
    turret->mMuzzleBone = kDeathStarTurrets[turret->mVariant].mBarrels[0];
    turret->mGun.mFire = DeathStarTurretFire;
    turret->mGun.mShotSpeed = static_cast<LevelDeathStarTurret*>(record)->mShotSpeed;
    turret->mRecoiling = 0;
    turret->mTurnRate = 0.017453292f * static_cast<LevelDeathStarTurret*>(record)->mTurnRate;
    turret->mLeastPitch = 0.0f;
    turret->mMostPitch = 0.7853982f;
    turret->mPitchFactor = -1.0f;
    LevelObjectAwake(record, turret, 0.0f);
    return true;
}

bool DeathStar2TurretLoad(LevelObject*) {
    gDeathStar2PivotKnown[0] = gDeathStar2PivotKnown[1] = gDeathStar2PivotKnown[2] = false;
    return false;
}

struct NewDeathStar2Turret : NewTurret {
    TABLE(NewDeathStar2Turret)
    u8 x348_[0x10];

    NewDeathStar2Turret() { SET_TABLE(lbl_7FDCED30); }
};
WObject* DeathStar2TurretNew() {
    NewDeathStar2Turret* const turret = new NewDeathStar2Turret;
    return reinterpret_cast<WObject*>(turret);
}

void DeathStar2TurretDestroy(DeathStarTurret* turret) {
    LevelObjectSleep(const_cast<LevelObject*>(turret->mRecord), turret, nullptr);
    Destroy(turret);
    DeleteObject(turret);
}

bool DeathStar2TurretInit(DeathStarTurret* turret, LevelObject* record) {
    turret->mSide = 2;
    static_cast<LevelTurret*>(record)->mSight.mAngle = 180.0f;
    turret->mVariant = static_cast<LevelDeathStarTurret*>(record)->mVariant;
    if (!fn_7FD8E1F0(turret, record, kDeathStar2Turrets[turret->mVariant].mModel, kDeathStar2Turrets[turret->mVariant].mWreck, false, false)) {
        ObjectDelete(turret);
        return false;
    }
    turret->mPitchFactor = -1.0f;
    if (!gDeathStar2PivotKnown[turret->mVariant]) {
        gDeathStar2PivotKnown[turret->mVariant] = true;
        Vec3 pivot, other;
        TurretFindPivot(turret, &pivot, kDeathStar2Turrets[turret->mVariant].mBarrels[0], kDeathStar2Turrets[turret->mVariant].mHeadingAnim,
                        kDeathStar2Turrets[turret->mVariant].mPitchAnim);
        TurretFindPivot(turret, &other, kDeathStar2Turrets[turret->mVariant].mBarrels[1], kDeathStar2Turrets[turret->mVariant].mHeadingAnim,
                        kDeathStar2Turrets[turret->mVariant].mPitchAnim);
        VecAdd(&pivot, &pivot, &other);
        VecScale(&gDeathStar2Pivots[turret->mVariant], &pivot, 0.5f);
    }
    turret->mPivot = gDeathStar2Pivots[turret->mVariant];
    turret->mHeadingAnim = kDeathStar2Turrets[turret->mVariant].mHeadingAnim;
    turret->mPitchAnim = kDeathStar2Turrets[turret->mVariant].mPitchAnim;
    turret->mMuzzleBone = kDeathStar2Turrets[turret->mVariant].mBarrels[0];
    turret->mGun.mFire = DeathStar2TurretFire;
    turret->mGun.mShotSpeed = static_cast<LevelDeathStarTurret*>(record)->mShotSpeed;
    turret->mRecoiling = 0;
    turret->mTurnRate = 0.017453292f * static_cast<LevelDeathStarTurret*>(record)->mTurnRate;
    turret->mLeastPitch = 0.0f;
    turret->mMostPitch = 0.7853982f;
    turret->mPitchFactor = -1.0f;
    LevelObjectAwake(record, turret, 0.0f);
    return true;
}

bool TurboLaserTurretLoad(LevelObject*) {
    gTurboLaserPivotKnown = false;
    return false;
}

struct NewTurboLaserTurret : NewTurret {
    TABLE(NewTurboLaserTurret)
    u8 x348_[0xc];

    NewTurboLaserTurret() { SET_TABLE(lbl_7FDCEC78); }
};
WObject* TurboLaserTurretNew() {
    NewTurboLaserTurret* const turret = new NewTurboLaserTurret;
    return reinterpret_cast<WObject*>(turret);
}

void TurboLaserTurretDestroy(TurboLaserTurret* turret) {
    Destroy(turret);
    DeleteObject(turret);
}

bool TurboLaserTurretInit(TurboLaserTurret* turret, LevelObject* record) {
    turret->mSide = 2;
    static_cast<LevelTurret*>(record)->mSight.mAngle = 180.0f;
    if (!fn_7FD8E1F0(turret, record, "gfxTurboLaser", nullptr, false, true)) {
        ObjectDelete(turret);
        return false;
    }
    turret->mHeadingAnim = 4;
    turret->mPitchAnim = 8;
    turret->mMuzzleBone = 3;
    if (!gTurboLaserPivotKnown) {
        gTurboLaserPivotKnown = true;
        TurretFindPivot(turret, &gTurboLaserPivot, turret->mMuzzleBone, turret->mHeadingAnim, turret->mPitchAnim);
    }
    turret->mPivot = gTurboLaserPivot;
    turret->mGun.mFire = TurboLaserTurretFire;
    turret->mGun.mShotSpeed = static_cast<LevelGun*>(record)->mShotSpeed;
    turret->mRecoiling = 0;
    turret->mTurnRate = 0.017453292f * static_cast<LevelGun*>(record)->mTurnRate;
    turret->mLeastPitch = 0.0f;
    turret->mMostPitch = 0.7853982f;
    turret->mPitchFactor = -1.0f;
    turret->mDestroyed = 0;
    turret->mSilent = 0;
    return true;
}
