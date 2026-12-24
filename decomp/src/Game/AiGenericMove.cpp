#include "Engine/HeightTerrain.hpp"
#include "Engine/Math.hpp"
#include "Engine/ModelPackage.hpp"
#include "Engine/Placement.hpp"
#include "Game/AiMover.hpp"
#include "Game/AiMoving.hpp"
#include "Game/AiShared.hpp"
#include "Game/Debris.hpp"
#include "Game/Effects.hpp"
#include "Game/Explosion.hpp"
#include "Game/Flock.hpp"
#include "Game/Game.hpp"
#include "Game/HeightRay.hpp"
#include "Game/ObjectRegistry.hpp"
#include "Game/RayCast.hpp"
#include "Game/Sounds.hpp"
#include "Game/Weapons.hpp"
#include "Game/Wingmen.hpp"
#include "System/Heap.hpp"
#include "System/Log.hpp"
#include "System/Random.hpp"
#include "System/Runtime.hpp"

// AiGenericMove: how objects fly or drive by themselves. They follow a target, turn away from what is in front of them, bank
// and wobble. Rates are per 60th of a second: 59.94 is what the television shows in one.

extern f32 lbl_80095D7C;                    // seconds, next to gObjectDelta; the frame before, a guess
extern const TypeInfo gTypeWObjectOfMove, gTypeAiMoving, gTypeAiFiring, gTypeAiHover, gTypePlayerCraftOfMove;

typedef void (*AiMoveModeFn)(AiGenericMove* move, f32 dt);
extern const AiMoveModeFn kAiMoveModes[kAiNumMoveModes] = {    // the wingmen's do without the time step
    AiGenericMoveStay,
    reinterpret_cast<AiMoveModeFn>(WingmanFormation),
    reinterpret_cast<AiMoveModeFn>(WingmanTurn),
    reinterpret_cast<AiMoveModeFn>(WingmanAttack),
    reinterpret_cast<AiMoveModeFn>(WingmanRetreat),
    reinterpret_cast<AiMoveModeFn>(AiGenericMoveDodge),
    AiGenericMoveStay,
    AiGenericMoveStay};
extern const u32 kAvoidKinds[2], kAvoidNearKinds[1], kRunIntoKinds[1];
const u32 kAvoidKinds[2] = {0x22, 1};      // of the objects that RayCast looks at; only the first is used
const u32 kAvoidNearKinds[1] = {1};
const u32 kRunIntoKinds[1] = {8};

static const f32 kPi = 3.1415927f;
static const f32 kTwoPi = 6.2831855f;

static inline f32 Degrees(f32 radians) { return 57.29578f * radians; }

void AiGenericMoveInit(AiGenericMove* move, AiMovingObject* object, s32 xe0, u8 mode) {
    move->mObject = object;
    move->mTurn = 0.0f;
    move->mWobble = 0.0f;
    move->mWobbleWait = 0.0f;
    move->mWobbleBy.x = 0.0f;
    move->mWobbleBy.y = 0.0f;
    move->mWobbleBy.z = 0.0f;
    move->mWobbleSpeed.x = 0.0f;
    move->mWobbleSpeed.y = 0.0f;
    move->mWobbleSpeed.z = 0.0f;
    move->mWobbleSize = 0.0f;
    move->mTarget = kNoObject;
    move->xe0_ = xe0;
    move->mMode = mode;
    move->mFlags = 0;
    move->mModeTime = 0.0f;
    move->xd8_ = 0.0f;
    move->xd4_ = 0.0f;
    move->mStuckTime = 0.0f;
    move->x60_ = 0.0f;
    move->x64_ = 0.0f;
    move->xdc_ = 0.0f;
    move->mBankFactor = 1.0f;
    move->mSlideFollow = 1.0f;
    move->mSlide = 0.0f;
}

void AiGenericMoveDelete(AiGenericMove* move) { MemDelete(move); }

#define ROTATE_AROUND_Y(v, sine, cosine)      \
    x = (v).x;                                \
    (v).x = x * cosine + (v).z * sine;        \
    (v).z = (v).z * cosine - x * sine;

f32 AiTurnHeading(AiGenericMove*, Placement* place, f32* turned, f32 from, f32 to, f32 rate, f32 most) {
    const f32 way = AiAngleTo(from, to);
    f32 turn = way;
    if (way > most)
        turn = most;
    else if (turn < -most)
        turn = -most;
    const f32 step = 59.94f * rate;
    turn *= step;
    if (FAbs(turn) > FAbs(way)) turn = way;
    f32 cosine;
    const f32 sine = fn_7FC8E3E8(turn, &cosine);
    f32 x;
    ROTATE_AROUND_Y(place->mAxis.z, sine, cosine)
    ROTATE_AROUND_Y(place->mAxis.x, sine, cosine)
    ROTATE_AROUND_Y(place->mAxis.y, sine, cosine)
    if (step != 0.0f)
        turn /= step;
    else
        turn = 0.0f;
    *turned = turn;
    return turn;
}

// The level axis at the right of where a place points.
#define LEVEL_AXIS(axis, place)                                \
    if ((place)->mAxis.z.x != 0.0f || (place)->mAxis.z.z != 0.0f) { \
        (axis).x = (place)->mAxis.z.z;                         \
        (axis).y = 0.0f;                                       \
        (axis).z = -(place)->mAxis.z.x;                        \
    } else {                                                   \
        (axis).x = (place)->mAxis.y.x;                         \
        (axis).y = 0.0f;                                       \
        (axis).z = (place)->mAxis.y.z;                         \
    }

f32 AiTurnPitch(AiGenericMove*, Placement* place, f32 pitch, f32 rate, f32 most) {
    const f32 now = AiPlacePitch(place);
    const f32 turn = AiAngleTo(AiAngleTowards(now, pitch, most), now);
    Vec3 axis;
    LEVEL_AXIS(axis, place)
    f32 step = 59.94f * (turn * rate);
    const f32 way = AiAngleTo(pitch, now);
    if (FAbs(step) > FAbs(way)) step = way;
    PlacementRotateAround(place, &axis, Degrees(step));
    return turn;
}

#define UP_OR_DOWN(axis, place)     \
    (axis).x = 0.0f;                \
    if ((place)->mAxis.y.y >= 0.0f) \
        (axis).y = 1.0f;            \
    else                            \
        (axis).y = -1.0f;           \
    (axis).z = 0.0f;

