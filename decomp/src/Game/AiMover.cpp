#include "Game/AiMover.hpp"

#include "Engine/Math.hpp"
#include "Engine/Placement.hpp"
#include "Game/AiMoving.hpp"
#include "Game/Atat.hpp"
#include "Game/Atst.hpp"
#include "Game/CameraView.hpp"
#include "Game/Flock.hpp"
#include "Game/Game.hpp"
#include "Game/Level.hpp"
#include "Game/ObjAtpt.hpp"
#include "Game/ObjectRegistry.hpp"
#include "Game/RayCast.hpp"
#include "Game/Script.hpp"
#include "System/Heap.hpp"
#include "System/Random.hpp"

struct ObjAtpt;

#define CAST(T, object, to) reinterpret_cast<T*>(fn_8004DDF8(object, 0x80, &to, &lbl_80094040, 0))
extern const TypeInfo lbl_80094040;     // WObject
extern const TypeInfo lbl_8009405C;     // OBJatst
extern const TypeInfo lbl_8009406C;     // OBJatat
extern const TypeInfo lbl_8009407C;     // OBJatpt

static inline const LevelPath* PathOf(u32 number) {
    if ((number & 0xFFFF) == 0 || (number & 0xFFFF) == 0xFFFF || (number >> 16 & 0xFF)) return nullptr;
    const LevelObject* const object = gLevel.mData->mObjects[(number & 0xFFFF) - 1];
    return object->mClass == LevelPath::kClass ? reinterpret_cast<const LevelPath*>(object) : nullptr;
}

static inline s32 FlagNumber(StateRef ref) {
    if ((ref & 0xFFFF) == 0 || (ref & 0xFFFF) == 0xFFFF) return 0;
    if ((ref >> 16 & 0xFF) == 3) return ref & 0xFFFF;
    if ((ref >> 16 & 0xFF) == 1) return (ref & 0xFFFF) + 0x80;
    return 0;
}

static inline void ChangeFlag(StateRef ref, s32 op) {
    const u16 number = ref;
    if (number == 0 || number == 0xFFFF || (ref >> 16 & 0xFF) != 3) return;
    switch (op) {
    case 0: lbl_7FDE8294[number >> 5 & 3] &= ~(1 << (number & 31)); break;
    case 1: lbl_7FDE8294[number >> 5 & 3] |= 1 << (number & 31); break;
    case 2: lbl_7FDE8294[number >> 5 & 3] ^= 1 << (number & 31); break;
    }
}

static inline void AddToCounter(StateRef ref, s32 amount) {
    const u16 number = ref;
    if (number == 0 || number == 0xFFFF || (ref >> 16 & 0xFF) != 4) return;
    lbl_7FDE82A4[number] += amount;
}

void AiMoveInit(AiMove* move, WObject* object, const LevelObject* record) {
    move->mObject = object;
    move->mState = &move->mOwnState;
    move->mState->x0c_ = kMoveNone;
    move->mState->mMove = nullptr;
    move->mState->mFlock = nullptr;
    move->mState->mMover = nullptr;
    move->mRecord = record;
    if (record && AiMoverWanted(record)) {
        move->mState->mMover = static_cast<AiMover*>(MemNew(sizeof(AiMover)));
        move->mState->x0c_ = kMovePath;
        AiMoverInit(move->mState->mMover, move->mObject, record);
    }
}

void AiMoveDestroy(AiMove* move) {
    if (move->mState->mMover) MemDelete(move->mState->mMover);
    move->mState->mMover = nullptr;
    if (move->mState->mFlock) FlockRemove(move->mState->mFlock, move->mObject);
    move->mState->mFlock = nullptr;
    if (move->mState->mMove) move->mState->mMove->Delete();
    move->mState->mMove = nullptr;
    move->mState->x0c_ = kMoveNone;
}

