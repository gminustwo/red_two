#include "Engine/ModelPackage.hpp"
#include "Engine/Placement.hpp"
#include "Game/AiMover.hpp"
#include "Game/AiMoving.hpp"
#include "Game/AiObjects.hpp"
#include "Game/IonSparks.hpp"
#include "Game/Level.hpp"
#include "Game/NewObject.hpp"
#include "Game/ObjectRegistry.hpp"
#include "Game/Scene.hpp"
#include "System/Memory.hpp"
#include "System/Random.hpp"

static inline void SetPose(const AiWingedObject* object) {
    fn_7FC99AE8(reinterpret_cast<u32*>(object->mWingPose));
    ModelPoseFor(const_cast<AiWingedObject*>(object), object->mModel);
}
static inline void PosePart(const AiWingedObject* object, s32 part) {
    fn_7FC99AC0(reinterpret_cast<u32*>(object->mWingPose), object->mWingParts[part], object->mWings);
}
static inline void PoseWings(const AiWingedObject* object) {
    for (s32 i = 0; i < object->mNumWingParts; i++) PosePart(object, i);
    SetPose(object);
}
static inline const AiGenericMove* MoveOf(const AiMovingObject* object) { return object->mMoving.mState->mMove; }

static inline void Delete(AiMovingObject* object) {
    AiMovingObject* const self = object;
    if (self) reinterpret_cast<AiMovingFace*>(self)->Delete(1);
}

bool AiFiringInit(AiFiringObject* object, const char*, const char* model, const LevelObject* record, AiGunFire fire,
                  s32 anims) {
    PlacementReset(&object->mPlace);
    if (model)
        object->mModel = ModelNew(model, anims);
    else
        object->mModel = 0;
    AiObjectInit(object, object, record);
    AiMoveInit(&object->mMoving, object, record);
    if (object->mModel) ModelPoseFor(object, object->mModel);
    AiGunInit(&object->mGun, object, -1, record, 0);
    object->mGun.mFire = fire;
    AiObjectAddGun(object, &object->mGun);
    return true;
}

bool AiFiringStunned(AiFiringObject* object, HitInfo*) {
    AiSeekerForget(&object->mGun);
    IonSparksAdd(object->mId, 0, true);
    return true;
}

void AiFiringUpdate(AiFiringObject* object) {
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
    if (MoveOf(object) && (MoveOf(object)->mFlags & kMoveNoFire)) object->mGun.mFireWait = object->mGun.mBurstWait;
}

s32 AiFiringSceneCue(AiFiringObject* object, u32 r4, u32 cue, u32 value, f32 time) {
    switch (s32(cue)) {
    case 0xFFFF:
        object->mGun.mFireAsleep = 1;
        object->mGun.mFireWait = 0.0f;
        return 0;
    default: return fn_7FD56A6C(object, r4, cue, value, -1, time);
    }
}

bool AiWingedInit(AiWingedObject* object, const char* name, const char* model, const LevelObject* record, AiGunFire fire,
                  const AiModelInfo* info, u8 part) {
    AiMovingInit(object, name, model, record, 0);
    AiGunInit(&object->mGun, object, -1, record, 0);
    object->mGun.mFire = fire;
    AiObjectAddGun(object, &object->mGun);
    object->mWingParts[0] = part;
    object->mNumWingParts = 1;
    object->mWingsWait = 0.0f;
    reinterpret_cast<AiMovingFace*>(object)->OpenWings(false, 1.0f);
    object->mWings = object->mWingsTo;
    object->mWingPose = new BonePose(object, object->mModel);
    object->mWingAnim = static_cast<const ModelAnim*>(LevelFindAnimation(info->mModel, nullptr));
    fn_7FC99A74(reinterpret_cast<u32*>(object->mWingPose), object->mWingAnim);
    PosePart(object, 0);
    SetPose(object);
    return true;
}

