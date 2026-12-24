#include "Game/Ai.hpp"

#include "Engine/Math.hpp"
#include "Engine/Placement.hpp"
#include "Game/Game.hpp"
#include "Game/ObjectRegistry.hpp"
#include "Game/Progress.hpp"
#include "Game/Targeting.hpp"
#include "System/Memory.hpp"
#include "System/Random.hpp"

enum {
    kNumTurns = 8,
    kUnlockFastGuns = 0x200         // of Progress::mUnlocks, a guess: other objects fire three times as often
};
const ObjectId kNoTarget = 0xFFFFFFFF;

u16 gSeekerTurns[kNumTurns];
u16 gGunTurns[kNumTurns];

void AiSeekerInit(AiSeeker* seeker, WObject* object, s32 bone, const LevelObject* record, s32 which) {
    seeker->mObject = object;
    seeker->mBone = s16(bone);
    seeker->mPlace = nullptr;
    AiSeekerForget(seeker);
    AiSeekerClear(seeker);
    seeker->mLeastWait = 0.5f;
    seeker->mMostWait = 3.0f;
    seeker->mSight = nullptr;
    seeker->mSecondSight = nullptr;
    int best = 0;                       // the turn that the fewest have so far
    for (int i = 1; i < kNumTurns; i++) {
        if (gSeekerTurns[i] < gSeekerTurns[best]) best = i;
    }
    gSeekerTurns[best]++;
    seeker->mTurn = best;

    switch (which) {
    default: {
        const LevelSight* sight;
        if (record && (sight = static_cast<const LevelSight*>(LevelObjectSight(record))) != nullptr) {
            seeker->mWidth = 1.0f;
            seeker->mCosine = fn_80053884(0.017453292f * sight->mAngle);
            seeker->mRange = sight->mRange;
            AiSeekerSetSight(seeker, sight->mKinds);
            seeker->mSight = sight;
        } else {
            seeker->mWidth = 1.0f;
            seeker->mCosine = 0.70710677f;
            seeker->mRange = 1000.0f;
        }
        break;
    }
    case 1: {
        const LevelSight* sight;
        if (record && (sight = static_cast<const LevelSight*>(fn_7FC21BF8(record))) != nullptr) {
            seeker->mWidth = 1.0f;
            seeker->mCosine = fn_80053884(0.017453292f * sight->mAngle);
            seeker->mRange = sight->mRange;
            AiSeekerSetSight(seeker, sight->mKinds);
            seeker->mSecondSight = sight;
        } else {
            seeker->mWidth = 1.0f;
            seeker->mCosine = 0.70710677f;
            seeker->mRange = 1000.0f;
        }
        break;
    }
    }
}

void AiSeekerNewSide(AiSeeker* seeker) {
    AiSeekerClear(seeker);
    if (seeker->mSight) AiSeekerSetSight(seeker, seeker->mSight->mKinds);
    if (seeker->mSecondSight) AiSeekerSetSight(seeker, seeker->mSecondSight->mKinds);
}

bool AiSeekerAddKind(AiSeeker* seeker, s32 kind) {
    s32 i;
    for (i = 0; i < AiSeeker::kMostKinds && seeker->mKinds[i] != kNumObjectKinds; i++) {
        if (seeker->mKinds[i] == kind) return true;
    }
    if (i >= AiSeeker::kMostKinds) return false;
    seeker->mKinds[i] = kind;
    seeker->mKinds[i + 1] = kNumObjectKinds;
    if (kind == kKindSide1Air) seeker->mPlayerFirst = true;
    return true;
}

bool AiSeekerAddTarget(AiSeeker* seeker, const MissileTarget* target) {
    s32 i;
    for (i = 0; i < AiSeeker::kMostTargets && seeker->mTargets[i].mObject != kNoTarget; i++) {}
    if (i >= AiSeeker::kMostTargets) return false;
    seeker->mTargets[i] = *target;
    seeker->mTargets[i + 1].mObject = kNoTarget;
    return true;
}

