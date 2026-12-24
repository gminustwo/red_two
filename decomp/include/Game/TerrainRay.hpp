#pragma once

#include "Engine/Vec.hpp"
#include "types.h"

// Rays against the tiles and towers of Engine/TileTerrain.hpp, called through Rays::mGroundRays and mGroundSphereRays.

struct RayHit;
struct TerrainPatch;

// A tile that a thick ray may touch.
struct RayTile {
    enum { kMaxTiles = 64 };

    f32 mPart;                      // how far along the ray
    s32 mColumn;
    s32 mRow;
};
CHECK_SIZEOF(RayTile, 0xC);

bool TerrainRay(const Vec3* from, const Vec3* way, u32 what, RayHit* hit, f32 length);
bool TerrainSphereRay(const Vec3* from, const Vec3* way, u32 what, RayHit* hit, f32 length, f32 radius);

// The steps. from and way of the first are in the patch's grid; fullFrom and fullWay are in units.
bool TerrainClipRay(const TerrainPatch* patch, Vec3* from, Vec3* way);
bool TerrainClipSphereRay(const TerrainPatch* patch, Vec3* from, Vec3* way, f32 radius);
bool RayBoxSide(const Vec3* from, const Vec3* way, const Vec3* middle, const Vec3* half, RayHit* hit, f32 length);
bool TerrainRayTile(const TerrainPatch* patch, s32 kind, s32 turn, s32 column, s32 row, const Vec3* from, const Vec3* way,
                    u32 what, RayHit* hit, f32 low, f32 high, f32 length);
bool TerrainRayPatch(const TerrainPatch* patch, const Vec3* from, const Vec3* way, const Vec3* fullFrom, const Vec3* fullWay,
                     u32 what, RayHit* hit, f32 length);
bool TerrainSphereRayTile(TerrainPatch* patch, s32 kind, s32 turn, s32 column, s32 row, const Vec3* from, const Vec3* way,
                          u32 what, RayHit* hit, f32 length, f32 radius);
bool TerrainSphereRayPatch(TerrainPatch* patch, const Vec3* from, const Vec3* way, const Vec3* fullFrom, const Vec3* fullWay,
                           u32 what, RayHit* hit, f32 length, f32 radius);
