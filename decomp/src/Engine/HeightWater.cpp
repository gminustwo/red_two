#include "Engine/HeightWater.hpp"

#include "Engine/HeightTerrain.hpp"
#include "Engine/Math.hpp"
#include "Engine/WaterLook.hpp"
#include "Game/Game.hpp"
#include "System/Heap.hpp"
#include "System/Random.hpp"

f32 lbl_80095FC8;
f32 gWaterTime;                                          // of the waves: 0 to 1

enum { kWaveSteps = 256, kPlaceSize = 0x200, kWavesSize = 0x800 };

void HeightWavesFill(s16* waves, f32 height, f32 waveHeight) {
    for (s32 i = 0; i < kWaveSteps; i++) {
        const f32 sine = fn_80053A18(6.2831853f * f32(i) / 256.0f);
        f32 value = 64.0f * waveHeight * sine;
        value += 128.0f * height;
        value += value >= 0.0f ? 0.5f : -0.5f;
        waves[i] = s16(value);
        waves[i + kWaveSteps] = s16(value);
        value = 64.0f * (128.0f * waveHeight) * sine;
        value += value >= 0.0f ? 0.5f : -0.5f;
        waves[i + 2 * kWaveSteps] = s16(value);
        waves[i + 3 * kWaveSteps] = s16(value);
    }
}

void HeightWavesShuffle(u16* places, u32 seed) {
    s32 x, z;
    for (z = 0; z < 16; z++) {
        for (x = 0; x < 16; x++) {
            u32 left = x ^ seed;
            u32 right = z ^ seed;
            PseudoDes(&left, &right);
            places[x + z * 16] = (left & 0xFF) << 1;
        }
    }
}

void fn_7FCC6C58(s32* time) {
    if (gHeightTerrains.mTerrains->mHasWater) *time = s32(256.0f * gWaterTime);
}

void fn_7FCC6C98() {
    const HeightTerrain* terrain = gHeightTerrains.mTerrains;
    if (!terrain || !terrain->mHasWater) return;
    gWaterTime += gGame.mDelta * terrain->mWater->mWaveSpeed;
    if (gWaterTime >= 1.0f) gWaterTime -= 1.0f;
}

static inline void WavesMake(const HeightWater* water) {
    gHeightTerrains.mWaves = static_cast<s16*>(HeapAlloc(kWavesSize + 3 * kPlaceSize, 0));
    gHeightTerrains.mWavePlaces = reinterpret_cast<u16*>(u32(gHeightTerrains.mWaves) + kWavesSize + kPlaceSize - 1 & ~(kPlaceSize - 1));
    gHeightTerrains.mWaveBlocks = gHeightTerrains.mWavePlaces + kWaveSteps;
    HeightWavesFill(const_cast<s16*>(gHeightTerrains.mWaves), water->mHeight, water->mWaveHeight);
    HeightWavesShuffle(const_cast<u16*>(gHeightTerrains.mWavePlaces), 0x4877A);
    HeightWavesShuffle(const_cast<u16*>(gHeightTerrains.mWaveBlocks), 0xAD025);
}

void HeightWaterLoad() {
    HeightTerrain* terrain = gHeightTerrains.mTerrains;
    lbl_80095FC8 = -1e37f;
    if (terrain->mHasWater) {
        gWaterTime = 0.0f;
        terrain->mWater->mWaveSpeed = 0.0f;
        terrain->mWater->mWaveHeight = 0.0f;
        lbl_80095FC8 = terrain->mPos.y + terrain->mWater->mHeight * terrain->mCell.y;
        gHeightTerrains.mWaterOn = true;
        WaterLookLoad(&terrain->mWater->mWaveHeight, &terrain->mWater->mWaveSpeed);
        WavesMake(terrain->mWater);
    }
}

void HeightWaterFree() {
    if (gHeightTerrains.mTerrains->mHasWater) {
        HeapFree(const_cast<s16*>(gHeightTerrains.mWaves));
        WaterLookFree();
    }
}