f32 AiSteer(AiGenericMove* move, Placement* place, const Vec3* at, f32* away, bool* avoided, bool wobbled, s32* what, f32 ahead,
            f32 mostTurn) {
    const f32 dt = gObjectDelta;
    if (!(move->mObject->mMoving.mState->mMove->mFlags & kMoveLevel) && !wobbled) move->WobbleOff(place);
    Mtx34 m;
    Vec4 inverse;
    Vec3 way;
    f32 pitch, heading, roll;
    PlacementEuler(place, &roll, &pitch, &heading);
    Placement level = *place;
    PlacementRotateAxis(&level, kAxisZ, 57.29578f * roll);
    PlacementMatrix(&level, &m);
    fn_7FC8F184(&inverse, &m);
    inverse.x = -inverse.x;
    inverse.y = -inverse.y;
    inverse.z = -inverse.z;
    way.x = at->x - place->mPos.x;
    way.y = at->y - place->mPos.y;
    way.z = at->z - place->mPos.z;
    Vec3 own;
    fn_7FC8E9E0(&own, &way, &inverse);
    f32 part;
    if (own.z != 0.0f)
        part = 1.0f / own.z;
    else
        part = 1.0f;
    f32 most;
    if (mostTurn != -123.0f) {
        const f32 distance = own.x * own.x + own.y * own.y + own.z * own.z;
        if (own.z > 0.0f && distance < 250000.0f)
            most = mostTurn;
        else
            most = move->mMostTurn;
    } else {
        most = move->mMostTurn;
    }
    own.x *= part;
    own.y *= part;
    *away = fn_7FC8E954(own.x * own.x + own.y * own.y);
    f32 turn = 0.4f * own.x;
    if (turn > most)
        turn = most;
    else if (turn < -most)
        turn = -most;
    f32 up = 0.4f * -own.y;
    if (own.z < 0.0f) {         // behind: turn around as fast as it can, and level off
        if (turn <= 0.0f)
            turn = most;
        else
            turn = -most;
        up = 0.2f * pitch;
        *away = 100000.0f;
    }
    if (up > most)
        up = most;
    else if (up < -most)
        up = -most;
    move->mTurn = turn;
    if (!(move->mObject->mMoving.mState->mMove->mFlags & kMoveLevel)) move->WobbleOn(place, &move->mTurn, &up);
    Vec3 axis;
    UP_OR_DOWN(axis, place)
    PlacementRotateAround(place, &axis, 57.29578f * (59.94f * (move->mTurn * dt)));
    PlacementRotateAround(place, &level.mAxis.x, 57.29578f * (59.94f * (up * dt)));
    PlacementSquare(place);
    if (move->mFlags & kMoveAvoid)
        *avoided = AiAvoid(move, place, &move->mTurn, &up, what, ahead);
    else
        *avoided = false;
    if ((move->mFlags & kMoveUnstick) && most != 0.0f) {
        if (own.z < 100.0f && FAbs(move->mTurn / most) > 0.7f)
            move->mStuckTime += dt;
        else
            move->mStuckTime = 0.0f;
        move->x60_ = roll;
    }
    AiBank(move, place, move->mTurn, roll);
    reinterpret_cast<AiMovingFace*>(move->mObject)->Turning(move->mTurn);
    return own.z;
}

void AiGenericMoveWobbleOff(AiGenericMove* move, Placement* place) { VecSub(&place->mPos, &place->mPos, &move->mWobbleBy); }

static inline f32 Lerp(f32 a, f32 b, f32 part) { return a + part * (b - a); }

void AiGenericMoveWobbleOn(AiGenericMove* move, Placement* place, f32* turn, f32* pitch) {
    if (move->mWobbleSize != 0.0f) {
        f32 size0, size1, least0, least1, most0, most1, follow0, follow1, speed0, speed1, tilt0, tilt1, part;
        const f32 wobble = move->mWobble;
        if (wobble < 1.0f) {
            size0 = 0.0f;
            size1 = 2.0f;
            least0 = 2.0f;
            least1 = 2.0f;
            most0 = 4.0f;
            most1 = 4.0f;
            follow0 = 0.004f;
            follow1 = 0.004f;
            speed0 = 0.04f;
            speed1 = 0.04f;
            tilt0 = 0.1f;
            tilt1 = 0.1f;
            part = wobble;
        } else if (wobble <= 2.0f) {
            size0 = 2.0f;
            size1 = 5.0f;
            least0 = 2.0f;
            least1 = 0.0f;
            most0 = 4.0f;
            most1 = 0.1f;
            follow0 = 0.004f;
            follow1 = 0.02f;
            speed0 = 0.04f;
            speed1 = 0.2f;
            tilt0 = 0.1f;
            tilt1 = 1.0f;
            part = wobble - 1.0f;
        } else if (wobble == 100.0f) {
            size0 = 0.7f;
            size1 = 0.7f;
            least0 = 0.4f;
            least1 = 0.4f;
            most0 = 0.8f;
            most1 = 0.8f;
            follow0 = 0.007f;
            follow1 = 0.007f;
            speed0 = 0.06f;
            speed1 = 0.06f;
            tilt0 = 0.1f;
            tilt1 = 0.1f;
            part = 0.0f;
        } else {
            LogPrintf("Invalid wobble %f\n", wobble);
            size0 = 5.0f;
            size1 = 5.0f;
            least0 = 0.0f;
            least1 = 0.0f;
            most0 = 0.1f;
            most1 = 0.1f;
            follow0 = 0.02f;
            follow1 = 0.02f;
            speed0 = 0.4f;
            speed1 = 0.4f;
            tilt0 = 1.0f;
            tilt1 = 1.0f;
            part = 0.0f;
        }
        move->mWobbleSize = Lerp(size0, size1, part);
        const f32 least = Lerp(least0, least1, part);
        const f32 most = Lerp(most0, most1, part);
        const f32 follow = Lerp(follow0, follow1, part);
        const f32 speed = Lerp(speed0, speed1, part);
        const f32 tilt = Lerp(tilt0, tilt1, part);
        move->mWobbleWait -= gObjectDelta;
        if (move->mWobbleWait <= 0.0f) {
            move->mWobbleWait = RandomFloatRange(least, most);
            move->mWobbleTo.x = RandomFloatRange(-move->mWobbleSize, move->mWobbleSize);
            move->mWobbleTo.y = 3.0f * RandomFloatRange(-move->mWobbleSize, move->mWobbleSize);
            move->mWobbleTo.z = RandomFloatRange(-move->mWobbleSize, move->mWobbleSize);
        }
        if (move->mWobbleBy.x > move->mWobbleSize || move->mWobbleBy.x < -move->mWobbleSize) move->mWobbleTo.x = 0.0f;
        if (move->mWobbleBy.y > 3.0f * move->mWobbleSize || move->mWobbleBy.y < 3.0f * -move->mWobbleSize)
            move->mWobbleTo.y = 0.0f;
        if (move->mWobbleBy.z > move->mWobbleSize || move->mWobbleBy.z < -move->mWobbleSize) move->mWobbleTo.z = 0.0f;
        Vec3 way;
        VecSub(&way, &move->mWobbleTo, &move->mWobbleBy);
        f32 length = fn_7FC90A9C(&way);
        if (length != 0.0f) {
            VecScale(&way, &way, 1.0f / length);
            VecScale(&way, &way, follow);
            VecScale(&move->mWobbleSpeed, &move->mWobbleSpeed, 1.0f - follow);
            VecAdd(&move->mWobbleSpeed, &move->mWobbleSpeed, &way);
        }
        length = fn_7FC90A9C(&move->mWobbleSpeed);
        if (length != 0.0f) {
            VecScale(&move->mWobbleSpeed, &move->mWobbleSpeed, speed / length);
            VecAdd(&move->mWobbleBy, &move->mWobbleBy, &move->mWobbleSpeed);
        }
        VecAdd(&place->mPos, &place->mPos, &move->mWobbleBy);
        *pitch += move->mWobbleSpeed.y * tilt;
        *turn += move->mWobbleSpeed.x * tilt;
    }
}

