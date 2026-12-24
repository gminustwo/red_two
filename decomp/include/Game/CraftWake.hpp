#pragma once

#include "Engine/VertexMesh.hpp"
#include "Engine/Vec.hpp"
#include "Game/Craft.hpp"
#include "Game/MissionTables.hpp"
#include "types.h"

// What the player's craft whirls up when it flies low: water, snow or sand, in the color of the ground, and a mark on the
// ground behind it. Only in some missions.

// Where a class of craft whirls it up: a rectangle in the craft's space
struct WakeShape {
    Vec3 mCorners[4];
    f32 mHeight;                    // +0x30: it starts below this height
};
CHECK_SIZEOF(WakeShape, 0x34);

struct CraftWake {
    Color mWaterColors[8];          // from a light blue to white
    s32 mNextColor;                 // +0x20: only counts up
    f32 mHeight;                    // +0x24: of the shape
    bool mOn;                       // +0x28
    Color mColor;                   // +0x29: of the mark
    bool mVisible;                  // +0x2D: this frame
    VertexMesh* mMark;              // +0x30
};
CHECK_OFFSETOF(CraftWake, mHeight, 0x24);
CHECK_OFFSETOF(CraftWake, mColor, 0x29);
CHECK_SIZEOF(CraftWake, 0x34);

// The corner nearest to the ground: how strong the wake is there, 0 to 1, or -1 if it is too high. spot is on the ground;
// the ways go from the corner to its neighbors, 1 long, with their lengths as seen from above.
f32 CraftWakeFind(const Mtx34* place, const WakeShape* shape, Vec3* spot, Vec3* corner, Vec3* nextWay, Vec3* lastWay,
                  f32* nextLength, f32* lastLength, bool* onWater);
void CraftWakeSpray(const Placement* place, const Vec3* from, const Vec3* way, f32 length, f32 strength, bool onWater);
void fn_7FC85E00(u32 object, u32 model, const Placement* place, s32 craft, bool wingsOpen);
void fn_7FC863D8();
void CraftWakeOpen();
void CraftWakeClose();
