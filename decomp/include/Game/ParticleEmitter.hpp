#pragma once

#include "Engine/Vec.hpp"
#include "Game/WObject.hpp"
#include "types.h"

// An object that sends out particles (the game's name for it: PARTICLEemitter). It works out where each one starts, how fast
// and how large it is, and hands that to a function of whoever made the emitter. "Up" is its y axis, the way they fly.

struct ParticleEmitter;

struct NewParticle {
    Vec3 mPos;
    Vec3 mDir;              // +0x0C: times mSpeed, unless kEmitDirOnly is set
    f32 mSpeed;             // +0x18
    f32 mLife;              // +0x1C: seconds
    f32 mSize;              // +0x20: these two mean what the maker takes them for
    f32 mSize2;             // +0x24
    Vec3 mOffset;           // +0x28: from the emitter
    f32 mDistance;          // +0x34: the offset's length
    ParticleEmitter* mEmitter;      // +0x38
    u32 mData[2];           // +0x3C: the emitter's
    const Vec4* mExtra;     // +0x44: the emitter's, or null
};
CHECK_SIZEOF(NewParticle, 0x48);

// Whether it made one; the emitter then waits for it. dt: how long ago it started.
typedef bool (*ParticleMaker)(NewParticle* particle, f32 dt);

enum {
    kEmitNoDir = 0x1,               // leaves out mDir and mSpeed
    kEmitDirOnly = 0x2,             // leaves out mSpeed
    kEmitNoSize = 0x4,
    kEmitNoLife = 0x8,
    kEmitOnce = 0x10,               // done when the rate has come down to 0
    kEmitExtra = 0x1000000,
    kEmitFollowsModel = 0x2000000,
    kEmitFollowsObject = 0x4000000,
    kEmitFollowsBone = 0x10000000,  // with kEmitFollowsObject; nothing here sets it
    kEmitStays = 0x20000000,        // after the last particle
    kEmitOutlives = 0x40000000,     // stays where it is when the object it follows is gone
    kEmitEnding = 0x80000000        // it goes when the last particle is gone
};

enum EmitterShape {
    kEmitPoint,
    kEmitBox,
    kEmitRing,
    kEmitSphere,
    kEmitTube,
    kEmitNowhere                    // the start is not worked out
};

struct ParticleEmitter : WObject {
    f32 mDelta;             // +0x0E0: gObjectDelta of the last update
    ParticleMaker mMaker;   // +0x0E4
    u32 mEmitFlags;         // +0x0E8
    s32 mLeft;              // +0x0EC: particles to send out, -1 without end
    s32 mAlive;             // +0x0F0: the makers' other functions count it down
    u32 mData[2];           // +0x0F4
    ObjectId mFollowed;     // +0x0FC
    u32 mFollowedModel;     // +0x100
    s32 mBone;              // +0x104: -1 for the object itself
    Vec3 mLocalPos;         // +0x108: these three in the followed object's space
    Vec3 mLocalY;           // +0x114
    Vec3 mLocalZ;           // +0x120
    s8 mKeepAxes;           // +0x12C: it follows only the place of the bone
    f32 mAhead;             // +0x130: particles start this far up
    f32 mWidth;             // +0x134: of the box, or what the radius may have more than mRadius
    f32 mDepth;             // +0x138: of the box, or the tube's length
    f32 mRadius;            // +0x13C
    u8 mShape;              // +0x140: an EmitterShape
    f32 mRate;              // +0x144: particles a second
    f32 mRateLoss;          // +0x148: by the second
    f32 mRateRandom;        // +0x14C: at most this much more
    f32 mRateRandomLoss;    // +0x150
    f32 mDue;               // +0x154: particles to send out by now
    s32 mMost;              // +0x158: alive at a time, -1 for any number
    f32 mAngleXTo;          // +0x15C: degrees away from up
    f32 mAngleXFrom;        // +0x160
    f32 mAngleZTo;          // +0x164
    f32 mAngleZFrom;        // +0x168
    f32 mSpeed;             // +0x16C
    f32 mSpeedRandom;       // +0x170
    bool mOutwards;         // +0x174: they lean away from the middle
    bool mBothWays;         // +0x175: the angles count for both sides
    f32 mLife;              // +0x178
    f32 mLifeRandom;        // +0x17C
    f32 mSize;              // +0x180
    f32 mSizeRandom;        // +0x184
    f32 mSize2;             // +0x188
    f32 mSize2Random;       // +0x18C
    f32 x190_;              // these four are only cleared here
    f32 x194_;
    f32 x198_;
    bool x19c_;
    u8 x19d_[7];
    Vec4 mExtra;            // +0x1A4: a color?
};
CHECK_OFFSETOF(ParticleEmitter, mLeft, 0xEC);
CHECK_OFFSETOF(ParticleEmitter, mBone, 0x104);
CHECK_OFFSETOF(ParticleEmitter, mAhead, 0x130);
CHECK_OFFSETOF(ParticleEmitter, mDue, 0x154);
CHECK_OFFSETOF(ParticleEmitter, mLife, 0x178);
CHECK_SIZEOF(ParticleEmitter, 0x1B4);

