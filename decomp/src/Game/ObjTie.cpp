#ifndef __MWERKS__
#define OWN_CALL [[clang::noinline]]    // the game's compiler expands three levels of constructors and calls the fourth
#define AI_CALLED OWN_CALL
#else
#define OWN_CALL
#endif

#include "Game/ObjTie.hpp"

#include "Engine/Math.hpp"
#include "Engine/ModelPackage.hpp"
#include "Engine/Placement.hpp"
#include "Game/Ai.hpp"
#include "Game/AiObjects.hpp"
#include "Game/Bolts.hpp"
#include "Game/Bomb.hpp"
#include "Game/CameraView.hpp"
#include "Game/CraftWeapons.hpp"
#include "Game/Debris.hpp"
#include "Game/Effects.hpp"
#include "Game/Explosion.hpp"
#include "Game/Game.hpp"
#include "Game/GroundMarks.hpp"
#include "Game/HeightRay.hpp"
#include "Game/IonSparks.hpp"
#include "Game/NewObject.hpp"
#include "Game/ObjShips.hpp"
#include "Game/ObjectRegistry.hpp"
#include "Game/RayTests.hpp"
#include "Game/Rocket.hpp"
#include "Game/Smoke.hpp"
#include "Game/VolFog.hpp"
#include "Game/WaterEffects.hpp"
#include "Game/Wingmen.hpp"
#include "System/Random.hpp"
#include "System/Runtime.hpp"

extern const u32 lbl_7FDCE6E4[];    // WingDebris
extern const u32 lbl_7FDCE738[];    // OBJtieVader
extern const u32 lbl_7FDCE830[];    // OBJtieBomber
extern const u32 lbl_7FDCE92C[];    // OBJtieInterceptor
extern const u32 lbl_7FDCE9C8[];    // OBJtieFighter
extern const TypeInfo gTypeTieFighter;
extern const TypeInfo gTypeTieVader;

enum { kDrawMirrored = kDrawMode3 | kDrawLowDetail | kDrawNoShadow | 2 };     // a guess

#define Face(tie) reinterpret_cast<AiMovingFace*>(tie)

extern const Vec3 kTieGravity = {0.0f, -100.0f, 0.0f};
extern const s32 kTieFallSounds[] = {0xF5, 0xF8, 0xFB, 0xFE};
extern const char* const kTieWings[] = {"tie_aiBrknWing01", "tie_aiBrknWing02", "TIEInterceptBrknWing01", "TIEInterceptBrknWing02"};

struct NewTie : NewFiring, NewEngineSound {     // a base class: it comes before the table
    TABLE(NewTie)
    u8 x2b0_[0x44];

    NewTie() { SET_TABLE(lbl_7FDCE9C8); }
};
CHECK_SIZEOF(NewTie, sizeof(ObjTie));
struct NewInterceptor : NewTie {
    TABLE(NewInterceptor)

    NewInterceptor() { SET_TABLE(lbl_7FDCE92C); }
};
struct NewBomber : NewTie {
    TABLE(NewBomber)
    u8 x2f4_[0xB8];

    NewBomber() { SET_TABLE(lbl_7FDCE830); }
};
CHECK_SIZEOF(NewBomber, sizeof(ObjTieBomber));
struct NewVader : NewTie {
    TABLE(NewVader)

    NewVader() { SET_TABLE(lbl_7FDCE738); }
};

// A step of its own: the game expands one constructor less here.
static inline NewTie* MakeTie() { return new NewTie; }

WObject* ObjTieNew() { return reinterpret_cast<WObject*>(MakeTie()); }

void ObjTieDestroy(ObjTie* tie) {
    RaysRemoveObject(tie->mRays);
    ModelDelete(tie->mDetailed);
    fn_7FD4F068(&tie->mEngine);
    AiMovingDestroy(tie);
}

bool ObjTieInit(ObjTie* tie, const AiModelInfo* info, const LevelObject* record) {
    AiObjectAddKinds(tie, record, 0, 0, 2, false);
    WObjectAddKind(tie, 8);
    WObjectAddKind(tie, 9);
    WObjectAddKind(tie, 0x29);
    WObjectAddKind(tie, 0x22);
    WObjectAddKind(tie, 0x30);
    WObjectAddKind(tie, 0x35);
    WObjectAddKind(tie, RangeKind(info->mFlags));
    AiFiringInit(tie, "", info->mModel, record, reinterpret_cast<AiGunFire>(ObjTieFire), 0);
    ModelSetShadow(tie->mModel, 0, kShadowDetailed | kShadowShared);
    WObjectAddKind(tie, 0x34);
    tie->mBarrel = 0;
    tie->mGun.mShotSpeed = fn_7FC69078(1)->mSpeed;
    fn_7FD4FA30(&tie->mEngine, 0xEB, 0xEF, 0x7F, true, 0.0f, 0.0f);
    tie->mRays = RaysAddObject(tie);
    tie->mDetailed = 0;
    tie->mFallSound = false;
    tie->mFallPitch = 1.0f;
    tie->mKind = kTieFighter;
    return true;
}

