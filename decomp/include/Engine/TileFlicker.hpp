#pragma once

#include "Engine/TileTerrain.hpp"
#include "types.h"

// Parts of the Death Star's surface whose lights flicker and go out, when the flag of a level object of the kind 0xA5 gets
// set. It is not known which missions have such objects.

struct TileFlicker {
    enum { kMost = 8 };

    TerrainPatch* mPatch;           // null if free
    Vec3 mPos;
    f32 mRadius;                    // +0x10
    f32 mTime;                      // since the flag was set
    bool mLit;                      // +0x18
};
CHECK_SIZEOF(TileFlicker, 0x1C);

extern TileFlicker gTileFlickers[TileFlicker::kMost];

void TileFlickersClear();
void TileFlickersUpdate(TerrainPatch* patch);               // each frame, by TerrainDraw
void TilesLight(TerrainPatch* patch, const Vec3* pos, f32 radius, bool on);     // the lights of the tiles around a place