void AiBankFromAxes(AiGenericMove* move, Placement* place, f32 turn) {
    f32 roll;
    if (place->mAxis.x.x != 0.0f || place->mAxis.x.z != 0.0f) {
        const f32 level = fn_7FC8E954(place->mAxis.x.x * place->mAxis.x.x + place->mAxis.x.z * place->mAxis.x.z);
        const f32 down = -place->mAxis.x.y;
        const f32 angle = fn_80053680(down, level);
        roll = angle;
        if (angle < 0.0f) roll += kTwoPi;
    } else if (place->mAxis.x.y >= 0.0f) {
        roll = 1.5707964f;
    } else {
        roll = 4.712389f;
    }
    AiBank(move, place, turn, roll);
}

void AiBank(AiGenericMove* move, Placement* place, f32 turn, f32 roll) {
    const f32 dt = gObjectDelta;
    if (move->mMostTurn != 0.0f) {
        if (move->mFlags & kMoveHover)
            roll += static_cast<const AiHover*>(fn_8004DDF8(move->mObject, 0x80, &gTypeAiHover, &gTypeAiMoving, 0))->mRoll;
        f32 bank;
        if (move->mBankFactor == 1.0f) {
            bank = move->mMostBank * (turn / move->mMostTurn);
        } else {
            bank = move->mMostBank * (turn * move->mBankFactor / move->mMostTurn);
            if (bank > move->mMostBank)
                bank = move->mMostBank;
            else if (bank < -move->mMostBank)
                bank = -move->mMostBank;
        }
        if (bank < 0.0f) bank += kTwoPi;
        if (bank > 1.5707964f && bank < 4.712389f) {
            if (bank > kPi)
                bank = 4.886922f;
            else
                bank = 1.3962634f;
        }
        f32 most, rate;
        if (roll > move->mMostBank && roll < kTwoPi - move->mMostBank) {
            most = 0.1f;
            rate = 1.0f;
        } else {
            most = 0.02f;
            rate = 0.05f;
        }
        f32 step = AiAngleTo(bank, roll);
        step *= rate;
        if (step > most)
            step = most;
        else if (step < -most)
            step = -most;
        step *= 59.94f * dt;
        PlacementRotateAxis(place, kAxisZ, Degrees(step));
    }
}

void AiSpeedUp(AiGenericMove* move, Placement* place, f32 speed) { AiSpeedUpBy(move, place, speed, move->mAcceleration); }

void AiSpeedUpBy(AiGenericMove* move, Placement* place, f32 speed, f32 acceleration) {
    if (place->x3c_ != speed) {
        if (place->x3c_ > speed) {
            place->x3c_ -= 59.94f * (acceleration * gObjectDelta);
            if (place->x3c_ < speed) place->x3c_ = speed;
        } else if (place->x3c_ < speed) {
            place->x3c_ += 59.94f * (acceleration * gObjectDelta);
            if (place->x3c_ > speed) place->x3c_ = speed;
        }
    }
    AiSetVelocity(move, place);
}

void AiSetVelocity(AiGenericMove* move, Placement* place) {
    if (move->mSlide == 0.0f) {
        place->x30_.x = place->mAxis.z.x * place->x3c_;
        place->x30_.y = place->mAxis.z.y * place->x3c_;
        place->x30_.z = place->mAxis.z.z * place->x3c_;
        return;
    }
    f32 follow;
    if (move->mSlide < 1.0f)
        follow = Lerp(move->mSlideFollow, 0.2f, 1.0f - move->mSlide);
    else
        follow = move->mSlideFollow;
    follow *= 59.94f * gObjectDelta;
    if (follow > 1.0f) follow = 1.0f;
    place->x30_.x = Lerp(place->x30_.x, place->mAxis.z.x * place->x3c_, follow);
    place->x30_.y = Lerp(place->x30_.y, place->mAxis.z.y * place->x3c_, follow);
    place->x30_.z = Lerp(place->x30_.z, place->mAxis.z.z * place->x3c_, follow);
}

f32 AiGenericMoveX24(AiGenericMove*) { return 0.0f; }

#define STAND_ON_GROUND(normal)                                                                                      \
    {                                                                                                                \
        move->mObject->mPlace.mPos.y = AiGround(&normal, plane, move->mObject->mPlace.mPos.x,                        \
                                                move->mObject->mPlace.mPos.y, move->mObject->mPlace.mPos.z);         \
        AiVelocityAlong(move, &normal);                                                                              \
    }