void AiMoveUpdate(AiMove* move, f32 dt) {
    switch (move->mState->x0c_) {
    case kMovePath: AiMoverUpdate(move->mState->mMover, dt); break;
    case kMoveForward: AiGenericMoveTowards(move->mState->mMove, 0, -1, dt, 0.0f, -123.0f); break;
    case kMoveFree: move->mState->mMove->Update(dt); break;
    case kMoveFall: AiGenericMoveFall(move->mState->mMove, dt); break;
    }
    if (move->mRecord) AreaTriggerUpdate(reinterpret_cast<TriggerUser*>(const_cast<LevelObject*>(move->mRecord)), &move->mObject->mPlace.mPos);
}

static inline void SplineOf(Spline* spline, const LevelPath* path) {
    spline->mNumPoints = path->mNumPoints;
    spline->mLengths = path->mLengths;
    spline->mSegments = reinterpret_cast<const SplineSegment* const*>(path->mLengths)[s32(path->mNumPoints - 2)];
}

static inline f32 LengthOf(const AiMover* mover) { return mover->mSpline.mLengths[mover->mSpline.mNumPoints - 3]; }

static inline void PlaceOnPath(AiMover* mover, Placement* place) {
    SplinePlaceAt(&mover->mSpline, mover->mLength, &mover->mAt);
    VecAdd(&place->mPos, &mover->mAt.mPos, &mover->mPath->mPos);
}

static inline void AxesOnPath(AiMover* mover, Placement* place) {
    place->mAxis.z = mover->mAt.mForward;
    fn_7FC8FC40(&place->mAxis.y, &mover->mAt.mForward, &mover->mAt.mRight);
    PlacementSquare(place);
}

bool AiMoverSetPath(AiMover* mover, const LevelPath* path, f32 speed, f32 start, f32 x0c, f32 x10, f32 lean) {
    mover->mPath = path;
    mover->mNextPath = nullptr;
    SplineOf(&mover->mSpline, path);
    mover->mAt.mSegment = 0;
    mover->mAt.mLean = lean;
    mover->x58_ = -1;
    mover->mLaps = 0;
    mover->mSpeedTo = speed;
    mover->mSpeedFrom = speed;
    mover->mSpeed = speed;
    mover->mSpeedChanges = 0;
    mover->mTurns = 0;
    mover->mFlag = 0;
    mover->mLength = start > 1.0f ? 0.0f : start * LengthOf(mover);
    if (path->mNumEvents)
        mover->mEventLength = path->mEvents[0].mLength;
    else
        mover->mEventLength = 10000000.0f;
    mover->mEvent = 0;
    mover->xd8_ = lean;
    mover->xdc_ = 150.0f;
    mover->mBob = 0.0f;
    mover->mHeight = 0.0f;
    Placement* const place = &mover->mObject->mPlace;
    PlaceOnPath(mover, place);
    AxesOnPath(mover, place);
    return true;
}

bool AiMoverWanted(const LevelObject* record) {
    const LevelMovement* const movement = LevelObjectMovement(record);
    if (!movement) return false;
    if (PathOf(movement->mPath)) return true;
    return false;
}

bool AiMoverInit(AiMover* mover, WObject* object, const LevelObject* record) {
    mover->mRecord = record;
    const LevelMovement* const movement = LevelObjectMovement(record);
    if (!movement) return false;
    const LevelPath* path;
    if (!(path = PathOf(movement->mPath))) return false;
    const LevelSpeed* const speed = LevelObjectSpeed(record);
    f32 start;
    if (speed)
        start = speed->mSpeed;
    else
        start = 30.0f;
    mover->mObject = object;
    AiMoverSetPath(mover, path, start, movement->mStart, movement->x0c_, movement->x10_, 75.0f);
    if (movement->mHeight > 0.0f) {
        mover->mHeight = movement->mHeight;
        const f32 bob = movement->mBob;
        mover->mBob = bob;
        if (bob > 0.0f) {
            mover->mBobRate = 1.0f;
            mover->mBobFrom = 0.0f;
            mover->mBobPart = 0.0f;
            mover->mBobTo = mover->mBob * RandomUpTo(100) / 100.0f;
        }
    }
    if (mover->mFlag = FlagNumber(movement->mFlag)) {
        if (!TestFlag(mover->mFlag)) {
            mover->mSpeedFrom = 0.0f;
            mover->mSpeed = 0.0f;
        }
    }
    return true;
}

