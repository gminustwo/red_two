#pragma once

#include "Engine/Camera.hpp"
#include "Game/HudSprite.hpp"
#include "Game/ParticleEmitter.hpp"
#include "Game/WObject.hpp"
#include "Sdk/GX.hpp"
#include "System/IndexList.hpp"
#include "types.h"

// Two sorts of small round blobs, drawn as points with the texture "part/blbPart": the sparks behind a torpedo as it is
// fired, and the puffs from the engines of a craft that speeds up.

struct BlobSpark {
    Vec3 mPos;
    Vec3 mVelocity;                 // +0x0C
    Vec3 x18_;                      // where it is slowed down to, a guess: only worked out, never used
    f32 mLeft;                      // +0x24: seconds
    f32 mRate;                      // +0x28: 1 / seconds in all
    u8 mKind;                       // +0x2C: its colors
};
CHECK_OFFSETOF(BlobSpark, mKind, 0x2C);
CHECK_SIZEOF(BlobSpark, 0x30);

struct BlobPuff {
    Vec3 mPos;
    Vec3 mVelocity;                 // +0x0C
    f32 mAge;                       // +0x18
    f32 mLife;                      // +0x1C
    u8 mKind;                       // +0x20: its colors
    u8 mSize;                       // +0x21: on the screen, in sixths of a pixel
};
CHECK_SIZEOF(BlobPuff, 0x24);

struct BlobSparks {
    BlobSpark* mSparks;
    IndexList* mUsed;
    ImageHeader* mImage;            // of the texture
};

struct BlobPuffs {
    IndexList* mUsed;
    BlobPuff* mPuffs;
};

void BlobSparksDrawBegin(const Camera* camera, GXTexObj* texture);
void BlobSparkDraw(const BlobSpark* spark, const Camera* camera);
bool BlobSparkMake(NewParticle* particle, f32 dt);
void BlobMove(Vec3* out, const Vec3* pos, const Vec3* velocity, f32 dt);
bool BlobSparksOpen();
void BlobSparksClose();
void BlobSparksDraw(const Camera* camera);
void BlobSparksUpdate(f32 dt);
void BlobSparksClear();
// Sparks behind the place, along with the owner; returns the emitter.
ObjectId BlobSparksEmit(const Placement* place, ObjectId owner, u8 kind, f32 seconds, f32 amount, f32 spread);

bool BlobPuffsOpen();
void BlobPuffsClose();
void BlobPuffsDrawBegin(const Camera* camera);
void BlobPuffsDraw(const Camera* camera);
void BlobPuffsUpdate(f32 dt);
void BlobPuffsClear();
bool BlobPuffMake(NewParticle* particle, f32 dt);
// `amount` puffs in all from the bones of the craft's model. Always returns -1.
s32 BlobPuffsEmit(u32 kind, u32 numBones, const u32* bones, ObjectId object, u32 model, const Camera* camera, u16 amount,
                  f32 f1, f32 depth, f32 width);
s32 CraftPuffs(Craft* craft, const Camera* camera, u32 numBones, const u32* bones, bool kind, u16 amount, f32 f1, f32 width,
               f32 depth, f32 f4);