void AiGenericMoveTowards(AiGenericMove* move, s32 exact, s32 plane, f32 dt, f32 ahead, f32 mostTurn) {
    f32 away;
    MissileTarget found;
    Vec3 normal;
    bool avoided;
    f32 across;
    Vec3 at, between;
    ObjectSphere sphere;
    f32 pitch, heading, roll, off, ground, water;
    Vec3 normalAfter;
    WObject* target = ObjectById(move->mTarget);
    if (!target) {
        AiMove* moving = reinterpret_cast<AiMove*>(move->mObject);
        if (moving) moving = &move->mObject->mMoving;
        if (moving && moving->mState->mFlock && moving->mState->mMover) {
            FlockForgetTarget(moving->mState->mFlock);
            move->mObject->mTable->Move(move->mObject);
            return;
        }
        AiFiringObject* const firing =
            static_cast<AiFiringObject*>(fn_8004DDF8(move->mObject, 0x80, &gTypeAiFiring, &gTypeAiMoving, 0));
        if (firing) {
            target = ObjectResolve(firing->mGun.mTarget.mObject);
            if (!target) {
                if (AiSeekerNear(&firing->mGun, &found)) target = ObjectResolve(found.mObject);
            }
        }
        if (!target) {
            if (move->mFlags & kMoveLevel) STAND_ON_GROUND(normal)
            move->mObject->mTable->Move(move->mObject);
            return;
        }
        move->mTarget = target->mId;
    }
    move->WobbleOff(&move->mObject->mPlace);
    PlacementAngleTo(&move->mObject->mPlace, &across, &target->mPlace.mAxis.z, kPlaneZX);
    f32 room;
    if (!(move->mFlags & kMoveLevel)) {
        room = 40.0f;
        if (FAbs(across) > 80.0f) room += FAbs(across);
    } else {
        room = 20.0f;
    }
    VecSub(&between, &move->mObject->mPlace.mPos, &target->mPlace.mPos);
    f32 distance = fn_7FC90A9C(&between);
    f32 wanted = 70.0f;
    if (FAbs(wanted - distance) < 100.0f && fn_7FCE52A4(&gAiShared, move->mTarget) == 0) room += 150.0f;
    if (target != reinterpret_cast<WObject*>(gCraftManager.mCraft)) {
        if (target->mTable->FindSphere(target, &sphere)) room += sphere.mRadius;
    }
    VecSub(&at, &move->mObject->mPlace.mPos, &target->mPlace.mPos);
    bool close;
    if (fn_7FC90A9C(&at) < room) {      // away from it
        VecAdd(&at, &move->mObject->mPlace.mPos, &at);
        close = true;
        move->xd8_ = 0.0f;
    } else {
        close = false;
        if (move->xd8_ == 0.0f) {
            at = target->mPlace.mPos;
        } else {                        // it notices what its target does a little late
            PlacementEuler(&target->mPlace, &roll, &pitch, &heading);
            f32 headingRate, pitchRate;
            const f32 time = lbl_80095D7C;
            if (time != 0.0f) {
                headingRate = AiAngleTo(heading, move->mTargetHeading) / (59.94f * time);
                pitchRate = AiAngleTo(pitch, move->mTargetPitch) / (59.94f * time);
            } else {
                headingRate = 0.0f;
                pitchRate = 0.0f;
            }
            const f32 headingChange = FAbs(headingRate - move->mTargetHeadingRate);
            const f32 pitchChange = FAbs(pitchRate - move->mTargetPitchRate);
            if (move->xd4_ == 0.0f) {
                at = target->mPlace.mPos;
                if (headingChange > 0.003f || pitchChange > 0.003f) {
                    move->xd4_ = move->xd8_;
                    move->mTargetPlace = target->mPlace;
                }
            } else {
                VecAddScaled(&move->mTargetPlace.mPos, &move->mTargetPlace.mPos, &move->mTargetPlace.x30_, dt);
                move->xd4_ -= dt;
                at = move->mTargetPlace.mPos;
                if (move->xd4_ <= 0.0f) move->xd4_ = 0.0f;
            }
            move->mTargetPitch = pitch;
            move->mTargetHeading = heading;
            move->mTargetPitchRate = pitchRate;
            move->mTargetHeadingRate = headingRate;
        }
    }
    const s32 mode = move->mMode;
    if (mode == 0) {
        PlacementAngleTo(&move->mObject->mPlace, &off, &target->mPlace.mAxis.z, kPlaneZX);
        const f32 front = AiSteer(move, &move->mObject->mPlace, &at, &away, &avoided, true, nullptr, ahead,
                                  FAbs(off) < 45.0f ? mostTurn : -123.0f);
        if (!close && move->mStuckTime >= 3.0f && !(move->mFlags & kMoveLevel)) {
            move->mTable->SetMode(move, 6);
            f32 turn = RandomFloatRange(0.3f * move->mMostTurn, 0.8f * move->mMostTurn);
            move->mStuckTime = RandomFloatRange(2.0f, 4.0f);
            if (move->x60_ < kPi) turn = -turn;
            move->x60_ = turn;
            move->x64_ = 0.0f;
        }
        if (!(move->mFlags & kMoveLevel))
            PlacementSquare(&move->mObject->mPlace);
        else
            AiStandUp(move);
        distance += move->mTable->x24_(move);
        f32 fast = 100.0f + target->mPlace.x3c_;
        if (fast > move->mHighSpeed) fast = move->mHighSpeed;
        f32 slow = target->mPlace.x3c_ - 50.0f;
        if (exact == 0 && fn_8004DDF8(target, 0x80, &gTypePlayerCraftOfMove, &gTypeWObjectOfMove, 0)) {
            if (slow < 40.0f) slow = 40.0f;
        } else {
            if (slow < move->mLowSpeed) slow = move->mLowSpeed;
        }
        const f32 mine = move->mObject->mPlace.x3c_;
        const f32 theirs = target->mPlace.x3c_;
        const f32 rate = 59.94f * move->mAcceleration;
        const f32 time = (mine - theirs) / rate;
        const f32 brake = theirs * time + time * (0.5f * rate * time);
        f32 speed;
        if (front < 0.0f)
            speed = move->mTurnSpeed;
        else if (distance < wanted - 60.0f)
            speed = slow;
        else if (distance < wanted)
            speed = target->mPlace.x3c_ + (slow - target->mPlace.x3c_) * ((wanted - distance) / 60.0f);
        else if (distance < brake)
            speed = target->mPlace.x3c_;
        else
            speed = fast;
        if (avoided) speed = target->mPlace.x3c_ - 30.0f;
        if (speed < slow) speed = slow;
        if (move->mFlags & kMoveLevel) {        // it stops in front of water
            const f32 x = move->mObject->mPlace.mPos.x + 60.0f * move->mObject->mPlace.mAxis.z.x;
            const f32 z = move->mObject->mPlace.mPos.z + 60.0f * move->mObject->mPlace.mAxis.z.z;
            if (HeightGroundAndWater(x, z, &ground, &water, nullptr, nullptr) && water > ground) speed = 0.0f;
        }
        AiSpeedUpBy(move, &move->mObject->mPlace, speed, move->mAcceleration);
        if (move->mFlags & kMoveLevel) STAND_ON_GROUND(normalAfter)
        move->mObject->mTable->Move(move->mObject);
    } else if (mode == 6) {
        AiDodge(move, true, ahead);
    } else if (mode == 7) {
        LogPrintf("Flyover\n");
    }
}

void AiVelocityAlong(AiGenericMove* move, const Vec3* normal) {
    Vec3 way;
    way.x = move->mObject->mPlace.x30_.x;
    way.z = move->mObject->mPlace.x30_.z;
    if (normal->y != 0.0f)
        way.y = (-normal->x * move->mObject->mPlace.x30_.x - normal->z * move->mObject->mPlace.x30_.z) / normal->y;
    else
        way.y = 10000.0f;
    const f32 length = fn_7FC90A9C(&way);
    f32 scale;
    if (length != 0.0f)
        scale = move->mObject->mPlace.x3c_ / length;
    else
        scale = 0.0f;
    VecScale(&move->mObject->mPlace.x30_, &way, scale);
}

void AiStandUp(AiGenericMove* move) {
    Vec3 side;
    move->mObject->mPlace.mAxis.y.x = 0.0f;
    move->mObject->mPlace.mAxis.y.y = 1.0f;
    move->mObject->mPlace.mAxis.y.z = 0.0f;
    fn_7FC8FC40(&side, &move->mObject->mPlace.mAxis.y, &move->mObject->mPlace.mAxis.z);
    fn_7FC8F8B4(&move->mObject->mPlace.mAxis.z, &side, &move->mObject->mPlace.mAxis.y);
    fn_7FC8FC40(&move->mObject->mPlace.mAxis.x, &move->mObject->mPlace.mAxis.y, &move->mObject->mPlace.mAxis.z);
}

void AiGenericMoveUpdate(AiGenericMove* move, f32 dt) {
    kAiMoveModes[move->mMode](move, dt);
    if (!(move->mFlags & kMoveNoHits)) AiRunInto(move->mObject, nullptr, nullptr);
}

void AiGenericMoveSetMode(AiGenericMove* move, u8 mode) {
    move->mMode = mode;
    move->mNextMode = mode;
    move->mModeTime = 0.0f;
}

void AiGenericMoveSetModeLater(AiGenericMove* move, u8 mode, f32 seconds) {
    if (seconds == 0.0f) seconds = 0.016683351f;
    move->mNextMode = mode;
    move->mModeTime = seconds;
}

#define IS_WRONG(hit)                                                                                           \
    (fn_7FC8F9C0((hit).mSpot.x) || fn_7FC8F9C0((hit).mSpot.y) || fn_7FC8F9C0((hit).mSpot.z) ||                   \
     fn_7FC8F9C0((hit).mNormal.x) || fn_7FC8F9C0((hit).mNormal.y) || fn_7FC8F9C0((hit).mNormal.z))

static inline u32 ModelOf(const WObject* object) { return object->mModel; }
static inline ObjectId IdOf(const WObject* object) { return object->mId; }

