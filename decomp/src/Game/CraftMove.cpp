#include "Game/CraftMove.hpp"

#include "Engine/Math.hpp"
#include "Engine/Turn.hpp"
#include "Game/AreaTrigger.hpp"
#include "Game/Craft.hpp"
#include "Game/CraftBase.hpp"
#include "Game/CraftParts.hpp"
#include "Game/CraftForce.hpp"
#include "Game/Game.hpp"
#include "Game/Level.hpp"
#include "Game/LevelPlace.hpp"
#include "Game/ObjectRegistry.hpp"

static inline f32 Radians(f32 degrees) { return 0.017453292f * degrees; }
static inline bool HasStatus(const Craft* craft, u32 bits) { return craft->mStatus & bits; }

static inline bool IsZero(const Vec3* v, f32 tolerance) {
    if (FAbs(v->x) <= tolerance && FAbs(v->y) <= tolerance && FAbs(v->z) <= tolerance) return true;
    return false;
}

static inline bool IsNear(const Vec3* a, const Vec3* b, f32 tolerance) {
    if (FAbs(a->x - b->x) <= tolerance && FAbs(a->y - b->y) <= tolerance && FAbs(a->z - b->z) <= tolerance) return true;
    return false;
}

static inline f32 Clamp(f32 x, f32 low, f32 high) {
    if (x < low) x = low;
    if (x > high) x = high;
    return x;
}

static inline void Flip(Vec3* v) {
    v->x = -v->x;
    v->y = -v->y;
    v->z = -v->z;
}

static inline void VecSet(Vec3* out, f32 x, f32 y, f32 z) {
    out->x = x;
    out->y = y;
    out->z = z;
}

static inline f32 Lerp(f32 a, f32 b, f32 t) { return a + t * (b - a); }

void CraftStep(Craft* craft) {
    VecScale(&craft->mMove, &craft->mPlace.x30_, gObjectDelta);
    VecAddScaled(&craft->mPlace.mPos, &craft->mPlace.mPos, &craft->mPlace.x30_, gObjectDelta);
    AreaTriggerUpdate(reinterpret_cast<TriggerUser*>(gCraftManager.mStart), &craft->mPlace.mPos);
    if (craft->mCockpit) craft->mCockpit->mPlace.mPos = craft->mPlace.mPos;
}

void CraftClearTurns(Craft* craft) {
    craft->mTurn.x = 0.0f;
    craft->mTurn.y = 0.0f;
    craft->mTurn.z = 0.0f;
    craft->mSteerTurn.x = 0.0f;
    craft->mSteerTurn.y = 0.0f;
    craft->mSteerTurn.z = 0.0f;
    craft->mOtherTurn.x = 0.0f;
    craft->mOtherTurn.y = 0.0f;
    craft->mOtherTurn.z = 0.0f;
}

void fn_7FC361D0(Craft*) {}

void CraftLimitTurn(Craft* craft) {
    if (FAbs(craft->mTurn.x) < 0.01f) craft->mTurn.x = 0.0f;
    if (FAbs(craft->mTurn.y) < 0.01f) craft->mTurn.y = 0.0f;
    if (FAbs(craft->mTurn.z) < 0.01f) craft->mTurn.z = 0.0f;
    if (craft->mData->mAboveGround) {
        if (craft->mStatus & 2) return;
    } else {
        if (craft->mStatus & 3) return;
    }

    if (!(craft->GetInput()->Button(craft->GetInput()->x0e4_) && craft->x170_()) &&
        FAbs(craft->X61c()) < fn_80053A18(Radians(craft->GetData()->X030())) && craft->X610() > -0.1f) {
        const f32 bank = craft->mBank + craft->mTurn.z * gObjectDelta;
        if ((bank >= craft->GetData()->X04c() && craft->mTurn.z > 0.0f) || (bank <= craft->GetData()->X048() && craft->mTurn.z < 0.0f))
            craft->mTurn.z = 0.0f;
    }
    if ((craft->mPitch >= craft->GetData()->X03c() && craft->mTurn.x > 0.0f) ||
        (craft->mPitch <= craft->GetData()->X038() && craft->mTurn.x < 0.0f))
        craft->mTurn.x = 0.0f;
}

