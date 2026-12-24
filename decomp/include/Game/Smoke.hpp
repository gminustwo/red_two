#pragma once

#include "Engine/Camera.hpp"
#include "Engine/Glide.hpp"
#include "Engine/Vec.hpp"
#include "Game/HudSprite.hpp"
#include "Game/Level.hpp"
#include "Game/MissionTables.hpp"
#include "Game/ParticleEmitter.hpp"
#include "Game/WObject.hpp"
#include "Sdk/GX.hpp"
#include "System/IndexList.hpp"
#include "types.h"

// Smoke: puffs that turn to the camera and run through the frames of one texture file, "smoke". Emitters send most of them
// out. Ten winds that keep changing blow them about, and craft that fly through the smoke of one object push it away.

struct SmokePuff {
    Vec3 mPos;
    Vec3 mSpeed;            // +0x0C
    Vec3 mPush;             // +0x18: added to the speed; it dies down when it came from craft
    f32 mSize;              // +0x24: half of it
    f32 mGrowth;            // +0x28: by the second
    f32 mAlpha;             // +0x2C: 0 to 255
    f32 mSin;               // +0x30: of the angle the picture is turned by
    f32 mCos;               // +0x34
    f32 mLife;              // +0x38: seconds until it starts to fade
    f32 mFrame;             // +0x3C: the first seven repeat until mLast is set
    bool mLast;             // +0x40: it goes on to the last frame, and is gone then
    s8 mRate;               // +0x41: of kSmokeRates, or -1 for mOwnRate
    u8 mWind;               // +0x42: which one blows it, from 1; 0 for none
    u8 mFade;               // +0x43: a quarter of what mAlpha loses in a second
    Color mColor;           // +0x44: its alpha is set as the puff is drawn
    f32 mOwnRate;           // +0x48: frames a second
    ObjectId mForces;       // +0x4C: a SmokeForces
};
CHECK_OFFSETOF(SmokePuff, mLast, 0x40);
CHECK_SIZEOF(SmokePuff, 0x50);

struct SmokeWind {
    f32 mAngle;             // around the world's y axis, radians
    f32 mAngleMiddle;       // +0x04
    f32 mAngleTime;         // +0x08: seconds until it changes
    Glide mAngleGlide;      // +0x0C
    f32 mStrength;          // +0x2C
    f32 mStrengthLeast;     // +0x30
    f32 mStrengthTime;      // +0x34
    Glide mStrengthGlide;   // +0x38
};
CHECK_SIZEOF(SmokeWind, 0x58);

enum { kNumSmokeWinds = 10 };

struct SmokeAir {
    Vec3 mWay;                      // of the winds before each is turned; 1 long
    Vec3 mFall;                     // +0x0C: a speed, for puffs in a wind
    Vec3 mWinds[kNumSmokeWinds];    // +0x18: as they are now
};

struct Smoke {
    enum { kNumFrames = 20, kNumFirstFrames = 7, kMostLimited = 4 };

    IndexList* mUsed;
    SmokePuff* mPuffs;                      // +0x004: null without smoke
    ImageHeader* mFile;                     // +0x008: all frames one after the other
    GXTexObj mFrames[kNumFrames + 1];       // +0x00C: the last one stays empty
    f32 mDelta;                             // +0x2AC: of the update
    const Camera* mCamera;                  // +0x2B0: of the drawing
    SmokeAir mAir;                          // +0x2B4
    SmokeWind mWindStates[kNumSmokeWinds];       // +0x344
    ObjectId mLimited[kMostLimited];        // +0x6B4: emitters started with SmokeParams::mLimited, the oldest first
    s32 mNumLimited;                        // +0x6C4
};
CHECK_OFFSETOF(Smoke, mDelta, 0x2AC);
CHECK_OFFSETOF(Smoke, mWindStates, 0x344);
CHECK_SIZEOF(Smoke, 0x6C8);

extern Smoke gSmoke;
extern u32 gSmokeForcesTable[];
extern u32 gFlakSmokeTable[];

// What kind of smoke an emitter sends out. The Random fields are parts of the value before them.
struct SmokeParams {
    s32 mPriority;          // the emitter's
    f32 mRate;              // +0x04: puffs a second
    f32 mRateRandom;
    f32 mRateLoss;          // +0x0C: by the second
    f32 mRateLossRandom;
    s32 mCount;             // +0x14: puffs in all, -1 without end
    f32 mLife;              // +0x18
    f32 mLifeRandom;
    f32 mSpeed;             // +0x20
    f32 mSpeedRandom;
    f32 mSize;              // +0x28: at the start
    f32 mSizeRandom;
    f32 mSize2;             // +0x30: after a second
    f32 mSize2Random;
    f32 mAngleFrom;         // +0x38: degrees away from up
    f32 mAngleTo;
    f32 mRingFrom;          // +0x40: they start between these two away from the middle
    f32 mRingTo;
    Color mColors[2];       // +0x48: each puff's is between them
    Color mExtra;           // +0x50: these three only go to the emitter
    s8 mExtra2;
    s8 mExtra3;
    f32 mRunFor;            // +0x58: seconds; what was due in them is there at once
    bool mAlongZ;           // +0x5C: of the object
    bool mIsLocal;          // +0x5D
    bool mLimited;          // +0x5E: only four at a time, then the oldest one has to go
    bool mWindy;            // +0x5F
};
CHECK_OFFSETOF(SmokeParams, mColors, 0x48);
CHECK_SIZEOF(SmokeParams, 0x60);