WObject* ObjTieInterceptorNew() { return reinterpret_cast<WObject*>(new NewInterceptor); }

bool ObjTieInterceptorInit(ObjTie* tie, const LevelObject* record) {
    AiObjectAddKinds(tie, record, 0, 0, 2, false);
    WObjectAddKind(tie, 8);
    WObjectAddKind(tie, 9);
    WObjectAddKind(tie, 0x29);
    WObjectAddKind(tie, 0x35);
    WObjectAddKind(tie, 0x22);
    WObjectAddKind(tie, 0x34);
    WObjectAddKind(tie, 0x30);
    WObjectAddKind(tie, RangeKind(record->mFlags));
    AiFiringInit(tie, "", "tieInter", record, reinterpret_cast<AiGunFire>(ObjTieInterceptorFire), 0);
    tie->mBarrel = 0;
    tie->mGun.mShotSpeed = fn_7FC69078(1)->mSpeed;
    fn_7FD4FA30(&tie->mEngine, 0x107, 0x10B, 0x7F, true, 0.0f, 0.0f);
    tie->mRays = RaysAddObject(tie);
    tie->mDetailed = 0;
    ModelSetShadow(tie->mModel, 0, kShadowDetailed | kShadowShared);
    tie->mFallSound = false;
    tie->mFallPitch = 1.0f;
    tie->mKind = kTieInterceptor;
    return true;
}

WObject* ObjTieBomberNew() { return reinterpret_cast<WObject*>(new NewBomber); }

bool ObjTieBomberInit(ObjTieBomber* tie, const LevelObject* record) {
    AiObjectAddKinds(tie, record, 0, 0, 2, false);
    WObjectAddKind(tie, 8);
    WObjectAddKind(tie, 9);
    WObjectAddKind(tie, 0x29);
    WObjectAddKind(tie, 0x22);
    WObjectAddKind(tie, 0x34);
    WObjectAddKind(tie, 0x35);
    WObjectAddKind(tie, RangeKind(record->mFlags));
    AiFiringInit(tie, "", "tieBomber", record, reinterpret_cast<AiGunFire>(ObjTieBomberFire), 0);
    tie->mBarrel = 0;
    tie->mGun.mShotSpeed = fn_7FC69078(1)->mSpeed;
    tie->x3a8_ = 0;
    AiGunInit(&tie->mBombGun, tie, 2, record, 1);
    tie->mBombGun.mFire = reinterpret_cast<AiGunFire>(ObjTieBomberDrop);
    AiObjectAddGun(tie, &tie->mBombGun);
    ModelSetShadow(tie->mModel, 0, kShadowDetailed | kShadowShared);
    fn_7FD4EFD4(&tie->mEngine, 0x110, 0x111, 0x7F, true, 0.0f, 0.0f);
    tie->mRays = RaysAddObject(tie);
    tie->mDetailed = 0;
    tie->mFallSound = false;
    tie->mFallPitch = 1.0f;
    tie->mKind = kTieBomber;
    return true;
}

WObject* ObjTieVaderNew() { return reinterpret_cast<WObject*>(new NewVader); }

bool ObjTieVaderInit(ObjTie* tie, const LevelObject* record) {
    AiObjectAddKinds(tie, record, 0, 0, 2, false);
    WObjectAddKind(tie, 8);
    WObjectAddKind(tie, 9);
    WObjectAddKind(tie, 0x29);
    WObjectAddKind(tie, 0x22);
    WObjectAddKind(tie, 0x34);
    WObjectAddKind(tie, 0x30);
    WObjectAddKind(tie, RangeKind(record->mFlags));
    AiFiringInit(tie, "", "tieVader", record, reinterpret_cast<AiGunFire>(ObjTieVaderFire), 0);
    tie->mBarrel = 0;
    tie->mGun.mShotSpeed = fn_7FC69078(1)->mSpeed;
    fn_7FD4FA30(&tie->mEngine, 0x107, 0x10B, 0x7F, true, 0.0f, 0.0f);
    ModelSetShadow(tie->mModel, 0, kShadowDetailed | kShadowShared);
    tie->mRays = RaysAddObject(tie);
    tie->mDetailed = 0;
    tie->mFallSound = false;
    tie->mFallPitch = 1.0f;
    tie->mKind = kTieVader;
    return true;
}

static inline u32 TargetObject(const AiGun* gun) { return gun->mTarget.mObject; }
static inline s32 TargetPoint(const AiGun* gun) { return gun->mTarget.mPoint; }