static inline void TurnOnPath(Vec4* turn, const AiMover* mover) {
    Mtx34 m;
    Vec3 up;
    fn_7FC8FD64(&m, &mover->mAt.mRight, 0);
    fn_7FC8FD64(&m, &mover->mAt.mForward, 2);
    fn_7FC8FC40(&up, &mover->mAt.mForward, &mover->mAt.mRight);
    fn_7FC8FD64(&m, &up, 1);
    fn_7FC8F184(turn, &m);
}

static inline void PlaceTurned(Placement* place, const Vec4* turn) {
    Mtx34 m;
    fn_7FC8F304(&m, turn);
    fn_7FC907C8(&m, &place->mPos);
    PlacementFromScaledMatrix(place, &m);
}

void AiMoverUpdate(AiMover* mover, f32 dt) {
    Placement* const place = &mover->mObject->mPlace;
    AiHeading(mover->mAt.mForward.x, mover->mAt.mForward.z);
    const Vec3 before = mover->mAt.mPos;
    if (mover->mFlag && TestFlag(mover->mFlag)) {
        mover->mFlag = 0;
        mover->mSpeedChanges = 1;
        mover->mSpeedByLength = 0;
        mover->mSpeedPart = 0.0f;
        mover->mSpeedRate = 1.0f;
    }
    f32 part;
    if (mover->mSpeedChanges) {
        if (!mover->mSpeedByLength) {
            part = mover->mSpeedPart += mover->mSpeedRate * dt;
        } else {
            part = (mover->mSpeedRate - (mover->mSpeedPart - mover->mLength)) / mover->mSpeedRate;
        }
        if (part >= 1.0f) {
            mover->mSpeed = mover->mSpeedTo;
            mover->mSpeedChanges = 0;
        } else {
            mover->mSpeed = mover->mSpeedFrom + part * (mover->mSpeedTo - mover->mSpeedFrom);
        }
    }
    if (mover->mTurns && !mover->mTurnByLength) mover->mTurnPart += mover->mTurnRate * dt;

    const f32 way = mover->mSpeed * dt;
    while (mover->mLength + way >= mover->mEventLength) {
        AiMoverEvent(mover, mover->mPath->mEvents[mover->mEvent].mWhat);
        mover->mEvent++;
        if (mover->mEvent < mover->mPath->mNumEvents)
            mover->mEventLength = mover->mPath->mEvents[mover->mEvent].mLength;
        else
            mover->mEventLength = 1000000.0f;
    }
    mover->mLength += way;
    if (mover->mLength > LengthOf(mover)) {
        mover->mLaps++;
        const LevelPath* const path = mover->mPath;
        AddToCounter(path->mCounter, path->mAmount);
        ChangeFlag(path->mFlag, path->mFlagOp);
        if (path->mScript)
            ScriptRun(reinterpret_cast<void*>(path->mScript + u32(path)), true, const_cast<LevelPath*>(path),
                      const_cast<LevelObject*>(mover->mRecord));
        if (mover->mNextPath || AiMoverNextPath(mover)) {
            mover->mLength -= LengthOf(mover);
            mover->mPath = mover->mNextPath;
            mover->mNextPath = nullptr;
            mover->mSpline.mNumPoints = mover->mPath->mNumPoints;
            mover->mSpline.mLengths = mover->mPath->mLengths;
            mover->mSpline.mSegments =
                reinterpret_cast<const SplineSegment* const*>(mover->mPath->mLengths)[s32(mover->mSpline.mNumPoints - 2)];
            mover->mAt.mSegment = 0;
        } else {
            ObjectDelete(mover->mObject);
            return;
        }
        mover->mEvent = 0;
        if (mover->mPath->mNumEvents)
            mover->mEventLength = mover->mPath->mEvents[0].mLength;
        else
            mover->mEventLength = 10000000.0f;
    }

    PlaceOnPath(mover, place);
    VecSub(&place->x30_, &mover->mAt.mPos, &before);
    VecScale(&place->x30_, &place->x30_, 1.0f / gObjectDelta);
    place->x3c_ = fn_7FC90A9C(&place->x30_);
    if (place->x3c_ > 1.5f * mover->mSpeed) {       // it has jumped, to another path
        place->x3c_ = 0.0001f;
        fn_7FC90D50(&place->x30_);
        VecScale(&place->x30_, &place->x30_, place->x3c_);
    }

    if (mover->mTurns) {
        if (mover->mTurnBegins)
            TurnOnPath(&mover->mTurnFrom, mover);
        else if (mover->mTurnsBack)
            TurnOnPath(&mover->mTurnTo, mover);
        if (mover->mTurnByLength == 1)
            part = (mover->mTurnRate - (mover->mTurnPart - mover->mLength)) / mover->mTurnRate;
        else
            part = mover->mTurnPart;
        if (part >= 1.0f) {
            if (mover->mTurnsBack) {
                mover->mTurns = 0;
            } else {
                mover->mTurnByLength = 0;
                mover->mTurnPart = 1.0f;
                mover->mTurnBegins = 0;
            }
            PlaceTurned(place, &mover->mTurnTo);
        } else {
            Vec4 turn;
            fn_7FC8F0C4(&turn, &mover->mTurnFrom, &mover->mTurnTo, part);
            PlaceTurned(place, &turn);
        }
    } else {
        AxesOnPath(mover, place);
    }

    if (mover->mHeight > 0.0f) {
        f32 bob = 0.0f;
        if (mover->mBob > 0.0f) {
            if ((mover->mBobPart += dt * mover->mBobRate) > 1.0f) {
                mover->mBobFrom = mover->mBobTo;
                mover->mBobTo = mover->mBob * RandomUpTo(100) / 100.0f;
                mover->mBobPart -= 1.0f;
            }
            bob = (mover->mBobFrom * (1.0f - mover->mBobPart) + mover->mBobTo * mover->mBobPart) *
                  fn_7FC8E6BC(2.0f * (3.1415927f * mover->mBobPart));
        }
        Vec3 down;
        Vec3 from;
        VecScale(&down, &gGame.x1d4_.mAxis.y, -1.0f);
        VecAddScaled(&from, &place->mPos, &down, -200.0f);
        RayHit hit;
        if (fn_7FCACF80(&from, &down, kRayGround | kRayWater, &hit, nullptr, 0, nullptr, 0, 400.0f))
            VecAddScaled(&place->mPos, &from, &down, bob + (hit.mDistance - mover->mHeight));
        else
            VecAddScaled(&place->mPos, &place->mPos, &down, bob);
    }
}

