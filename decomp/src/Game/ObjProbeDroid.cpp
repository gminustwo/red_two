#ifndef __MWERKS__
#define AI_CALLED [[clang::noinline]]   // the game's compiler expands three levels of constructors and calls the fourth
#endif
#include "Game/ObjProbeDroid.hpp"

#include "Engine/Math.hpp"
#include "Engine/ModelPackage.hpp"
#include "Engine/Placement.hpp"
#include "Game/Ai.hpp"
#include "Game/AiObjects.hpp"
#include "Game/Bolts.hpp"
#include "Game/CameraView.hpp"
#include "Game/CraftWeapons.hpp"
#include "Game/Debris.hpp"
#include "Game/Effects.hpp"
#include "Game/Explosion.hpp"
#include "Game/Flock.hpp"
#include "Game/Game.hpp"
#include "Game/GroundMarks.hpp"
#include "Game/HeightRay.hpp"
#include "Game/HitSparks.hpp"
#include "Game/ObjShips.hpp"
#include "Game/NewObject.hpp"
#include "Game/ObjectRegistry.hpp"
#include "Game/RayTests.hpp"
#include "Game/Smoke.hpp"
#include "System/Random.hpp"

extern const u32 lbl_7FDD6ACC[];    // OBJprobeDroid

#define Face(droid) reinterpret_cast<ProbeDroidFace*>(droid)

#ifdef __MWERKS__
#define EXPANDED                        // the game's compiler expands small functions that stand above their use
#else
#define EXPANDED [[clang::always_inline]]
#endif

enum { kDrawMirrored = kDrawMode3 | kDrawLowDetail | kDrawNoShadow | 2 };     // a guess

extern const Vec3 kDroidGravity = {0.0f, -100.0f, 0.0f};

void ObjProbeDroidFireGun(ObjProbeDroid* droid, AiGun*) { ObjProbeDroidFire(droid); }

void ObjProbeDroidUpdate(ObjProbeDroid* droid) {
    if (droid->mHealth > 0) {
        AiFiringUpdate(droid);
        fn_7FD4F0B8(&droid->mEngine, &droid->mPlace, 0x7F);
        if (!droid->mChatters) {
            if ((Random() & 0xFFFF) < 0x55) {
                fn_7FD4DFC8(&droid->mChatter, 0x15C, 0x7F, true, true);
                droid->mChatters = true;
            }
        } else if ((Random() & 0xFFFF) < 0x30) {
            fn_7FD4E02C(&droid->mChatter);
            droid->mChatters = false;
        } else {
            fn_7FD4E088(&droid->mChatter, &droid->mPlace, 0x7F);
        }
    } else {
        ObjProbeDroidUpdateDying(droid);
    }
    RaysMoveObject(droid, droid->mRays);
}

static const u32 kDroidInTheWay[] = {9, kNumObjectKinds};

#define BLOW_UP(droid)                                                                              \
    ObjProbeDroidExplode(droid);                                                                    \
    ObjProbeDroidDebris(droid, 3, 6)

#define DIES_IN_TIME(droid)                                                                         \
    if ((droid->mTimeLeft -= gObjectDelta) <= 0.0f) {                                               \
        BLOW_UP(droid);                                                                             \
        Face(droid)->DeathSound(nullptr);                                                           \
        ObjectDelete(droid);                                                                        \
        break;                                                                                      \
    }

#define DIES_ON_THE_WAY(droid, way)                                                                 \
    if (fn_7FCACFA4(&droid->mPlace.mPos, way, 0xE, &hit, kDroidInTheWay, 1, nullptr, 0,             \
                    droid->mPlace.x3c_ * gObjectDelta, 0.0f)) {                                     \
        droid->mPlace.mPos = hit.mSpot;                                                             \
        BLOW_UP(droid);                                                                             \
        ObjProbeDroidHitGround(droid, &hit);                                                        \
        Face(droid)->DeathSound(nullptr);                                                           \
        ObjectDelete(droid);                                                                        \
        break;                                                                                      \
    }

#define SMOKE(droid, way)                                                                           \
    Color gray;                                                                                     \
    VecScale(&way, &gGame.x1d4_.mAxis.y, 10.0f);                                                    \
    gray.r = gray.g = gray.b = 0x20 + (Random() & 15);                                              \
    gray.a = RandomRange(140, 180);                                                                 \
    SmokeAddColored(&droid->mPlace.mPos, &way, nullptr, 6, &gray, RandomFloatRange(1.0f, 2.0f),     \
                    RandomFloatRange(6.0f, 6.8f), RandomFloatRange(0.0f, 5.0f), 0.2f, 24.0f, 0.0f)