// While there is one of these the object's x7c_ is one higher. Release and the destructor both count down, also in the game;
// the object is deleted in between.

#define EXPLODE(tie)                                                                                                        \
    tie->mTable->FindSphere(tie, &sphere);                                                                                  \
    fn_7FC7C718(GetId(tie), &tie->mPlace.mPos, true, true, 3.0f * sphere.mRadius, 4.0f * sphere.mRadius,                    \
                2.0f + RandomFloatUpTo(0.5f));                                                                              \
    fn_7FC7C910(tie->mId, &tie->mPlace.mPos, 5, 10, true, true, 0.5f * sphere.mRadius, sphere.mRadius,                      \
                1.5f * sphere.mRadius, 4.0f * sphere.mRadius, 1.5f)

static inline void Explode(ObjTie* tie) {
    ObjectSphere sphere;
    EXPLODE(tie);
}

static inline void BlowUp(ObjTie* tie, s32 least, s32 most) {
    Vec3 way;
    Placement place;
    ObjectSphere sphere;
    EXPLODE(tie);
    VecSub(&way, &gObjectCamera->mPlace.mPos, &tie->mPlace.mPos);
    fn_7FC90D50(&way);
    PlacementAlong(&place, &way, &tie->mPlace);
    DebrisThrow(&place, RandomRange(least, most), 10000.0f, 1.0f, 2.0f, 20.0f, 100.0f, 50.0f, 1.0f, 0.5f);
}

void ObjTieUpdate(ObjTie* tie) {
    if (tie->mHealth > 0)
        AiMovingUpdate(tie);
    else
        ObjTieUpdateDying(tie);
    ObjTieMoveSound(tie, &tie->mPlace, 0x7F);
    RaysMoveObject(tie, tie->mRays);
}

extern const Color kTieBurn = {0, 0, 0, 200};

void ObjTieHitGround(ObjTie*, const RayHit* hit) {
    Placement place;
    f32 ground, water;
    Vec3 from, to;
    if (hit->mWhat == 3) {
        HeightGroundAndWater(hit->mSpot.x, hit->mSpot.z, &ground, &water, nullptr, nullptr);
        if (water > ground) goto splash;
        PlacementAlong(&place, &hit->x30_, nullptr);
        place.mPos = hit->mSpot;
        ground = 4.0f + 0.1f * RandomUpTo(15);
        water = 4.0f + 0.1f * RandomUpTo(15);
        MarkAdd(kMarkExplosion, kMarkFades, &place, &kTieBurn, nullptr, 0, ground, water, 30.0f);
    } else if (hit->mWhat == 4) {
    splash:
        PlacementReset(&place);
        place.mPos = hit->mSpot;
        from.x = 3.0f;
        from.y = 30.0f;
        from.z = 3.0f;
        to.x = 12.0f;
        to.y = 120.0f;
        to.z = 12.0f;
        WaterSplashAdd(&place, kNoObject, &from, &to, nullptr, 2.0f, 0.5f, 1.0f, 0.0f);
        from.x = 1.0f;
        from.y = 0.1f;
        from.z = 1.0f;
        to.x = 7.0f;
        to.y = 0.1f;
        to.z = 7.0f;
        WaterRippleAdd(&place, kNoObject, &from, &to, nullptr, 2.0f, 0.0f, 1.0f, 0.0f);
        to.x = 5.0f;
        to.y = 0.1f;
        to.z = 5.0f;
        WaterRippleAdd(&place, kNoObject, &from, &to, nullptr, 2.0f, 0.0f, 1.0f, 0.4f);
    }
}

bool ObjTieBreakWings(ObjTie* tie) {
    s32 first;
    switch (tie->mKind) {
    default: return false;
    case kTieFighter: first = 0; break;
    case kTieInterceptor: first = 2; break;
    }
    for (s32 side = 0; side < 2; side++) {
        Vec3 way;
        if (side == 0)
            way = tie->mPlace.mAxis.x;
        else
            VecNeg(&way, &tie->mPlace.mAxis.x);
        Placement place = tie->mPlace;
        for (s32 piece = 0; piece < 2; piece++) {
            const s32 count = piece == 0 ? 1 : RandomRange(1, 4);
            TieWing* wing;
            for (s32 i = 0; i < count; i++) {
                gObjectPriority = 10;
                wing = TieWingNew();
                RandomDirectionNear(&place.x30_, &way, 30.0f);
                VecScale(&place.x30_, &place.x30_, tie->mPlace.x3c_ * RandomFloatRange(0.8f, 1.1f));
                place.x3c_ = fn_7FC90A9C(&tie->mPlace.x30_);
                const f32 seconds = 0.5f * RandomRange(3, 8);
                const f32 sparksAt = tie->mInSpace          ? seconds
                                     : RandomUpTo(100) < 40 ? RandomFloatRange(0.2f * seconds, 0.8f * seconds)
                                                            : -1.0f;
                TieWingInit(wing, &place, first + piece, tie->mInSpace,
                            tie->mInSpace ? false : RandomUpTo(100) < (piece == 0 ? 50 : 30), seconds, sparksAt);
            }
        }
    }
    return true;
}

