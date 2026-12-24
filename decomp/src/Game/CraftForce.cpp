#include "Game/CraftForce.hpp"

#include "Engine/Math.hpp"
#include "Engine/Placement.hpp"
#include "Game/Craft.hpp"
#include "Game/CraftSend.hpp"
#include "Game/Game.hpp"

void ForceReset(CraftForce* force) {
    force->mKind = 0;
    force->mFlags = 0;
    force->mDuration = 0.0f;
    force->mTime = 0.0f;
    VecZero(&force->mPush);
    VecZero(&force->mAxis);
    force->mPushSpeed = 0.0f;
    force->mRotateSpeed = 0.0f;
    force->mLastStep = 0.0f;
    VecZero(&force->mLastPos);
    VecZero(&force->mLastSway);
    VecZero(&force->mSway);
    VecZero(&force->mSwayRate);
    force->mWorked = 0.0f;
}

static inline bool IsZero(const Vec3* v, f32 tolerance) {
    if (FAbs(v->x) <= tolerance && FAbs(v->y) <= tolerance && FAbs(v->z) <= tolerance) return true;
    return false;
}

static inline f32 Clamp(f32 x, f32 low, f32 high) {
    if (x < low) x = low;
    if (x > high) x = high;
    return x;
}

// How far the craft falls each second, less near the ground.
static inline f32 Fall(Craft* craft, f32 dt) {
    return dt * craft->GetData()->X098() * craft->x134_(craft->X514());
}

static inline f32 Lerp(f32 a, f32 b, f32 t) { return a + t * (b - a); }

// A spring from one point to the other, which also evens out their speeds.
static inline void Spring(const CraftForce* force, Vec3* out, const Vec3* from, const Vec3* to, const Vec3* fromSpeed,
                          const Vec3* toSpeed, f32 dt) {
    Vec3 dir;
    Vec3 v;
    VecSub(&dir, to, from);
    const f32 length = fn_7FC90D50(&dir);
    if (FAbs(length) < 0.00001f) return;
    VecScale(&v, &dir, force->mStiffness * (length - force->mLength));
    *out = v;
    VecSub(&v, toSpeed, fromSpeed);
    VecScale(&v, &v, Clamp(dt * force->mDamping, 0.0f, 1.0f));
    VecAdd(out, out, &v);
    VecScale(out, out, dt);
}

// Turns the rotation a fifth of the way to where the craft goes.
static inline void FaceVelocity(const Craft* craft, Vec4* rotation) {
    if (!IsZero(&craft->mPlace.x30_, 0.000001f)) {
        Mtx34 m;
        Placement place;
        Vec3 dir;
        Vec4 wanted;
        fn_7FC8F304(&m, rotation);
        PlacementFromScaledMatrix(&place, &m);
        dir = craft->mPlace.x30_;
        fn_7FC90D50(&dir);
        PlacementAim(&place, &dir, kAxisZ);
        PlacementMatrix(&place, &m);
        fn_7FC8F184(&wanted, &m);
        fn_7FC8F0C4(rotation, rotation, &wanted, 0.2f);
    }
}

// x between low, which is negative, and as much above zero.
static inline f32 Bound(f32 x, f32 low) {
    const f32 high = -low;
    if (x < low) x = low;
    if (x > high) x = high;
    return x;
}

