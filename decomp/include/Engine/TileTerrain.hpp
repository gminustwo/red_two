#pragma once

#include "Engine/Camera.hpp"
#include "Engine/TerrainView.hpp"
#include "Engine/TileQueue.hpp"
#include "Game/MissionTables.hpp"
#include "types.h"

// The Death Star's surface: a grid of square tiles with towers on them ("tmap" in the level's files). The part near the
// camera is walked row by row, in strips that go to and fro; every tile goes to the queue of Engine/TileQueue.hpp.

struct StaticModel;

// A map of tiles. In it a tile is one unit wide.
struct TerrainPatch {
    enum { kNoTile = 0x1F, kKindMask = 0x1F, kDark = 0x20, kTurnShift = 6 };

    Vec3 mPos;
    Vec3 mAcross;               // +0x0C: these two are directions, the names guesses
    Vec3 mAlong;                // +0x18
    Vec3 mCell;                 // +0x24: how large a tile is; y is 1
    s32 mColumns;               // +0x30
    s32 mRows;
    u8* mTiles;                 // +0x38: a kind, kDark, and quarter turns
    Mtx34 mToGrid;              // +0x3C: from the world
    Mtx34 mTurns[4];            // +0x6C: a tile's place for each quarter turn, without the position
    f32 mLow;                   // +0x12C: nothing on it reaches lower than this,
    f32 mHeight;                // +0x130: or higher than this
    Vec3 mMiddle;               // +0x134: of everything on it, in the grid
    Vec3 mHalf;                 // +0x140
    u8 x14c_[8];
};
CHECK_OFFSETOF(TerrainPatch, mTurns, 0x6C);
CHECK_OFFSETOF(TerrainPatch, mHeight, 0x130);
CHECK_SIZEOF(TerrainPatch, 0x154);

// Room for the list of a model's materials.
union TerrainMaterials {
    TileMaterials mList;
    u8 mRoom[0xC];
};

// The towers of one kind of tile.
struct TerrainTowerList {
    s32 mCount;
    s32 mTowers[8];
};
CHECK_SIZEOF(TerrainTowerList, 0x24);

struct TerrainTile {
    f32 mBottom;                // of its model
    f32 mTop;
    f32 mLow;                   // with its towers
    f32 mHigh;                  // +0x0C
    f32 mVolume;                // +0x10: goes to RayHit::x44_
    TileSphere mSphere;         // +0x14
    bool mFlat;                 // +0x24: far away it is a square of the ground's picture, not a model
    s32 mFirst;                 // +0x28: this frame's squares, a list of numbers; -1 for none
    s32 mLast;
    s32 mNumModels;             // +0x30
    s32 mFirstSpot;             // +0x34: where its towers stand
    StaticModel* mModels[2];    // +0x38: near and far
    TerrainMaterials mMaterials[2];     // +0x40
    void* mFiles[2][4];         // +0x58: see TerrainLoadModel
};
CHECK_OFFSETOF(TerrainTile, mFlat, 0x24);
CHECK_OFFSETOF(TerrainTile, mMaterials, 0x40);
CHECK_SIZEOF(TerrainTile, 0x78);

struct TerrainTower {
    enum { kNumModels = 4 };

    u8 mUsed;                   // on some tile
    u8 mFade;                   // +0x01: which of gTowerFades, 1 for the farther ones
    s16 mNumModels;             // +0x02: the best one first
    f32 mBottom;
    f32 mTop;                   // +0x08
    Vec3 mMiddle;               // +0x0C
    Vec3 mSize;                 // +0x18: half of it
    f32 mVolume;                // +0x24: goes to RayHit::x44_
    StaticModel* mModels[kNumModels];           // +0x28
    TerrainMaterials mMaterials[kNumModels];    // +0x38
    void* mFiles[kNumModels][4];                // +0x68
};
CHECK_OFFSETOF(TerrainTower, mModels, 0x28);
CHECK_SIZEOF(TerrainTower, 0xA8);

