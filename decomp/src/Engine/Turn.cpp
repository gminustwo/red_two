#include "Engine/Math.hpp"
#include "Engine/Turn.hpp"

const f32 kDegree = 0.017453292f;
const f32 kClose = 0.999999f;

void TurnStart(Turn* turn, const Vec3* from, const Vec3* to, f32 seconds, s32 curve) {
    turn->mAtSpeed = false;
    turn->mFrom = *from;
    turn->mTo = *to;
    turn->mClose = kClose;
    fn_7FC8EBB0(&turn->mFromRotation, &turn->mFrom, 0.0f);
    fn_7FC8F428(&turn->mToRotation, &turn->mFrom, &turn->mTo);
    GlideStart(&turn->mGlide, 0.0f, 1.0f, seconds, curve, nullptr);
    turn->mValue = turn->mFrom;
    turn->mRotation = turn->mFromRotation;
}

void TurnStartAtSpeed(Turn* turn, const Vec3* from, const Vec3* to, f32 degrees) {
    turn->mAtSpeed = true;
    turn->mFrom = *from;
    turn->mTo = *to;
    turn->mClose = kClose;
    turn->mSpeed = kDegree * degrees;
    fn_7FC8EBB0(&turn->mFromRotation, &turn->mFrom, 0.0f);
    fn_7FC8EBB0(&turn->mToRotation, &turn->mTo, 0.0f);
    turn->mValue = turn->mFrom;
    turn->mRotation = turn->mFromRotation;
}

void TurnSetSpeed(Turn* turn, f32 degrees) { turn->mSpeed = kDegree * degrees; }

void TurnUpdate(Turn* turn, f32 dt) {
    if (!turn->mAtSpeed) {
        if (turn->mGlide.mDone >= 1.0f) return;
        GlideUpdate(&turn->mGlide, dt);
        if (!(turn->mGlide.mDone >= 1.0f)) {
            fn_7FC8F0C4(&turn->mRotation, &turn->mFromRotation, &turn->mToRotation, turn->mGlide.mDone);
            fn_7FC8E9E0(&turn->mValue, &turn->mFrom, &turn->mRotation);
        } else {
            turn->mRotation = turn->mToRotation;
            turn->mValue = turn->mTo;
        }
        return;
    }

    const f32 cosine = VecDot(&turn->mTo, &turn->mValue);
    if (cosine < turn->mClose) {
        Vec3 axis;
        if (cosine > -turn->mClose) {
            const f32 angle = fn_7FC8DE10(cosine);
            const f32 speed = turn->mSpeed > angle ? turn->mSpeed : angle;      // not slower than there in a second
            Vec3 after;
            fn_7FC8FC40(&axis, &turn->mValue, &turn->mTo);
            fn_7FC8EBB0(&turn->mRotation, &axis, speed * dt);
            fn_7FC8E9E0(&turn->mValue, &turn->mValue, &turn->mRotation);
            fn_7FC90D50(&turn->mValue);
            fn_7FC8FC40(&after, &turn->mValue, &turn->mTo);
            if (VecDot(&after, &axis) < 0.0f) {     // too far
                turn->mValue = turn->mTo;
                turn->mRotation = turn->mToRotation;
            }
        } else {                                    // the opposite way: any axis will do
            fn_7FC8EAD4(&turn->mRotation, fn_7FC90E7C(&axis, &turn->mTo), 0.5f);
            fn_7FC8E9E0(&turn->mValue, &turn->mValue, &turn->mRotation);
        }
    } else {
        turn->mValue = turn->mTo;
        turn->mRotation = turn->mToRotation;
    }
}

void TurnSetTo(Turn* turn, const Vec3* to) { turn->mTo = *to; }
