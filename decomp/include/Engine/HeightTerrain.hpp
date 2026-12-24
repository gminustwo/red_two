#pragma once

#include "Engine/ImageBanks.hpp"
#include "Engine/Math.hpp"
#include "Engine/TerrainView.hpp"
#include "Engine/Vec.hpp"
#include "Sdk/GX.hpp"
#include "types.h"

struct Camera;
struct GXTexObj;

// The ground made of a map of heights, as on Hoth. The map is cut into blocks of 8x8 cells; far blocks and flat ones keep
// fewer heights.

// The heights of one level of detail, in up to four pieces. A step is 2, 4, 8 or 16 cells.
struct HeightLevel {
    u8 mFirstColumn[4];             // where each piece begins, in blocks
    u8 mFirstRow[4];                // +0x04
    u16 mStride[4];                 // +0x08
    u8 x10_[8];
    s8* mHeights[4];                // +0x18
};
CHECK_SIZEOF(HeightLevel, 0x28);

struct HeightWater {
    struct Span {
        s16 mFirst;                 // blocks, both included
        s16 mLast;
    };

    f32 mHeight;                    // in steps of height
    f32 mLow;                       // +0x04: between these it moves, a guess
    f32 mHigh;
    f32 mWaveHeight;                // +0x0C: in the same steps
    f32 mWaveSpeed;                 // +0x10: turns of mWaves in a second
    u8 mRed;                        // +0x14: of the plane below the ground, see fn_7FCC0F24
    u8 mGreen;
    u8 mBlue;
    u8 x17_[5];
    // +0x1C: the number of each row's first span, then the spans, counted from the same place. The rows go kBorder further
    // than the map to both sides.
    u16* mRows;
};
CHECK_OFFSETOF(HeightWater, mRows, 0x1C);

struct HeightBlock {
    s8 mLow;
    s8 mHigh;
};

// A texture that repeats over the ground.
struct HeightRepeat {
    ImageHash mImage;
    u16 mWidth;                     // +0x14
    u16 mHeight;
    u8 mLevels;                     // +0x18
    u8 x19_[2];
    u8 mBlend;                      // +0x1B: this is HeightTerrains::mBlendLook, a guess
    f32 mScaleX;                    // +0x1C
    f32 mScaleZ;
    f32 mAngle;                     // +0x24: in degrees
    f32 mMoveX;                     // +0x28
    f32 mMoveZ;
};
CHECK_SIZEOF(HeightRepeat, 0x30);

// "mixmaps/MixInfo_0"
struct HeightMixInfo {
    enum { kIA4 = 0x80000000 };     // the format, else I4

    u32 mCount;
    u32 mOffsets[1];                // into "mixmaps/Data_0"
};

struct HeightTerrain {
    enum {
        kBlockShift = 3,
        kFirst = -0x80,             // the range of blocks that mColumnLevels and mRowLevels are asked for
        kLast = 0x160,
        kOutside = 0x80,            // a level: not on the map
        kWaterBorder = 0xBF
    };