static inline s32 CounterNumber(StateRef ref) {
    if ((ref & 0xFFFF) == 0 || (ref & 0xFFFF) == 0xFFFF || (ref >> 16 & 0xFF) != 4) return 0;
    return ref & 0xFFFF;
}

bool AiMoverNextPath(AiMover* mover) {
    if (mover->mPath->x58_) return false;
    const LevelPathNext* next = mover->mPath->mNext;
    u32 open[LevelPath::kMostNext];
    bool met = false;
    s32 count = 0;
    for (s32 i = 0; i < LevelPath::kMostNext; i++, next++) {
        if (!PathOf(next->mPath)) continue;
        const s32 flag = FlagNumber(next->mFlag);
        if (flag != 0) {
            if (!TestFlag(flag)) continue;
            met = true;
        }
        s32 counter;
        if ((counter = CounterNumber(next->mCounter)) != 0) {
            const s32 value = lbl_7FDE82A4[counter & 0x7F];
            switch (next->mTest) {
            case 0: met = value >= next->mValue; break;
            case 1: met = value > next->mValue; break;
            case 2: met = value == next->mValue; break;
            case 3: met = value != next->mValue; break;
            case 4: met = value < next->mValue; break;
            case 5: met = value <= next->mValue; break;
            }
            if (!met) continue;
        }
        if (met) {
            if ((mover->mNextPath = PathOf(next->mPath))) return true;
            met = false;
        } else {
            open[count] = next->mPath;
            count++;
        }
    }
    if (count > 0) {
        s32 which = RandomUpTo(count);
        if (which >= count) which = count - 1;
        if ((mover->mNextPath = PathOf(open[which]))) return true;
    }
    mover->mNextPath = mover->mPath;
    return true;
}