// The game's name for it: SMOKEforces. It stays where the smoke of an object rises and looks which craft fly through it.
struct SmokeForces : WObject {
    enum { kMostCraft = 4 };

    ObjectId mEmitter;              // +0x0E0: or kNoObject when it is gone; ten seconds later this one goes too
    ObjectId mCraft[kMostCraft];    // +0x0E4: the first is the player's
    s32 mNumCraft;                  // +0x0F4
    f32 mAlone;                     // +0x0F8: seconds without the emitter
    f32 mRangeSq;                   // +0x0FC
    f32 mTop;                       // +0x100: they count while they are below this and above the place
    bool mActive;                   // +0x104: there is one
    Vec3 mWay;                      // +0x108: where they push the smoke
    Vec3 x114_;                     // the place; nothing here reads it
    Vec3 mCenter;                   // +0x120: where the nearest one is
    f32 mStrength;                  // +0x12C
};
CHECK_OFFSETOF(SmokeForces, mNumCraft, 0xF4);
CHECK_OFFSETOF(SmokeForces, mWay, 0x108);
CHECK_SIZEOF(SmokeForces, 0x130);

// The level objects that puffs of smoke rise from, as those of flak would.
struct FlakSmokeDisc {
    enum { kKind = 0xA3 };

    u8 x00_[0x10];
    Vec3 mPos;              // +0x10
    f32 mRadius;            // +0x1C
    u8 x20_[4];
    StateRef mFlag;         // +0x24: this flag has to be set
    StateRef mCounter;      // +0x28: and this counter has to be
    s32 mLeast;             // +0x2C: at least this
    f32 mLow;               // +0x30: heights above the ground
    f32 mHigh;
    f32 mRate;              // +0x38: puffs a second; only mission 17 looks at it
};
struct FlakSmokeBox {
    enum { kKind = 0xA4 };

    u8 x00_[0x10];
    Vec3 mPos;              // +0x10
    Vec3 mAngles;           // +0x1C: degrees
    Vec3 mSize;             // +0x28
    u8 x34_[4];
    StateRef mFlag;         // +0x38: these as above
    StateRef mCounter;
    s32 mLeast;
    f32 mLow;               // +0x44
    f32 mHigh;
    f32 mRate;              // +0x4C
};
CHECK_OFFSETOF(FlakSmokeDisc, mRate, 0x38);
CHECK_OFFSETOF(FlakSmokeBox, mRate, 0x4C);

// The game's name for it: OBJflakSmokeHarvey. mPlace.x30_ is half the box' size.
struct FlakSmoke : WObject {
    f32 mNext;                      // +0xE0: seconds until the next puff
    const FlakSmokeDisc* mDisc;     // +0xE4: one of these two is null
    const FlakSmokeBox* mBox;       // +0xE8
    f32 mHeight;                    // +0xEC: from mLow to mHigh
};
CHECK_SIZEOF(FlakSmoke, 0xF0);

void SmokeForcesDestroy(WObject* object);
WObject* SmokeForcesDelete(WObject* object, s16 how);
void SmokeForcesInit(SmokeForces* forces, ObjectId emitter, WObject* owner);
void SmokeForcesUpdate(SmokeForces* forces);
bool SmokeInit(s32 most);                                   // false without the file; true if most is 0
void SmokeClose();
void SmokeWindsUpdate();
void SmokeClear();
void SmokeUpdate(f32 dt);
void SmokeDraw(const Camera* camera);
// Returns the emitter, or kNoObject. place is the emitter's, or on the object if that isn't kNoObject; bone: -1 for the
// object itself
ObjectId SmokeStart(const SmokeParams* params, const Placement* place, ObjectId object, s32 bone);
void SmokeStop(ObjectId emitter, f32 seconds);              // it thins out in that time
void SmokeForcesAdd(ObjectId emitter);                      // craft push the smoke of this one's from now on
bool SmokeMakePuff(NewParticle* particle, f32 dt);          // the emitters' maker
// Sizes from and to: at the start and after a second. way and push may be null.
void SmokeAdd(const Vec3* pos, const Vec3* way, f32 from, f32 to, f32 life);
void SmokeAddColored(const Vec3* pos, const Vec3* way, const Vec3* push, s32 fade, const Color* color, f32 from, f32 to,
                     f32 frame, f32 life, f32 rate, f32 dt);
void SmokeSetUpDraw();
void SmokeEndDraw();                                        // does nothing
void SmokePuffUpdate(SmokePuff* puff, u16 index);
void SmokePuffDraw(SmokePuff* puff);
void FlakSmokeDestroy(WObject* object);
WObject* FlakSmokeDelete(WObject* object, s16 how);
void FlakSmokeUpdate(FlakSmoke* smoke);
void FlakSmokeMakeAll();                                    // at the start of a mission