bool ForceApply(CraftForce* force, Craft* craft, Vec3* move, Vec4* rotation, f32 dt, f32) {
    if (!(force->mFlags & CraftForce::kForever)) {
        force->mTime += dt;
        if (force->IsDone()) return false;
    }

    bool any = false;
    if ((force->mFlags & CraftForce::kPush) && move) {
        VecAddScaled(move, move, &force->mPush, force->mPushSpeed * dt);
        any = true;
    }
    if ((force->mFlags & CraftForce::kRotate) && rotation) {
        Vec4 turn, result;
        fn_7FC8EAD4(&turn, &force->mAxis, force->mRotateSpeed * dt);
        if (force->mOwnAxis)
            fn_7FC8EE7C(&result, rotation, &turn);
        else
            fn_7FC8EE7C(&result, &turn, rotation);
        *rotation = result;
        any = true;
    }
    if ((force->mFlags & CraftForce::kFaceVelocity) && rotation) {
        FaceVelocity(craft, rotation);
        any = true;
    }
    if ((force->mFlags & CraftForce::kSpeedUp) && move) {
        Vec3 more;
        VecScale(&more, &craft->mPlace.x30_, force->mSpeedUp * dt);
        VecAdd(move, move, &more);
        any = true;
    }
    if ((force->mFlags & CraftForce::kStop) && move) {
        VecScale(move, &craft->mPlace.x30_, -1.0f);
        any = true;
    }

    if ((force->mFlags & CraftForce::kGround) && move && craft->mState == kCraftFlying) {
        Vec3 fall;
        VecScale(&fall, reinterpret_cast<const Vec3*>(gGame.x1d4_.mAxes[1]), Fall(craft, dt));
        Vec3 from = craft->mPlace.mPos;
        Vec3 to = craft->mPlace.mPos;
        const f32 height = craft->mData->x084_;
        f32 low, high;
        high = craft->x530_ + height;
        low = craft->mPlace.mPos.y - height;
        to.y = Lerp(low, high, craft->x134_(craft->x514_));
        VecScale(&fall, &fall, craft->x134_(craft->x538_));
        Vec3 fromSpeed;
        VecAdd(&fromSpeed, &craft->mPlace.x30_, &fall);
        fromSpeed.x = fromSpeed.z = 0.0f;
        Vec3 toSpeed;
        const f32 rise = Bound(craft->x530_ - craft->x534_, craft->mData->x098_);
        VecScale(&toSpeed, &craft->mGroundNormal, rise);
        toSpeed.x = toSpeed.z = 0.0f;
        VecScale(&toSpeed, &toSpeed, 1.0f / dt);

        const f32 near = craft->mData->x084_;
        if (craft->x538_ < near && fn_7FC2EA70(craft->mInput, craft->mInput->x10c_) > -0.1f) {
            Spring(force, move, &from, &to, &fromSpeed, &toSpeed, dt);
            VecScale(move, move, craft->x134_(craft->x514_));
            any = true;
        }
        if (move->y < 0.0f) VecZero(move);
        const f32 up = VecDot(&craft->mGroundNormal, reinterpret_cast<const Vec3*>(craft->mPlace.mAxes[2]));
        if (up < 0.0f) {
            const f32 angle = FAbs(57.29578f * fn_7FC8DE10(up) - 180.0f);
            VecScale(move, move, fn_7FC68038(0, angle, 40.0f, 90.0f, false));
        }
        VecAdd(move, move, &fall);
        if (fn_7FC2EA70(craft->mInput, craft->mInput->x10c_) < -0.1f && move->y < 0.0f) {
            const f32 share = 1.0f - FAbs(fn_7FC2EA70(craft->mInput, craft->mInput->x10c_));
            VecScale(move, move, share);
        }
    }

    if ((force->mFlags & CraftForce::kSway) && move && craft->mState == kCraftFlying &&
        !craft->mInput->Axis(craft->mInput->mAxis) && !craft->mInput->Axis(craft->mInput->x10c_)) {
        Vec3 sway;
        VecZero(&sway);
        const f32 size = (1.5f + fn_80053A18(gGame.mTime / 1.5f)) / 2.0f;
        const f32 x = fn_80053A18(gGame.mTime * force->mSwayRate.x);
        const f32 y = size * -fn_80053A18(gGame.mTime * force->mSwayRate.y);
        sway.x = x * force->mSway.x;
        sway.y = y * force->mSway.y;
        Mtx34 m;
        PlacementMatrix(&craft->mPlace, &m);
        fn_7FC8F9F0(&sway, &m, &sway);

        Vec3 from = craft->mPlace.mPos;
        Vec3 to = sway;
        Vec3 fromSpeed = craft->mPlace.x30_;
        Vec3 toSpeed;
        VecZero(&toSpeed);
        VecSub(&toSpeed, &to, &force->mLastSway);
        VecScale(&toSpeed, &toSpeed, 1.0f / dt);
        if (force->mLastStep != 0.0f && dt > force->mLastStep) {
            Vec3 extra;
            VecSub(&extra, &to, &force->mLastSway);
            VecScale(&extra, &extra, 1.0f - force->mLastStep / dt);
            VecSub(&to, &to, &extra);
            dt = force->mLastStep;
        }
        Spring(force, move, &from, &to, &fromSpeed, &toSpeed, dt);
        const f32 full = craft->mData->x0c4_;
        const f32 share = force->mWorked / full;
        if (share < 1.0f) VecScale(move, move, share);
        any = true;
        force->mLastPos = from;
        force->mLastSway = to;
    }

    if (any)
        force->mWorked += dt;
    else
        force->mWorked = 0.0f;
    force->mLastStep = dt;
    if (any) {
        if (force->mFlags & CraftForce::kMark20) craft->mStatus |= 0x20;
        if (force->mFlags & CraftForce::kMark40) craft->mStatus |= 0x40;
        if (force->mFlags & CraftForce::kMark80) craft->mStatus |= 0x80;
        if (force->mFlags & CraftForce::kGround) craft->mStatus |= 0x800;
    } else if (force->mFlags & CraftForce::kGround) {
        craft->mStatus &= ~0x800;
    }
    return any;
}