    Vec3 mPos;
    Vec3 mRight;                    // +0x0C: two axes of the grid, a guess
    Vec3 mAhead;
    Vec3 mCell;                     // +0x24: the size of a cell; y: of a step of height
    u16 mStride;                    // +0x30: of mHeights, which has this many columns
    u16 mHeightRows;
    u16 mColumns;                   // +0x34: in blocks
    u16 mRows;
    u16 mFirstColumn;               // +0x38: where mHeights begins
    u16 mFirstRow;
    u8 x3c_[8];
    u16 mBlockCells;                // +0x44: cells to the side of a block, 8, a guess
    u8 x46_[2];
    Mtx34 mToGrid;                  // +0x48: from the world; there a block is one unit wide
    Vec3 mMiddle;                   // +0x78: of the box around it, in the grid
    Vec3 mHalf;                     // +0x84
    s8* mHeights;                   // +0x90
    HeightLevel mLevels[4];         // +0x94
    HeightBlock* mBlocks;           // +0x134
    // Each level is the larger of a column's and a row's: 0 for mHeights, else mLevels[level >> 5], piece (level >> 3) & 3.
    // Tables of 0xE0; asking beyond them reads what follows.
    u8 mColumnLevels[0x160];        // +0x138: from column kFirst
    u8 mRowLevels[0x160];           // +0x298: from row kFirst
    u8 x3f8_[0x80];
    u16 mTextureX;                  // +0x478: where mRepeats begin, in blocks
    u16 mTextureZ;
    u16 mNumTextures;               // +0x47C: that repeat over the ground, a guess
    u16 mHasWater;                  // +0x47E
    HeightRepeat* mRepeats;         // +0x480: mNumTextures of them
    HeightWater* mWater;            // +0x484
    // The images of HeightTerrains::x10c_, x130_ and x154_; a width of 0: there is none.
    u16 mNearWidth;                 // +0x488
    u16 mNearHeight;
    u16 mFarWidth;                  // +0x48C
    u16 mFarHeight;
    u16 mWindWidth;                 // +0x490
    u16 mWindHeight;
    u8 mNearLevels;                 // +0x494
    u8 mFarLevels;
    u8 mWindLevels;
    u8 x497_;
    ImageHash mNearImage;           // +0x498
    ImageHash mFarImage;
    ImageHash mWindImage;
};
CHECK_OFFSETOF(HeightTerrain, mToGrid, 0x48);
CHECK_OFFSETOF(HeightTerrain, mHeights, 0x90);
CHECK_OFFSETOF(HeightTerrain, mBlocks, 0x134);
CHECK_OFFSETOF(HeightTerrain, mHasWater, 0x47E);
CHECK_SIZEOF(HeightTerrain, 0x4D4);

// What the camera sees of a map of heights, and the walk over its blocks: row by row from the camera to the back, then from
// the camera to the front, and each row there and back.
struct HeightWalk {
    enum { kNumPlanes = 5, kNumPairs = 4, kNumLevels = 4 };

    // The blocks of one row that belong to a level, as runs of columns, both ends included. A row is walked in two parts;
    // where the second one starts anew, it begins with the last run of the first.
    struct Run {
        s16 mFirst;
        s16 mLast;
    };
    struct Runs {
        enum { kMax = 8, kMaxBefore = 6 };

        s16 mStart;                 // the first run of the current part
        s16 mCount;
        s16 mOtherStart;            // +0x04
        s16 mOtherCount;
        Run mRuns[kMax];            // +0x08
        Run mOther[kMax];           // +0x28
        s16 mRow;                   // +0x48
        s16 mRight;                 // +0x4A: the first vertex of the run that begins at the camera's column
        s16 mLeft;                  // +0x4C: and that of the first block to its left
        s16 mStride;                // +0x4E: vertices in a row
        s16 mOtherRight;            // +0x50: the same for the water
        s16 mOtherLeft;
        s16 mOtherStride;

        void Clear() {
            mStart = 0;
            mCount = 0;
            mOtherStart = 0;
            mOtherCount = 0;
        }
    };

