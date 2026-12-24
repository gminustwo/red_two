#pragma once

#include "Engine/HeightTerrain.hpp"
#include "Engine/Vec.hpp"
#include "types.h"

// Heights of the ground of Engine/HeightTerrain.hpp and rays against it, called through Rays::mGroundRays and
// mGroundSphereRays.

struct RayHit;

// A thin ray through the grid, cut down to the box around the ground.
struct HeightGridRay {
    enum { kLowX, kLowZ, kHighX, kHighZ };      // the sides of a cell

    Vec3 mFrom;
    Vec3 mWay;
    f32 mFirst;                     // +0x18: the part of the whole ray that is left
    f32 mLast;
    s32 mForwardX;                  // +0x20: 1 when it goes up the axis
    s32 mForwardZ;
    s32 mSideX;                     // +0x28: the side where it comes into the next column
    s32 mSideZ;
};
CHECK_SIZEOF(HeightGridRay, 0x30);

// A walk along it, over blocks or over the cells of a block.
struct HeightRayWalk {
    bool mStarted;
    f32 mStepX;                     // +0x04: how much of the ray lies between two columns, always for the way up
    f32 mStepZ;
    f32 mStepXHeight;               // +0x0C: and how far it rises there
    f32 mStepZHeight;
    f32 mNextX;                     // +0x14: where it leaves the column
    f32 mNextZ;
    f32 mAt;                        // +0x1C: where it came into the cell
    f32 mNextXHeight;               // +0x20
    f32 mNextZHeight;
    f32 mHeight;                    // +0x28
    f32 mLow;
    f32 mHigh;                      // +0x30
    s32 mColumn;
    s32 mRow;                       // +0x38
    s32 mSide;                      // +0x3C: where it came in
};
CHECK_SIZEOF(HeightRayWalk, 0x40);

// A block or a cell that a thick ray may touch.
struct HeightRayTile {
    enum { kMax = 64 };

    f32 mPart;                      // how far along the ray
    s32 mColumn;
    s32 mRow;
};
CHECK_SIZEOF(HeightRayTile, 0xC);

// The ground at a place; normal, water and waterNormal: as for the ground. False when there is no such ground.
bool HeightGround(f32* height, Vec3* normal, f32 x, f32 z);
bool HeightGroundAndWater(f32 x, f32 z, f32* height, f32* water, Vec3* normal, Vec3* waterNormal);
// How far the ground is drawn below its real height at a place, 0 or less: far from the camera it sinks. What stands on it
// is moved by the same, a guess.
f32 HeightSink(f32 x, f32 z);

bool HeightRay(const Vec3* from, const Vec3* way, u32 what, RayHit* hit, f32 length);
bool HeightSphereRay(const Vec3* from, const Vec3* way, u32 what, RayHit* hit, f32 length, f32 radius);

// The steps of a thin ray.
bool HeightClipRay(const HeightTerrain* terrain, HeightGridRay* ray, f32 above);
bool HeightRayCell(const HeightTerrain* terrain, const HeightGridRay* ray, const Vec3* way, f32 part, f32 heightOut,
                   f32 heightIn, s32 column, s32 row, s32 sideIn, s32 sideOut, RayHit* hit);
bool HeightRayBlock(const HeightTerrain* terrain, HeightGridRay* ray, HeightRayWalk* blocks, HeightRayWalk* cells, RayHit* hit);
bool HeightRayBlocks(const HeightTerrain* terrain, HeightGridRay* ray, RayHit* hit);

// The steps of a ball, from the last to the first.
s32 HeightSphereRayEdges(const Vec3* from, const Vec3* way, u32 edges, const Vec3* points, const Vec3* normal, RayHit* hit,
                         f32 length, f32 radius);
bool HeightSphereRayHalves(const Vec3* from, const Vec3* way, RayHit* hit, f32 length, f32 radius, f32 x, f32 z, f32 size,
                           f32 corner, f32 highX, f32 highZ, f32 highBoth);
bool HeightSphereRayBlock(const HeightTerrain* terrain, const HeightRayTile* block, const Vec3* from, const Vec3* way,
                          RayHit* hit, f32 size, f32 length, f32 radius);
bool HeightSphereRayBlocks(const HeightTerrain* terrain, const HeightGridRay* ray, const Vec3* from, const Vec3* way, RayHit* hit,
                           f32 size, f32 length, f32 radius);