bool AiAvoid(AiGenericMove* move, Placement* place, f32* turn, f32* pitch, s32* what, f32 ahead) {
    if (!ModelOf(move->mObject)) return false;
    u32 rays;
    if (move->mFlags & kMoveHover) {
        rays = kRayObjects;
        AiHoverUpdate(move);
    } else {
        rays = 0;
    }
    PlacementSquare(place);
    RayHit hit;
    ObjectId self;
    Placement from = *place;
    ModelCorners box;
    ModelBox(ModelOf(move->mObject), &box);
    f32 radius = 1.7f * box.mMax.x + ahead;
    Placement level = *place;
    level.mAxis.x.y = 0.0f;
    fn_7FC90D50(&level.mAxis.x);
    fn_7FC8F8B4(&level.mAxis.y, &level.mAxis.z, &level.mAxis.x);
    self = move->mObject->mId;
    bool found = RayCast(&from.mPos, &place->mAxis.z, rays | kRayKeepShape, &hit, kAvoidNearKinds, 1, &self, 1, 0.001f, radius);
    if (found && IS_WRONG(hit)) found = false;
    if (found) {
        if (hit.mWhat == kHitObject)
            AiAvoidObject(move, place, turn, pitch, &hit, radius);
        else
            AiAvoidSurface(move, place, turn, pitch, &hit, radius);
    }
    radius = 1.7f * box.mMax.x + ahead;
    found = RayCast(&from.mPos, &place->mAxis.z,
                    gGame.mMission != 1 ? rays | kRayObjects | kRayGround | kRayWater | kRayKeepShape : kRayObjects | kRayKeepShape,
                    &hit, kAvoidKinds, 1, &self, 1, 150.0f, radius);
    if (found && IS_WRONG(hit)) found = false;
    if (found) {
        if (what) *what = hit.mWhat;
        if (hit.mShape == kHitAroundKept) {
            switch (gLastHitShape.mKind) {
            case HitShape::kBox: AiAvoidBox(move, place, turn, pitch, &hit, radius); break;
            case 0: LogPrintf("hit aabb\n"); break;
            case HitShape::kSphere: break;
            case HitShape::kPolygon: AiAvoidSurface(move, place, turn, pitch, &hit, radius); break;
            }
        } else if (hit.mWhat == kHitObject) {
            AiAvoidObject(move, place, turn, pitch, &hit, radius);
        } else {
            AiAvoidSurface(move, place, turn, pitch, &hit, radius);
        }
    }
    if ((gGame.mMission == 1 && gGame.mMissionPart != 2) || gGame.mMission == 6 || gGame.mMission == 15 ||
        gGame.mMission == 16) {
        f32 height;
        if (gGame.mMission == 15)
            height = 60.0f;
        else if (gGame.mMission == 6)
            height = -310.0f;
        else
            height = 40.0f;
        AiAvoidDepth(move, place, pitch, height);
    }
    return found;
}

void AiAvoidDepth(AiGenericMove* move, Placement* place, f32* pitch, f32 height) {
    if (place->mPos.y < height) {
        const f32 now = AiPlacePitch(place);
        if (now < 0.34906584f) {
            const f32 deep = height - place->mPos.y;
            if (deep < 10.0f)
                move->mTargetPitch = 0.34906584f * (deep / 10.0f);
            else
                move->mTargetPitch = 0.34906584f;
            f32 way, turn;
            turn = way = move->mTargetPitch - now;
            if (way > 0.0f) {
                f32 most = move->mMostTurn;
                if (*pitch > 0.0f) most += *pitch;
                if (turn > most) turn = most;
                turn *= 59.94f * gObjectDelta;
                if (turn > way) turn = way;
                Vec3 axis;
                LEVEL_AXIS(axis, place)
                PlacementRotateAround(place, &axis, Degrees(-turn));
            }
        }
    }
}

// How far it may turn in a second's 60th. What it has turned already for its target counts, one way or the other.
#define FLOCK_TURN(factor)                                                                                          \
    const AiMoveState* const state = move->mObject->mMoving.mState;                                                 \
    if (state && state->mFlock)                                                                                     \
        factor = state->mFlock->mTurnFactor;                                                                        \
    else                                                                                                            \
        factor = 1.0f;

#define MOST_TURN(most, way, sign, turned)                                            \
    if (((way) < 0.0f && *(turned) >= 0.0f) || ((sign) >= 0.0f && *(turned) < 0.0f)) \
        most = move->mMostTurn * factor + FAbs(*(turned));                            \
    else                                                                              \
        most = move->mMostTurn * factor - FAbs(*(turned));

void AiAvoidBox(AiGenericMove* move, Placement* place, f32* turn, f32* pitch, const RayHit* hit, f32 ahead) {
    Vec3 middle;
    Placement level = *place;
    level.mAxis.x.y = 0.0f;
    fn_7FC90D50(&level.mAxis.x);
    fn_7FC8F8B4(&level.mAxis.y, &level.mAxis.z, &level.mAxis.x);
    Mtx34 m;
    PlacementMatrix(&level, &m);
    Vec4 inverse;
    fn_7FC8F184(&inverse, &m);
    inverse.x = -inverse.x;
    inverse.y = -inverse.y;
    inverse.z = -inverse.z;
    Vec3 half;
    VecSub(&half, &gLastHitShape.mBox.mPos, &place->mPos);
    fn_7FC8E9E0(&middle, &half, &inverse);
    s32 i, side, top;
    Vec3 corners[8];
    Mtx34 box;
    PlacementMatrixScaled(&gLastHitShape.mBox, &box, 1.0f);
    half.x = gLastHitShape.mBox.x30_.x;
    half.y = gLastHitShape.mBox.x30_.y;
    half.z = gLastHitShape.mBox.x30_.z;
    side = 0;
    top = 0;
    corners[0].x = 0.0f;
    corners[0].y = -999999.0f;
    corners[0].z = 0.0f;
    for (i = 0; i < 8; i++) {
        fn_7FC8F9F0(&corners[i], &box, &half);
        VecSub(&corners[i], &corners[i], &place->mPos);
        fn_7FC8E9E0(&corners[i], &corners[i], &inverse);
        if (i != 0 && corners[i].z > 0.0f) {
            if (middle.x >= 0.0f) {
                if (corners[i].x < corners[side].x) side = i;
            } else {
                if (corners[i].x > corners[side].x) side = i;
            }
            if (middle.y > corners[top].y) top = i;
        }
        if (i & 1) half.x = -half.x;
        if (i & 2) half.y = -half.y;
        if (i & 4) half.z = -half.z;
    }
    if (middle.x >= 0.0f)
        corners[side].x -= ahead;
    else
        corners[side].x += ahead;
    f32 way = AiHeading(corners[side].x, corners[side].z);
    if (way > kPi) way -= kTwoPi;
    way = -way;
    f32 most, factor;
    FLOCK_TURN(factor)
    MOST_TURN(most, way, way, turn)
    most *= 59.94f * gObjectDelta;
    if (150.0f * hit->mPart > 100.0f) most *= (150.0f - 150.0f * hit->mPart) / 50.0f;
    if (way > most)
        way = most;
    else if (way < -most)
        way = -most;
    if (hit->mWhat != 1) {
        if (gObjectDelta != 0.0f) *turn += way / (59.94f * gObjectDelta);
        Vec3 axis;
        UP_OR_DOWN(axis, place)
        PlacementRotateAround(place, &axis, Degrees(way));
    }
    corners[top].y += ahead;
    if (hit->mWhat == 1) {
        f32 up = AiPitch(corners[top].x, corners[top].y, corners[top].z);
        if (up > kPi) up -= kTwoPi;
        f32 step = -up;
        f32 mostUp;
        MOST_TURN(mostUp, step, up, pitch)
        mostUp *= 59.94f * gObjectDelta;
        if (150.0f * hit->mPart > 100.0f) mostUp *= (150.0f - 150.0f * hit->mPart) / 50.0f;
        if (step > mostUp)
            step = mostUp;
        else if (step < -mostUp)
            step = -mostUp;
        PlacementRotateAround(place, &level.mAxis.x, Degrees(step));
    }
}