    ViewVolume mVolume;             // in the terrain's grid
    Vec3 mHull[9];                  // +0x03C: seen from above
    s32 mColumn;                    // +0x0A8: the camera's
    s32 mRow;
    TerrainOutline mOutline;        // +0x0B0
    s32 mCameraSpan;                // +0x0C0: mRow, but one of the spans
    s32 mFirstSpan;                 // +0x0C4: 0
    s32 mLastSpan;
    s32 mMaxSpans;                  // +0x0CC: how many there is room for
    TerrainSpan* mSpans;            // +0x0D0: the blocks in sight, row by row
    HeightBlock* mNoBlocks;         // +0x0D4: read off the map, to the right
    HeightBlock* mNoBlocksBack;     // +0x0D8: and to the left
    s32 mSpan;                      // +0x0DC: the current one
    s32 mEndSpan;
    s32 mRowStep;                   // +0x0E4: first -1, from the camera's row back, then 1
    s32 mColumnStep;                // +0x0E8: 1 or -1
    s32 mEndColumn;
    s32 mStop;                      // +0x0F0: mEndColumn, or where the map begins or ends before it
    s32 mWaterLeft;                 // +0x0F4: how many spans of water the row still has
    const s16* mNextWater;          // +0x0F8: the end of the next one that is reached first
    s32 mNumDown;                   // +0x0FC: see TerrainPlanes
    s32 mNumUp;
    f32 mHeights[kNumPlanes];       // +0x104
    u8 x118_[0x14];
    f32 mSlopesX[kNumPlanes];       // +0x12C
    f32 mSlopesZ[kNumPlanes];       // +0x140
    f32 mPairs[kNumPairs][2];       // +0x154: the same planes, one from below and one from above, for paired singles
    f32 mPairSlopes[kNumPairs][2][2];   // +0x174
    Vec3 mEye;                      // +0x1B4: the camera, in sixteenths of a cell; y: 0
    Runs* mFirstRows[kNumLevels];   // +0x1C0: the rows of each level
    u8 x1d0_[4];
    Runs* mMiddleRows[kNumLevels];  // +0x1D4: the first one before the camera's row
    Runs* mRows[kNumLevels];        // +0x1E4: the current one
    s32 mShadowTime;                // +0x1F4: see HeightCorner
    s32 mShadowPart;                // +0x1F8: from this time to the next, to 255
    s32 mWaterTime;                 // +0x1FC: to 256, a guess
    s16 mLastPicture;               // +0x200: what the last block was drawn with
    s16 mLastRow;
    f32 x204_;                      // these three turn the water's depth into its alpha
    s32 x208_;
    s32 x20c_;
};
CHECK_SIZEOF(HeightWalk::Runs, 0x56);
CHECK_OFFSETOF(HeightWalk, mColumn, 0xA8);
CHECK_OFFSETOF(HeightWalk, mStop, 0xF0);
CHECK_OFFSETOF(HeightWalk, mPairs, 0x154);
CHECK_OFFSETOF(HeightWalk, mFirstRows, 0x1C0);
CHECK_OFFSETOF(HeightWalk, mShadowTime, 0x1F4);
CHECK_SIZEOF(HeightWalk, 0x210);

// A corner as the graphics chip reads it, 11 bytes. The two colors overlap the position: shade is the first one's blue, alpha
// the second one's.
struct HeightVertex {
    enum { kSize = 0xB };

    u8 mData[kSize];                // s16 x, y, z; u8 shade, alpha; s8 normal[3]
};
CHECK_SIZEOF(HeightVertex, 0xB);

// The blocks in sight that look the same, as a list.
struct HeightBucket {
    enum { kNumLooks = 0x80, kNumNear = 3 };

    u16 mFirst;                     // 0: none
    u16 mLast;
    u16 mLook;                      // how many textures, and which ones
};
CHECK_SIZEOF(HeightBucket, 6);

struct HeightItem {
    u8 mLevel;
    u16 mNext;                      // +0x02: 0 for the last one
    s16 mColumn;
    s16 mRow;
    u16 mVertex;                    // +0x08: its first one
    u16 mStride;
};
CHECK_SIZEOF(HeightItem, 0xC);

// Textures that repeat over the ground take the upper two rows of a matrix.
struct HeightTextureMatrix {
    f32 m[2][4];
};
CHECK_SIZEOF(HeightTextureMatrix, 0x20);

// Blocks that are drawn once more with another texture, both ends included.
struct HeightDecal {
    enum { kMax = 160 };

    s32 mFirstColumn;
    s32 mFirstRow;
    s32 mLastColumn;
    s32 mLastRow;
    void* mTexture;
};
CHECK_SIZEOF(HeightDecal, 0x14);

