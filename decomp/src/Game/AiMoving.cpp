#include "Game/AiMoving.hpp"

#include "Engine/Camera.hpp"
#include "Engine/Math.hpp"
#include "Engine/ModelPackage.hpp"
#include "Engine/Placement.hpp"
#include "Game/AiMover.hpp"
#include "Game/AiObjects.hpp"
#include "Game/CameraView.hpp"
#include "Game/Debris.hpp"
#include "Game/Effects.hpp"
#include "Game/Explosion.hpp"
#include "Game/Flock.hpp"
#include "Game/Game.hpp"
#include "Game/GameModes.hpp"
#include "Game/HitSparks.hpp"
#include "Game/IonSparks.hpp"
#include "Game/NewObject.hpp"
#include "Game/ObjectRegistry.hpp"
#include "Game/RayTests.hpp"
#include "Game/Scene.hpp"
#include "Game/Sounds.hpp"
#include "Game/Stats.hpp"
#include "Game/Wingmen.hpp"
#include "System/Heap.hpp"
#include "System/Log.hpp"
#include "System/Random.hpp"
#include "System/Runtime.hpp"

extern const TypeInfo gTypeAiMoving;
extern const TypeInfo gTypeAiFiring;

bool AiMovingInit(AiMovingObject* object, const char*, const char* model, const LevelObject* record, s32 anims) {
    PlacementReset(&object->mPlace);
    if (model)
        object->mModel = ModelNew(model, anims);
    else
        object->mModel = 0;
    AiObjectInit(object, object, record);
    AiMoveInit(&object->mMoving, object, record);
    if (object->mModel) ModelPoseFor(object, object->mModel);
    return true;
}

static inline void Delete(AiMovingObject* object) {
    AiMovingObject* const self = object;
    if (self) reinterpret_cast<AiMovingFace*>(self)->Delete(1);
}

void AiMovingDestroy(AiMovingObject* object) {
    AiObjectDestroy(object);
    AiMoveDestroy(&object->mMoving);
    if (object->mModel) ModelDelete(object->mModel);
    Delete(object);
}

// The compiler's form of destructors: how > 0 frees the memory as well.
AiMovingObject* AiMovingDelete(AiMovingObject* object, s16 how) {
    if (object) {
        SetTable(object, 0x80, lbl_7FDCD4B8);
        CloseAi(reinterpret_cast<ObjectFront*>(object));
        if (how > 0) WObjectFree(object);
    }
    return object;
}

void AiMovingUpdate(AiMovingObject* object) {
    if (!(object->mFlags & kObjectAsleep)) {
        if (object->mMoving.mState->mMove && object->mMoving.mState->mMove->mSlide > 0.0f) {
            object->mMoving.mState->mMove->mSlide -= gObjectDelta;
            if (object->mMoving.mState->mMove->mSlide < 0.0f) object->mMoving.mState->mMove->mSlide = 0.0f;
        }
        if (object->mStunTime > 0.0f &&
            (!object->mMoving.mState->mMove || !(object->mMoving.mState->mMove->mFlags & kMoveNoFire)))
            reinterpret_cast<AiMovingFace*>(object)->UpdateStunned();
        AiObjectUpdate(object);
        AiMoveUpdate(&object->mMoving, gObjectDelta);
    } else {
        AiObjectUpdate(object);
    }
}

void AiMovingUpdateAsleep(AiMovingObject* object) {
    AiObjectUpdate(object);
    ModelPoseFor(object, object->mModel);
    RaysMoveObject(object, object->mRays);
}

void AiMovingDraw(AiMovingObject* object, s32 pass) {
    if (!object->mModel) return;
    Mtx34 matrix;
    PlacementMatrix(&object->mPlace, &matrix);
    switch (pass) {
    case 3: ModelDraw(object->mModel, 0, &matrix, 0x98, 0.0f); break;
    case 1: object->xdc_ = ModelDraw(object->mModel, 0, &matrix, 0, 0.0f); break;
    case 5: ModelDraw(object->mModel, 0, &matrix, 0x4C0002, 0.0f); break;
    case 0: ModelShadow(object->mModel, &matrix, object->xdc_, 1.0f); break;
    }
}

void AiMovingDeathSound(AiMovingObject* object) { fn_7FD50CF8(&object->mPlace, 0x92, 0xFFFF); }

void AiMovingHitSound(AiMovingObject*, HitInfo* hit) { fn_7FD50AFC(hit); }

void AiMovingFallSound(AiMovingFace* object) { object->DeathSound(); }

static inline ObjectId IdOf(const WObject* object) { return object->mId; }
static inline ObjectId PlayerId() { return gCraftManager.mCraft->mId; }