bool CraftAddForce(Craft* craft, const CraftForce* force) {
    if (craft->NumForces() < kMaxForces) {
        for (u32 i = 0; i < kMaxForces; i++) {
            if (!craft->mForces[i].IsUsed()) {
                craft->mForces[i].CopyFrom(force);
                craft->mForces[i].SetUsed();
                craft->mNumForces++;
                return true;
            }
        }
    }
    return false;
}

void CraftDropForce(Craft* craft, u32 index) {
    if (craft->mForces[index].IsUsed()) craft->mNumForces--;
    ForceReset(&craft->mForces[index]);
}

void CraftDropForces(Craft* craft) {
    for (u32 i = 0; i < kMaxForces; i++) craft->DropForce(i);
    craft->mNumForces = 0;
}

// Looks at no more places than there are forces, so it misses one that has a free place before it.
u32 CraftCountForces(Craft* craft, s32 kind) {
    if (craft->NumForces() == 0) return 0;
    u32 count = 0;
    for (u32 i = 0; i < craft->NumForces(); i++) {
        if (craft->mForces[i].IsUsed() && kind == craft->mForces[i].GetKind()) count++;
    }
    return count;
}

bool CraftApplyForces(Craft* craft, Vec3* move, Vec4* rotation) {
    if (craft->NumForces() == 0) return false;
    if (craft->mState == kCraftGoing || craft->mState == kCraftTurning) return false;
    bool any = false;
    for (u32 i = 0; i < kMaxForces; i++) {
        if (craft->mForces[i].IsUsed()) {
            Vec3 push;
            VecZero(&push);
            if (ForceApply(&craft->mForces[i], craft, &push, rotation, gObjectDelta, craft->GetData()->X07c())) any = true;
            VecAdd(move, move, &push);
            if (craft->mForces[i].IsDone()) craft->DropForce(i);
        }
    }
    return any;
}

// The level axis at its side; its own one when the nose points straight up or down.
void CraftPitchAxis(Craft* craft, Vec3* out) {
    Vec3 level;
    Vec3 side;
    level.x = craft->mPlace.mAxes[2][2];
    level.y = 0.0f;
    level.z = -craft->mPlace.mAxes[2][0];
    side = craft->mPlace.mAxis.x;
    const f32 size = level.x * level.x + level.z * level.z;
    fn_7FC90D50(&level);
    if (size < 0.25f) {
        if (size > 0.15f) {
            f32 share = (size - 0.15f) / (0.25f - 0.15f);
            if (craft->mPlace.mAxes[1][1] < 0.0f) Flip(&level);
            level.x = share * level.x + (1.0f - share) * side.x;
            level.y = share * level.y + (1.0f - share) * side.y;
            level.z = share * level.z + (1.0f - share) * side.z;
        } else {
            level = side;
        }
    } else if (craft->mPlace.mAxes[1][1] < 0.0f) {
        Flip(&level);
        if (!HasStatus(craft, 0xC)) {
            craft->mStatus |= 8;
            if (craft->mPlace.mAxes[2][1] > 0.0f)
                craft->x488_ = -6.0f;
            else
                craft->x488_ = 6.0f;
        }
    }
    fn_7FC90D50(&level);
    *out = level;
}

// Straight up, or its own axis when the nose points up or down; the change from one to the other takes a while.
void CraftYawAxis(Craft* craft, Vec3* out) {
    static Turn axis;
    static bool started = false;
    if (!started) {
        started = true;
        TurnStartAtSpeed(&axis, &lbl_7FDCA040, &lbl_7FDCA040, 90.0f);
    }
    const f32 steep = CraftSteepness(craft);
    Vec3 own = craft->mPlace.mAxis.y;
    Vec3 up = lbl_7FDCA040;
    f32 low = 0.15f;
    f32 high = 0.25f;
    if (steep < 0.8f && FAbs(fn_7FC2EA70(craft->mInput, craft->mInput->x10c_)) >= 0.5f) {
        low = 0.6f;
        high = 0.8f;
    }
    if (steep < high) {
        if (steep > low) {
            const f32 share = (steep - low) / (high - low);
            if (craft->mPlace.mAxes[1][1] < 0.0f) VecScale(&up, &up, -1.0f);
            out->x = Lerp(up.x, own.x, share);
            out->y = Lerp(up.y, own.y, share);
            out->z = Lerp(up.z, own.z, share);
            fn_7FC90D50(out);
        } else {
            if (craft->mPlace.mAxes[1][1] < 0.0f) VecScale(&up, &up, -1.0f);
            *out = up;
        }
    } else {
        *out = own;
    }
    if (VecDot(out, &own) < 0.0f) VecScale(out, out, -1.0f);
    TurnSetTo(&axis, out);
    TurnUpdate(&axis, gObjectDelta);
    fn_7FC90D50(out);
}