static const u32 kTieInTheWay[] = {9, kNumObjectKinds};

void ObjTieUpdateDying(ObjTie* tie) {
    ObjectSphere sphere;
    RayHit hit;
    Vec3 way;
    f32 length;
    tie->mTable->FindSphere(tie, &sphere);
    switch (tie->mDying) {
    case kTieSpins:
        if ((tie->mTimeLeft -= gObjectDelta) <= 0.0f) {
            if (RandomUpTo(100) < 10) {
                if (!ObjTieBreakWings(tie)) BlowUp(tie, 20, 30);
            } else {
                BlowUp(tie, 20, 30);
            }
            Face(tie)->DeathSound();
            ObjectDelete(tie);
            break;
        }
        PlacementRotateAround(&tie->mPlace, &tie->mSpinAxis, tie->mSpin * gObjectDelta);
        PlacementRotate(&tie->mPlace, &tie->mTumble);
        fn_7FC8E9E0(&tie->mPlace.x30_, &tie->mPlace.x30_, &tie->mTumble);
        PlacementSquare(&tie->mPlace);
        length = tie->mPlace.x3c_ * gObjectDelta;
        if (fn_7FCACFA4(&tie->mPlace.mPos, &tie->mPlace.mAxis.z, 0xE, &hit, kTieInTheWay, 1, nullptr, 0, length, 0.0f)) {
            tie->mPlace.mPos = hit.mSpot;
            BlowUp(tie, 20, 30);
            ObjTieHitGround(tie, &hit);
            Face(tie)->DeathSound();
            ObjectDelete(tie);
        } else {
            tie->mTable->Move(tie);
            fn_7FC7C718(kNoObject, &tie->mPlace.mPos, false, true, 2.0f * sphere.mRadius, sphere.mRadius,
                        2.0f + RandomFloatUpTo(0.5f));
        }
        break;
    case kTieFalls:
        if ((tie->mTimeLeft -= gObjectDelta) <= 0.0f) {
            BlowUp(tie, 20, 30);
            Face(tie)->DeathSound();
            ObjectDelete(tie);
            break;
        }
        PlacementRotateAround(&tie->mPlace, &tie->mSpinAxis, tie->mSpin * gObjectDelta);
        PlacementSquare(&tie->mPlace);
        VecAddScaled(&tie->mPlace.x30_, &tie->mPlace.x30_, &kTieGravity, gObjectDelta);
        length = tie->mPlace.x3c_ * gObjectDelta;
        fn_7FC90DE4(&way, &tie->mPlace.x30_);
        if (fn_7FCACFA4(&tie->mPlace.mPos, &way, 0xE, &hit, kTieInTheWay, 1, nullptr, 0, length, 0.0f)) {
            tie->mPlace.mPos = hit.mSpot;
            BlowUp(tie, 20, 30);
            ObjTieHitGround(tie, &hit);
            Face(tie)->DeathSound();
            ObjectDelete(tie);
        } else {
            Color gray;
            tie->mTable->Move(tie);
            VecScale(&way, &gGame.x1d4_.mAxis.y, 10.0f);
            gray.r = gray.g = gray.b = (Random() & 15) + 32;
            gray.a = RandomRange(140, 180);
            SmokeAddColored(&tie->mPlace.mPos, &way, nullptr, 6, &gray, RandomFloatRange(6.0f, 8.0f),
                            RandomFloatRange(6.0f, 6.8f), RandomFloatRange(0.0f, 5.0f), 0.2f, 24.0f, 0.0f);
            if ((tie->mNextBlast -= gObjectDelta) <= 0.0f) {
                if (RandomUpTo(100) < 10) {
                    ObjTieBreakWings(tie);
                    BlowUp(tie, 10, 20);
                    Face(tie)->DeathSound();
                    ObjectDelete(tie);
                } else {
                    Vec3 back;
                    Placement place;
                    VecNeg(&back, &tie->mPlace.x30_);
                    fn_7FC90D50(&back);
                    PlacementAlong(&place, &back, &tie->mPlace);
                    DebrisThrow(&place, RandomRange(10, 18), 10000.0f, 1.0f, 2.0f, 20.0f, 100.0f, 50.0f, 1.0f, 0.5f);
                    fn_7FC7C718(GetId(tie), &tie->mPlace.mPos, false, true, 1.6f * sphere.mRadius, 0.8f * sphere.mRadius,
                                2.0f + RandomFloatUpTo(0.5f));
                    tie->mNextBlast = RandomFloatRange(0.8f, 1.3f);
                }
            }
        }
        break;
    }
}

