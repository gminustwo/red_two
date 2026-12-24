#pragma once

#include "Engine/Camera.hpp"
#include "Engine/Vec.hpp"
#include "Game/HudSprite.hpp"
#include "Game/ParticleEmitter.hpp"
#include "Game/WObject.hpp"
#include "Sdk/GX.hpp"
#include "System/IndexList.hpp"
#include "types.h"

// Fireballs: pictures that turn to the camera and run through the frames of one texture file, "explo".

struct Explosion {
    Vec3 mPos;
    f32 mHalfSize;          // +0x0C
    f32 mRate;              // +0x10: 1 for 2 seconds in all
    f32 mFrame;             // +0x14: below 0 it hasn't started yet; that counts in seconds
    f32 mCos;               // +0x18: of the angle the picture is turned by
    f32 mSin;               // +0x1C
    s16 mShown;             // +0x20: mFrame, rounded
    bool mLight;            // +0x22: it lights up what is near
    ObjectId mObject;       // +0x24: it moves with this one
    Vec3 mOnObject;         // +0x28: mPos in the object's space

    bool HasLight() const { return mLight; }
};
CHECK_OFFSETOF(Explosion, mShown, 0x20);
CHECK_SIZEOF(Explosion, 0x34);

struct Explosions {
    enum { kNumFrames = 39 };

    ImageHeader* mFile;             // all frames one after the other
    GXTexObj mFrames[kNumFrames];   // +0x004
    IndexList* mUsed;               // +0x4E4
    Explosion* mExplosions;         // +0x4E8
    const Camera* mCamera;          // +0x4EC: of the drawing
    f32 mDelta;                     // +0x4F0: of the update
};
CHECK_OFFSETOF(Explosions, mUsed, 0x4E4);
CHECK_SIZEOF(Explosions, 0x4F4);

extern Explosions gExplosions;

void ExplosionsSetUpDraw(const Mtx34* world);
void ExplosionDraw(const Explosion* explosion);
void ExplosionsDraw(const Camera* camera);
void ExplosionUpdate(Explosion* explosion, u16 index);
void ExplosionsUpdate(f32 dt);
void ExplosionsInit(s32 most);
void ExplosionsClose();
void ExplosionsClear();
// object may be kNoObject. rate: 1 for 2 seconds. Those without "Quiet" make a sound unless `quiet` is set.
void ExplosionAddQuiet(ObjectId object, const Vec3* pos, bool light, f32 size, f32 rate, f32 delay);
void ExplosionAddOn(ObjectId object, const Vec3* pos, bool light, bool quiet, f32 size);
void fn_7FC7C718(ObjectId object, const Vec3* pos, bool light, bool quiet, f32 size, f32 sizeRandom, f32 rate);
void ExplosionAddPlain(const Vec3* pos, bool light, bool, f32 size);       // never makes a sound
void ExplosionAdd(const Vec3* pos, bool light, bool quiet, f32 size, f32 sizeRandom, f32 rate);
// Between least and most of them, from near to far away from pos
void fn_7FC7C910(ObjectId object, const Vec3* pos, s32 least, s32 most, bool light, bool quiet, f32 near, f32 far, f32 size,
                 f32 sizeRandom, f32 rate);
// The same for a box around a place: near and far are parts of its half sizes
void ExplosionAddBox(ObjectId object, const Placement* place, const Vec3* box, s32 least, s32 most, bool light, bool quiet,
                     f32 near, f32 far, f32 size, f32 sizeRandom, f32 rate);

// Fire: the same pictures, sent out by emitters, straight on at one speed.
struct FirePuff {
    Vec3 mPos;
    Vec3 mSpeed;            // +0x0C
    f32 mSin;               // +0x18: the other way round than in Explosion
    f32 mCos;               // +0x1C
    f32 mSize;              // +0x20
    f32 mFrame;             // +0x24
    f32 mRate;              // +0x28: frames a second
};
CHECK_SIZEOF(FirePuff, 0x2C);

struct Fires {
    FirePuff* mPuffs;
    IndexList* mUsed;
};
CHECK_SIZEOF(Fires, 0x8);

extern Fires gFires;

struct FireParams {
    f32 mSpeed;
    f32 mSize;
    f32 mRingTo;            // +0x08: the puffs start between these two away from the middle
    f32 mRingFrom;          // +0x0C
    f32 mSpread;            // +0x10: degrees
    f32 mLife;              // +0x14: seconds
    f32 mRate;              // +0x18: 1 for 40 to 52 puffs a second
};
CHECK_SIZEOF(FireParams, 0x1C);

static inline void FireParamsReset(FireParams* params) {
    params->mSpeed = 5.0f;
    params->mRingTo = 1.0f;
    params->mRingFrom = 0.0f;
    params->mLife = 2.0f;
    params->mSize = 4.0f;
    params->mSpread = 15.0f;
    params->mRate = 1.0f;
}

bool FireInit(s32 most);
void FireClose();
void FireClear();
void FireSetUpDraw(const Camera* camera);
void FirePuffDraw(const FirePuff* puff, const Camera* camera);
void FireDraw(const Camera* camera);
void FireUpdate(f32 dt);
bool FireMakePuff(NewParticle* particle, f32 dt);           // the emitters' maker
// Returns the emitter. place may be null; bone: -1 for the object itself
ObjectId FireStart(const FireParams* params, const Placement* place, ObjectId object, s32 bone, bool alongZ);
void FireStop(ObjectId fire, f32 seconds);                  // it burns down in that time
void FireAddPuff(const NewParticle* particle, f32 dt);