f32 CraftSteepness(Craft* craft) {
    f32 up = FAbs(VecDot(&craft->mPlace.mAxis.z, &lbl_7FDCA040));
    if (up < 0.0f) up = 0.0f;
    if (up > 1.0f) up = 1.0f;
    up *= up;
    return up;
}

void CraftFly(Craft* craft) {
    Vec3 push;
    Placement home;
    Vec3 axis;
    Vec4 turn, result;
    Vec3 side;
    *reinterpret_cast<Placement*>(craft->x3d4_) = craft->mPlace;
    if (craft->mState == kCraftGoing || craft->mState == kCraftTurning) {
        craft->x114_(&craft->x6b8_);
        craft->Move();
        return;
    }
    if (craft->mState == 6) {
        craft->Move();
        return;
    }
    if (craft->mState == 6) {       // never: a leftover
        craft->mSteerTurn.x = 0.0f;
        if (craft->mOtherTurn.y < 0.0f) {
            if (craft->mSteerTurn.y > 0.0f) {
                craft->mSteerTurn.y = 0.0f;
                craft->mSteerTurn.z = 0.0f;
            }
        } else if (craft->mOtherTurn.y > 0.0f) {
            if (craft->mSteerTurn.y < 0.0f) {
                craft->mSteerTurn.y = 0.0f;
                craft->mSteerTurn.z = 0.0f;
            }
        }
    }

    if ((craft->mStatus & 0x10) && (craft->mStatus & 1)) {      // a leftover too: nothing uses these
        bool other = false, steer = false;
        if (craft->mOtherTurn.x < 0.0f) other = true;
        if (craft->mSteerTurn.x < 0.0f) steer = true;
    }

    VecZero(&push);
    craft->mNextRotation = craft->mRotation;
    craft->x474_ = craft->mNextRotation;
    craft->ApplyForces(&push, &craft->mNextRotation);
    if (craft->mHome && craft->x6ff_) {
        fn_7FC22824(&home, craft->mHome);
        const u8 x0e4 = craft->mData->x0e4_;
        const f32 x0e0 = craft->mData->x0e0_;
        craft->x1d8_(&home, LevelObjectFirst(craft->mHome, nullptr), x0e4, x0e0 != 0.0f);
    } else {
        craft->mStatus &= ~0x400;
    }
    if (craft->mData->mAboveGround && craft->mState == kCraftFlying)
        craft->x1dc_(&craft->mGroundNormal, &craft->x474_);
    else
        craft->mSteerTurn.x *= craft->x1b0_();
    if (craft->mStatus & 0x400) craft->mNextRotation = craft->x474_;
    if (craft->mState == kCraftGoing) craft->mNextRotation = craft->x6b8_;
    if (craft->mStatus & 0x40) VecZero(&craft->mSteerTurn);
    if (craft->mStatus & 0x1000) craft->mSteerTurn.x = 0.0f;
    if (craft->mStatus & 0x80) VecZero(&craft->mOtherTurn);
    VecAdd(&craft->mTurn, &craft->mSteerTurn, &craft->mOtherTurn);
    craft->x218_();
    VecScale(&craft->mTurn, &craft->mTurn, gObjectDelta);

    side.x = 1.0f;
    side.y = 0.0f;
    side.z = 0.0f;
    if ((fn_7FC8F99C(fn_7FC2EA70(craft->mInput, craft->mInput->mAxis), 0.0f, 1e-6f) &&
         fn_7FC8F99C(fn_7FC2EA70(craft->mInput, craft->mInput->mAxis), 0.0f, 1e-6f)) ||
        !IsZero(&craft->mOtherTurn, 1e-6f))
        craft->x701_ = false;
    if (!craft->x701_) {
        // as seen from the ground, but not while a button is held
        if (craft->x6fe_ && !(craft->mInput->Button(craft->mInput->x0e4_) && craft->x170_()) && craft->mPlace.mAxes[1][1] >= 0.0f)
            CraftPitchAxis(craft, &side);
        if (craft->mTurn.z != 0.0f) {
            axis.x = 0.0f;
            axis.y = 0.0f;
            axis.z = 1.0f;
            fn_7FC8EAD4(&turn, &axis, craft->mTurn.z);
            fn_7FC8EE7C(&result, &craft->mNextRotation, &turn);
            craft->mNextRotation = result;
        }
        if (craft->mTurn.x != 0.0f) {
            fn_7FC8EAD4(&turn, &side, craft->mTurn.x);
            if (craft->x6fe_ && !(craft->mInput->Button(craft->mInput->x0e4_) && craft->x170_()) && craft->mPlace.mAxes[1][1] >= 0.0f)
                fn_7FC8EE7C(&result, &turn, &craft->mNextRotation);
            else
                fn_7FC8EE7C(&result, &craft->mNextRotation, &turn);
            craft->mNextRotation = result;
        }
        if (craft->mTurn.y != 0.0f) {
            axis = lbl_7FDCA040;
            if (craft->x6fd_)
                CraftYawAxis(craft, &axis);
            else if (craft->mPlace.mAxes[1][1] < 0.0f)
                VecScale(&axis, &axis, -1.0f);
            fn_7FC8EAD4(&turn, &axis, craft->mTurn.y);
            fn_7FC8EE7C(&result, &turn, &craft->mNextRotation);
            craft->mNextRotation = result;
        }
    } else {
        if (craft->mTurn.z != 0.0f) {
            axis.x = 0.0f;
            axis.y = 0.0f;
            axis.z = 1.0f;
            fn_7FC8EAD4(&turn, &axis, craft->mTurn.z);
            fn_7FC8EE7C(&result, &craft->mNextRotation, &turn);
            craft->mNextRotation = result;
        }
        if (craft->mTurn.x != 0.0f) {
            fn_7FC8EAD4(&turn, &side, craft->mTurn.x);
            fn_7FC8EE7C(&result, &craft->mNextRotation, &turn);
            craft->mNextRotation = result;
        }
        if (craft->mTurn.y != 0.0f) {
            axis = lbl_7FDCA040;
            fn_7FC8EAD4(&turn, &axis, craft->mTurn.y);
            fn_7FC8EE7C(&result, &craft->mNextRotation, &turn);
            craft->mNextRotation = result;
        }
    }
    if (craft->mState == kCraftFlying) {
        if (craft->mData->mAboveGround)
            craft->x1e0_(&craft->mGroundNormal, &craft->mNextRotation);
        else
            craft->x1e4_(&gGame.x1d4_.mAxis.y, &craft->mNextRotation);
    }
    if (!(craft->mStatus & 0x100) && craft->mState != kCraftExploding) craft->x2a0_();
    craft->x114_(&craft->mNextRotation);

    if (!(craft->mStatus & 0x20)) {
        const f32 old = craft->mPlace.x3c_;
        const f32 faster = craft->mData->x01c_;
        const f32 slower = craft->mData->x028_;
        const f32 wanted = craft->x6cc_;
        if (wanted - old > faster)
            craft->mPlace.x3c_ = old + faster;
        else if (wanted - old < slower)
            craft->mPlace.x3c_ = old + slower;
        else
            craft->mPlace.x3c_ = wanted;
        if (craft->mPlace.x3c_ > craft->x234_())
            craft->mPlace.x3c_ = craft->x234_();
        else if (craft->mPlace.x3c_ < craft->x23c_())
            craft->mPlace.x3c_ = craft->x23c_();
        if (fn_7FC8F99C(old, craft->mPlace.x3c_, 0.0001f)) craft->mPlace.x3c_ = old;

        if (!(craft->mStatus & 0x800)) {
            VecScale(&craft->mNextVelocity, &craft->mPlace.mAxis.z, craft->mPlace.x3c_);
        } else {
            // along the ground, and part of the way towards it or up from it
            Vec3 ahead, along, flat, now, rise;
            const f32 up = VecDot(&craft->mPlace.mAxis.z, &craft->mGroundNormal);
            f32 share = 1.0f;
            if (up < 0.0f) share = fn_7FC68038(0, FAbs(57.29578f * (fn_7FC8DE10(up) - 180.0f)), 40.0f, 90.0f, false);
            VecScale(&ahead, &craft->mPlace.mAxis.z, craft->mPlace.x3c_);
            VecScale(&along, &craft->mGroundNormal, VecDot(&craft->mGroundNormal, &ahead));
            VecSubScaled(&flat, &ahead, &along, share);
            f32 keep = gObjectDelta * craft->GetData()->X094();
            if (keep < 0.0f) keep = 0.0f;
            if (keep > 1.0f) keep = 1.0f;
            f32 dive = 0.0f;
            if (fn_7FC2EA70(craft->mInput, craft->mInput->x10c_) < -0.1f)
                dive = -fn_7FC68038(0, fn_7FC2EA70(craft->mInput, craft->mInput->x10c_), 0.0f, 1.0f, false);
            VecScale(&now, &craft->mGroundNormal, keep * VecDot(&craft->mGroundNormal, &craft->mPlace.x30_));
            VecSet(&rise, Lerp(now.x, along.x, dive), Lerp(now.y, along.y, dive), Lerp(now.z, along.z, dive));
            VecAdd(&craft->mNextVelocity, &flat, &rise);
        }
    } else {
        craft->mNextVelocity = craft->mPlace.x30_;
    }

    const Vec3 before = craft->mNextVelocity;
    VecAdd(&craft->mNextVelocity, &craft->mNextVelocity, &push);
    if (craft->mState == kCraftFlying) {
        craft->x1c0_();
        fn_7FC33AD8(craft);
    }
    if (!(craft->mStatus & 0x100) && craft->x2a4_()) craft->x288_(&craft->mNextRotation, 45.0f);
    if (!IsNear(&before, &craft->mNextVelocity, 0.001f)) {
        craft->mPlace.x30_ = craft->mNextVelocity;
        craft->mPlace.x3c_ = fn_7FC90A9C(&craft->mNextVelocity);
    } else {
        craft->mPlace.x30_ = craft->mNextVelocity;
    }
    craft->Move();
}