void AiWingedAddPart(AiWingedObject* object, u8 part) {
    object->mWingParts[object->mNumWingParts] = part;
    PosePart(object, object->mNumWingParts);
    object->mNumWingParts++;
}

void AiWingedOpen(AiWingedObject* object, s32 now, f32 mostWait) {
    if (object->mWingsTo == 0.0f && !now) {
        const f32 wait = RandomFloatUpTo(mostWait);
        object->mWingsWait = wait;
        if (wait == 0.0f) reinterpret_cast<AiMovingFace*>(object)->WingsOpened();
    }
    object->mWingsTo = 1.0f;
    if (now) {
        object->mWings = object->mWingsTo;
        PoseWings(object);
    }
}

void AiWingedOpened(AiWingedObject*) {}

void AiWingedClose(AiWingedObject* object, s32 now, f32 mostWait) {
    if (object->mWingsTo == 1.0f && !now) {
        const f32 wait = RandomFloatUpTo(mostWait);
        object->mWingsWait = wait;
        if (wait == 0.0f) reinterpret_cast<AiMovingFace*>(object)->WingsClosed();
    }
    object->mWingsTo = 0.0f;
    if (now) {
        object->mWings = object->mWingsTo;
        PoseWings(object);
    }
}

void AiWingedClosed(AiWingedObject*) {}

void AiWingedUpdate(AiWingedObject* object) {
    if (object->mWingsWait > 0.0f) {
        object->mWingsWait -= gObjectDelta;
        if (object->mWingsWait <= 0.0f) {
            if (object->mWingsTo >= 0.5f)
                reinterpret_cast<AiMovingFace*>(object)->WingsOpened();
            else
                reinterpret_cast<AiMovingFace*>(object)->WingsClosed();
        }
    } else if (object->mWingsTo != object->mWings) {
        // slow at both ends
        f32 step;
        if (object->mWings < 0.2f) {
            step = 5.0f * object->mWings;
            if (step < 0.01f) step = 0.01f;
            step *= gObjectDelta;
        } else if (object->mWings < 0.8f) {
            step = gObjectDelta;
        } else {
            step = 5.0f * (1.0f - object->mWings);
            if (step < 0.01f) step = 0.01f;
            step *= gObjectDelta;
        }
        if (object->mWings < object->mWingsTo) {
            object->mWings += step;
            if (object->mWings > object->mWingsTo) object->mWings = object->mWingsTo;
        } else {
            object->mWings -= step;
            if (object->mWings < object->mWingsTo) object->mWings = object->mWingsTo;
        }
        PoseWings(object);
    }
    if (object->mWings != 1.0f) object->mGun.mFireWait = object->mGun.mBurstWait;
    AiMovingUpdate(object);
    if (MoveOf(object) && (MoveOf(object)->mFlags & kMoveNoFire)) object->mGun.mFireWait = object->mGun.mBurstWait;
}

void AiWingedDestroy(AiWingedObject* object) {
    fn_7FC99A08(reinterpret_cast<u32*>(object->mWingPose), 1);
    AiObjectDestroy(object);
    AiMoveDestroy(&object->mMoving);
    if (object->mModel) ModelDelete(object->mModel);
    Delete(object);
}

// The compiler's form of destructors: how > 0 frees the memory as well.
AiWingedObject* AiWingedDelete(AiWingedObject* object, s16 how) {
    if (object) {
        SetTable(object, 0x80, lbl_7FDCD378);
        CloseFiring(reinterpret_cast<ObjectFront*>(object));
        if (how > 0) WObjectFree(object);
    }
    return object;
}

AiFiringObject* AiFiringDelete(AiFiringObject* object, s16 how) {
    if (object) {
        SetTable(object, 0x80, lbl_7FDCD41C);
        CloseMoving(reinterpret_cast<AiMovingObject*>(reinterpret_cast<ObjectFront*>(object)));
        if (how > 0) WObjectFree(object);
    }
    return object;
}
