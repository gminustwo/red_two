#pragma once

#include "Engine/Glide.hpp"
#include "Engine/Vec.hpp"
#include "types.h"

// A direction that turns towards another one, either in a given time or at a given speed.
struct Turn {
    Vec3 mFrom;
    Vec3 mTo;               // +0x0C
    Vec3 mValue;            // +0x18
    Vec4 mFromRotation;     // +0x24: the rotations are quaternions, all counted from mFrom while there is a time
    Vec4 mToRotation;       // +0x34
    Vec4 mRotation;         // +0x44: with a speed: the last step
    Glide mGlide;           // +0x54: 0 to 1
    bool mAtSpeed;          // +0x74
    f32 mSpeed;             // +0x78: radians a second
    f32 mClose;             // +0x7C: the cosine of an angle too small to matter

    const Vec3* GetValue() const { return &mValue; }
};
CHECK_OFFSETOF(Turn, mGlide, 0x54);
CHECK_SIZEOF(Turn, 0x80);

void TurnStart(Turn* turn, const Vec3* from, const Vec3* to, f32 seconds, s32 curve);       // GlideKind
void TurnStartAtSpeed(Turn* turn, const Vec3* from, const Vec3* to, f32 degrees);
void TurnSetSpeed(Turn* turn, f32 degrees);                 // a second
void TurnUpdate(Turn* turn, f32 dt);
void TurnSetTo(Turn* turn, const Vec3* to);                 // only for one with a speed
