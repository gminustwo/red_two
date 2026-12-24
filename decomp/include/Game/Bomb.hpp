#pragma once

#include "Engine/VertexMesh.hpp"
#include "Game/WObject.hpp"
#include "types.h"

// The bombs of the TIE bomber and the Y-wing (weapons/bmbTIE and weapons/bmbYWNG). In the game WPNBombImage has the looks and
// the drawing of WPNBomb, the class made from it.

enum BombType { kBombTie, kBombYWing, kNumBombTypes };

struct Bomb;
struct BombTable {
    u8 x00_[8];
    Bomb* (*Delete)(Bomb*, s16 how);        // +0x08: the destructor; how > 0 frees the memory too
};

// Begins like every WObject.
struct Bomb {
    enum { kNumGlows = 3, kTrail = 10 };

    u32 mFlags;
    u32 mFrame;
    s32 mSide;              // +0x08: the shooter's
    u32 mSlot;
    u32 mNode;
    ObjectId mId;           // +0x14
    u32 mNodes[12];
    s32 mKinds[12];
    u8 mPriority;
    u8 mNumLists;
    s16 mPaused;
    s16 x7c_;
    BombTable* mTable;      // +0x80
    Placement mPlace;       // +0x84
    u32 mModel;
    f32 mDistance;
    Vec3 mToCamera;
    bool xdc_;
    s32 mType;              // +0xE0: a BombType
    f32 mSize;              // +0xE4
    f32 mAge;               // +0xE8: seconds
    VertexMesh* mGlows[kNumGlows];      // +0xEC: the light in front of it
    Vec3 mTrail[kTrail];    // +0xF8: where it was in the last frames
    s16 mNext;              // +0x170: the oldest of them
    f32 mTimeLeft;          // +0x174
    f32 mFall;              // +0x178: how much it falls, 1 as usual
    u8 x17c_;               // handed on to the ones it splits into
    u8 mSplits;             // +0x17D: into eight more where it hits
    s32 mDamage;            // +0x180
    f32 mRadius;            // +0x184: what is that near gets some of the damage
    f32 mRadiusSq;          // +0x188
    ObjectId mOwner;        // +0x18C: who dropped it
    u8 x190_[0x60];

    Bomb* Delete(s16 how) { return mTable->Delete(this, how); }
};
CHECK_OFFSETOF(Bomb, mTable, 0x80);
CHECK_OFFSETOF(Bomb, mTrail, 0xF8);
CHECK_OFFSETOF(Bomb, mOwner, 0x18C);
CHECK_SIZEOF(Bomb, 0x1F0);

void BombImageDestroy(Bomb* bomb);
void BombDraw(Bomb* bomb, s32 pass);
Bomb* BombImageDelete(Bomb* bomb, s16 how);
void BombDestroy(Bomb* bomb);
Bomb* BombDelete(Bomb* bomb, s16 how);
// speed: along the place's z axis, on top of the owner's
bool BombInit(Bomb* bomb, const Placement* place, f32 size, s32 type, f32 speed, s32 damage, f32 radius, ObjectId owner, bool r8,
              bool splits, f32 fall);
bool BombAim(Vec3* out);            // where the player's next one would hit; false without one, or if it hits nothing
// The same for any bomb. keep: for BombGetAim as well
bool BombTrace(Vec3* out, const Placement* from, f32 speed, ObjectId owner, bool keep);
bool BombGetAim(Vec3* out);
void BombUpdate(Bomb* bomb);
Bomb* BombDrop(const Placement* place, s32 type, f32 size, f32 speed, s32 damage, f32 radius, ObjectId owner, bool r7,
               bool splits);
void BombImagesDraw(s32 pass);
void BombsLoad();
void BombsDraw(s32 pass);           // all of them