struct HeightTerrains {
    s32 mCount;
    HeightTerrain* mTerrains;
    bool mWaterOn;                  // +0x008: a guess
    u8 x009_[3];
    s32 mMaxVertices;               // +0x00C: in one of three buffers, which take turns
    HeightVertex* mVertices;        // +0x010: this frame's
    HeightVertex* mBuffers;         // +0x014
    s32 mLastLevel;                 // +0x018
    s32 x01c_;
    s32 mStep;                      // +0x020: between the corners of level 0, in 128ths of a block
    s32 x024_;
    f32 mLevelReach[4];             // +0x028: how far each level goes, in blocks, a guess
    f32 mLevelEnds[5];              // +0x038: how far each level goes, squared, a guess
    f32 mMorphStarts[4];            // +0x04C: from this distance on, squared, a level's corners move to where the next one
    f32 mMorphScales[4];            // +0x05C: has the ground, and how fast
    f32 x06c_;                      // from here on the ground sinks with the distance: the distance squared,
    f32 x070_;                      // and how fast, a guess
    const s16* mWaves;              // +0x074: the water's heights over time: mWaterTime counts on from a random place
    const u16* mWavePlaces;         // +0x078: for z and x in 16ths of a block, xor
    const u16* mWaveBlocks;         // +0x07C: for the block; the result is twice an index
    // +0x080: a table for each row of blocks: for each column where its times begin, counted from the table, then the times.
    u8** mShadowTimes;
    s32 mBlendLook;                 // +0x084: a second texture with this number is laid over the first by its alpha, a guess
    s32 x088_;                      // these two count something HeightDecalsDraw and HeightWaterDecalsDraw draw
    HeightDecal* mDecals;           // +0x08C: x088_ of them
    u8* mShades;                    // +0x090: of the corners that are drawn now
    u8* mNextShades;                // +0x094: of the next level's
    s32 mLitWords;                  // +0x098: in a row
    u32* mLit;                      // +0x09C: a bit for each block: lights reach it
    s32 x0a0_;
    HeightDecal* mWaterDecals;      // +0x0A4: x0a0_ of them, drawn after the water
    const u32* mPictures;           // +0x0A8: for each block; the upper half is the number of its own picture
    u8* mLooks;                     // +0x0AC: which HeightBucket each block belongs to
    u8* mMixes;                     // +0x0B0: "mixmaps/Data_0", the pictures of mTextures
    HeightMixInfo* mMixInfo;
    s32 mNumLooks;                  // +0x0B8
    HeightBucket* mBuckets;         // +0x0BC: kNumLooks each for level 0, level 1 and the others
    HeightItem* mItems;             // +0x0C0: number 0 is not used
    s32 mNumRepeats;                // +0x0C4: HeightTerrain::mRepeats without those that have the same image
    u8 mLookTextures[0xF];          // +0x0C8: which of mRepeats a part of a look means
    u8 mRepeatOwners[0xD];          // +0x0D7: the first of HeightTerrain::mRepeats that has it
    GXTexObj* mTextures;            // +0x0E4
    GXTexObj* mRepeats;             // +0x0E8: the textures that repeat over the ground
    HeightTextureMatrix* mMatrices;     // +0x0EC: for each of them
    // What the graphics chip is set to at the moment, to set only what changes; -1 is unknown.
    s8 mSetTextures[3];             // +0x0F0
    u32 mSetMatrices[4];            // +0x0F4
    s8 mSetCount;                   // +0x104: textures of a look
    s8 mSetNear;                    // +0x105
    s8 mSetFar;
    s8 mSetNext;                    // +0x107
    s8 mSet150;                     // +0x108: x150_
    bool mLightsOn;                 // +0x109
    bool mSetBlend;                 // +0x10A
    bool x10b_;                     // the blocks of level 0 are drawn in a way of their own
    GXTexObj x10c_;                 // laid over them: its texture and how large, see Engine/TerrainShading.cpp
    bool x12c_;                     // the same for those behind them
    u8 x12d_[3];
    GXTexObj x130_;                 // +0x130
    u8 x150_;
    u8 x151_[3];
    GXTexObj x154_;                 // +0x154: this one moves with the wind
};
CHECK_OFFSETOF(HeightTerrains, x06c_, 0x6C);
CHECK_OFFSETOF(HeightTerrains, mShadowTimes, 0x80);
CHECK_OFFSETOF(HeightTerrains, mBuckets, 0xBC);
CHECK_OFFSETOF(HeightTerrains, mLightsOn, 0x109);
CHECK_OFFSETOF(HeightTerrains, mSetMatrices, 0xF4);
CHECK_OFFSETOF(HeightTerrains, x150_, 0x150);
CHECK_SIZEOF(HeightTerrains, 0x174);
extern HeightTerrains gHeightTerrains;
extern HeightWalk gHeightWalk;

