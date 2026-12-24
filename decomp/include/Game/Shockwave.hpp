#pragma once

#include "Engine/VertexMesh.hpp"
#include "Game/WObject.hpp"
#include "types.h"

// Flat shapes that grow and fade out within a second.
enum ShockwaveKind {
    kWaveBeam,              // a guess: in the place's x and y, turning
    kWaveRing,              // a guess: flat on the ground, rising
    kNumWaveKinds
};

struct Shockwave {
    Shockwave* mNext;
    f32 mLeft;              // +0x04: seconds
    f32 mAge;               // +0x08
    Placement mPlace;       // +0x0C
    VertexMesh* mMesh;      // +0x50
};
CHECK_SIZEOF(Shockwave, 0x54);

struct Shockwaves {
    Shockwave* mWaves;
    u32 mCount;
    Shockwave* mFree;
    Shockwave* mFirst[kNumWaveKinds];       // +0x0C: the oldest
    Shockwave* mLast[kNumWaveKinds];        // +0x14
};
CHECK_SIZEOF(Shockwaves, 0x1C);

void ShockwavesOpen(u32 count);
void ShockwavesClose();
void ShockwavesClear();
void ShockwaveAdd(s32 kind, const Placement* place);
void ShockwavesUpdate(f32 dt);
void ShockwavesDraw();
Shockwave* ShockwaveTake(Shockwaves* waves);    // a free one, or else the oldest
void ShockwaveClose(Shockwave* wave);
