#pragma once

#include "Engine/Camera.hpp"
#include "Engine/ModelPackage.hpp"
#include "Engine/Vec.hpp"
#include "Game/CameraView.hpp"
#include "Game/Stats.hpp"
#include "System/Heap.hpp"
#include "types.h"

// The large asteroids and mines of a level, which craft can hit: they drift, bounce off each other, follow the player a
// little, and break into smaller ones when they are shot. RockTree finds them for collisions. The same level objects
// describe the small harmless ones around the camera, which are Game/Asteroids.hpp's.

struct Rock {
    enum State {
        kFree,
        kThere,
        kWaiting                // for its group's flag
    };

    Vec3 mPos;
    f32 mScale;                 // +0x0C
    u8 mState;                  // +0x10
    u8 mKind;                   // +0x11
    bool mInView;               // +0x12: in the last picture; the others move only every 64th frame
    u8 mAlpha;                  // +0x13: goes up to 255 after the rock appears
};
CHECK_SIZEOF(Rock, 0x14);

struct RockMotion {
    enum { kSmallest = 2 };

    Vec3 mSpeed;
    Vec3 mAxisX;                // +0x0C: where the axes of the model point
    Vec3 mAxisY;                // +0x18
    Vec3 mAxisZ;                // +0x24
    Vec3 mSpinAxis;             // +0x30
    f32 mSpin;                  // +0x3C: degrees for one frame of 1 / 59.94 seconds
    f32 mLength;                // +0x40: mSpeed's
    u8 mHealth;                 // +0x44
    u8 mSize;                   // +0x45: 0 the whole ones; each time one breaks, the parts have one more, up to kSmallest
    u8 mTurn;                   // +0x46: 0 to 63: in which frame it has its turn for what isn't done in every one
    u8 mGroup;                  // +0x47
};
CHECK_OFFSETOF(RockMotion, mSpinAxis, 0x30);
CHECK_SIZEOF(RockMotion, 0x48);

// Where rocks are at the start: from the level objects of the kinds 0x8F and 0x90.
struct RockGroup {
    Vec3 mPos;
    Vec3 mHalf;                 // +0x0C: half the size of the box around mPos
    s32 mCount;                 // +0x18
    f32 mSpeedFrom;             // +0x1C
    f32 mSpeedTo;
    f32 mSpinFrom;              // +0x24: degrees a second
    f32 mSpinTo;
    f32 mScaleFrom;             // +0x2C
    f32 mScaleTo;
    s32 mFlag;                  // +0x34: of the mission; waiting ones appear with it
    f32 mFollowSq;              // +0x38: they turn to the player when this near, squared
    f32 mFollowTurn;            // +0x3C: radians a second
    u8 mIsBox;                  // +0x40: from a level object of the kind 0x90; nothing here reads it
    u8 mMines;                  // +0x41: in rows, all of the kind RockField::mMineKind; the others are spread by chance
};
CHECK_OFFSETOF(RockGroup, mFlag, 0x34);
CHECK_SIZEOF(RockGroup, 0x44);

// The level objects they come from. They start as LevelObject does.
struct LevelRockKind {
    enum { kKind = 0x8C };

    u8 x00_[0x4C];
    const char* mModel;         // +0x4C: the nearest one's; the others have _1 to _5 behind the name
    u32 mUsed;                  // +0x50
    u32 mHealth[3];             // +0x54
    u32 mFollowsBehind;         // +0x60
    f32 mPartSpeed;
    u32 mIsMine;                // +0x68: then the model is always "gfxminemid"
};
struct LevelMine {
    enum { kKind = 0x8D };

    u8 x00_[0x4C];
    const char* mModel;         // +0x4C
    s32 mWhich;                 // +0x50: 0 to 2; the values below are those of the last one
    f32 mRange;
    s32 mDamage;                // +0x58
};
struct LevelRockBall {
    enum { kKind = 0x8F };

    u8 x00_[0x10];
    Vec3 mPos;                  // +0x10
    f32 mHalf;                  // +0x1C
    u8 x20_[4];
    s32 mCount;                 // +0x24
    f32 mSpeedFrom;
    f32 mSpeedTo;
    f32 mSpinFrom;              // +0x30
    f32 mSpinTo;
    u32 mUsed;                  // +0x38
    f32 mFollowTurn;            // degrees
    f32 mScaleFrom;             // +0x40
    f32 mScaleTo;
    u32 mMines;                 // +0x48
    u32 mFlag;                  // a StateRef
    f32 mFollow;                // +0x50
};
struct LevelRockBox {
    enum { kKind = 0x90 };