static inline AiGenericMove* NewMove() {
    AiGenericMove* const move = static_cast<AiGenericMove*>(MemNew(sizeof(AiGenericMove)));
    if (move) SetTable(move, 0x74, lbl_7FDCD2F0);
    return move;
}

s32 AiMovingDamage(AiMovingObject* object, HitInfo* hit) {
    if (WingmenHas(&gWingmen, IdOf(object))) WingmenHit(&gWingmen, object, hit);
    if (object->mMoving.mState->mFlock && object->mMoving.mState->mFlock->mSpots) return -1;
    if (object->mHealth != 0) {
        const s32 left = ObjectDamage(object, hit);
        if (hit->mKind == 10) {
            ObjectDelete(object);
            return 0;
        }
        const Placement* shooter = ObjectPlace(hit->x00_);
        Placement at;
        Vec3 way;
        if (!object->mMoving.mState->mMove || !(object->mMoving.mState->mMove->mFlags & kMoveNoSparks)) {
            if (shooter)
                VecNeg(&way, &shooter->mAxis.z);
            else if (hit->mWhere)
                way = hit->mWhere->mNormal;
            else
                VecNeg(&way, &object->mPlace.mAxis.z);
            PlacementAlong(&at, &way, &object->mPlace);
            PlacementRotateAxis(&at, kAxisX, RandomFloatRange(-5.0f, 5.0f));
            PlacementRotateAxis(&at, kAxisZ, RandomFloatRange(-5.0f, 5.0f));
            if (hit->mWhere) at.mPos = hit->mWhere->mSpot;
            HitSparksStart(&at, object->mId, 0.1f, 10.0f, 25.0f, 0.3f, 40.0f);
        }
        if ((!object->mMoving.mState->mFlock || !(object->mMoving.mState->mFlock->mFlags & ObjFlock::kSteady)) && left != -1 &&
            hit->mWhere && shooter) {
            Vec3 axis;
            VecSub(&axis, &hit->mWhere->mSpot, &object->mPlace.mPos);
            fn_7FC90D50(&axis);
            fn_7FC8FC40(&axis, &axis, &shooter->mAxis.z);
            fn_7FC90D50(&axis);
            f32 least;
            f32 most;
            reinterpret_cast<AiMovingFace*>(object)->HitTurn(&least, &most);
            PlacementRotateAround(&object->mPlace, &axis, RandomFloatRange(least, most));
        }
        if ((!object->mMoving.mState->mMove || !(object->mMoving.mState->mMove->mFlags & kMoveNoSparks)) && RandomUpTo(100) < 60) {
            VecSub(&way, &gObjectCamera->mPlace.mPos, &at.mPos);
            fn_7FC90D50(&way);
            PlacementAlong(&at, &way, &object->mPlace);
            DebrisThrow(&at, RandomRange(2, 4), 10000.0f, 0.5f, 1.0f, 20.0f, 100.0f, 50.0f, 1.0f, 0.5f);
        }
        if (left == 0) {
            AiFiringObject* firing =
                static_cast<AiFiringObject*>(fn_8004DDF8(object, 0x80, &gTypeAiFiring, &gTypeAiMoving, 0));
            if (firing) firing->mGun.mBurst = 0;
            AiObjectRemoveKinds(object);
            if (WObjectIs(object, kKind29)) WObjectRemoveKind(object, kKind29);
            if (object->mMoving.mState->mMove && (object->mMoving.mState->mMove->mFlags & kMoveJustGone)) {
                if (object->mMoving.mState->x0c_ == 1) {
                    LogPrintf("BLOKE DIE\n");
                    FlockRemove(object->mMoving.mState->mFlock, object);
                    object->mMoving.mState->mFlock = nullptr;
                }
                ObjectDelete(object);
                return 0;
            }
            if (hit->mKind == 8 || (hit->mKind != 9 && (Random() & 0xFF) < 170 && object->x7c_ == 0) ||
                (object->mMoving.mState->mMove && (object->mMoving.mState->mMove->mFlags & kMoveNoFall))) {
                ObjectSphere sphere;
                object->mTable->FindSphere(object, &sphere);
                const ObjectId id = object->mId;
                fn_7FC7C718(id, &object->mPlace.mPos, true, true, 3.0f * sphere.mRadius, 4.0f * sphere.mRadius,
                            2.0f + RandomFloatUpTo(0.5f));
                fn_7FC7C910(object->mId, &object->mPlace.mPos, 5, 10, true, true, 0.5f * sphere.mRadius, sphere.mRadius,
                            1.5f * sphere.mRadius, 4.0f * sphere.mRadius, 1.5f);
                if (!object->mMoving.mState->mMove || !(object->mMoving.mState->mMove->mFlags & kMoveNoSparks)) {
                    VecSub(&way, &gObjectCamera->mPlace.mPos, &at.mPos);
                    fn_7FC90D50(&way);
                    PlacementAlong(&at, &way, &object->mPlace);
                    DebrisThrow(&at, RandomRange(20, 30), 10000.0f, 1.0f, 2.0f, 20.0f, 100.0f, 50.0f, 1.0f, 0.5f);
                }
                reinterpret_cast<AiMovingFace*>(object)->DeathSound();
                ObjectDelete(object);
                return 0;
            }
            if (object->x7c_ == 0) {
                ObjectSphere sphere;
                object->mTable->FindSphere(object, &sphere);
                if ((Random() & 0xFF) < 128)
                    ExplosionAdd(&object->mPlace.mPos, true, true, 2.5f * sphere.mRadius, 1.5f * sphere.mRadius,
                                 2.0f + RandomFloatUpTo(0.5f));
                else
                    fn_7FC7C910(object->mId, &object->mPlace.mPos, 5, 10, true, true, 0.5f * sphere.mRadius, sphere.mRadius,
                                1.5f * sphere.mRadius, 0.4f * sphere.mRadius, 1.5f);
            }
            if (object->mMoving.mState->x0c_ == 1) {
                FlockRemove(object->mMoving.mState->mFlock, object);
                object->mMoving.mState->mFlock = nullptr;
            }
            object->mMoving.mState->x0c_ = kMoveFall;
            if (!object->mMoving.mState->mMove) {
                object->mMoving.mState->mMove = NewMove();
                object->mMoving.mState->mMove->Init(object, 0, 0);
            }
            object->mMoving.mState->mMove->mWobbleSize = RandomFloatRange(3.0f, 6.0f);
            object->mMoving.mState->mMove->mWobbleSpeed.z = RandomFloatRange(10.0f, 15.0f);
            if (object->mPlace.mAxis.x.y <= 0.0f)
                object->mMoving.mState->mMove->mWobbleSpeed.z = -object->mMoving.mState->mMove->mWobbleSpeed.z;
            object->mMoving.mState->mMove->mWobbleSpeed.x = RandomFloatRange(3.0f, 5.0f);
            if ((Random() & 0xFF) < 128)
                object->mMoving.mState->mMove->mWobbleSpeed.x = -object->mMoving.mState->mMove->mWobbleSpeed.x;
            object->mMoving.mState->mMove->mWobbleWait = 1.0f / 59.94f;
            if (object->x7c_ == 0) {
                fn_7FC90F94(&object->mPlace.x30_, &object->mPlace.x30_, &object->mPlace.mAxis.y,
                            RandomFloatRange(-10.0f, 10.0f));
                fn_7FC90F94(&object->mPlace.x30_, &object->mPlace.x30_, &object->mPlace.mAxis.x,
                            RandomFloatRange(-10.0f, 10.0f));
                VecScale(&object->mPlace.x30_, &object->mPlace.x30_, RandomFloatRange(1.1f, 1.4f));
                reinterpret_cast<AiMovingFace*>(object)->FallSound();
            }
            return -1;
        }
        reinterpret_cast<AiMovingFace*>(object)->HitSound(hit);
        if (object->mMoving.mState->mMove && object->mMoving.mState->mFlock &&
            !(object->mMoving.mState->mFlock->mFlags & ObjFlock::kSteady) &&
            (Random() & 0xFF) < object->mMoving.mState->mFlock->mDodgeChance)
            reinterpret_cast<AiMovingFace*>(object)->Dodge();
        return left;
    }
    if (hit->mShooter == PlayerId()) gStats.mHits++;
    return -1;
}