bool AiSeekerSetSight(AiSeeker* seeker, u32 kinds) {
    s32 air;
    s32 ground;
    s32 third;
    switch (seeker->mObject->mSide) {
    case 1:
        air = kKindSide2Air;
        ground = kKindSide2Ground;
        third = kKindSide2Third;
        break;
    case 2:
        air = kKindSide1Air;
        ground = kKindSide1Ground;
        third = kKindSide1Third;
        break;
    default:
        air = kNumObjectKinds;
        ground = kNumObjectKinds;
        third = kNumObjectKinds;
        break;
    }
    switch (kinds) {
    case kSightAll:
        if (!AiSeekerAddKind(seeker, air)) return false;
        if (!AiSeekerAddKind(seeker, ground)) return false;
        if (!AiSeekerAddKind(seeker, third)) return false;
        break;
    case kSightAllAndSide3:
        if (!AiSeekerAddKind(seeker, air)) return false;
        if (!AiSeekerAddKind(seeker, ground)) return false;
        if (!AiSeekerAddKind(seeker, third)) return false;
        if (!AiSeekerAddKind(seeker, kKindSide3)) return false;
        break;
    case kSightClass0:
        if (!AiSeekerAddKind(seeker, air)) return false;
        break;
    case kSightClass1:
        if (!AiSeekerAddKind(seeker, ground)) return false;
        break;
    case kSightClass2:
        if (!AiSeekerAddKind(seeker, third)) return false;
        break;
    case kSightClasses01:
        if (!AiSeekerAddKind(seeker, air)) return false;
        if (!AiSeekerAddKind(seeker, ground)) return false;
        break;
    case kSightClasses02:
        if (!AiSeekerAddKind(seeker, air)) return false;
        if (!AiSeekerAddKind(seeker, third)) return false;
        break;
    case kSightClasses12:
        if (!AiSeekerAddKind(seeker, ground)) return false;
        if (!AiSeekerAddKind(seeker, third)) return false;
        break;
    case kSightSide3:
        if (!AiSeekerAddKind(seeker, kKindSide3)) return false;
        break;
    case kSightNothing: break;
    }
    return true;
}

void AiSeekerClear(AiSeeker* seeker) {
    seeker->mKinds[0] = kNumObjectKinds;
    seeker->mTargets[0].mObject = kNoTarget;
    seeker->mPlayerFirst = false;
    seeker->mTarget.mObject = kNoTarget;
    seeker->mWait = 0.0f;
    seeker->mOnPlayer = false;
}

void AiSeekerForget(AiSeeker* seeker) {
    seeker->mTarget.mObject = kNoTarget;
    seeker->mWait = 0.0f;
    seeker->mOnPlayer = false;
}

static inline ObjectId PlayerCraft() {
    KindWalk walk;
    return ObjectsFirst(1, &walk);
}

bool AiSeekerUpdate(AiSeeker* seeker, f32 dt) {
    if (seeker->mOnPlayer && PlayerCraft() == kNoTarget) AiSeekerForget(seeker);
    if (seeker->mTarget.mObject != kNoTarget) {
        WObject* object = ObjectById(seeker->mTarget.mObject);
        Vec3 point;
        if (object && (seeker->mTarget.mPoint == -1 || object->mTable->GetPoint(object, seeker->mTarget.mPoint, &point))) {
            seeker->mWait -= dt;
            if (seeker->mWait > 0.0f || (gGame.mFrame % u32(kNumTurns)) != seeker->mTurn) return true;
        }
        seeker->mTarget.mObject = kNoTarget;
    }
    if ((gGame.mFrame % u32(kNumTurns)) != seeker->mTurn) return false;
    Placement bone;
    const Placement* place;
    if (seeker->mPlace) {
        place = seeker->mPlace;
    } else if (seeker->mBone != -1) {
        ModelBonePlace(&bone, seeker->mObject->mModel, &seeker->mObject->mPlace, seeker->mBone);
        place = &bone;
    } else {
        place = &seeker->mObject->mPlace;
    }
    Vec3 dir;
    ObjectSearch search;
    search.mHow = 0x100;
    search.mWidth = seeker->mWidth;
    search.mCosine = seeker->mCosine;
    search.mNear = 0.0f;
    VecScale(&dir, &place->mAxis.z, seeker->mRange);
    MissileTarget found[10];
    s32 count = TargetsFindAmong(found, 10, place, &dir, &search, seeker->mTargets);
    if (count == 0) {
        count = TargetsFind(found, 10, place, &dir, &search, seeker->mKinds);
        if (count == 0) {
            seeker->mWait = 0.001f * RandomUpTo(100);
            return false;
        }
    }
    if (seeker->mPlayerFirst) {
        KindWalk walk;
        const ObjectId id = ObjectsFirst(1, &walk);
        if (id != kNoTarget && found[0].mObject != id) {
            for (s32 i = 1; i < count; i++) {
                if (id == found[i].mObject) {
                    found[i] = found[0];
                    found[0].mObject = id;
                    found[0].mPoint = -1;
                    break;
                }
            }
        }
        seeker->mTarget = found[0];
        if (seeker->mTarget.mObject == id) {
            seeker->mOnPlayer = true;
            seeker->mWait = 5.0f;
            return true;
        }
    }
    seeker->mTarget = found[0];
    Vec3 way;
    VecSub(&way, &ObjectPlace(seeker->mTarget.mObject)->mPos, &place->mPos);
    const f32 part = fn_7FC90A9C(&way) / seeker->mRange;
    if (part < 1.0f)
        seeker->mWait = FClamp((1.0f - part) * seeker->mMostWait, seeker->mLeastWait, seeker->mMostWait);
    else
        seeker->mWait = seeker->mLeastWait;
    return true;
}

