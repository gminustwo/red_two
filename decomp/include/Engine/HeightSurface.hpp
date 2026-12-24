#pragma once

#include "Engine/HeightTerrain.hpp"
#include "Engine/Vec.hpp"
#include "Game/MissionTables.hpp"
#include "types.h"

// What the ground of Engine/HeightTerrain.hpp looks like: its textures and the pictures laid over it. The same source file as
// the rest of the ground, by its variables.

// A look has the number of its textures in the lowest two bits, 1 to 3, then four bits for each of them. The textures repeat
// over the ground; with two or more a picture made for the block says how much there is of each.
void HeightTexturesStart(const HeightTerrain* terrain);
void HeightTexturesEnd();
void HeightSetLook(const HeightTerrain* terrain, const HeightItem* item, u32 look, bool near, bool far, bool next);
void HeightSetCount(s32 count, const HeightTerrain* terrain, const HeightItem* item, bool near, bool far, bool next);
s32 HeightMatrixId(s32 number);                                 // where the graphics chip keeps it
void HeightSetMatrix(s32 slot, u32 number);
void HeightSetTexture(s32 slot, s32 number);
void HeightSetBlend(s32 number, u32 look);                      // the texture with this number is cut out by its alpha
void HeightEndBlend();

// A picture on all blocks within radius of pos. For this frame, a guess.
void HeightDecalAdd(const Vec3* pos, void* texture, f32 radius);
void HeightDecalsDraw(const HeightTerrain* terrain);
void HeightWaterDecalAdd(const Vec3* pos, void* texture, f32 radius);
void HeightWaterDecalsDraw(const HeightTerrain* terrain);

f32 HeightNormalScale();                                        // 0.8 and more: from how far the ground ahead of the camera is
s32 HeightLookAt(const Vec3* pos);                              // the first texture of the ground there, -1 without a ground
void HeightColorAt(Color* color, const Vec3* pos);              // in the light, a little different each time