void AiAvoidSurface(AiGenericMove* move, Placement* place, f32* turn, f32* pitch, const RayHit* hit, f32 ahead) {
    if (gObjectDelta != 0.0f) {
        Placement level = *place;
        level.mAxis.x.y = 0.0f;
        fn_7FC90A9C(&level.mAxis.x);
        fn_7FC90D50(&level.mAxis.x);
        fn_7FC8F8B4(&level.mAxis.y, &level.mAxis.z, &level.mAxis.x);
        Mtx34 m;
        PlacementMatrix(&level, &m);
        Vec4 inverse;
        fn_7FC8F184(&inverse, &m);
        inverse.x = -inverse.x;
        inverse.y = -inverse.y;
        inverse.z = -inverse.z;
        Vec3 side;
        fn_7FC8FC40(&side, &hit->mNormal, &place->mAxis.z);
        Vec3 along;
        fn_7FC8F8B4(&along, &side, &hit->mNormal);
        if (!(VecLengthSq(&along) < 0.9f)) {
            Vec3 own;
            fn_7FC8E9E0(&own, &along, &inverse);
            Vec3 spot;
            fn_7FC8F6BC(&spot, &place->mPos, &hit->mNormal, &hit->mSpot);
            Vec3 to;
            VecSub(&to, &spot, &place->mPos);
            const f32 distance = fn_7FC90A9C(&to);
            f32 length;
            if (distance < 150.0f)
                length = fn_7FC8E954(22500.0f - distance * distance);
            else
                length = 0.0f;
            VecAddScaled(&to, &spot, &along, length);
            VecAddScaled(&to, &to, &hit->mNormal, ahead);
            VecSub(&along, &to, &place->mPos);
            Vec3 way;
            fn_7FC8E9E0(&way, &along, &inverse);
            f32 across = AiHeading(way.x, way.z);
            f32 up = AiPitch(way.x, way.y, way.z);
            if (across > kPi) across -= kTwoPi;
            if (up > kPi) up -= kTwoPi;
            across = -across;
            up = -up;
            f32 mostUp, mostAcross, factor;
            FLOCK_TURN(factor)
            MOST_TURN(mostAcross, across, across, turn)
            mostAcross *= 59.94f * gObjectDelta;
            MOST_TURN(mostUp, up, up, pitch)
            mostUp *= 59.94f * gObjectDelta;
            if (mostAcross < 0.0f) mostAcross = 0.0f;
            if (mostUp < 0.0f) mostUp = 0.0f;
            if (150.0f * hit->mPart > 100.0f) {
                const f32 near = (150.0f - 150.0f * hit->mPart) / 50.0f;
                mostAcross *= near;
                mostUp *= near;
            }
            if (across > mostAcross)
                across = mostAcross;
            else if (across < -mostAcross)
                across = -mostAcross;
            *turn += across / (59.94f * gObjectDelta);
            Vec3 axis;
            UP_OR_DOWN(axis, place)
            PlacementRotateAround(place, &axis, Degrees(across));
            if (up > mostUp)
                up = mostUp;
            else if (up < -mostUp)
                up = -mostUp;
            *pitch += up / (59.94f * gObjectDelta);
            PlacementRotateAround(place, &level.mAxis.x, Degrees(up));
            PlacementSquare(place);
        }
    }
}

void AiAvoidObject(AiGenericMove* move, Placement* place, f32* turn, f32* pitch, const RayHit* hit, f32) {
    if (gObjectDelta != 0.0f) {
        const WObject* const object = ObjectResolve(hit->mObject);
        if (object) {
            Vec3 way;
            VecSub(&way, &place->mPos, &object->mPlace.mPos);
            Placement level = *place;
            level.mAxis.x.y = 0.0f;
            fn_7FC90D50(&level.mAxis.x);
            fn_7FC8F8B4(&level.mAxis.y, &level.mAxis.z, &level.mAxis.x);
            Mtx34 m;
            PlacementMatrix(&level, &m);
            Vec4 inverse;
            fn_7FC8F184(&inverse, &m);
            inverse.x = -inverse.x;
            inverse.y = -inverse.y;
            inverse.z = -inverse.z;
            fn_7FC8E9E0(&way, &way, &inverse);
            f32 across = way.x;
            f32 up = way.y;
            f32 mostUp, mostAcross, factor;
            FLOCK_TURN(factor)
            MOST_TURN(mostAcross, across, across, turn)
            mostAcross *= 59.94f * gObjectDelta;
            MOST_TURN(mostUp, up, up, pitch)
            mostUp *= 59.94f * gObjectDelta;
            if (150.0f * hit->mPart > 100.0f) {
                const f32 near = (150.0f - 150.0f * hit->mPart) / 50.0f;
                mostAcross *= near;
                mostUp *= near;
            }
            if (across > mostAcross)
                across = mostAcross;
            else if (across < -mostAcross)
                across = -mostAcross;
            *turn += across / (59.94f * gObjectDelta);
            Vec3 axis;
            UP_OR_DOWN(axis, place)
            PlacementRotateAround(place, &axis, Degrees(across));
            if (up > mostUp)
                up = mostUp;
            else if (up < -mostUp)
                up = -mostUp;
            *pitch += up / (59.94f * gObjectDelta);
            PlacementRotateAround(place, &level.mAxis.x, Degrees(up));
            PlacementSquare(place);
        }
    }
}

static inline f32 DegreesFrom(f32 angle, f32 from) { return Degrees(angle) - from; }
static inline f32 PerSecond(f32 perFrame) {
    const f32 rate = 59.94f * perFrame;
    return rate;
}

