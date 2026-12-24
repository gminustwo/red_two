#pragma once

#include "Engine/Camera.hpp"
#include "Engine/ModelPackage.hpp"
#include "System/Heap.hpp"
#include "types.h"

// The small asteroids around the camera. Space is cut into cells of 240; the 5 x 5 x 5 around the camera hold rocks, and
// when it leaves the middle one, the cells it left behind are filled anew on the other side.

struct Asteroid {
    enum { kFree, kPoint, kModel };     // kModel until it was far enough away to be drawn as a point alone

    Vec3 mPos;
    u8 mState;              // +0x0C
    u8 mKind;               // +0x0D
    bool mInView;           // +0x0E
    u8 x0f_;
};
CHECK_SIZEOF(Asteroid, 0x10);

struct AsteroidMove {
    Vec3 mSpeed;
    Vec4 mTurn;             // +0x0C
    Vec3 mAxis;             // +0x1C: what it turns around
    f32 mTurnSpeed;         // +0x28: degrees for one frame of 1 / 59.94 seconds
};
CHECK_SIZEOF(AsteroidMove, 0x2C);

struct AsteroidKind {
    u32 x00_;
    StaticModel* mModel;    // +0x04
    f32 mRadius;            // +0x08
};
CHECK_SIZEOF(AsteroidKind, 0xC);

struct AsteroidCell {
    Vec3 mCenter;
    s16 mCount;             // +0x0C: how many of its rocks are used
    bool mInView;           // +0x0E
    u8 x0f_;
};
CHECK_SIZEOF(AsteroidCell, 0x10);

// Where there are rocks: a ball or a box, from the level objects of the kinds 0x8F and 0x90.
struct AsteroidArea {
    enum { kBall, kBox };

    Vec3 mPos;
    Vec3 mSize;             // +0x0C: half of it
    s32 mCount;             // +0x18: rocks in all of it
    f32 mSpeedMin;          // +0x1C
    f32 mSpeedMax;
    f32 mTurnMin;           // +0x24: degrees in a second
    f32 mTurnMax;
    f32 x2c_;
    f32 x30_;
    u32 x34_;
    u8 mShape;              // +0x38
};
CHECK_SIZEOF(AsteroidArea, 0x3C);

struct AsteroidPlace {
    s8 x, y, z;             // of a cell, 0 to 4
};

struct Asteroids {
    enum { kWidth = 5, kNumCells = kWidth * kWidth * kWidth, kMaxPoints = 3800 };

    Asteroid* mRocks;       // mCellSize for each cell
    AsteroidMove* mMoves;   // +0x04
    AsteroidKind* mKinds;   // +0x08
    AsteroidCell* mCells;   // +0x0C
    AsteroidArea* mAreas;   // +0x10
    Vec3* mPoints;          // +0x14: the far ones are drawn as points
    u8* mPointAlphas;       // +0x18
    u8 mNumKinds;           // +0x1C
    AsteroidPlace mMiddle;  // +0x1D: the camera's cell
    s16 mMiddleCell;        // +0x20
    s32 mNumAreas;          // +0x24
    s32 mNumRocks;          // +0x28
    s32 mCellSize;          // +0x2C

    Asteroids();            // 7FC9FCE4
#ifndef __MWERKS__
    static void* operator new(unsigned long size) noexcept { return MemNew(size); }    // what new is in the game
#endif
};
CHECK_OFFSETOF(Asteroids, mMiddleCell, 0x20);
CHECK_SIZEOF(Asteroids, 0x30);

extern Asteroids* gAsteroids;       // null in levels without them

void fn_7FCA040C(Asteroids* field);                         // how many rocks there are, and the memory for them
void fn_7FCA09BC(Asteroids* field, const Vec3* center);     // fills all cells around there
void fn_7FCA0B34(Asteroids* field, s32 cell, const Vec3* center);   // fills one, which is there now

void AsteroidsUpdate(f32 dt);
void AsteroidsMove(Asteroids* field, f32 dt);
void AsteroidBounce(Asteroids* field, s32 rock, f32 dt);    // off the objects in its way
void AsteroidsDraw(Camera* camera);
void AsteroidsDrawField(Asteroids* field, Camera* camera);
s16 AsteroidCellNumber(const Asteroids* field, const AsteroidPlace* cell);
void AsteroidsFollow(Asteroids* field, const Vec3* eye);    // moves the cells along with the camera
void AsteroidsFree();
void fn_7FC9FCB4();                                         // makes the Asteroids
Asteroids* AsteroidsDestroy(Asteroids* field, s16 kind);    // the destructor; kind > 0 frees the memory too
