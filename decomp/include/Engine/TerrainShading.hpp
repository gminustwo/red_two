#pragma once

#include "types.h"

// How the ground of Engine/HeightTerrain.hpp is colored: its textures by the lights, two more textures laid over it, with
// bumps or without, and the shadows of clouds that move with the wind, a guess. near and far tell which of the two is there,
// clouds whether there are any.
struct Mtx34;
void TerrainCloudMatrix(Mtx34* m);
void fn_7FD2F930();
void fn_7FD2F96C();                                             // before the ground is drawn
void fn_7FD2FC18(u8 near, u8 far, u8 next, u8 clouds);          // for one texture,
void fn_7FD2FD60(u8 near, u8 far, u8 next, u8 clouds);          // two
void fn_7FD2FF30(u8 near, u8 far, u8 next, u8 clouds);          // and three