bool AiSeekerNear(AiSeeker* seeker, MissileTarget* out) {
    Placement bone;
    const Placement* place;
    if (seeker->mBone != -1) {
        ModelBonePlace(&bone, seeker->mObject->mModel, &seeker->mObject->mPlace, seeker->mBone);
        place = &bone;
    } else {
        place = &seeker->mObject->mPlace;
    }
    if (TargetsNearAmong(out, 1, place, seeker->mTargets) == 0 && TargetsNear(out, 1, place, seeker->mKinds) == 0) return false;
    return true;
}

void AiSeekersReset() { MemSet(gSeekerTurns, 0, sizeof(gSeekerTurns)); }

bool AiSeekerPoint(const AiSeeker* seeker, Vec3* out) {
    const s32 point = seeker->mTarget.mPoint;
    if (point == -1) return false;
    WObject* object = ObjectById(seeker->mTarget.mObject);
    if (object) return object->mTable->GetPoint(object, point, out);
    return false;
}

void AiGunInit(AiGun* gun, WObject* object, s32 bone, const LevelObject* record, s32 which) {
    AiSeekerInit(gun, object, bone, record, which);
    gun->mShots = 0;
    gun->mOrdered = 0;
    gun->mFireWait = 0.0f;
    gun->mRandom = 0.5f;
    gun->mShotSpeed = 0.0f;
    gun->mAmmo = -1;
    gun->mWhich = which;
    gun->mFireAsleep = 0;
    int best = 0;
    for (int i = 1; i < kNumTurns; i++) {
        if (gGunTurns[i] < gGunTurns[best]) best = i;
    }
    gGunTurns[best]++;
    gun->mFireTurn = best;

    switch (gun->mWhich) {
    default: {
        const LevelSight* sight;
        if (record && (sight = static_cast<const LevelSight*>(LevelObjectSight(record))) != nullptr) {
            gun->mFireCosine = fn_80053884(0.017453292f * sight->mFireAngle);
            gun->mFireRange = sight->mFireRange;
            gun->mBurst = sight->mBurst;
            gun->mShotWait = sight->mShotWait;
            gun->mBurstWait = sight->mBurstWait;
            gun->mMostTurn = 0.017453292f * sight->mMostTurn;
            if (gProgress.mUnlocks & kUnlockFastGuns) {
                gun->mBurstWait *= 0.33f;
                gun->mShotWait *= 0.33f;
            }
        } else {
            gun->mFireCosine = fn_80053884(0.2617994f);
            gun->mFireRange = 1000.0f;
            gun->mFire = nullptr;
            gun->mBurst = 1;
            gun->mShotWait = 0.0f;
            gun->mBurstWait = 0.0f;
            gun->mMostTurn = 0.0f;
        }
        break;
    }
    case 1: {
        const LevelSight* sight;
        if (record && (sight = static_cast<const LevelSight*>(fn_7FC21BF8(record))) != nullptr) {
            gun->mFireCosine = fn_80053884(0.017453292f * sight->mFireAngle);
            gun->mFireRange = sight->mFireRange;
            gun->mBurst = sight->mBurst;
            gun->mShotWait = sight->mShotWait;
            gun->mBurstWait = sight->mBurstWait;
            gun->mMostTurn = 0.017453292f * sight->mMostTurn;
            gun->mAmmo = sight->mAmmo;
        } else {
            gun->mFireCosine = fn_80053884(0.2617994f);
            gun->mFireRange = 1000.0f;
            gun->mFire = nullptr;
            gun->mBurst = 1;
            gun->mShotWait = 0.0f;
            gun->mBurstWait = 0.0f;
            gun->mMostTurn = 0.0f;
        }
        break;
    }
    }
}