void ObjProbeDroidUpdateDying(ObjProbeDroid* droid) {
    RayHit hit;
    switch (droid->mDying) {
    case kDroidThrown: {
        Vec3 way;
        DIES_IN_TIME(droid)
        fn_7FC90DE4(&way, &droid->mPlace.x30_);
        DIES_ON_THE_WAY(droid, &way)
        droid->mTable->Move(droid);
        PlacementRotateAround(&droid->mPlace, &droid->mSpinAxis, droid->mSpin * gObjectDelta);
        PlacementSquare(&droid->mPlace);
        SMOKE(droid, way);
        break;
    }
    case kDroidFalls: {
        Vec3 way;
        DIES_IN_TIME(droid)
        VecNeg(&way, &gGame.x1d4_.mAxis.y);
        DIES_ON_THE_WAY(droid, &way)
        droid->mTable->Move(droid);
        VecAddScaled(&droid->mPlace.x30_, &droid->mPlace.x30_, &kDroidGravity, gObjectDelta);
        SMOKE(droid, way);
        break;
    }
    case kDroidSpins: {
        Vec3 way;
        DIES_IN_TIME(droid)
        fn_7FC90DE4(&way, &droid->mPlace.x30_);
        DIES_ON_THE_WAY(droid, &way)
        droid->mTable->Move(droid);
        VecAddScaled(&droid->mPlace.x30_, &droid->mPlace.x30_, &kDroidGravity, gObjectDelta);
        PlacementRotateAround(&droid->mPlace, &droid->mSpinAxis, droid->mSpin * gObjectDelta);
        PlacementSquare(&droid->mPlace);
        VecAddScaled(&droid->mPlace.x30_, &droid->mPlace.x30_, &kDroidGravity, gObjectDelta);
        droid->mPlace.x3c_ = fn_7FC90A9C(&droid->mPlace.x30_);
        SMOKE(droid, way);
        break;
    }
    }
}

void ObjProbeDroidExplode(ObjProbeDroid* droid) {
    ObjectSphere sphere;
    droid->mTable->FindSphere(droid, &sphere);
    ExplosionAddPlain(&sphere.mCenter, false, true, RandomFloatRange(2.0f * sphere.mRadius, 2.6f * sphere.mRadius));
}

void ObjProbeDroidDebris(ObjProbeDroid* droid, s32 least, s32 most) {
    Vec3 way;
    Placement place;
    VecSub(&way, &gObjectCamera->mPlace.mPos, &droid->mPlace.mPos);
    fn_7FC90D50(&way);
    PlacementAlong(&place, &way, &droid->mPlace);
    DebrisThrow(&place, RandomRange(least, most), 10000.0f, 1.0f, 2.0f, 20.0f, 100.0f, 50.0f, 1.0f, 0.5f);
}

extern const Color kDroidBurn = {0, 0, 0, 200};

void ObjProbeDroidHitGround(ObjProbeDroid*, const RayHit* hit) {
    Placement place;
    f32 ground, water;
    if (hit->mWhat == 3) {
        HeightGroundAndWater(hit->mSpot.x, hit->mSpot.z, &ground, &water, nullptr, nullptr);
        PlacementAlong(&place, &hit->x30_, nullptr);
        place.mPos = hit->mSpot;
        ground = 1.0f + 0.35f * RandomUpTo(5);
        water = 1.0f + 0.35f * RandomUpTo(5);
        MarkAdd(kMarkExplosion, kMarkFades, &place, &kDroidBurn, nullptr, 0, ground, water, 15.0f);
    }
}

#define SPIN(droid, degrees) droid->mSpin = degrees * RandomRange(20, 40)

