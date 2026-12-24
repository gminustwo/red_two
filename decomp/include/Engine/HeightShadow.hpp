#pragma once

#include "types.h"

struct HeightCorner;
struct HeightTerrain;

// The shadows on a map of heights, worked out beforehand: for each corner whether the sun reaches it at first, and the times
// of the day when that turns (HeightTerrains::mShadowTimes).
void HeightShadowsLoad();
void HeightShadowsFree();

// Fills the corner's mLight, mNumTimes and mFirstTime. Without a time of its own the two corners behind it, step apart along
// z, are looked at too.
void HeightCornerShadow(HeightCorner* corner, const HeightTerrain* terrain, s32 x, s32 z, s32 step);
