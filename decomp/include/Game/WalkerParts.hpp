#pragma once

#include "Engine/HeightSurface.hpp"
#include "Engine/Math.hpp"
#include "Game/AiMoving.hpp"
#include "Game/AiObjects.hpp"
#include "Game/Effects.hpp"
#include "Game/Game.hpp"
#include "Game/HeightRay.hpp"
#include "Game/Level.hpp"
#include "Game/NewObject.hpp"
#include "Game/ObjectRegistry.hpp"
#include "Game/RayTests.hpp"
#include "Game/Walker.hpp"

// Inline helpers of the AT-AT and the AT-ST.

static inline LevelWalker* RecordOf(const AiObject* object) {
    return reinterpret_cast<LevelWalker*>(const_cast<LevelObject*>(object->mRecord));
}

static inline void ChangeKind(WObject* object, s32 from, s32 to) {
    WObjectRemoveKind(object, from);
    WObjectAddKind(object, to);
}

static inline s32 KindOf(const AiMove* move) {
    const AiMoveState* const state = move->mState;
    return state->x0c_;
}

static inline AiMover* MoverOf(const AiMove* move) {
    const AiMoveState* const state = move->mState;
    AiMover* const mover = state->mMover;
    return mover;
}

static inline void SetSpeed(AiMove* move, f32 speed, f32 seconds) {
    switch (KindOf(move)) {
    case kMovePath: {
        AiMover* const mover = MoverOf(move);
        AiMoverSetSpeed(mover, 0, speed, seconds);
        break;
    }
    case kMoveNone: break;
    }
}

// Brings it to a stop; the speed it had.
static inline f32 StopMoving(AiMove* move, f32 seconds) {
    f32 speed = 0.0f;
    switch (move->mState->x0c_) {
    case kMovePath: {
        AiMover* const mover = MoverOf(move);
        speed = mover->mSpeed;
        AiMoverSetSpeed(mover, 0, 0.0f, seconds);
        break;
    }
    case kMoveNone: break;
    }
    return speed;
}

static inline void VecSet(Vec3* v, f32 x, f32 y, f32 z) {
    v->x = x;
    v->y = y;
    v->z = z;
}

static inline void HitsAdd(WalkerHits* hits) {
    const f32 since = gGame.mTime - hits->mLast;
    hits->mLast = gGame.mTime;
    if (since < 2.0f) {
        hits->mCount++;
        hits->mLeft = 8.0f;
    }
}

// The angles about x and y that turn (0, 0, 1) to a direction, radians.
static inline void AnglesOf(const Vec3* dir, f32* pitch, f32* yaw) {
    Mtx34 m;
    Vec3 flat;
    VecSet(&flat, dir->x, 0.0f, dir->z);
    fn_7FC90D50(&flat);
    f32 cosine = VecDot(&lbl_7FDCA04C, &flat);
    f32 sign = dir->x < 0.0f ? -1.0f : 1.0f;
    *yaw = sign * fn_7FC8DE10(cosine);
    fn_7FC901CC(&m, -*yaw);
    fn_7FC8FBEC(&flat, &m, dir);
    fn_7FC90D50(&flat);
    cosine = VecDot(&lbl_7FDCA04C, &flat);
    sign = dir->y < 0.0f ? -1.0f : 1.0f;
    *pitch = sign * fn_7FC8DE10(cosine);
}

// Puts it on the ground, or on what stands there.
template <class T>
static inline void StandOnGround(T* walker) {
    f32 water;
    RayHit hit;
    Vec3 from, way;
    PlacementAim(&walker->mPlace, &gGame.x1d4_.mAxis.y, kAxisY);
    if (!HeightGroundAndWater(walker->mPlace.mPos.x, walker->mPlace.mPos.z, &walker->mPlace.mPos.y, &water, nullptr, nullptr)) {
        VecAddScaled(&from, &walker->mPlace.mPos, &walker->mPlace.mAxis.y, 20.0f);
        VecNeg(&way, &walker->mPlace.mAxis.y);
        if (fn_7FCACF80(&from, &way, 0xC, &hit, nullptr, 0, nullptr, 0, 200.0f)) walker->mPlace.mPos.y = hit.mSpot.y;
        walker->mInWater = 0;
    } else {
        walker->mInWater = walker->mPlace.mPos.y < water;
    }
}

static inline void SetTrackSpeed(AnimTrack* track, f32 speed) {
    if (track) track->mSpeed = speed;
}

// How a track moves the walker, for how fast it has to play.
#define MOVE_OF(move, track)                                                    \
    Vec3 move;                                                                  \
    if (track) {                                                                \
        const Vec3* const from = &track->mMove;                                 \
        move = *from;                                                           \
    } else {                                                                    \
        VecSet(&move, 0.0f, 0.0f, 0.0f);                                        \
    }