ParticleEmitter* EmitterNew();
void EmitterDestroy(WObject* object);                   // now, or once its particles are gone
WObject* EmitterDelete(WObject* object, s16 how);
bool EmitterInit(ParticleEmitter* emitter);
void EmitterReset(ParticleEmitter* emitter);
void EmitterFollow(ParticleEmitter* emitter);
void EmitterFollowModel(ParticleEmitter* emitter);
void EmitterUpdate(ParticleEmitter* emitter);
void EmitterSetMaker(ParticleEmitter* emitter, ParticleMaker maker);
void EmitterSetFlags(ParticleEmitter* emitter, u16 set, u16 clear);
bool EmitterAttach(ParticleEmitter* emitter, ObjectId object, const Placement* place, bool isLocal, bool unused = false);
// place, or axes along the object's own (alongZ: its z is up); offset may be null. isLocal: both are in the object's space.
bool EmitterAttachModel(ParticleEmitter* emitter, ObjectId object, s32 bone, bool alongZ, const Placement* place,
                        const Vec3* offset, bool isLocal, s32 keepAxes);
void EmitterDetach(ParticleEmitter* emitter);
void EmitterSetPos(ParticleEmitter* emitter, const Vec3* pos);
void EmitterSetAxes(ParticleEmitter* emitter, const Placement* place, f32 ahead);
void EmitterSetPoint(ParticleEmitter* emitter);
void EmitterSetBox(ParticleEmitter* emitter, f32 width, f32 depth);
void EmitterSetRing(ParticleEmitter* emitter, f32 to, f32 from);
void EmitterSetTube(ParticleEmitter* emitter, f32 to, f32 from, f32 length);
f32 EmitterStart(const ParticleEmitter* emitter, Vec3* pos, Vec3* offset);      // -> how far from the emitter
void EmitterAim(const ParticleEmitter* emitter, Vec3* dir, const Vec3* offset, f32 distance);
void EmitterSetRate(ParticleEmitter* emitter, s32 count, s32 most, f32 rate, f32 random, f32 loss, f32 randomLoss);
void EmitterSetRateLoss(ParticleEmitter* emitter, f32 loss, f32 randomLoss);
void EmitterSetAngles(ParticleEmitter* emitter, f32 xFrom, f32 xTo, f32 zFrom, f32 zTo);
void EmitterSetBothWays(ParticleEmitter* emitter, bool both);
void EmitterSetOutwards(ParticleEmitter* emitter, f32 from, f32 to);
void EmitterSetSpeed(ParticleEmitter* emitter, f32 speed, f32 random);
void EmitterSetSizes(ParticleEmitter* emitter, f32 size, f32 random, f32 size2, f32 random2);
void EmitterSetLife(ParticleEmitter* emitter, f32 life, f32 random);
void EmitterSetExtra(ParticleEmitter* emitter, const Vec4* extra);      // null for none
bool EmitterEmit(ParticleEmitter* emitter, const Vec3* offset, f32 dt);
void EmitterRun(ParticleEmitter* emitter, f32 seconds, f32 step);       // sends out what is due after that time, at once