s32 ObjProbeDroidDamage(ObjProbeDroid* droid, HitInfo* hit) {
    s32 left;
    if (droid->mHealth > 0) {
        Face(droid)->HitEffect(hit);
        left = ObjectDamage(droid, hit);
        Face(droid)->HitSound(hit);
    } else {
        left = -1;
    }
    if (left == 0) {
        if (droid->mMoving.mState->x0c_ == 1) {
            FlockRemove(droid->mMoving.mState->mFlock, droid);
            droid->mMoving.mState->mFlock = nullptr;
        }
        WObjectRemoveKind(droid, 9);
        WObjectRemoveKind(droid, 0x29);
        WObjectRemoveKind(droid, 0x27);
        WObjectRemoveKind(droid, 0x26);
        WObjectRemoveKind(droid, 0x25);
        WObjectRemoveKind(droid, 0x28);
        if (!hit->mWhere) {
            EXPANDED ObjProbeDroidExplode(droid);
            EXPANDED ObjProbeDroidDebris(droid, 3, 6);
            Face(droid)->DeathSound(hit);
            ObjectDelete(droid);
            return 0;
        }
        const s32 roll = RandomUpTo(100);
        if (roll < 50) {
            EXPANDED ObjProbeDroidExplode(droid);
            EXPANDED ObjProbeDroidDebris(droid, 3, 6);
            Face(droid)->DeathSound(hit);
            ObjectDelete(droid);
            return 0;
        }
        if (roll < 70) {
            droid->mDying = kDroidSpins;
            droid->mTimeLeft = 10.0f;
            RandomDirection(&droid->mSpinAxis);
            SPIN(droid, 20.0f);
            EXPANDED ObjProbeDroidExplode(droid);
            EXPANDED ObjProbeDroidDebris(droid, 1, 2);
        } else if (roll < 90) {
            droid->mDying = kDroidFalls;
            droid->mTimeLeft = 10.0f;
            VecScale(&droid->mPlace.x30_, &kDroidGravity, 0.2f);
            droid->mPlace.x3c_ = fn_7FC90A9C(&droid->mPlace.x30_);
            EXPANDED ObjProbeDroidExplode(droid);
            EXPANDED ObjProbeDroidDebris(droid, 1, 2);
        } else {
            droid->mDying = kDroidThrown;
            if (hit->mDirection) {
                Vec3 way;
                fn_7FC8F7C4(&way, static_cast<const Vec3*>(hit->mDirection), &droid->mPlace.mAxis.y);
                VecScale(&droid->mPlace.x30_, &way, RandomFloatRange(250.0f, 400.0f));
            } else {
                VecScale(&droid->mPlace.x30_, &hit->mWhere->mNormal, -RandomFloatRange(250.0f, 400.0f));
            }
            if ((droid->mPlace.x3c_ = fn_7FC90A9C(&droid->mPlace.x30_)) <= 0.1f) {
                RandomDirection(&droid->mPlace.x30_);
                droid->mPlace.x3c_ = 1.0f;
            }
            droid->mTimeLeft = RandomFloatRange(0.7f, 1.2f);
            droid->mSpinAxis = droid->mPlace.mAxis.x;
            SPIN(droid, 40.0f);
            EXPANDED ObjProbeDroidExplode(droid);
            EXPANDED ObjProbeDroidDebris(droid, 1, 2);
        }
        return 0;
    }
    return left;
}

void ObjProbeDroidDraw(ObjProbeDroid* droid, s32 pass) {
    Mtx34 matrix;
    PlacementMatrix(&droid->mPlace, &matrix);
    switch (pass) {
    case 1: droid->xdc_ = ModelDraw(droid->mModel, 0, &matrix, 0, 0.0f); break;
    case 0: ModelShadow(droid->mModel, &matrix, droid->xdc_, 1.0f); break;
    case 5: ModelDraw(droid->mModel, 0, &matrix, kDrawMirrored, 0.0f); break;
    }
}

void ObjProbeDroidUpdateAsleep(ObjProbeDroid* droid) {
    if (!(droid->mFlags & kObjectSilent)) fn_7FD4F0B8(&droid->mEngine, &droid->mPlace, 0x7F);
    AiFiringUpdate(droid);
    RaysMoveObject(droid, droid->mRays);
}

s32 ObjProbeDroidSceneCue(ObjProbeDroid* droid, u32 r4, u32 cue, u32 value, f32 time) {
    switch (s32(cue)) {
    case 8:
        if (s32(r4) == 0) {
            droid->mFlags |= kObjectSilent;
            fn_7FD4E1B8(&droid->mEngine);
            return 1;
        }
        if (s32(r4) == 2) {
            droid->mFlags &= ~kObjectSilent;
            fn_7FD4E20C(&droid->mEngine);
            return 3;
        }
        break;
    default: return AiFiringSceneCue(droid, r4, cue, value, time);
    }
    return 0;
}

static inline ObjectId TargetOf(const ObjProbeDroid* droid) { return droid->mGun.mTarget.mObject; }

void ObjProbeDroidFire(ObjProbeDroid* droid) {
    Placement muzzle;
    Vec3 way;
    const WeaponData* data = fn_7FC69078(17);
    const ObjectId target = TargetOf(droid);
    if (target != kNoObject) {
        const Placement* place = ObjectPlace(target);
        if (place) {
            PlacementLead(place, &droid->mPlace, &way, droid->mGun.mShotSpeed);
            VecSub(&way, &way, &droid->mPlace.mPos);
            if (fn_7FC90D50(&way) > 1e-6f) {
                muzzle = droid->mPlace;
                PlacementAim(&muzzle, &way, kAxisZ);
                WeaponFlash(droid->mId, -1, kBoltRed, data);
                WeaponFire(&muzzle, kBoltRed, data, droid->mId, droid->mGun.mOrdered == 0, droid->mPlace.x3c_);
                fn_7FD512F8(0x15B, &muzzle, 0);
            }
        }
    }
}