// A corner of the ground, in the grid around the camera that each level keeps.
struct HeightCorner {
    s8 mHeight;                     // in steps of height
    s8 mNormal[3];
    // Whether the sun reaches it changes with the hour: the light at first, 0 or 255, and the times when it turns. Less than
    // no times: the light around the corner is known, and this and mFirstTime are minus sixteen times that.
    u8 mLight;                      // +0x04
    s8 mNumTimes;
    u8 mFirstTime;                  // +0x06
};
CHECK_SIZEOF(HeightCorner, 7);

// Columns of blocks that are drawn at one level, both ends included.
struct HeightRange {
    s32 mFirst;
    s32 mLast;
};

// Draw one square, or the squares of a range at its outer and its inner rows.
typedef void (*HeightDrawSquare)(HeightCorner* const* cells, u8* const* shades, s32 left, s32 top, s32 x, s32 z, s32 step, s32 odd,
                                 s32 sink);
typedef void (*HeightDrawEdge)(s32 x, s32 z, s32 count, s32 step, s32 edge, s32 sink, s32 sinkStep, s32 sinkStep2,
                               HeightCorner** cells, s32* sizes, s32* left, u8** shades);
typedef void (*HeightDrawInner)(s32 x, s32 z, s32 count, s32 step, s32 stepZ, s32 sink, s32 sinkStep, s32 sinkStep2,
                                HeightCorner** cells, s32* sizes, s32* left, u8** shades);

void HeightTerrainLoad();                           // for a level; nothing if it has no such ground
void HeightTerrainUnload();
void HeightTerrainLocate(HeightTerrain* terrain);   // makes pointers of the distances in the file
void HeightTerrainRoundOff(HeightTerrain* terrain); // the clouds of some missions: a hill that falls off to all sides
void HeightTerrainLevels(const HeightTerrain* terrain);     // how far each level goes
void HeightTerrainSetup();                          // the walk, and room for the vertices
void HeightTerrainLists(const HeightTerrain* terrain);
void HeightTerrainLoadMixes(const HeightTerrain* terrain);
void HeightTerrainLoadRepeats(const HeightTerrain* terrain);
void HeightTerrainLoadImages(const HeightTerrain* terrain);
void HeightTerrainView(const Vec3* points, const HeightTerrain* terrain);
void HeightTerrainSpanEdge(s32 side, f32* x, f32* z, f32* stepX, f32* stepZ, s16* column, s16* other, s16* row, s16* right,
                           s32* point);
void HeightTerrainSpans();
void HeightTerrainWalk(const HeightTerrain* terrain);
void HeightWalkRegisters(const HeightWater* water, s32* r4, s32* r5);
void HeightCornerPlanes(s32 step, s32 column, s32 row, HeightWalk* walk, s32* r7, s32* r8);
void HeightWaterStart(const HeightTerrain* terrain, s32 step, s32 column, s32 row, s32* next, s32* end);
void HeightTerrainFirstRow(const HeightTerrain* terrain, HeightBlock** block, s32* column, s32* row, s32* r7, s32* r8,
                           u8* inRun, s32* nextWater, s32* endWater, u8* inOther);
void HeightTerrainStartRow(const HeightTerrain* terrain, HeightBlock** block, s32 column, s32 row);
bool HeightTerrainNextRow(const HeightTerrain* terrain, HeightBlock** block, s32* column, s32* row, s32* r7, s32* r8,
                          u8* inRun, s32* nextWater, s32* endWater, u8* inOther, HeightWalk::Runs* runs);
void HeightShades(const HeightCorner* cell, s32 left, s32 rowsLeft, s32 size, u8* out, s32 step, s32 shift,
                  const HeightRange* ranges, s32 count, s32 z, s32 endZ);
void HeightLevelShades(u8** shades, s32* widths, s32 level, s32 step, s32 shift, const HeightRange* ranges, s32 count, s32 z,
                       s32 endZ);
void HeightLevelDraw(HeightDrawSquare draw, HeightDrawEdge drawEdge, HeightDrawInner drawInner, s32 level, s32 step,
                     const HeightRange* ranges, s32 row, s32 count, f32 sinkStart, f32 sinkScale);