void AiHoverUpdate(AiGenericMove* move) {
    AiHover* const hover = static_cast<AiHover*>(fn_8004DDF8(move->mObject, 0x80, &gTypeAiHover, &gTypeAiMoving, 0));
    if (!hover) return;
    f32 ground;
    s32 kind = kCraftSnowspeeder;
    Vec3 normal;
    if (!HeightGround(&ground, &normal, move->mObject->mPlace.mPos.x, move->mObject->mPlace.mPos.z)) return;
    Vec3 dir;
    dir.x = move->mObject->mPlace.mAxis.z.x;
    dir.z = move->mObject->mPlace.mAxis.z.z;
    dir.y = hover->mSlope * fn_7FC8E954(dir.x * dir.x + dir.z * dir.z);
    if (fn_7FC90D50(&dir) > 0.9f) {     // the ground ahead counts as well, further and further up
        RayHit hit;
        if (HeightRay(&move->mObject->mPlace.mPos, &dir, kRayObjects | kRayGround | kRayWater, &hit, 100.0f)) {
            if (hit.mSpot.y > ground) ground = hit.mSpot.y;
            hover->mSlope += 5.994f * gObjectDelta;
            if (hover->mSlope > 0.5f) hover->mSlope = 0.5f;
        } else {
            hover->mSlope -= 5.994f * gObjectDelta;
            if (hover->mSlope < -0.3f) hover->mSlope = -0.3f;
        }
    }
    f32 low;
    const f32 above = move->mObject->mPlace.mPos.y - ground;
    low = gCraftData.mData[kind]->x084_ - 2.0f;
    f32 want = 0.0f;
    const f32 pitch = AiPlacePitch(&move->mObject->mPlace);
    Vec3 along;
    fn_7FC8FC40(&along, &normal, &move->mObject->mPlace.mAxis.z);
    hover->mRoll = AiPitch(along.x, along.y, along.z);
    hover->mRoll *= gCraftManager.mCraft->x134_(0.5f * above);
    fn_7FC8FC40(&along, &normal, &move->mObject->mPlace.mAxis.x);
    const f32 slope = AiPitch(along.x, along.y, along.z);
    f32 most = 20.0f;
    if (slope < 0.0f) most -= Degrees(slope);
    if (above < low) {
        if (pitch < most) {
            const f32 missing = low - above;
            f32 up;
            if (missing < 6.0f)
                up = most * (missing / 6.0f);
            else
                up = most;
            want = 0.2f * PerSecond(DegreesFrom(pitch, up));
        }
    } else if (above > gCraftData.mData[kind]->x09c_) {
        want = 10.0f;
    }
    f32 step = FAbs(want - hover->mPitch);
    if (step > 80.0f)
        step *= 0.4f;
    else if (step > 50.0f)
        step *= 0.4f;
    else
        step *= 0.2f;
    if (hover->mPitch > want) {
        hover->mPitch -= step;
        if (hover->mPitch < want) hover->mPitch = want;
    } else if (hover->mPitch < want) {
        hover->mPitch += step;
        if (hover->mPitch > want) hover->mPitch = want;
    }
    const f32 turn = hover->mPitch;
    if (turn != 0.0f) {
        Vec3 axis;
        LEVEL_AXIS(axis, &move->mObject->mPlace)
        PlacementRotateAround(&move->mObject->mPlace, &axis, turn * gObjectDelta);
    }
}

static inline Placement* PlaceOf(WObject* object) { return &object->mPlace; }

s32 AiRunInto(AiMovingObject* object, Vec3* dir, Vec3* normal) {
    if (!object->mModel) return kAiRanFree;
    bool found;
    RayHit hit;
    ObjectId self;
    Vec3 out;
    ModelCorners box;
    ModelBox(object->mModel, &box);
    self = IdOf(object);
    s8 own;
    if (!dir) {
        dir = &PlaceOf(object)->mAxis.z;
        own = 1;
    } else {
        own = 0;
    }
    f32 length = object->mPlace.x3c_ * gObjectDelta;
    if (length <= 0.001f) length = 0.001f;
    found = RayCast(&object->mPlace.mPos, dir, kRayObjects | kRayGround | kRayWater, &hit, kRunIntoKinds, 1, &self, 1,
                    length, box.mMax.x);
    if (gHeightTerrains.mCount > 0) {
        if (found) length *= hit.mPart;
        if (length != 0.0f) {
            const bool ground = HeightRay(&object->mPlace.mPos, dir, kRayObjects | kRayGround | kRayWater, &hit, length);
            if (found || ground) found = true;
        }
    }
    if (found && (fn_7FC8F9C0(hit.mNormal.x) || fn_7FC8F9C0(hit.mNormal.y) || fn_7FC8F9C0(hit.mNormal.z) ||
                  fn_7FC8F9C0(hit.mSpot.x) || fn_7FC8F9C0(hit.mSpot.y) || fn_7FC8F9C0(hit.mSpot.z)))
        found = false;
    if (found) {
        HitInfo info;
        info.x00_ = -1;
        info.mShooter = kNoObject;
        info.mSide = 0;
        info.mKind = 0;
        if (object->mSide == 1)
            info.mAmount = 2;
        else
            info.mAmount = 40;
        info.mWhere = &hit;
        info.mDirection = nullptr;
        AiBounce(&object->mPlace.mPos, dir, &hit, &out);
        if (own)
            PlacementAim(&object->mPlace, &out, kAxisZ);
        else
            *dir = out;
        if (HitObject(&info, object) == 0) return kAiRanDead;
        if (normal) *normal = hit.mNormal;
    }
    if (found) return kAiRanInto;
    return kAiRanFree;
}

void AiBounce(const Vec3* pos, const Vec3* dir, const RayHit* hit, Vec3* out) {
    Vec3 back;
    back.x = -hit->mNormal.x;
    back.y = -hit->mNormal.y;
    back.z = -hit->mNormal.z;
    const f32 length = fn_7FC90A9C(&back);
    f32 angle;
    if (length != 0.0f)
        angle = fn_7FC8DE10(VecDot(&back, dir) / length);
    else
        angle = 0.0f;
    const f32 part = FAbs(fn_80053884(angle));
    Vec3 way;
    if (hit->mWhat != kHitObject || hit->x44_ > 3000.0f || hit->mObject == kNoObject) {
        if (FAbs(angle) < 1.5707964f) {
            way = hit->mNormal;
        } else {                                // it flies away from it already
            *out = *dir;
            return;
        }
    } else {
        VecSub(&way, pos, &ObjectById(hit->mObject)->mPlace.mPos);
        fn_7FC90D50(&way);
    }
    VecScale(&back, &way, part);
    VecAdd(out, &back, dir);
    VecAdd(out, out, out);
    VecSub(out, out, dir);
    fn_7FC90D50(out);
}

void AiGenericMoveDeathSound(AiGenericMove*, const Placement* place) { fn_7FD50CF8(place, 0x92, 0xFFFF); }

static inline f32 DirectionOf(AiGenericMove* move, Vec3* way) {
    f32 speed = fn_7FC90A9C(&move->mObject->mPlace.x30_);
    if (speed == 0.0f) {
        way->x = 0.0f;
        way->y = 0.0f;
        way->z = 1.0f;
        speed = 0.0f;
    } else {
        VecScale(way, &move->mObject->mPlace.x30_, 1.0f / speed);
    }
    return speed;
}

