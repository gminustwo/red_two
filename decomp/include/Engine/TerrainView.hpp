#pragma once

#include "Engine/Vec.hpp"

// The volume the camera sees, moved into the terrain's grid.
struct ViewVolume {
    enum { kNumPoints = 5 };

    Vec3 mPoints[kNumPoints];   // the camera, then the corners of its far plane
};

// The outline is one array: a chain of points from the lowest z to the highest, then the way back down on the other
// side. Both chains hold the topmost point, the last entry is the first point again.
struct TerrainOutline {
    s32 mUpFirst;           // +0x0
    s32 mDownLast;          // +0x4
    s32 mUpLast;            // +0x8
    s32 mDownFirst;         // +0xC
};
CHECK_SIZEOF(TerrainOutline, 0x10);

struct TerrainSpan {
    s16 mFirst;                 // columns; more than mLast if there are none
    s16 mLast;

    void Set(s16 first, s16 last) {
        mFirst = first;
        mLast = last;
    }
};

void TerrainHull(const ViewVolume* view, Vec3* hull, TerrainOutline* outline);
void TerrainPlanes(const ViewVolume* view, s32 column, s32 row, s32* numDown, s32* numUp, f32* heights, f32* slopesX,
                   f32* slopesZ);
s32 TerrainRows(f32 cellSize);