f32 CraftLookAhead(Craft* craft, const Vec3* push, CraftHit* hit, f32 strength, f32 seconds, f32 step) {
    if (IsZero(push, 1e-6f) && IsZero(&craft->mPlace.x30_, 1e-6f)) return 0.0f;
    Vec3 way = craft->mPlace.x30_;
    fn_7FC90D50(&way);
    if (VecDot(&way, &craft->mPlace.mAxis.z) <= 0.5f) return 0.0f;

    CraftHit unused;
    CraftHit* at;
    if (!hit)
        at = &unused;
    else
        at = hit;
    f32 time = 0.0f;
    Vec3 velocity = craft->mPlace.x30_;
    Vec3 pos = craft->mPlace.mPos;
    const f32 radius = craft->GetSphere()->mRadius;
    const f32 growth = strength * step;
    while (time <= seconds) {
        Vec3 move, more;
        VecAddScaled(&velocity, &velocity, push, step);
        VecScale(&more, &velocity, growth);
        VecAdd(&velocity, &velocity, &more);
        VecScale(&move, &velocity, step);
        if (craft->x298_(&pos, &move, at, radius)) {
            if (at->mPart < 0.0f) at->mPart = 0.0f;
            if (at->mPart > 1.0f) at->mPart = 1.0f;
            return Clamp((time + step * at->mPart) / seconds, 0.0f, 1.0f);
        }
        VecAdd(&pos, &pos, &move);
        time += step;
    }
    at->mPos = pos;
    return 1.0f;
}