static inline f32 Size(f32 x) { return FAbs(x); }
static inline void Limit(f32* x, f32 most) {
    if (*x > most)
        *x = most;
    else if (*x < -most)
        *x = -most;
}

void AiMovingDodge(AiMovingObject* object) {
    object->mMoving.mState->mMove->SetMode(5);
    object->mMoving.mState->mMove->mStuckTime = RandomFloatRange(2.0f, 4.0f);
    if ((object->mMoving.mState->mFlock->mFlags & ObjFlock::kDodgeUp) && (Random() & 0xFF) < 64) {
        object->mMoving.mState->mMove->x60_ = RandomFloatRange(0.0f, 0.02268928f);
        object->mMoving.mState->mMove->x64_ = RandomFloatRange(0.008726646f, 0.02268928f);
        if ((Random() & 0xFF) < 128) object->mMoving.mState->mMove->x60_ = -object->mMoving.mState->mMove->x60_;
    } else {
        f32 turn = RandomFloatRange(0.006981317f, 0.013962634f);
        if ((Random() & 0xFF) < 128) turn = -turn;
        turn += object->mMoving.mState->mMove->mTurn;
        Limit(&turn, object->mMoving.mState->mFlock->mMostTurn);
        if (Size(turn) < 0.012217305f) {
            if (turn < 0.0f)
                turn = -0.012217305f;
            else
                turn = 0.012217305f;
        }
        if (gGame.mMission != 12) {
            object->mMoving.mState->mMove->x60_ = turn;
            object->mMoving.mState->mMove->x64_ = RandomFloatRange(0.0f, 0.0017453292f);
        } else {
            object->mMoving.mState->mMove->x60_ = 0.0f;
            object->mMoving.mState->mMove->x64_ = 0.0f;
        }
    }
    if ((Random() & 0xFF) < 128) object->mMoving.mState->mMove->x64_ = -object->mMoving.mState->mMove->x64_;
}