// Where a tower stands on its tile.
struct TerrainSpot {
    Vec3 mPos;
    s32 mTurn;                  // +0x0C: quarter turns
};
CHECK_SIZEOF(TerrainSpot, 0x10);

// Tiles that a projected texture falls on: shadows, a guess.
struct TerrainDecal {
    s32 mFirstColumn;
    s32 mFirstRow;
    s32 mLastColumn;
    s32 mLastRow;
    void* mTexture;             // +0x10: the renderer's
};
CHECK_SIZEOF(TerrainDecal, 0x14);

struct TileTerrain {
    enum { kMaxDecals = 64 };

    bool x00_;                  // the tiles are memory of their own
    bool mOverHeights;          // +0x01: there is a heightmap below as well
    u8 x02_[2];
    s16 mMaxSquares;            // +0x04
    f32 mFadeStart;             // +0x08: how far away the squares begin to take over
    f32 mFadeEnd;               // +0x0C: and have done so
    f32 mShine;                 // +0x10: these three light the squares
    f32 mShineFall;
    f32 mShineLeast;            // +0x18
    TerrainTowerList* mTowerLists;      // +0x1C: by kind of tile
    s32 mNumPatches;            // +0x20
    TerrainPatch* mPatches;
    s32 mNumKinds;              // +0x28
    TerrainTile* mKinds;
    s32 mNumTowers;             // +0x30
    TerrainTower* mTowers;
    TerrainSpot* mSpots;        // +0x38
    s32 mNumDecals;
    TerrainDecal* mDecals;      // +0x40
    s32 mLitWords;              // +0x44: in a row
    u32* mLit;                  // +0x48: a bit for each tile: lights reach it
    bool x4c_;
    bool x4d_;
};
CHECK_OFFSETOF(TileTerrain, mTowerLists, 0x1C);
CHECK_OFFSETOF(TileTerrain, mLit, 0x48);
CHECK_SIZEOF(TileTerrain, 0x50);

// The patch that is drawn, as the camera sees it, and the walk over its tiles.
struct TerrainWalk {
    enum { kNumPlanes = 5 };

    ViewVolume mVolume;         // in the patch's grid
    Vec3 mHull[9];              // +0x03C: seen from above
    s32 mColumn;                // +0x0A8: the camera's
    s32 mRow;
    TerrainOutline mOutline;    // +0x0B0
    s32 mCameraSpan;            // +0x0C0: mRow, but one of the spans
    s32 mFirstSpan;             // +0x0C4: 0
    s32 mLastSpan;
    s32 mMaxSpans;              // +0x0CC: how many there is room for
    TerrainSpan* mSpans;        // +0x0D0: the tiles in sight, row by row
    s32 mSpan;                  // +0x0D4: the current one
    s32 mEndSpan;
    s32 mRowStep;               // +0x0DC: first -1, from the camera's row back, then 1
    s32 mColumnStep;            // +0x0E0: 1 or -1
    s32 mEndColumn;
    Vec3 mWay;                  // +0x0E8: from one tile to the next, for the camera
    Vec3 mEye;                  // +0x0F4: where the camera is
    Mtx34 mTurns[4];            // +0x100: the patch's, for the camera
    Mtx34 mPlace;               // +0x1C0: from the grid to the camera
    s32 mNumDown;               // +0x1F0: see TerrainPlanes
    s32 mNumUp;
    f32 mHeights[kNumPlanes];   // +0x1F8: the planes over the camera's tile
    f32 mNow[kNumPlanes];       // +0x20C: over the current one
    f32 mSlopesX[kNumPlanes];   // +0x220: these change their signs with mColumnStep
    f32 mSlopesZ[kNumPlanes];   // +0x234
    f32 mFog;                   // +0x248: for MissionFogOn; 0 or less hides the terrain
};
CHECK_OFFSETOF(TerrainWalk, mColumn, 0xA8);
CHECK_OFFSETOF(TerrainWalk, mTurns, 0x100);
CHECK_OFFSETOF(TerrainWalk, mPlace, 0x1C0);
CHECK_OFFSETOF(TerrainWalk, mNumDown, 0x1F0);
CHECK_SIZEOF(TerrainWalk, 0x24C);