void ObjTieDraw(ObjTie* tie, s32 pass) {
    const ModelHandle own = tie->mModel;
    if (tie->mDetailed) {
        ModelSetX154(tie->mDetailed, ModelX154(own));
        tie->mModel = tie->mDetailed;
    }
    Mtx34 matrix;
    PlacementMatrix(&tie->mPlace, &matrix);
    switch (pass) {
    case 0: ModelShadow(tie->mModel, &matrix, tie->xdc_, 1.0f); break;
    case 1:
        tie->xdc_ = ModelDraw(tie->mModel, 0, &matrix, 0, 0.00125f * FClamp(tie->mDistance - 50.0f, 0.0f, 800.0f));
        break;
    case 3: ModelDraw(tie->mModel, 0, &matrix, 0x98, 0.0f); break;
    case 5: ModelDraw(tie->mModel, 0, &matrix, kDrawMirrored, 0.0f); break;
    }
    tie->mModel = own;
}

void ObjTieDeathSound(ObjTie* tie) { fn_7FD50F2C(&tie->mPlace, 0xF2, 0xFFFF); }

void ObjTieFallSound(ObjTie* tie) {
    Face(tie)->DeathSound();
    fn_7FD4F068(&tie->mEngine);
    f32 how = FMin(tie->mPlace.x3c_ / 200.0f, 1.0f) + 2.2f * FAbs(tie->mSpin / 650.0f);
    how = FMin(how, 3.0f);
    fn_7FD4FA30(&tie->mEngine, kTieFallSounds[s32(how)], 0xFFFF, 0x7F, true, 0.0f, 0.0f);
    tie->mFallSound = true;
}

static inline void MoveSound(ObjTie* tie, const Placement* place, u8 volume) {
    if (tie->mFallSound) {
        tie->mFallPitch = FMin(tie->mFallPitch + 0.4f * gObjectDelta, 3.0f);
        tie->mEngine.mPitch = tie->mFallPitch;
    } else if (0.0f == place->x3c_) {
        if (!(tie->mEngine.mFlags & 1)) fn_7FD4E1B8(&tie->mEngine);
    } else if (tie->mEngine.mFlags & 1) {
        fn_7FD4E20C(&tie->mEngine);
    }
    fn_7FD4F0B8(&tie->mEngine, place, volume);
}

void ObjTieMoveSound(ObjTie* tie, const Placement* place, u8 volume) { MoveSound(tie, place, volume); }

void ObjTieFire(ObjTie* tie, AiGun* gun) {
    Placement muzzle;
    const s32 bone = tie->mBarrel ? 1 : 2;
    ModelBonePlace(&muzzle, tie->mModel, &tie->mPlace, bone);
    AiGunAim(&tie->mGun, &muzzle, nullptr);
    tie->mBarrel ^= 1;
    const WeaponData* data = fn_7FC69078(1);
    WeaponFlash(GetId(tie), bone, kBoltGreen, data);
    WeaponFire(&muzzle, kBoltGreen, data, tie->mId, gun->mOrdered == 0, tie->mPlace.x3c_);
    if (gun->mOrdered < 2) {
        fn_7FD51418(0xE3, &muzzle, 0);
        AiGunOrder(gun, 0.1f);
    } else {
        fn_7FD51418(0xE6, &muzzle, 0);
    }
}

void ObjTieUpdateAsleep(ObjTie* tie) {
    if (!(tie->mFlags & kObjectSilent)) MoveSound(tie, &tie->mPlace, 0x7F);
    AiObjectUpdate(tie);
    if (tie->mDetailed) ModelMoved(tie->mDetailed);
    RaysMoveObject(tie, tie->mRays);
}

bool ObjTieX44(ObjTie* tie, bool on) {
    if (!on && (tie->mFlags & kObjectSilent)) fn_7FD4E20C(&tie->mEngine);
    return true;
}

static inline s32 SceneCue(ObjTie* tie, u32 r4, u32 cue, u32 value, f32 time) {
    switch (s32(cue)) {
    case 8:
        if (s32(r4) == 0) {
            tie->mFlags |= kObjectSilent;
            fn_7FD4E1B8(&tie->mEngine);
            return 0;
        }
        break;
    default: return AiFiringSceneCue(tie, r4, cue, value, time);
    }
    return 0;
}

s32 ObjTieSceneCue(ObjTie* tie, u32 r4, u32 cue, u32 value, f32 time) { return SceneCue(tie, r4, cue, value, time); }

