#pragma once

#include "types.h"

// The waves of the water on a map of heights: a sine of 256 steps that repeats, first as heights in 128ths of a step of height,
// then the same as slopes. Two tables of random places in it make the waves run in no order; see HeightTerrains::mWaves.

extern f32 lbl_80095FC8;                    // the water's height in the world, far below everything without water

void HeightWavesFill(s16* waves, f32 height, f32 waveHeight);
void HeightWavesShuffle(u16* places, u32 seed);         // 16 x 16 numbers from 0 to 255, times two
void fn_7FCC6C98();                         // once a frame: the time goes on
void HeightWaterLoad();
void HeightWaterFree();
