#pragma once

#include "Engine/Vec.hpp"
#include "Game/WObject.hpp"
#include "types.h"

// The ribbon that a missile leaves behind: four sides around a line through the last places, wider and fainter with age.

struct TrailPoint {
    Vec3 mPos;
    Vec3 mUp;               // +0x0C
    f32 mAlpha;             // +0x18: gone after a second
};
CHECK_SIZEOF(TrailPoint, 0x1C);

struct Trail : WObject {
    TrailPoint* mPoints;    // +0x0E0: a ring
    u32 mNext;              // +0x0E4: where the next one goes
    u32 mCount;             // +0x0E8
    u32 mMost;              // +0x0EC
    TrailPoint mHead;       // +0x0F0: where it is now
    s32 mWalk;              // +0x10C: a walk from the newest point to the oldest: where it is
    u32 mWalked;            // +0x110: and how many it has had
    bool mOnPoint;          // +0x114: the newest point is where the head is
    bool mStopped;          // +0x115: goes once it can't be seen
    u8 mUnseen;             // +0x116: frames
    f32 mStep;              // +0x118: between two points
    f32 mWidth;             // +0x11C
    f32 mGrowth;            // +0x120: along all of it, as a part of mWidth

    // Null for none
    TrailPoint* First() {
        if (mCount == 0) return nullptr;
        if ((mWalk = mNext - 1) < 0) mWalk = mMost - 1;
        mWalked = 1;
        return &mPoints[mWalk];
    }
    TrailPoint* Next() {
        if (mWalked >= mCount) return nullptr;
        mWalked++;
        if (--mWalk < 0) mWalk = mMost - 1;
        return &mPoints[mWalk];
    }
};
CHECK_OFFSETOF(Trail, mHead, 0xF0);
CHECK_OFFSETOF(Trail, mStep, 0x118);
CHECK_SIZEOF(Trail, 0x124);

// `length` in all, a point every `step`. Writes the new trail's id.
void fn_7FC7AD78(ObjectId* trail, f32 length, f32 step, f32 width, f32 growth);
void fn_7FC7AE18(ObjectId* trail);                              // lets it fade
void fn_7FC7AE74(ObjectId* trail, const Placement* place);      // on to there

void TrailMove(Trail* trail, const Placement* place);
void TrailInit(Trail* trail, f32 length, f32 step, f32 width, f32 growth);
Trail* TrailNew();
void TrailDestroy(WObject* object);
WObject* TrailDelete(WObject* object, s16 how);
void TrailAddPoint(Trail* trail, const Placement* place);
void TrailUpdate(WObject* object);
void TrailDraw(WObject* object, s32 pass);