bool AiGunUpdate(AiGun* gun, f32 dt) {
    f32 rangeSq;
    f32 nearest = 20.0f;
    if (gun->mObject->mFlags & kObjectAsleep) return AiGunUpdateAsleep(gun, dt);
    if (gun->mBurst == 0) return false;
    AiSeekerUpdate(gun, dt);
    gun->mFireWait -= dt;
    if (gun->mShots || gun->mOrdered) {
        if (gun->mFireWait <= 0.0f) {
            AiGunShoot(gun);
            return true;
        }
        return false;
    }
    if (gun->mTarget.mObject == kNoTarget) return false;
    if ((gGame.mFrame % u32(kNumTurns)) != gun->mFireTurn) return false;
    Placement bone;
    const Placement* place;
    if (gun->mPlace) {
        place = gun->mPlace;
    } else if (gun->mBone != -1) {
        ModelBonePlace(&bone, gun->mObject->mModel, &gun->mObject->mPlace, gun->mBone);
        place = &bone;
    } else {
        place = &gun->mObject->mPlace;
    }
    Placement point;
    const Placement* target;
    if (gun->mTarget.mPoint != -1) {
        WObject* object = ObjectById(gun->mTarget.mObject);
        point = object->mPlace;
        object->mTable->GetPoint(object, gun->mTarget.mPoint, &point.mPos);
        target = &point;
    } else {
        target = ObjectPlace(gun->mTarget.mObject);
    }
    Vec3 way;
    Vec3 dir;
    VecScale(&dir, &place->mAxis.z, gun->mFireRange);
    rangeSq = gun->mFireRange * gun->mFireRange;
    if (gun->mShotSpeed > 0.0f) {
        PlacementLead(target, place, &way, gun->mShotSpeed);
        VecSub(&way, &way, &place->mPos);
    } else {
        VecSub(&way, &target->mPos, &place->mPos);
    }
    const f32 distanceSq = VecDot(&way, &way);
    if (distanceSq < rangeSq && distanceSq >= nearest) {
        const f32 dot = VecDot(&dir, &way);
        // dot / (length of dir * length of way) >= cosine, squared with the signs kept
        const f32 dotSq = (dot < 0.0f ? -1.0f : 1.0f) * (dot * dot);
        f32 least = gun->mFireCosine;
        least = rangeSq * (distanceSq * ((least < 0.0f ? -1.0f : 1.0f) * (least * least)));
        if (dotSq >= least && gun->mFireWait <= 0.0f) {
            AiGunShoot(gun);
            return true;
        }
    }
    return false;
}

bool AiGunUpdateAsleep(AiGun* gun, f32 dt) {
    if (gun->mBurst == 0) return false;
    gun->mFireWait -= dt;
    if (gun->mShots || gun->mOrdered) {
        if (gun->mFireWait <= 0.0f) {
            AiGunShoot(gun);
            return true;
        }
        return false;
    }
    if ((gGame.mFrame % u32(kNumTurns)) != gun->mFireTurn) return false;
    if (!gun->mFireAsleep) return false;
    if (gun->mFireWait <= 0.0f) {
        AiGunShoot(gun);
        return true;
    }
    return false;
}

void AiGunShoot(AiGun* gun) {
    const s16 ammo = gun->mAmmo;
    const u8 ordered = gun->mOrdered;
    if (ammo == 0) return;
    if (ammo > 0) gun->mAmmo = ammo - 1;
    if (gun->mFire) gun->mFire(gun->mObject, gun);
    if (ordered == gun->mOrdered) {     // else it has given an order for the next shot
        if (++gun->mShots >= gun->mBurst) {
            gun->mFireWait = gun->mBurstWait;
            gun->mFireWait += gun->mBurstWait * gun->mRandom * RandomUpTo(1000) / 1000.0f;
            gun->mShots = 0;
        } else {
            gun->mFireWait = gun->mShotWait;
            gun->mFireWait += gun->mShotWait * gun->mRandom * RandomUpTo(1000) / 1000.0f;
        }
        gun->mOrdered = 0;
    }
    gun->mFireAsleep = 0;
}

void AiGunOrder(AiGun* gun, f32 seconds) {
    gun->mOrdered++;
    gun->mFireWait = seconds;
    if (seconds <= 0.0f) AiGunShoot(gun);
}

void AiGunAim(const AiGun* gun, Placement* place, const Vec3* at) {
    if (!ObjectById(gun->mTarget.mObject) || gun->mMostTurn <= 0.0001f) return;
    Vec3 lead;                          // stays unset without a shot speed
    if (!at) {
        const WObject* target = ObjectById(gun->mTarget.mObject);
        if (gun->mShotSpeed > 0.0f) PlacementLead(&target->mPlace, place, &lead, gun->mShotSpeed);
        at = &lead;
    }
    Vec4 rotation;
    Vec3 way;
    VecSub(&way, at, &place->mPos);
    if (fn_7FC90D50(&way) > 0.0f) {
        Vec3 axis;
        fn_7FC8FC40(&axis, &place->mAxis.z, &way);
        f32 angle = fn_7FC8DE10(VecDot(&place->mAxis.z, &way));
        angle = FAbs(angle) < gun->mMostTurn ? angle : angle < 0.0f ? -gun->mMostTurn : gun->mMostTurn;
        fn_7FC8EBB0(&rotation, &axis, angle);
        fn_7FC8E9E0(&place->mAxis.z, &place->mAxis.z, &rotation);
        fn_7FC8E9E0(&place->mAxis.x, &place->mAxis.x, &rotation);
        fn_7FC8E9E0(&place->mAxis.y, &place->mAxis.y, &rotation);
    }
}

void AiGunsReset() { MemSet(gGunTurns, 0, sizeof(gGunTurns)); }