void AiGenericMoveFall(AiGenericMove* move, f32 dt) {
    const f32 gravity = gAiShared.mGravity;
    move->mObject->mPlace.x30_.y -= dt * gravity;
    move->mObject->mTable->Move(move->mObject);
    PlacementRotateAxis(&move->mObject->mPlace, kAxisZ, 59.94f * (move->mWobbleSpeed.z * dt));
    PlacementRotateAxis(&move->mObject->mPlace, kAxisX, 59.94f * (move->mWobbleSpeed.x * dt));
    PlacementSquare(&move->mObject->mPlace);
    move->mWobbleSize -= dt;
    Vec3 way;
    f32 speed = DirectionOf(move, &way);
    Vec3 normal;
    const s32 into = AiRunInto(move->mObject, &way, &normal);
    if (into == kAiRanDead) return;
    fn_7FC90A9C(&way);
    if (into == kAiRanInto) {
        ObjectSphere sphere;
        move->mObject->mTable->FindSphere(move->mObject, &sphere);
        ExplosionAdd(&move->mObject->mPlace.mPos, true, true, 2.0f * sphere.mRadius, sphere.mRadius,
                     2.0f + RandomFloatUpTo(0.5f));
        way.x *= 0.5f;
        way.z *= 0.5f;
        VecScale(&move->mObject->mPlace.x30_, &way, speed);
        move->mWobbleSpeed.x = -move->mWobbleSpeed.x;
        move->mWobbleBy.x = -move->mWobbleBy.x;
        move->mWobbleSpeed.z = -move->mWobbleSpeed.z;
        if (FAbs(move->mWobbleSpeed.z) < 7.0f) {
            if (move->mWobbleSpeed.z >= 0.0f)
                move->mWobbleSpeed.z = 7.0f;
            else
                move->mWobbleSpeed.z = -7.0f;
        }
    }
    move->mWobbleWait -= dt;
    if (move->mWobbleWait <= 0.0f) {
        move->mWobbleWait = 0.033366702f;
        ObjectSphere sphere;
        move->mObject->mTable->FindSphere(move->mObject, &sphere);
        fn_7FC7C718(kNoObject, &move->mObject->mPlace.mPos, true, true, 2.0f * sphere.mRadius, sphere.mRadius,
                    2.0f + RandomFloatUpTo(0.5f));
    }
    move->mObject->mPlace.x3c_ = fn_7FC90A9C(&move->mObject->mPlace.x30_);
    if (move->mWobbleSize <= 0.0f || (into != kAiRanFree && (move->mObject->mPlace.x30_.y >= 0.0f || gravity == 0.0f))) {
        Placement place;
        Vec3 up;
        ObjectSphere sphere;
        move->mObject->mTable->FindSphere(move->mObject, &sphere);
        const ObjectId id = move->mObject->mId;
        fn_7FC7C718(id, &move->mObject->mPlace.mPos, true, true, 4.0f * sphere.mRadius, 3.0f * sphere.mRadius,
                    2.0f + RandomFloatUpTo(0.5f));
        fn_7FC7C910(move->mObject->mId, &move->mObject->mPlace.mPos, 5, 10, true, true, 0.5f * sphere.mRadius, sphere.mRadius,
                    4.0f * sphere.mRadius, 2.0f * sphere.mRadius, 1.5f);
        if (into != kAiRanFree) {
            up = normal;
        } else {
            VecSub(&up, &gObjectCamera->mPlace.mPos, &move->mObject->mPlace.mPos);
            fn_7FC90D50(&up);
        }
        PlacementAlong(&place, &up, &move->mObject->mPlace);
        DebrisThrow(&place, RandomRange(20, 30), 10000.0f, 1.0f, 2.0f, 50.0f, 30.0f, 40.0f, 1.0f, 0.5f);
        move->DeathSound(&move->mObject->mPlace);
        ObjectDelete(move->mObject);
    }
}

f32 AiGenericMoveGround(AiGenericMove*, Vec3* normal, f32 x, f32 y, f32 z) { return AiGround(normal, -1, x, y, z); }

f32 AiGround(Vec3* normal, s32 plane, f32 x, f32, f32 z) {
    f32 height;
    Vec3 point;
    Vec3 up;
    f32 level;
    if (plane != -1) {
        AiSharedGetPlane(&gAiShared, plane, &point, &up);
        level = point.y - (up.x * (x - point.x) + up.z * (z - point.z)) / up.y;
    } else {
        level = 0.0f;
    }
    if (gGame.mMission == 8 || !HeightGround(&height, normal, x, z)) {
        up.x = 0.0f;
        up.y = 1.0f;
        up.z = 0.0f;
        if (normal) *normal = up;
        return level;
    }
    if (plane != -1 && level > height) {
        if (normal) *normal = up;
        height = level;
    }
    return height;
}

void AiHoverInit(AiHover* hover) {
    hover->mSlope = -0.3f;
    hover->mPitch = 0.0f;
    hover->mRoll = 0.0f;
}

bool AiGenericMoveX2c(AiGenericMove*) { return true; }

void AiGenericMoveStay(AiGenericMove*, f32) {}

f32 AiAngleTo(f32 from, f32 to) {
    if (from >= to) {
        const f32 way = from - to;
        if (way <= kPi) return -way;
        return kTwoPi - way;
    }
    const f32 way = to - from;
    if (way <= kPi) return way;
    return -(kTwoPi - way);
}

f32 AiAngleTowards(f32 from, f32 to, f32 most) {
    const f32 between = FAbs(from - to);
    f32 way = between;
    if (between > kPi) way = kTwoPi - between;
    f32 angle;
    if (way <= most) {
        angle = to;
    } else if (from >= to) {
        if (from - to <= kPi)
            angle = from - most;
        else
            angle = from + most;
    } else {
        if (to - from <= kPi)
            angle = from + most;
        else
            angle = from - most;
    }
    if (angle >= kTwoPi)
        angle -= kTwoPi;
    else if (angle < 0.0f)
        angle += kTwoPi;
    return angle;
}

f32 AiPlaceHeading(const Placement* place) {
    f32 heading;
    if (place->mAxis.z.x != 0.0f || place->mAxis.z.z != 0.0f)
        heading = fn_80053680(-place->mAxis.z.x, place->mAxis.z.z);
    else
        heading = fn_80053680(place->mAxis.y.x, -place->mAxis.y.z);
    if (heading < 0.0f) heading += kTwoPi;
    return heading;
}

f32 AiHeading(f32 x, f32 z) {
    f32 heading;
    if (x != 0.0f || z != 0.0f)
        heading = fn_80053680(-x, z);
    else
        heading = fn_80053680(x, -z);
    if (heading < 0.0f) heading += kTwoPi;
    return heading;
}

f32 AiPlacePitch(const Placement* place) {
    f32 pitch;
    const f32 level = fn_7FC8E954(place->mAxis.z.x * place->mAxis.z.x + place->mAxis.z.z * place->mAxis.z.z);
    if (level != 0.0f) {
        pitch = fn_80053680(place->mAxis.z.y, level);
        if (fn_7FC8F9C0(pitch))
            LogPrintf("%f %f %f, %f\n", place->mAxis.z.x, place->mAxis.z.y, place->mAxis.z.z, level);
    } else if (place->mAxis.z.y >= 0.0f) {
        pitch = 1.5707964f;
    } else {
        pitch = 4.712389f;
    }
    return pitch;
}

f32 AiPitch(f32 x, f32 y, f32 z) {
    f32 pitch;
    const f32 level = fn_7FC8E954(x * x + z * z);
    if (level != 0.0f) {
        pitch = fn_80053680(y, level);
        if (fn_7FC8F9C0(pitch)) LogPrintf("%f %f %f, %f\n", x, y, z, level);
    } else if (y >= 0.0f) {
        pitch = 1.5707964f;
    } else {
        pitch = 4.712389f;
    }
    return pitch;
}