// The vertices of one row of blocks, of the ground and of the water. They return how many, or -1 if there is no room.
s32 HeightRowGround(HeightWalk::Runs* runs, s32 first, s32 level, s32 step, s32 squares);
s32 HeightRowWater(HeightWalk::Runs* runs, s32 first, s32 level, s32 step, s32 squares);
void HeightTerrainVertices(const HeightTerrain* terrain);
void HeightDrawWaterBlock(const HeightTerrain* terrain, s32 level, u32 first, u32 stride, s32 x, s32 z, const Mtx34* place,
                          f32 radiusSq);
void HeightDrawItem(const HeightItem* item, u32 look, const HeightTerrain* terrain, const Mtx34* place, f32 radiusSq);
void HeightTerrainTiles(const Camera* camera, const HeightTerrain* terrain);
void fn_7FCC0F24(const Camera* camera, const HeightTerrain* terrain);       // a plane far below it all
void HeightTerrainWater(const Camera* camera, const HeightTerrain* terrain);
void fn_7FCC13E4(const Vec3* pos, f32 radius);                  // the renderer calls this for each light
void fn_7FCC15DC(Camera* camera);                               // before a frame: no lights
void fn_7FCC163C(Camera* camera);                               // draws the ground
void fn_7FCC1704(Camera* camera);                               // then the water
void fn_7FCC1888(const Camera* camera);                         // sets up drawing out of the vertex buffer
void fn_7FCC1B8C(const HeightTerrain* terrain, s32 level, s32 column, s32 row, s32 first, s32 stride);      // a block by itself
void fn_7FCC1C6C(const Vec3* center, f32 radius);               // draws the ground around there once more
void HeightDrawBlock8(u32 first, u32 stride);
void HeightDrawBlock4(u32 first, u32 stride);
void HeightDrawBlock2(u32 first, u32 stride);
void HeightDrawBlock1(u32 first, u32 stride);

// What HeightLevelDraw calls: for the ground and the water, for the last level and for the others.
void HeightCornerLast(HeightCorner* const* corners, u8* const* shades, s32 left, s32 top, s32 x, s32 z, s32 step, s32 odd,
                      s32 morph);
void HeightCornerNear(HeightCorner* const* corners, u8* const* shades, s32 left, s32 top, s32 x, s32 z, s32 step, s32 odd,
                      s32 morph);
void WaterCornerLast(HeightCorner* const* corners, u8* const* shades, s32 left, s32 top, s32 x, s32 z, s32 step, s32 odd,
                     s32 morph);
void WaterCornerNear(HeightCorner* const* corners, u8* const* shades, s32 left, s32 top, s32 x, s32 z, s32 step, s32 odd,
                     s32 morph);
void HeightRowLast(s32 x, s32 z, s32 count, s32 step, s32 stepZ, s32 morph, s32 morphStep, s32 morphStep2, HeightCorner** corners,
                   s32* sizes, s32* left, u8** shades);
void HeightRowOuter(s32 x, s32 z, s32 count, s32 step, s32 side, s32 morph, s32 morphStep, s32 morphStep2, HeightCorner** corners,
                    s32* sizes, s32* left, u8** shades);
void HeightRowInner(s32 x, s32 z, s32 count, s32 step, s32 stepZ, s32 morph, s32 morphStep, s32 morphStep2,
                    HeightCorner** corners, s32* sizes, s32* left, u8** shades);
void WaterRowLast(s32 x, s32 z, s32 count, s32 step, s32 stepZ, s32 morph, s32 morphStep, s32 morphStep2, HeightCorner** corners,
                  s32* sizes, s32* left, u8** shades);
void WaterRowOuter(s32 x, s32 z, s32 count, s32 step, s32 side, s32 morph, s32 morphStep, s32 morphStep2, HeightCorner** corners,
                   s32* sizes, s32* left, u8** shades);
void WaterRowInner(s32 x, s32 z, s32 count, s32 step, s32 stepZ, s32 morph, s32 morphStep, s32 morphStep2, HeightCorner** corners,
                   s32* sizes, s32* left, u8** shades);

void fn_7FCC6C58(s32* time);                        // the water's, to 256; nothing if there is no water
void fn_7FCC8E64(HeightCorner** cell, s32* left, s32* rowsLeft, s32* size, s32 level, s32 x, s32 z);      // where a corner is kept
void fn_7FCC945C(s32* time, s32* part);             // for the shadows