void ObjProbeDroidHitSound(ObjProbeDroid*, const HitInfo* hit) { fn_7FD50AFC(hit); }

void ObjProbeDroidDeathSound(ObjProbeDroid* droid, const HitInfo*) { fn_7FD50CF8(&droid->mPlace, 0x15E, 0xFFFF); }

void ObjProbeDroidHitEffect(ObjProbeDroid* droid, const HitInfo* hit) {
    Placement place;
    Vec3 way;
    if (hit && hit->mWhere) {
        if (hit->mWhere) {
            HIT_WAY(way, hit);
            PlacementAlong(&place, &way, &droid->mPlace);
            PlacementRotateAxis(&place, kAxisX, RandomFloatRange(-5.0f, 5.0f));
            PlacementRotateAxis(&place, kAxisZ, RandomFloatRange(-5.0f, 5.0f));
            place.mPos = hit->mWhere->mSpot;
            HitSparksStart(&place, droid->mId, 0.05f, 10.0f, 15.0f, 0.1f, 20.0f);
            ExplosionAdd(&hit->mWhere->mSpot, true, true, 1.0f, 0.0f, 8.0f);
        }
    }
}

void ObjProbeDroidXa8(ObjProbeDroid*, const HitInfo*) {}

bool ObjProbeDroidWreck(ObjProbeDroid* droid, const HitInfo*) {
    fn_7FC7C910(kNoObject, &droid->mPlace.mPos, 5, 8, true, true, 1.0f, 2.0f, 2.0f, 1.0f, 1.2f);
    return false;
}

void ObjProbeDroidX7c(ObjProbeDroid* droid, f32 value) { droid->x31c_ = value; }

f32 ObjProbeDroidX80(ObjProbeDroid* droid) { return droid->x31c_; }

// The compiler's form of destructors: how > 0 frees the memory as well.
ObjProbeDroid* ObjProbeDroidDelete(ObjProbeDroid* droid, s16 how) {
    if (droid) {
        SetTable(droid, 0x80, lbl_7FDD6ACC);
        CloseFiring(reinterpret_cast<ObjectFront*>(droid));
        if (how > 0) WObjectFree(droid);
    }
    return droid;
}

// ---- What makes it and takes it away

struct NewDroidSound : EngineSound {
    NewDroidSound() { Init(); }
};
struct NewDroidChatter : LoopSound {
    NewDroidChatter() { Init(); }
};
struct NewProbeDroid : NewFiring, NewDroidSound {   // a base class: it comes before the table
    TABLE(NewProbeDroid)
    NewDroidChatter mChatter;
    u8 x318_[0x20];

    NewProbeDroid() { SET_TABLE(lbl_7FDD6ACC); }
};
CHECK_SIZEOF(NewProbeDroid, sizeof(ObjProbeDroid));

WObject* ObjProbeDroidNew() {
    NewProbeDroid* const droid = new NewProbeDroid;
    return reinterpret_cast<WObject*>(droid);
}

void ObjProbeDroidDestroy(ObjProbeDroid* droid) {
    fn_7FD4E02C(&droid->mChatter);
    RaysRemoveObject(droid->mRays);
    fn_7FD4F068(&droid->mEngine);
    AiMovingDestroy(droid);
}

bool ObjProbeDroidInit(ObjProbeDroid* droid, const LevelObject* record) {
    AiObjectAddKinds(droid, record, 0, 0, 2, 0);
    WObjectAddKind(droid, 8);
    WObjectAddKind(droid, 9);
    WObjectAddKind(droid, 0x29);
    WObjectAddKind(droid, 0x22);
    WObjectAddKind(droid, RangeKind(record->mFlags));
    AiFiringInit(droid, "", record->mModel, record, reinterpret_cast<AiGunFire>(ObjProbeDroidFireGun), 0);
    droid->mGun.mShotSpeed = fn_7FC69078(0x11)->mSpeed;
    fn_7FD4EFD4(&droid->mEngine, 0x15D, 0xFFFF, 0x7F, true, 0.0f, 0.0f);
    droid->mRays = RaysAddObject(droid);
    ModelSetShadow(droid->mModel, 0, kShadowDetailed | kShadowShared);
    WObjectAddKind(droid, 0x34);
    droid->mChatters = false;
    return true;
}
