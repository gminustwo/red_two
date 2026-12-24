#pragma once

#include "types.h"

typedef f32 (*GlideCurve)(f32 done);

// How a value gets from one to the other.
enum GlideKind {
    kGlideLinear,
    kGlideHalfSines,        // up fast, slower in the middle, fast at the end
    kGlideSine,             // slower and slower
    kGlideCosine,           // slow at both ends
    kGlideSineIn,           // faster and faster
    kGlideRoot,             // slower and slower
    kGlideSquare,           // faster and faster
    kGlideSquares,          // slow at both ends
    kGlideSpeedUp,          // speeds up and brakes by adding to the speed; it has no function
    kGlideCustom            // the caller's own function
};

// A value that moves to another one in a given time.
struct Glide {
    f32 mFrom;
    f32 mTo;
    f32 mValue;             // +0x08
    f32 mDone;              // +0x0C: 0 to 1
    f32 mRate;              // +0x10
    f32 mSpeed;             // +0x14: of the value, for kGlideSpeedUp
    union {
        f32 mSpeedUp;       // +0x18: for kGlideSpeedUp
        GlideCurve mFunction;       // and for every other curve
    };
    s32 mCurve;             // +0x1C: GlideKind

    f32 GetTo() const { return mTo; }
    f32 GetValue() const { return mValue; }
};
CHECK_SIZEOF(Glide, 0x20);

// The first two are GlideStart and GlideUpdate.
void GlideStart(Glide* glide, f32 from, f32 to, f32 seconds, s32 curve, GlideCurve custom);    // 0 seconds: there at once
f32 GlideUpdate(Glide* glide, f32 dt);                      // the new value
void GlideSetCurve(Glide* glide, s32 curve, GlideCurve custom);
void GlideJump(Glide* glide, f32 done);                     // 0 to 1
f32 GlideTimeLeft(const Glide* glide);                      // seconds
f32 GlideWay(const Glide* glide);                           // how much of the way is behind it, 0 to 1
