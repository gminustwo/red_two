#pragma once

#include "Engine/Vec.hpp"
#include "types.h"

// The paths of a level: uniform cubic B-splines that are walked along by their length. They are in the level's file
// "spl"; what the level object of a path has in front of its own data is the Spline.

// Where on the curve a length is comes from a sum of Chebyshev polynomials.
struct SplineSegment {
    enum { kNumTerms = 15 };

    Vec3 mPoints[4];
    f32 mTerms[kNumTerms];      // +0x30
};
CHECK_SIZEOF(SplineSegment, 0x6C);

struct Spline {
    u32 mNumPoints;
    const f32* mLengths;        // +0x04: from the start of the path to each segment's; mNumPoints - 2 of them
    const SplineSegment* mSegments;     // +0x08: this is a distance from the start of the file "spl"
};

// A place on a path.
struct SplinePlace {
    Vec3 mPos;
    Vec3 mTurn;                 // +0x0C: the way it goes there, 1 long; SplinePlaceAt sets these four
    Vec3 mBend;                 // +0x18: which way and how much it bends
    Vec3 mForward;              // +0x24: the same as mTurn
    Vec3 mRight;                // +0x30: 1 long, leaning into the bend
    f32 mLean;                  // +0x3C: how much it leans, given by who walks along it
    u32 mSegment;               // +0x40: the one used last, where the search begins
};
CHECK_SIZEOF(SplinePlace, 0x44);

u32 SplineFindSegment(const Spline* spline, f32 length, SplinePlace* place);
void SplinePlaceAt(const Spline* spline, f32 length, SplinePlace* place);
void SplinePoint(const Spline* spline, f32 length, SplinePlace* place, Vec3* out);
f32 SplineNearest(const Spline* spline, SplinePlace* place, const Vec3* to, Vec3* out);     // the length there
const SplineSegment* SplineGetSegment(const Spline* spline, const SplinePlace* place, u32 segment);
void SplineLoad(s32 level);
void SplineUnload();
