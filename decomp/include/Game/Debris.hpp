#pragma once

#include "Engine/Camera.hpp"
#include "Engine/ModelPackage.hpp"
#include "Game/ParticleEmitter.hpp"
#include "Game/WObject.hpp"
#include "System/IndexList.hpp"
#include "types.h"

// What flies around after an explosion: pieces that fly on until their time is up, shrapnel that falls and sparks where it
// hits, and large chunks that bounce, leave marks and splash.

struct DebrisPiece {
    Placement mPlace;               // x3c_: how far it turns each frame, in degrees
    f32 mLeft;                      // +0x44: seconds
    Vec3 mAxis;                     // +0x48: it turns around this
    Vec3 mAcceleration;             // +0x54
    s8 mModel;                      // +0x60
};
CHECK_SIZEOF(DebrisPiece, 0x64);

struct Shrapnel {
    Placement mPlace;               // as above
    f32 mLeft;                      // +0x44
    Vec3 mAxis;                     // +0x48
    s8 mModel;                      // +0x54
};
CHECK_SIZEOF(Shrapnel, 0x58);

struct DebrisChunk {
    ModelHandle mModel;
    Placement mPlace;               // +0x04: here x3c_ is in degrees a second
    f32 mLeft;                      // +0x48
    Vec3 mAxis;                     // +0x4C
    s8 mKind;                       // +0x58: 0 or 1
    bool mInWater;                  // +0x59
};
CHECK_SIZEOF(DebrisChunk, 0x5C);

struct Debris {
    enum { kNumModels = 7, kSparkModel = 2, kChunkModel = 3 };

    ModelFiles mFiles[kNumModels];
    StaticModel* mModels[kNumModels];       // +0x70
    DebrisPiece* mPieces;                   // +0x8C: these are null for none
    Shrapnel* mShrapnel;                    // +0x90
    DebrisChunk* mChunks;                   // +0x94
    IndexList* mPiecesUsed;                 // +0x98
    IndexList* mShrapnelUsed;               // +0x9C
    IndexList* mChunksUsed;                 // +0xA0
    char mChunkPackage[8];                  // +0xA4: "_jdb2" or "_jdb3"
};
CHECK_OFFSETOF(Debris, mPieces, 0x8C);
CHECK_SIZEOF(Debris, 0xAC);

extern Debris gDebris;

void DebrisOpen(s32 maxPieces, s32 maxShrapnel, s32 maxChunks);
void DebrisClose();
void ShrapnelUpdate(Shrapnel* piece, u16 index, f32 dt);
void ChunkUpdate(DebrisChunk* chunk, u16 index, f32 dt);
bool DebrisMake(NewParticle* particle, f32 dt);
bool ShrapnelMake(NewParticle* particle, f32 dt);
void DebrisClear();
void DebrisUpdate(f32 dt);
void DebrisDrawShadows(const Camera* camera);
void DebrisDraw(const Camera* camera);
// Both return the emitter, or -1. spread: degrees away from the place's y axis.
ObjectId DebrisThrow(const Placement* place, s32 count, f32 rate, f32 minScale, f32 maxScale, f32 spread, f32 speed,
                     f32 speedRandom, f32 seconds, f32 secondsRandom);
ObjectId ShrapnelThrow(const Placement* place, s32 count, f32 from, f32 to, f32 length, f32 rate, f32 minScale, f32 maxScale,
                       f32 spread, f32 speed, f32 speedRandom, f32 seconds, f32 secondsRandom);
void ChunkAdd(const Vec3* pos, const Vec3* velocity, f32 scale, s32 kind, f32 seconds);
void DebrisAdd(const Vec3* pos, const Vec3* velocity, const Vec3* acceleration, s32 model, f32 scale, f32 seconds);