bool ObjTieSetDetailed(ObjTie* tie, s32, const char* model) {
    tie->mDetailed = ModelNew(model, 0);
    tie->mCalamari = false;
    if (fn_8004DDF8(tie, 0x80, &gTypeTieVader, &gTypeTieFighter, 0))
        ModelSetCallback(tie->mDetailed, 0, 0, reinterpret_cast<ModelCallback>(ObjTieVaderDrawCallback));
    else
        ModelSetCallback(tie->mDetailed, 0, 0, reinterpret_cast<ModelCallback>(ObjTieDrawCallback));
    ModelSetShadow(tie->mDetailed, 0, 3);
    return true;
}

void ObjTieDrawCallback(ObjTie* tie, ModelDrawPart* part) { fn_7FD61330(tie, 1, tie->mCalamari, 6, part); }

#define SPIN(tie)                                                                                   \
    Vec3 axis;                                                                                      \
    tie->mDying = kTieSpins;                                                                        \
    tie->mTimeLeft = RandomFloatRange(1.5f, 2.8f);                                                  \
    tie->mSpin = (gGame.mFrame & 1 ? 1.0f : -1.0f) * (10.0f * RandomRange(20, 80));                 \
    tie->mSpinAxis = tie->mPlace.mAxis.z;                                                           \
    RandomDirectionNear(&tie->mPlace.x30_, &tie->mPlace.x30_, 10.0f);                               \
    VecScale(&tie->mPlace.x30_, &tie->mPlace.x30_, RandomFloatRange(1.1f, 1.4f));                   \
    tie->mPlace.x3c_ = fn_7FC90DE4(&tie->mPlace.mAxis.z, &tie->mPlace.x30_);                        \
    RandomDirection(&axis);                                                                         \
    fn_7FC8EC8C(&tie->mTumble, &axis, 0.5f);                                                        \
    Face(tie)->FallSound()

s32 ObjTieDamage(ObjTie* object, HitInfo* hit) {
    ObjTie* const tie = object;
    ObjectHold hold(tie);
    const s32 left = AiMovingDamage(tie, hit);
    if (tie->mFlags & kObjectDelete) {
        hold.Release();
        ObjectDelete(tie);
        return left;
    }
    if (tie->mHealth == 0) {
        AiMoveDestroy(&tie->mMoving);
        WObjectRemoveKind(tie, 9);
        tie->mFlags |= 0x100000;
        tie->mInSpace = false;
        switch (gGame.mMission) {
        case kMissionMaw:
            if (gGame.mMissionPart == 1) break;
        case kMissionBespin:
            if (gGame.mMissionPart == 1) break;
        case kMissionDs1:
        case kMissionIson:
        case kMissionRazor:
        case kMissionEndor:
        case kMissionDs2:
        case kMissionEscape:
        case kMissionAsteroids:
        case kMissionYavin:
        case kMission16: tie->mInSpace = true; break;
        }
        s32 roll = RandomUpTo(100);
        if (tie->mPlace.x3c_ < 0.5f) roll = 0;
        if (tie->mInSpace) {
            if (roll < 40) {
                Face(tie)->DeathSound();
                BlowUp(tie, 20, 30);
                hold.Release();
                ObjectDelete(tie);
                return left;
            }
            if (roll < 55) {
                Face(tie)->DeathSound();
                ObjTieBreakWings(tie);
                Explode(tie);
                hold.Release();
                ObjectDelete(tie);
                return left;
            }
            if (roll < 70) {
                Face(tie)->DeathSound();
                ObjTieBreakWings(tie);
                BlowUp(tie, 20, 30);
                hold.Release();
                ObjectDelete(tie);
                return left;
            }
            SPIN(tie);
        } else {
            if (roll < 30) {
                Face(tie)->DeathSound();
                BlowUp(tie, 20, 30);
                hold.Release();
                ObjectDelete(tie);
                return left;
            }
            if (roll < 40) {
                Face(tie)->DeathSound();
                ObjTieBreakWings(tie);
                Explode(tie);
                hold.Release();
                ObjectDelete(tie);
                return left;
            }
            if (roll < 50) {
                Face(tie)->DeathSound();
                ObjTieBreakWings(tie);
                BlowUp(tie, 20, 30);
                hold.Release();
                ObjectDelete(tie);
                return left;
            }
            if (roll < 80) {
                SPIN(tie);
            } else {
                tie->mDying = kTieFalls;
                tie->mTimeLeft = 10.0f;
                tie->mSpin = (gGame.mFrame & 1 ? 1.0f : -1.0f) * (10.0f * RandomRange(10, 40));
                tie->mNextBlast = RandomFloatRange(0.5f, 1.1f);
                RandomDirectionNear(&tie->mPlace.x30_, &tie->mPlace.x30_, 20.0f);
                VecScale(&tie->mPlace.x30_, &tie->mPlace.x30_, RandomFloatRange(0.8f, 1.0f));
                tie->mPlace.x3c_ = fn_7FC90DE4(&tie->mPlace.mAxis.z, &tie->mPlace.x30_);
                RandomDirection(&tie->mSpinAxis);
                Face(tie)->FallSound();
            }
        }
    }
    return left;
}