    u8 x00_[0x10];
    Vec3 mPos;                  // +0x10
    u8 x1c_[0xC];
    Vec3 mHalf;                 // +0x28
    u8 x34_[4];
    s32 mCount;                 // +0x38
    f32 mSpeedFrom;
    f32 mSpeedTo;               // +0x40
    f32 mSpinFrom;
    f32 mSpinTo;                // +0x48
    u32 mUsed;
    f32 mFollowTurn;            // +0x50
    f32 mScaleFrom;
    f32 mScaleTo;               // +0x58
    u32 mMines;
    u32 mFlag;                  // +0x60
    f32 mFollow;
};
CHECK_OFFSETOF(LevelRockKind, mIsMine, 0x68);
CHECK_OFFSETOF(LevelRockBall, mFollow, 0x50);
CHECK_OFFSETOF(LevelRockBox, mFollow, 0x64);

// From the level objects of the kind 0x8C.
struct RockKind {
    enum { kMostModels = 6, kNumSizes = 3 };

    union {
        StaticModel* mModels[kMostModels];      // the nearest first. The last one would be the radius: nobody has as many
        struct {
            StaticModel* x00_[kMostModels - 1];
            f32 mRadius;        // +0x14: of the model, at scale 1
        } mSizes;
    };
    u8 mHealth[kNumSizes];      // +0x18: by RockMotion::mSize
    u8 mNumModels;              // +0x1B
    u8 mFlags;                  // +0x1C: 1: follows the player from behind as well
    f32 mPartSpeed;             // +0x20: how fast the parts fly away from the middle
};
CHECK_SIZEOF(RockKind, 0x24);

extern struct RockField* gRocks;            // null in levels without them

struct RockField {
    enum { kNumTurns = 64, kNumOtherModels = 3, kNoMines = 0x7F };

    Rock* mRocks;
    RockMotion* mMotions;       // +0x04
    RockGroup* mGroups;         // +0x08
    RockKind* mKinds;           // +0x0C
    StaticModel* mOtherModels[kNumOtherModels];     // +0x10
    u8 mMineKind;               // +0x1C: the kind that explodes near the player; or kNoMines
    u8 mNumKinds;               // +0x1D
    u8 mNumGroups;              // +0x1E
    s32 mCount;                 // +0x20: room, used or not
    s32 mTraced;                // +0x24: RocksTrace leaves this one out: its own way is looked at; or -1
    bool mReset;                // +0x28: all start again once the player's craft is back, a guess
    u8 mTurn;                   // +0x29: counts to 63 with the frames
    bool mTracing;              // +0x2A: RocksTrace is in the list of what rays can hit
    s16 mMineDamage;            // +0x2C
    f32 mMineRangeSq;           // +0x30

    RockField();                // 7FC9A8EC
#ifndef __MWERKS__
    static void* operator new(unsigned long size) noexcept { return MemNew(size); }    // what new is in the game
#endif

    Rock* GetRock(u32 number) { return &mRocks[number]; }
    RockKind* GetKind(u32 kind) { return &mKinds[kind]; }
    f32 GetKindRadius(u8 kind) { return mKinds[kind].mSizes.mRadius; }
    const Vec3* GetPos(u32 number) { return &GetRock(number)->mPos; }
    f32 GetRadius(u32 number) { return GetKind(GetRock(number)->mKind)->mSizes.mRadius * GetRock(number)->mScale; }
};
CHECK_OFFSETOF(RockField, mCount, 0x20);
CHECK_SIZEOF(RockField, 0x34);

void fn_7FC9A8BC();                                         // makes it
void fn_7FC9ADF4(RockField* field);                         // reads the groups
void fn_7FC9B38C();                                         // hits on rocks go to RocksHit
void fn_7FC9B3CC(RockField* field);
void fn_7FC9B44C(RockField* field);                         // puts all of them where they start
void fn_7FC9BD04(f32 dt);
void fn_7FC9BD30(RockField* field, f32 dt);

void RocksDraw(const Camera* camera);
void RockFieldDraw(RockField* field, const Camera* camera);
void RocksDelete();
RockField* RockFieldDelete(RockField* field, s16 how);      // the destructor
void RockFieldClear(RockField* field);                      // only the kinds stay
void RockFieldFree(RockField* field);                       // frees the rocks; the groups stay too
// The first rock on the way; the second one is as thick as radius. what: 8 has to be in it.
bool RocksTraceThin(const Vec3* from, const Vec3* way, f32 length, u32 what, RayHit* hit);
bool RocksTrace(const Vec3* from, const Vec3* way, f32 length, u32 what, RayHit* hit, f32 radius);
void RocksHit(const HitInfo* info);
void RockFieldHit(RockField* field, const HitInfo* info);   // health, and the parts when it breaks
void RocksRemove();                                         // these three are for scripts
void RocksReplace(f32 half, const Vec3* pos, f32 scaleFrom, f32 scaleTo, s32 count, f32 speedFrom, f32 speedTo,
                  f32 spinFrom, f32 spinTo);                // one group instead of the level's
void RocksRestore();                                        // the level's own again
void RockFieldReplace(RockField* field, const Vec3* pos, s32 count, f32 half, f32 scaleFrom, f32 scaleTo, f32 speedFrom,
                      f32 speedTo, f32 spinFrom, f32 spinTo);
void RockFieldRestore(RockField* field);