// A far tile: a square of the ground's picture.
struct GroundSquare {
    s32 mNext;                  // the next one of its kind
    s16 mColumn;
    s16 mRow;
    u16 mTurn;                  // +0x08
};
CHECK_SIZEOF(GroundSquare, 0xC);

// Where a tower's next simpler model fades in. All distances are squared.
struct TowerFade {
    f32 mStart;
    f32 mEnd;
    f32 mScale;                 // to 511
};
struct TowerFades {
    enum { kNumLevels = 3, kNumKinds = 2 };

    TowerFade mLevels[kNumKinds][kNumLevels];
};
CHECK_SIZEOF(TowerFades, 0x48);

extern TileTerrain gTileTerrain;
extern TerrainWalk gTerrainWalk;
extern Vec3* gSquareLights[3];          // one for each square, by turns: the chip still reads the last frame's
extern TowerFades gTowerFades;
extern f32 gShadeRange;
extern f32 gShadeLeast;
extern s32 gNumSquares;
extern GroundSquare* gSquares;
extern s32 gSquareTurn;                 // which of gSquareLights
extern u8 (*gSquareCorners)[2];         // texture coordinates
extern f32 gTerrainShade;
extern bool gNoSquares;                 // nothing in this file sets it

void TerrainSpanEdge(s32 side, f32* x, f32* z, f32* stepX, f32* stepZ, s16* column, s16* other, s16* row, s16* right,
                     s32* point);
void fn_7FCBA8F4(const TerrainPatch* patch, TerrainSpan* columns, s32* firstRow, s32* lastRow);     // what may be drawn of it
void TerrainSpans(const TerrainPatch* patch);
bool TerrainNextTile(s32* column, s32* row, f32* low, f32* high, Vec3* pos);
void TerrainDrawSquares(const TerrainPatch* patch, const Mtx34* place);
void TerrainAddSquare(f32 distanceSq, s32 column, s32 row, TerrainTile* tile, u32 turn, const TileSphere* sphere,
                      const Mtx34* place, const Vec3* light, const Vec3* normal, const Vec3* way, bool dark);
void TerrainAddTowers(f32 low, f32 high, s32 kind, s32 turn, bool lit, const Mtx34* place, const Vec3* pos, const Vec3* way,
                      bool dark);
void TerrainPrepare(const Camera* camera, const TerrainPatch* patch, Vec3* light, Mtx34* place, Vec3* normal, f32* nearSq,
                    f32* scale);
void TerrainDrawPatch(const Camera* camera, const TerrainPatch* patch);
void TerrainStartRow(s32 step, s32 column, s32 row, f32* low, f32* high, Vec3* pos);
void TerrainDrawDecals(const TerrainPatch* patch);
void TerrainSetFog(f32 fog);
void TerrainAddLight(const Vec3* pos, f32 radius);              // the renderer calls these two
void TerrainAddDecal(const Vec3* pos, void* texture, f32 radius);
void fn_7FCBCC68(Camera* camera);                               // before a frame: no lights, no decals
void TerrainDraw(Camera* camera);
void fn_7FCBCDF8();                                             // then what needs blending
f32 TerrainShade();                                             // darker in a trench, a guess

void TerrainFindBounds();
void TerrainPlacePatches();
void TerrainLoadModel(bool sharp, const char* prefix, s32 number, s32 version, void** files, StaticModel** models);
void TerrainEnlarge(TerrainPatch* patch);
void TerrainLoadTowerLists();
s32 TerrainQuarterTurns(const Mtx34* place);                    // which of the four it is; 4 for none
void TerrainLoadSpots();
void TerrainLoadTiles();
void TerrainLoadTowers();
void TerrainSetup();
void TerrainFindMaterials();
void TerrainLoad();                                             // all of it, if the level has it
void TerrainTeardown();