// The compiler's form of destructors: how > 0 frees the memory as well.
// OBJtieFighter's has the one of all AI objects expanded in it, the others don't.
static inline void CloseTie(ObjectFront* object) {
    if (object) {
        object->mTable = lbl_7FDCE9C8;
        CloseFiringByCall(reinterpret_cast<AiFiringObject*>(object));
    }
}

ObjTie* ObjTieDelete(ObjTie* tie, s16 how) {
    if (tie) {
        SetTable(tie, 0x80, lbl_7FDCE9C8);
        CloseFiring(reinterpret_cast<ObjectFront*>(tie));
        if (how > 0) WObjectFree(tie);
    }
    return tie;
}

void ObjTieInterceptorFire(ObjTie* tie, AiGun* gun) {
    Placement muzzle;
    const s32 bone = tie->mBarrel ? 1 : 2;
    ModelBonePlace(&muzzle, tie->mModel, &tie->mPlace, bone);
    AiGunAim(&tie->mGun, &muzzle, nullptr);
    tie->mBarrel ^= 1;
    const WeaponData* data = fn_7FC69078(1);
    WeaponFlash(GetId(tie), bone, kBoltGreen, data);
    WeaponFire(&muzzle, kBoltGreen, data, tie->mId, gun->mOrdered == 0, tie->mPlace.x3c_);
    if (gun->mOrdered < 2) {
        fn_7FD51418(0x101, &muzzle, 0);
        AiGunOrder(gun, 0.1f);
    } else {
        fn_7FD51418(0x104, &muzzle, 0);
    }
}

void ObjTieBomberFire(ObjTieBomber* tie, AiGun* gun) {
    MissileOrder order;
    Placement muzzle;
    ModelBonePlace(&muzzle, tie->mModel, &tie->mPlace, 1);
    const MissileData* data = fn_7FC6908C(1);
    order.x20_ = data->x1c_;
    order.x1c_ = data->x18_;
    order.x10_ = data->x0c_;
    order.mKind = kNumObjectKinds;
    order.mTurnRate = data->mTurnRate;
    order.mTarget.mObject = TargetObject(gun);
    order.mTarget.mPoint = TargetPoint(gun);
    order.mRange = data->mRange;
    order.x14_ = data->x10_;
    HomingMissileFire(&muzzle, data->mSpeed, data->mDamage, GetId(tie), &order);
    fn_7FD512F8(0xEA, &muzzle, 0);
}

void ObjTieBomberDrop(ObjTieBomber* tie, AiGun*) {
    Placement muzzle;
    ModelBonePlace(&muzzle, tie->mModel, &tie->mPlace, 2);
    BombDrop(&muzzle, kBombTie, 1.0f, 100.0f, 100, 4.0f, GetId(tie), true, false);
    fn_7FD512F8(0xE9, &muzzle, 0);
}

void ObjTieBomberHitTurn(ObjTieBomber*, f32* least, f32* most) {
    *least = -10.0f;
    *most = -5.0f;
}

s32 ObjTieBomberSceneCue(ObjTieBomber* tie, u32 r4, u32 cue, u32 value, f32 time) {
    switch (s32(cue)) {
    case 0xFFFF:
        tie->mBombGun.mFireAsleep = 1;
        tie->mBombGun.mFireWait = 0.0f;
        return 0;
    default: return SceneCue(tie, r4, cue, value, time);
    }
}

void ObjTieVaderFire(ObjTie* tie, AiGun* gun) {
    Placement muzzle;
    const s32 bone = tie->mBarrel ? 2 : 1;
    ModelBonePlace(&muzzle, tie->mModel, &tie->mPlace, bone);
    AiGunAim(&tie->mGun, &muzzle, nullptr);
    tie->mBarrel ^= 1;
    const WeaponData* data = fn_7FC69078(1);
    WeaponFlash(GetId(tie), bone, kBoltGreen, data);
    WingmenAim(&gWingmen, tie, &muzzle);
    WeaponFire(&muzzle, kBoltGreen, data, tie->mId, gun->mOrdered == 0, tie->mPlace.x3c_);
    if (gun->mOrdered < 2) {
        fn_7FD51418(0x101, &muzzle, 0);
        AiGunOrder(gun, 0.1f);
    } else {
        fn_7FD51418(0x104, &muzzle, 0);
    }
}

void ObjTieVaderDrawCallback(ObjTie* tie, ModelDrawPart* part) { fn_7FD61330(tie, 1, tie->mCalamari, 7, part); }