static inline const LevelEvent* EventOf(u32 number) {
    if ((number & 0xFFFF) == 0 || (number & 0xFFFF) == 0xFFFF || (number >> 16 & 0xFF)) return nullptr;
    const LevelObject* const object = gLevel.mData->mObjects[(number & 0xFFFF) - 1];
    return object->mClass == 0 ? reinterpret_cast<const LevelEvent*>(object) : nullptr;
}

// Where the event that ends a change is among the path's, from the next one on; their number if it isn't there.
static inline s32 NextEvent(const AiMover* mover, const LevelEventChange* change) {
    s32 i;
    for (i = mover->mEvent; i < mover->mPath->mNumEvents; i++)
        if (change->mUntil == mover->mPath->mEvents[i].mWhat) break;
    return i;
}

static inline f32 LengthAt(const AiMover* mover, s32 i) { return mover->mPath->mEvents[i].mLength; }

void AiMoverEvent(AiMover* mover, u32 number) {
    Mtx34 m;
    Vec3 forward;
    Vec3 right;
    const LevelEvent* const event = EventOf(number);
    if (!event) return;
    const s32 flag = FlagNumber(event->mFlag);
    if (flag != 0 && !TestFlag(flag)) return;
    const s32 counter = CounterNumber(event->mCounter);
    if (counter != 0 && lbl_7FDE82A4[counter & 0x7F] < event->mLeast) return;
    switch (event->mKind) {
    case kEventState: {
        const LevelEventState* const state = static_cast<const LevelEventState*>(event);
        ChangeFlag(state->mChangeFlag, state->mFlagOp);
        AddToCounter(state->mAddTo, state->mAmount);
        if (state->mScript)
            fn_7FC96A1C(reinterpret_cast<void*>(u32(event) + state->mScript), true, const_cast<LevelEvent*>(event), mover->mObject->mId);
        break;
    }
    case kEventSpeed: {
        const LevelEventChange* const change = static_cast<const LevelEventChange*>(event);
        f32 speed;
        if (change->x64_)
            speed = mover->mSpeed * change->mSpeed;
        else
            speed = change->mSpeed;
        if (!change->mUntil) {
            AiMoverSetSpeed(mover, false, speed, change->mSeconds);
        } else {
            s32 i = NextEvent(mover, change);
            if (i < mover->mPath->mNumEvents) AiMoverSetSpeed(mover, true, speed, LengthAt(mover, i));
        }
        break;
    }
    case kEventTurn: {
        const LevelEventChange* const turn = static_cast<const LevelEventChange*>(event);
        if (turn->x64_) break;
        mover->mTurnFrom = mover->mTurnTo;
        mover->mTurnsBack = 0;
        mover->mTurnBegins = 0;
        if (turn->mBack) {
            mover->mTurnsBack = 1;
        } else {
            if (!mover->mTurns) mover->mTurnBegins = 1;
            fn_7FC8FF80(&m, event->mAngles.x);
            fn_7FC908C0(&m, event->mAngles.y);
            fn_7FC90960(&m, event->mAngles.z);
            right.x = -m.m[0][0];       // nothing uses these two
            right.y = -m.m[1][0];
            right.z = -m.m[2][0];
            fn_7FC90D50(&right);
            forward.x = -m.m[0][2];
            forward.y = -m.m[1][2];
            forward.z = -m.m[2][2];
            fn_7FC90D50(&forward);
            fn_7FC8F184(&mover->mTurnTo, &m);
        }
        if (!turn->mUntil) {
            if (turn->mSeconds <= 0.0f)
                mover->mTurnRate = 1000000000.0f;
            else
                mover->mTurnRate = 1.0f / turn->mSeconds;
            mover->mTurnPart = 0.0f;
            mover->mTurnByLength = 0;
        } else {
            s32 i = NextEvent(mover, turn);
            if (i >= mover->mPath->mNumEvents) break;
            const f32 length = mover->mPath->mEvents[i].mLength;
            const f32 way = length - mover->mLength;
            if (way <= 0.0f) {
                mover->mTurnRate = 1000000000.0f;
                mover->mTurnPart = 0.0f;
                mover->mTurnByLength = 0;
            } else {
                mover->mTurnPart = length;
                mover->mTurnRate = way;
                mover->mTurnByLength = 1;
            }
        }
        mover->mTurns = 1;
        break;
    }
    case kEventWalk: {
        const LevelObject* const object = reinterpret_cast<const LevelObject*>(event);
        switch (mover->mRecord->mKind) {
        case 0x9C: AtstWait(CAST(ObjAtst, mover->mObject, lbl_8009405C), object); break;
        case 0x9B: AtatWait(CAST(ObjAtat, mover->mObject, lbl_8009406C), object); break;
        case 0x9D: fn_7FD04FF8(CAST(ObjAtpt, mover->mObject, lbl_8009407C), object); break;
        }
        break;
    }
    }
}