void AiMovingHitTurn(AiMovingObject* object, f32* least, f32* most) {
    if (object->mSide == 1) {
        *least = -5.0f;
        *most = 0.0f;
        return;
    }
    *least = -20.0f;
    *most = -15.0f;
}

void AiMovingOpenWings(AiMovingFace*, s32, f32) {}
void AiMovingCloseWings(AiMovingFace*, s32, f32) {}
void AiMovingTurning(AiMovingFace*, f32) {}
void AiMovingX78(AiMovingFace*, f32) {}
void AiMovingX7c(AiMovingFace*, f32) {}

f32 AiMovingX80(AiMovingFace*) { return 0.0f; }

bool AiMovingX44(AiMovingObject* object, bool on, bool r5, s32 r6, s32 r7) {
    if (object->mMoving.mState->mMove) return object->mMoving.mState->mMove->x2c_(on, r5, r6, r7);
    return true;
}

s32 AiMovingSceneCue(AiMovingObject* object, u32 r4, u32 cue, u32 value, f32 time) {
    return fn_7FD56A6C(object, r4, cue, value, -1, time);
}

bool AiMovingStunned(AiMovingObject* object, HitInfo*) {
    IonSparksAdd(object->mId, 0, true);
    return true;
}

void AiMovingRecover(AiMovingObject* object) {
    if (!object->mMoving.mState->mMove) return;
    object->mMoving.mState->mMove->mSlide = 3.0f;
    object->mMoving.mState->mMove->mSlideFollow = 0.01f;
}

void AiMovingUpdateStunned(AiMovingObject* object) {
    PlacementRotateAxis(&object->mPlace, kAxisZ, 59.94f * (1.4f * gObjectDelta));
    PlacementRotateAxis(&object->mPlace, kAxisX, 59.94f * (1.4f * gObjectDelta));
    PlacementSquare(&object->mPlace);
    if (object->mMoving.mState->mMove) AiRunInto(object, nullptr, nullptr);
    object->mTable->Move(object);
}

void AiMovingUpdateDodge(AiMovingObject* object) {
    if (!object->mMoving.mState->mMove) return;
    AiFiringObject* firing = static_cast<AiFiringObject*>(fn_8004DDF8(object, 0x80, &gTypeAiFiring, &gTypeAiMoving, 0));
    if (firing) firing->mGun.mFireWait = firing->mGun.mBurstWait;
    if (object->mMoving.mState->mMove->x64_ > 0.0f) {
        object->mMoving.mState->mMove->x64_ -= gObjectDelta;
        if (object->mMoving.mState->mMove->x64_ < 0.0f) object->mMoving.mState->mMove->x64_ = 0.0f;
        return;
    }
    object->mPlace.mPos.y += object->mMoving.mState->mMove->x60_ * gObjectDelta;
    object->mMoving.mState->mMove->mStuckTime -= gObjectDelta;
    if (object->mMoving.mState->mMove->mStuckTime < 0.0f) {
        if (object->mMoving.mState->mMove->x60_ > 0.0f) {
            object->mMoving.mState->mMove->x60_ -= 100.0f * gObjectDelta;
        } else {
            object->mMoving.mState->mMove->mStuckTime = 0.0f;
            object->mMoving.mState->mMove->x60_ = 0.0f;
            object->mMoving.mState->mMove->mFlags = object->mMoving.mState->mMove->mFlags & ~kMoveDodging;
        }
    } else if (object->mMoving.mState->mMove->x60_ < 30.0f) {
        object->mMoving.mState->mMove->x60_ += 100.0f * gObjectDelta;
    }
}