struct NewTieWing : NewObject {
    TABLE(NewTieWing)
    u8 xe0_[sizeof(TieWing) - sizeof(WObject)];

    NewTieWing() { SET_TABLE(lbl_7FDCE6E4); }
};
CHECK_SIZEOF(NewTieWing, sizeof(TieWing));

TieWing* TieWingNew() { return reinterpret_cast<TieWing*>(new NewTieWing); }

void TieWingDestroy(TieWing* wing) {
    if (wing->mSparks != kNoObject) ObjectDeleteById(wing->mSparks);
    RaysRemoveObject(wing->mRays);
    ModelDelete(wing->mModel);
    WObject* const self = wing;
    if (self) self->mTable->Delete(self, 1);
}

TieWing* TieWingDelete(TieWing* wing, s16 how) {
    if (wing) {
        SetTable(wing, 0x80, lbl_7FDCE6E4);
        WObjectDelete(wing, 0);
        if (how > 0) WObjectFree(wing);
    }
    return wing;
}

void TieWingUpdate(TieWing* wing) {
    if ((wing->mTimeLeft -= gObjectDelta) <= 0.0f) {
        ObjectDelete(wing);
        return;
    }
    if (wing->mTimeLeft < 1.0f) ModelSetAlpha(wing->mModel, u8(255.0f * wing->mTimeLeft));
    if (wing->mSparks == kNoObject && wing->mTimeLeft < wing->mSparksAt) wing->mSparks = IonSparksAdd(wing->mId, 2, false);
    wing->mTable->Move(wing);
    PlacementRotateAround(&wing->mPlace, &wing->mAxis, wing->mSpin * gObjectDelta);
    PlacementSquare(&wing->mPlace);
    if (wing->mTumbles)
        fn_7FC8E9E0(&wing->mPlace.x30_, &wing->mPlace.x30_, &wing->mTumble);
    else
        VecAddScaled(&wing->mPlace.x30_, &wing->mPlace.x30_, &kTieGravity, gObjectDelta);
    if (wing->mSmokes) {
        Vec3 way;
        Color gray;
        VecScale(&way, &gGame.x1d4_.mAxis.y, 10.0f);
        gray.r = gray.g = gray.b = Random() & 31;
        gray.a = RandomRange(160, 200);
        SmokeAddColored(&wing->mPlace.mPos, &way, nullptr, 6, &gray, RandomFloatRange(4.0f, 4.5f),
                        RandomFloatRange(6.0f, 6.8f), RandomFloatRange(0.0f, 5.0f), 0.2f, 24.0f, 0.0f);
    }
    RaysMoveObject(wing, wing->mRays);
}

void TieWingUpdateAsleep(TieWing* wing) { wing->mTable->Update(wing); }

void TieWingDraw(TieWing* wing, s32 pass) {
    Mtx34 matrix;
    PlacementMatrix(&wing->mPlace, &matrix);
    switch (pass) {
    case 1: wing->xdc_ = ModelDraw(wing->mModel, 0, &matrix, 0, 0.0f); break;
    }
}

void TieWingInit(TieWing* wing, const Placement* place, s32 which, bool tumbles, bool smokes, f32 seconds, f32 sparksAt) {
    wing->mSparks = kNoObject;
    wing->mPlace = *place;
    wing->mModel = ModelNew(kTieWings[which], 0);
    wing->mRays = RaysAddObject(wing);
    wing->mTumbles = tumbles;
    wing->mTimeLeft = seconds;
    wing->mSparksAt = sparksAt;
    wing->mSmokes = smokes;
    WObjectAddKind(wing, 0);
    WObjectAddKind(wing, 0x33);
    RandomDirection(&wing->mAxis);
    wing->mSpin = 5.0f * RandomRange(50, 100);
    if (wing->mTumbles) {
        Vec3 axis;
        RandomDirection(&axis);
        fn_7FC8EC8C(&wing->mTumble, &axis, 0.5f);
    }
}

#define DELETE_TIE(tie, table)                              \
    if (tie) {                                              \
        SetTable(tie, 0x80, table);                         \
        CloseTie(reinterpret_cast<ObjectFront*>(tie));      \
        if (how > 0) WObjectFree(tie);                      \
    }                                                       \
    return tie

ObjTie* ObjTieVaderDelete(ObjTie* tie, s16 how) { DELETE_TIE(tie, lbl_7FDCE738); }

ObjTieBomber* ObjTieBomberDelete(ObjTieBomber* tie, s16 how) { DELETE_TIE(tie, lbl_7FDCE830); }

ObjTie* ObjTieInterceptorDelete(ObjTie* tie, s16 how) { DELETE_TIE(tie, lbl_7FDCE92C); }