void AiMoverSetSpeed(AiMover* mover, u8 byLength, f32 speed, f32 until) {
    const f32 old = mover->mSpeed;
    mover->mSpeedTo = speed;
    if (old == speed) return;
    mover->mSpeedFrom = old;
    if (!byLength) {
        if (until <= 0.0f)
            mover->mSpeedRate = 1000000000.0f;
        else
            mover->mSpeedRate = 1.0f / until;
        mover->mSpeedPart = 0.0f;
        mover->mSpeedByLength = 0;
    } else {
        const f32 way = until - mover->mLength;
        if (way <= 0.0f) {
            mover->mSpeedRate = 1000000000.0f;
            mover->mSpeedPart = 0.0f;
            mover->mSpeedByLength = 0;
        } else {
            mover->mSpeedPart = until;
            mover->mSpeedRate = way;
            mover->mSpeedByLength = 1;
            if (0.0f == mover->mSpeedFrom) mover->mSpeedFrom = 0.5f;
        }
    }
    mover->mSpeedChanges = 1;
}

void AiMoverPlaceNear(AiMover* mover, const Vec3* pos, Placement* out) {
    Vec3 at;
    VecSub(&at, pos, &mover->mPath->mPos);
    mover->mLength = SplineNearest(&mover->mSpline, &mover->mAt, &at, &out->mPos);
    SplinePlaceAt(&mover->mSpline, mover->mLength, &mover->mAt);
    VecAdd(&out->mPos, &out->mPos, &mover->mPath->mPos);
    AiMoverUpdate(mover, 0.0f);
    out->mAxis.x = mover->mObject->mPlace.mAxis.x;
    out->mAxis.z = mover->mObject->mPlace.mAxis.z;
    out->mAxis.y = mover->mObject->mPlace.mAxis.y;
}

void AiMoverWaitFor(AiMover* mover, s32 flag, f32) {
    if (flag <= 0) return;
    if (TestFlag(flag)) return;
    mover->mFlag = flag;
    mover->mSpeedFrom = 0.0f;
    mover->mSpeed = 0.0f;
}

f32 AiMoverEventLength(const AiMover* mover, u32 number) {
    for (s32 i = 0; i < mover->mPath->mNumEvents; i++)
        if (number == mover->mPath->mEvents[i].mWhat) return mover->mPath->mEvents[i].mLength;
    return -1.0f;
}
