#pragma once

#include "Engine/Vec.hpp"
#include "Game/Craft.hpp"
#include "types.h"

// Something that pushes or turns a craft for a while: a hit, the ground, the sway of a craft that stands still.
struct CraftForce {
    enum {
        kForever = 1,           // mDuration does not count
        kPush = 2,
        kRotate = 4,
        kMark20 = 8,            // these three set a bit of the craft's status while the force works
        kMark40 = 0x10,
        kMark80 = 0x20,
        kUsed = 0x40,
        kSpeedUp = 0x80,        // along the velocity
        kStop = 0x100,          // against it, all of it
        kGround = 0x200,        // a spring that keeps the craft over the ground
        kSway = 0x400,          // up, down and to the sides while the stick is let go
        kFaceVelocity = 0x800   // turns the nose the way the craft goes
    };

    u32 x00_;                   // never copied or cleared here
    s32 mKind;                  // +0x04
    u32 mFlags;                 // +0x08
    Vec3 mPush;                 // +0x0C
    f32 mPushSpeed;             // +0x18
    Vec3 mAxis;                 // +0x1C
    f32 mRotateSpeed;           // +0x28
    bool mOwnAxis;              // +0x2C: mAxis is one of the craft's
    f32 mDuration;              // +0x30: seconds
    f32 mTime;                  // +0x34
    f32 mWorked;                // +0x38: seconds it has had an effect without a break
    f32 mSpeedUp;               // +0x3C
    f32 mLength;                // +0x40: these three of the spring
    f32 mStiffness;             // +0x44
    f32 mDamping;               // +0x48
    f32 mLastStep;              // +0x4C: the frame before, for kSway
    Vec3 mLastPos;              // +0x50
    Vec3 mLastSway;             // +0x5C
    Vec3 mSway;                 // +0x68: how far
    Vec3 mSwayRate;             // +0x74: and how fast

    bool IsUsed() const { return mFlags & kUsed; }
    void SetUsed() { mFlags |= kUsed; }
    s32 GetKind() const { return mKind; }
    bool IsDone() const {
        if (mFlags & kForever) return false;
        if (mTime >= mDuration) return true;
        return false;
    }
    void CopyFrom(const CraftForce* other) {
        mKind = other->mKind;
        mFlags = other->mFlags;
        mPush = other->mPush;
        mPushSpeed = other->mPushSpeed;
        mAxis = other->mAxis;
        mRotateSpeed = other->mRotateSpeed;
        mOwnAxis = other->mOwnAxis;
        mDuration = other->mDuration;
        mTime = other->mTime;
        mWorked = other->mWorked;
        mSpeedUp = other->mSpeedUp;
        mLength = other->mLength;
        mStiffness = other->mStiffness;
        mDamping = other->mDamping;
        mLastStep = other->mLastStep;
        mLastPos = other->mLastPos;
        mLastSway = other->mLastSway;
        mSway = other->mSway;
        mSwayRate = other->mSwayRate;
    }
};
CHECK_OFFSETOF(CraftForce, mLastStep, 0x4C);
CHECK_SIZEOF(CraftForce, 0x80);

enum { kMaxForces = 5 };        // of a craft

void ForceReset(CraftForce* force);
// Adds to the move and the rotation, either of which may be null. False if it does nothing now.
bool ForceApply(CraftForce* force, Craft* craft, Vec3* move, Vec4* rotation, f32 dt, f32 unused);

extern const u32 lbl_7FDBE868[];            // CraftForce's table

// A force that lives only as long as a function runs
struct LocalForce : CraftForce {
    LocalForce() {
        x00_ = reinterpret_cast<u32>(lbl_7FDBE868);
        ForceReset(this);
    }
    ~LocalForce() {
        x00_ = reinterpret_cast<u32>(lbl_7FDBE868);
        ForceReset(this);
    }

    void SetForever() { mFlags |= kForever; }
    void SetSpeedUp(f32 speedUp) {
        mFlags |= kSpeedUp;
        mSpeedUp = speedUp;
    }
    void SetPush(const Vec3* push, f32 speed) {
        mPush = *push;
        mPushSpeed = speed;
        mFlags |= kPush;
    }
    void SetSway(f32 length, f32 sideways, f32 upwards, f32 sidewaysRate, f32 upwardsRate, f32 stiffness, f32 damping) {
        mFlags |= kSway;
        mLength = length;
        mStiffness = stiffness;
        mDamping = damping;
        mSway.x = sideways;
        mSway.y = upwards;
        mSwayRate.x = sidewaysRate;
        mSwayRate.y = upwardsRate;
    }
    void SetGround(f32 length, f32 stiffness, f32 damping) {
        mFlags |= kGround;
        mLength = length;
        mStiffness = stiffness;
        mDamping = damping;
    }
};
