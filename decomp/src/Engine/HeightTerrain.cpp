#include "Engine/HeightTerrain.hpp"

#include "Engine/Camera.hpp"
#include "Engine/HeightCorners.hpp"
#include "Engine/HeightShadow.hpp"
#include "Engine/HeightSurface.hpp"
#include "Engine/HeightWater.hpp"
#include "Engine/ImageBanks.hpp"
#include "Engine/Material.hpp"
#include "Engine/Math.hpp"
#include "Engine/PointLights.hpp"
#include "Engine/Renderer.hpp"
#include "Engine/ShadingImage.hpp"
#include "Engine/TextureCache.hpp"
#include "Engine/Vec.hpp"
#include "Engine/WaterLook.hpp"
#include "Game/Game.hpp"
#include "Game/GroundMarks.hpp"
#include "Game/HeightRay.hpp"
#include "Game/Level.hpp"
#include "Game/MissionTables.hpp"
#include "Game/Packages.hpp"
#include "Game/RayTests.hpp"
#include "Sdk/GX.hpp"
#include "Sdk/OS.hpp"
#include "Sdk/Printf.hpp"
#include "Sdk/String.hpp"
#include "System/Heap.hpp"
#include "System/Memory.hpp"

#define AT_LEAST(a, b) ((a) >= (b) ? (a) : (b))
#define AT_MOST(a, b) ((a) <= (b) ? (a) : (b))

extern f32 lbl_80093D98;        // 4
extern u8 lbl_80093D9E;         // draw ranges of squares instead of single ones

HeightTerrains gHeightTerrains;
HeightWalk gHeightWalk;

void HeightTerrainView(const Vec3* points, const HeightTerrain* terrain) {
    fn_7FC8FAD4(gHeightWalk.mVolume.mPoints, &terrain->mToGrid, points, ViewVolume::kNumPoints);
    gHeightWalk.mColumn = fn_7FC8F94C(gHeightWalk.mVolume.mPoints[0].x);
    gHeightWalk.mRow = fn_7FC8F94C(gHeightWalk.mVolume.mPoints[0].z);
    TerrainHull(&gHeightWalk.mVolume, gHeightWalk.mHull, &gHeightWalk.mOutline);
    TerrainPlanes(&gHeightWalk.mVolume, gHeightWalk.mColumn, gHeightWalk.mRow,
                  &gHeightWalk.mNumDown, &gHeightWalk.mNumUp, gHeightWalk.mHeights,
                  gHeightWalk.mSlopesX, gHeightWalk.mSlopesZ);
    for (s32 i = 0; i < HeightWalk::kNumPairs; i++) {
        const s32 down = AT_MOST(i, gHeightWalk.mNumDown - 1);
        const s32 up = AT_LEAST(4 - i, 5 - gHeightWalk.mNumUp);
        gHeightWalk.mPairs[i][0] = 0.5f * gHeightWalk.mHeights[down];
        gHeightWalk.mPairs[i][1] = -0.5f * gHeightWalk.mHeights[up];
        gHeightWalk.mPairSlopes[i][0][0] = gHeightWalk.mSlopesX[down];
        gHeightWalk.mPairSlopes[i][0][1] = gHeightWalk.mSlopesZ[down];
        gHeightWalk.mPairSlopes[i][1][0] = -gHeightWalk.mSlopesX[up];
        gHeightWalk.mPairSlopes[i][1][1] = -gHeightWalk.mSlopesZ[up];
    }
    VecSub(&gHeightWalk.mEye, &points[0], &terrain->mPos);
    gHeightWalk.mEye.x *= 16.0f / terrain->mCell.x;
    gHeightWalk.mEye.z *= 16.0f / terrain->mCell.z;
    gHeightWalk.mEye.y = 0.0f;
    fn_7FCC945C(&gHeightWalk.mShadowTime, &gHeightWalk.mShadowPart);
    fn_7FCC6C58(&gHeightWalk.mWaterTime);
    gHeightWalk.x204_ = 128.0f / lbl_80093D98;
    gHeightWalk.x208_ = 65536.0f / lbl_80093D98;
    gHeightWalk.x20c_ = 255.0f * lbl_80093D98;
}

// The next edge of the outline, on one side of it: 0 the way down, 1 the way up.
void HeightTerrainSpanEdge(s32 side, f32* x, f32* z, f32* stepX, f32* stepZ, s16* column, s16* other, s16* row, s16* right,
                           s32* point) {
    if (point[side] == -1) {
        point[side] = (&gHeightWalk.mOutline.mUpFirst)[1 - side];
        column[side] = other[side] = fn_7FC8F94C(gHeightWalk.mHull[point[side]].x);
        *row = fn_7FC8F94C(gHeightWalk.mHull[point[side]].z);
    }
    s32 to, at;
    at = point[side];
    to = side == 0 ? --point[side] : ++point[side];
    if (at == gHeightWalk.mOutline.mUpLast) {
        x[side] = z[side] = stepZ[side] = 0.0f;
        return;
    }

    Vec3 from, way;
    from.x = gHeightWalk.mHull[at].x;
    from.z = gHeightWalk.mHull[at].z;
    way.x = gHeightWalk.mHull[to].x - from.x;
    way.z = gHeightWalk.mHull[to].z - from.z;
    const s16 goesRight = way.x > 0.0f;
    if (goesRight != right[side]) {
        other[side] = column[side];
        right[side] = goesRight;
    }
    if (way.x == 0.0f) {
        stepX[side] = 0.0f;
        x[side] = 1.0f;
    } else {
        stepX[side] = 1.0f / way.x;
        x[side] = (f32(goesRight + column[side]) - from.x) * stepX[side];
    }
    if (way.z == 0.0f) {
        stepZ[side] = 0.0f;
        z[side] = 1.0f;
    } else {
        stepZ[side] = 1.0f / way.z;
        z[side] = AT_MOST((f32(*row + 1) - from.z) * stepZ[side], 1.0f);
    }
    stepX[side] = FAbs(stepX[side]);
    stepZ[side] = FAbs(stepZ[side]);
}

// Which blocks the camera may see. An edge stands on each side; x and z tell how far along it the next column and the next
// row are, from 0 to 1.
void HeightTerrainSpans() {
    f32 x[2], z[2], stepX[2], stepZ[2];
    s16 column[2], other[2], row, right[2];
    s32 point[2];
    s32 i, side, first, count, last;

    for (last = 1; last >= 0; last--) {
        x[last] = z[last] = 1.0f;
        point[last] = -1;
    }
    first = fn_7FC8F94C(gHeightWalk.mHull[gHeightWalk.mOutline.mDownLast].z);
    last = fn_7FC8F94C(gHeightWalk.mHull[gHeightWalk.mOutline.mUpLast].z);
    gHeightWalk.mCameraSpan = gHeightWalk.mRow - first;
    gHeightWalk.mFirstSpan = 0;
    gHeightWalk.mLastSpan = last - first;
    count = last - first + 1;
    gHeightWalk.mCameraSpan = AT_MOST(AT_LEAST(gHeightWalk.mCameraSpan, gHeightWalk.mFirstSpan),
                                                gHeightWalk.mLastSpan);

    for (i = 0; i < count; i++, row++) {
        other[0] = column[0];
        other[1] = column[1];
        for (side = 0; side < 2; side++) {
            while (x[side] < z[side]) {
                x[side] += stepX[side];
                column[side] += 2 * right[side] - 1;
            }
            if (x[side] >= 1.0f && z[side] >= 1.0f) {
                HeightTerrainSpanEdge(side--, x, z, stepX, stepZ, column, other, &row, right, point);
            }
        }
        gHeightWalk.mSpans[i].Set(AT_MOST(other[0], column[0]), AT_LEAST(other[1], column[1]));
        z[0] = AT_MOST(z[0] + stepZ[0], 1.0f);
        z[1] = AT_MOST(z[1] + stepZ[1], 1.0f);
    }
}

// What the walk knows of the block it is at. The game keeps this in registers that its assembly functions share, f14 to f25;
// it is a struct only here, so the test runs see what the first two functions leave in it only through HeightTerrainWalk.
struct WalkPlanes {
    f32 mValues[HeightWalk::kNumPairs][2];  // of HeightWalk::mPairs here
    f32 mSteps[HeightWalk::kNumPairs][2];   // what a column adds
    f32 mMost[2];                   // the ground is in sight if it is higher than the first and lower than minus the second
    f32 mWaterLow;
    f32 mWaterHigh;
};
static WalkPlanes sPlanes;

void HeightWalkRegisters(const HeightWater* water, s32*, s32*) {
#ifndef __MWERKS__
    __builtin_ppc_mtspr(918, 0x70000u);
    __builtin_ppc_mtspr(919, 0x60000u);
#endif
    sPlanes.mWaterLow = water->mLow;
    sPlanes.mWaterHigh = water->mHigh;
}

static inline f32 Larger(f32 a, f32 b) { return a - b >= 0.0f ? a : b; }

static inline void PlanesMost() {
    for (s32 i = 0; i < 2; i++) {
        const f32 first = Larger(sPlanes.mValues[0][i], sPlanes.mValues[1][i]);
        const f32 second = Larger(sPlanes.mValues[2][i], sPlanes.mValues[3][i]);
        sPlanes.mMost[i] = Larger(first, second);
    }
}

void HeightCornerPlanes(s32 step, s32 column, s32 row, HeightWalk* walk, s32*, s32*) {
    const f32 x = s16(column - walk->mColumn);
    const f32 z = s16(row - walk->mRow);
    for (s32 i = 0; i < HeightWalk::kNumPairs; i++) {
        for (s32 k = 0; k < 2; k++) {
            const f32* const slopes = walk->mPairSlopes[i][k];
            const f32 half = walk->mPairs[i][k];
            sPlanes.mValues[i][k] = (x * slopes[0] + half) + (z * slopes[1] + half);
            sPlanes.mSteps[i][k] = step > 0 ? slopes[0] : -slopes[0];
        }
    }
    PlanesMost();
    walk->mColumnStep = step;
}

#ifdef __MWERKS__
#pragma peephole off            // it stays off after a function that is written in assembler, as the one before these is
#endif

// Water lies on a row in spans. The first one that ends in the walk's way, and where the walk leaves it again.
void HeightWaterStart(const HeightTerrain* terrain, s32 step, s32 column, s32 row, s32* next, s32* end) {
    const u16* rows;
    s32 count;
    if (!terrain->mHasWater) {
        count = 0;
    } else {
        rows = terrain->mWater->mRows;
        count = rows[row + 1] - rows[row];
    }
    if (count == 0) {
        *next = -HeightTerrain::kWaterBorder;
        *end = -HeightTerrain::kWaterBorder;
        gHeightWalk.mWaterLeft = 0;
        return;
    }
    if (step > 0) {
        const s16* span = (const s16*)rows + 2 * rows[row];
        s32 i;
        for (i = 0; i < count; i++, span += 2) {
            if (column <= span[1]) break;
        }
        if (i < count) {
            *next = span[0];
            *end = span[1] + 1;
            gHeightWalk.mWaterLeft = count - i - 1;
            gHeightWalk.mNextWater = span + 2;
        } else {
            *next = -HeightTerrain::kWaterBorder;
            *end = -HeightTerrain::kWaterBorder;
            gHeightWalk.mWaterLeft = 0;
        }
    } else {
        const s16* span = (const s16*)rows + 2 * rows[row] + 2 * count - 2;
        s32 i;
        for (i = count - 1; i >= 0; i--, span -= 2) {
            if (column >= span[0]) break;
        }
        if (i >= 0) {
            *next = span[1];
            *end = span[0] - 1;
            gHeightWalk.mWaterLeft = i;
            gHeightWalk.mNextWater = span - 1;
        } else {
            *next = -HeightTerrain::kWaterBorder;
            *end = -HeightTerrain::kWaterBorder;
            gHeightWalk.mWaterLeft = 0;
        }
    }
}

void HeightTerrainStartRow(const HeightTerrain* terrain, HeightBlock** block, s32 column, s32 row) {
    if (gHeightWalk.mColumnStep > 0) {
        if (column < 0) {
            gHeightWalk.mStop = AT_MOST(0, gHeightWalk.mEndColumn);
            *block = gHeightWalk.mNoBlocks;
        } else if (column < terrain->mColumns) {
            gHeightWalk.mStop = AT_MOST(terrain->mColumns, gHeightWalk.mEndColumn);
            *block = &terrain->mBlocks[column + row * terrain->mColumns];
        } else {
            gHeightWalk.mStop = gHeightWalk.mEndColumn;
            *block = gHeightWalk.mNoBlocks;
        }
    } else {
        if (column >= terrain->mColumns) {
            gHeightWalk.mStop = AT_LEAST(terrain->mColumns - 1, gHeightWalk.mEndColumn);
            *block = gHeightWalk.mNoBlocksBack;
        } else if (column >= 0) {
            gHeightWalk.mStop = AT_LEAST(-1, gHeightWalk.mEndColumn);
            *block = &terrain->mBlocks[column + row * terrain->mColumns];
        } else {
            gHeightWalk.mStop = gHeightWalk.mEndColumn;
            *block = gHeightWalk.mNoBlocksBack;
        }
    }
}

// The walk begins at the camera, to the right.
void HeightTerrainFirstRow(const HeightTerrain* terrain, HeightBlock** block, s32* column, s32* row, s32* r7, s32* r8,
                           u8* inRun, s32* nextWater, s32* endWater, u8* inOther) {
    gHeightWalk.mSpan = gHeightWalk.mCameraSpan;
    gHeightWalk.mColumnStep = 1;
    gHeightWalk.mRowStep = -1;
    *column = gHeightWalk.mColumn;
    *row = gHeightWalk.mRow;
    gHeightWalk.mEndSpan = gHeightWalk.mFirstSpan - 1;
    gHeightWalk.mEndColumn = AT_LEAST(*column, gHeightWalk.mSpans[gHeightWalk.mSpan].mLast) + 1;
    HeightWaterStart(terrain, 1, *column, *row, nextWater, endWater);
    for (s32 i = 0; i <= gHeightTerrains.mLastLevel; i++) {
        HeightWalk::Runs* runs = gHeightWalk.mFirstRows[i];
        gHeightWalk.mRows[i] = runs;
        runs->mStart = 0;
        runs->mCount = 0;
        runs->mOtherStart = 0;
        runs->mOtherCount = 0;
        gHeightWalk.mMiddleRows[i] = nullptr;
    }
    HeightCornerPlanes(1, *column, *row, &gHeightWalk, r7, r8);
    const s32 x = *column;
    if (*row < 0 || *row >= terrain->mRows) {
        *block = gHeightWalk.mColumnStep > 0 ? gHeightWalk.mNoBlocks : gHeightWalk.mNoBlocksBack;
        gHeightWalk.mStop = gHeightWalk.mEndColumn;
    } else {
        HeightTerrainStartRow(terrain, block, x, *row);
    }
    *inRun = false;
    *inOther = false;
}

// From the camera's column to the right, then what lies left of it, then the next row.
bool HeightTerrainNextRow(const HeightTerrain* terrain, HeightBlock** block, s32* column, s32* row, s32* r7, s32* r8,
                          u8* inRun, s32* nextWater, s32* endWater, u8* inOther, HeightWalk::Runs* runs) {
    s32 step;
    const s32 now = *column;
    if (*inRun) {
        runs->mRuns[runs->mCount].mLast = now;
        runs->mCount++;
        *inRun = false;
    }
    if (*inOther) {
        runs->mOther[runs->mOtherCount].mLast = now;
        runs->mOtherCount++;
        *inOther = false;
    }
    if (gHeightWalk.mColumnStep > 0) {
        for (s32 i = 0; i <= gHeightTerrains.mLastLevel; i++) {
            gHeightWalk.mRows[i]->mStart = gHeightWalk.mRows[i]->mCount;
            gHeightWalk.mRows[i]->mOtherStart = gHeightWalk.mRows[i]->mOtherCount;
        }
        if (gHeightWalk.mSpans[gHeightWalk.mSpan].mFirst < gHeightWalk.mColumn) {
            for (s32 i = 0; i <= gHeightTerrains.mLastLevel; i++) {
                if (gHeightWalk.mRows[i]->mCount >= HeightWalk::Runs::kMaxBefore + 1) {
                    gHeightWalk.mRows[i]->mRuns[HeightWalk::Runs::kMaxBefore - 1].mLast =
                        gHeightWalk.mRows[i]->mRuns[gHeightWalk.mRows[i]->mCount - 1].mLast;
                    gHeightWalk.mRows[i]->mStart = HeightWalk::Runs::kMaxBefore;
                    gHeightWalk.mRows[i]->mCount = HeightWalk::Runs::kMaxBefore;
                }
            }
            *column = AT_MOST(gHeightWalk.mSpans[gHeightWalk.mSpan].mLast, gHeightWalk.mColumn - 1);
            step = -1;
            gHeightWalk.mEndColumn = gHeightWalk.mSpans[gHeightWalk.mSpan].mFirst - 1;
            goto start;
        }
    }

    for (s32 i = 0; i <= gHeightTerrains.mLastLevel; i++) {
        if (gHeightWalk.mRows[i]->mCount > 0 || gHeightWalk.mRows[i]->mOtherCount > 0) {
            gHeightWalk.mRows[i]->mRow = *row;
            gHeightWalk.mRows[i]++;
            gHeightWalk.mRows[i]->mStart = 0;
            gHeightWalk.mRows[i]->mCount = 0;
            gHeightWalk.mRows[i]->mOtherStart = 0;
            gHeightWalk.mRows[i]->mOtherCount = 0;
        }
    }
    *row += gHeightWalk.mRowStep;
    gHeightWalk.mSpan += gHeightWalk.mRowStep;
    if (gHeightWalk.mSpan == gHeightWalk.mEndSpan) {
        if (gHeightWalk.mRowStep < 0) {
            for (s32 i = 0; i <= gHeightTerrains.mLastLevel; i++) gHeightWalk.mMiddleRows[i] = gHeightWalk.mRows[i];
        }
        if (gHeightWalk.mRowStep > 0 || gHeightWalk.mRowStep < 0 && gHeightWalk.mLastSpan == gHeightWalk.mCameraSpan) return false;
        gHeightWalk.mRowStep = 1;
        gHeightWalk.mEndSpan = gHeightWalk.mLastSpan + 1;
        gHeightWalk.mSpan = gHeightWalk.mCameraSpan + 1;
        *row = gHeightWalk.mRow + 1;
    }
    if (gHeightWalk.mSpans[gHeightWalk.mSpan].mLast >= gHeightWalk.mColumn) {
        *column = AT_LEAST(gHeightWalk.mSpans[gHeightWalk.mSpan].mFirst, gHeightWalk.mColumn);
        step = 1;
        gHeightWalk.mEndColumn = gHeightWalk.mSpans[gHeightWalk.mSpan].mLast + 1;
    } else {
        *column = AT_MOST(gHeightWalk.mSpans[gHeightWalk.mSpan].mLast, gHeightWalk.mColumn - 1);
        step = -1;
        gHeightWalk.mEndColumn = gHeightWalk.mSpans[gHeightWalk.mSpan].mFirst - 1;
    }
start:
    HeightCornerPlanes(step, *column, *row, &gHeightWalk, r7, r8);
    const s32 x = *column;
    if (*row < 0 || *row >= terrain->mRows) {
        *block = gHeightWalk.mColumnStep > 0 ? gHeightWalk.mNoBlocks : gHeightWalk.mNoBlocksBack;
        gHeightWalk.mStop = gHeightWalk.mEndColumn;
    } else {
        HeightTerrainStartRow(terrain, block, x, *row);
    }
    HeightWaterStart(terrain, step, *column, *row, nextWater, endWater);
    return true;
}

static inline bool GroundInSight(const HeightBlock* block) {
    return block->mLow <= block->mHigh && block->mLow < -sPlanes.mMost[1] && sPlanes.mMost[0] < block->mHigh;
}

static inline bool WaterInSight() { return sPlanes.mWaterLow < -sPlanes.mMost[1] && sPlanes.mMost[0] < sPlanes.mWaterHigh; }

// How far the middle of a block is from the camera, squared, in sixteenths of a cell, and how much farther the next one is.
struct WalkDistance {
    f32 mNow;
    f32 mStep;
    f32 mEnd;                       // of the level
    s32 mLevel;

    void Start(s32 column, s32 row) {
        Vec3 way;
        way.x = column * 128 + 64;
        way.y = 0.0f;
        way.z = row * 128 + 64;
        VecSub(&way, &way, &gHeightWalk.mEye);
        mNow = VecLengthSq(&way);
        mStep = 16384.0f + 256.0f * (gHeightWalk.mColumnStep > 0 ? way.x : -way.x);
        mLevel = gHeightTerrains.mLastLevel + 1;
        while (mNow < gHeightTerrains.mLevelEnds[mLevel]) mLevel--;
        mEnd = (&gHeightTerrains.mLevelEnds[mLevel])[1];
    }
    void Next() {
        mNow += mStep;
        mStep += 32768.0f;
        if (mNow >= mEnd) {
            mLevel++;
            mEnd = (&gHeightTerrains.mLevelEnds[mLevel])[1];
        }
    }
};

static inline void EndRun(HeightWalk::Runs* runs, s32 column, u8* inRun) {
    runs->mRuns[runs->mCount].mLast = column;
    runs->mCount++;
    *inRun = false;
}

static inline void EndOther(HeightWalk::Runs* runs, s32 column, u8* inOther) {
    runs->mOther[runs->mOtherCount].mLast = column;
    runs->mOtherCount++;
    *inOther = false;
}

// Notes the runs of blocks in sight, of the ground and of the water, for the level that each block's distance gives it.
void HeightTerrainWalk(const HeightTerrain* terrain) {
    s32 column, row, nextWater, endWater, x4c, x50, x44, x48;
    HeightBlock* block;
    u8 inRun, inOther;
    HeightWalk::Runs* runs = nullptr;
    WalkDistance distance;
    s32 runsLevel = -1;
    const bool hasWater = terrain->mHasWater != 0;
    HeightWalkRegisters(terrain->mWater, &x48, &x44);
    HeightTerrainFirstRow(terrain, &block, &column, &row, &x50, &x4c, &inRun, &nextWater, &endWater, &inOther);
    distance.Start(column, row);
    for (;;) {
        const s32 level = distance.mLevel;
        const bool inSight = GroundInSight(block);
        if (level != runsLevel) {
            if (inRun) EndRun(runs, column, &inRun);
            if (inOther) EndOther(runs, column, &inOther);
            runsLevel = level;
        }
        if (inSight && level < HeightWalk::kNumLevels) {
            if (!inRun) {
                runs = gHeightWalk.mRows[level];
                if (runs->mCount == HeightWalk::Runs::kMax) {       // no room: the last one goes on instead
                    runs->mRuns[HeightWalk::Runs::kMax - 2].mLast = runs->mRuns[HeightWalk::Runs::kMax - 1].mLast;
                    runs->mCount--;
                }
                runs->mRuns[runs->mCount].mFirst = column;
                inRun = true;
            }
        } else if (inRun) {
            EndRun(runs, column, &inRun);
        }
        if (hasWater) {
            if (WaterInSight() && level < HeightWalk::kNumLevels && column != endWater) {
                if (!inOther) {
                    const bool inWater = gHeightWalk.mColumnStep > 0 ? column >= nextWater && column < endWater
                                                                     : column <= nextWater && column > endWater;
                    if (inWater) {
                        runs = gHeightWalk.mRows[level];
                        runs->mOther[runs->mOtherCount].mFirst = column;
                        inOther = true;
                    }
                }
            } else if (inOther) {
                EndOther(runs, column, &inOther);
            }
            if (column == endWater && gHeightWalk.mWaterLeft > 0) {
                nextWater = gHeightWalk.mNextWater[0];
                endWater = gHeightWalk.mColumnStep + gHeightWalk.mNextWater[gHeightWalk.mColumnStep];
                gHeightWalk.mNextWater += 2 * gHeightWalk.mColumnStep;
                gHeightWalk.mWaterLeft--;
            }
        }
        distance.Next();
        for (s32 i = 0; i < HeightWalk::kNumPairs; i++) {
            sPlanes.mValues[i][0] += sPlanes.mSteps[i][0];
            sPlanes.mValues[i][1] += sPlanes.mSteps[i][1];
        }
        PlanesMost();
        column += gHeightWalk.mColumnStep;
        block += gHeightWalk.mColumnStep;
        if (column != gHeightWalk.mStop) continue;
        if (column != gHeightWalk.mEndColumn) {
            HeightTerrainStartRow(terrain, &block, column, row);
            continue;
        }
        if (!HeightTerrainNextRow(terrain, &block, &column, &row, &x50, &x4c, &inRun, &nextWater, &endWater, &inOther, runs)) break;
        distance.Start(column, row);
    }
}

// Whether the sun reaches a corner now, from 0 to 255: how often its light has turned, and how far it is through a turn.
#define CORNER_LIGHT(light, corner, times)                                                  \
    light = corner->mLight;                                                                 \
    numTimes = corner->mNumTimes;                                                             \
    if (numTimes > 0) {                                                                       \
        change = corner->mFirstTime + (((const u16*)times)[column] + times);                \
        for (s32 k = 0; k < numTimes; k++) {                                                  \
            if (change[k] > now) {                                                          \
                if (now + 1 == change[k]) light = light == 0 ? part : 255 - part;           \
                break;                                                                      \
            }                                                                               \
            light ^= 0xFF;                                                                  \
        }                                                                                   \
    }

// A corner's shade is its own light and that of the eight around it, 1 2 1 each way.
void HeightShades(const HeightCorner* corner, s32 left, s32 rowsLeft, s32 size, u8* out, s32 step, s32 shift,
                  const HeightRange* ranges, s32 count, s32 z, s32 endZ) {
    s32 before, here;
    s32 i, at;
    const HeightCorner* second;
    const HeightCorner* third;
    const s32 now = gHeightWalk.mShadowTime;
    const s32 part = gHeightWalk.mShadowPart;
    const u8* const* table = gHeightTerrains.mShadowTimes;
    const u8* above;
    const u8* middle = table[(z - step) >> 7];
    const u8* below = table[z >> 7];
    s32 rows = rowsLeft - 1;
    second = corner + (rows == 0 ? (1 - size) * size : size);
    rows--;
    third = second + (rows == 0 ? (1 - size) * size : size);

    for (at = z; at <= endZ; at += step) {
        above = middle;
        middle = below;
        below = table[(at + step) >> 7];
        const HeightCorner* b = second;
        const HeightCorner* c = third;
        s32 columnsLeft = left;
        const HeightRange* range = ranges;
        for (i = 0; i < count; i += 2) {
            s32 x = range->mFirst * 128 - step;
            const s32 endX = ((range->mLast + 1) << 7) + step;
            for (; x <= endX; x += step) {
                s32 sum = *(const s16*)&corner->mNumTimes;
                if (sum < 0) {
                    sum = -sum;
                } else {
                    const s32 column = x >> 7;
                    s32 numTimes, light;
                    const u8* change;
                    CORNER_LIGHT(sum, corner, above)
                    CORNER_LIGHT(light, b, middle)
                    sum += 2 * light;
                    CORNER_LIGHT(light, c, below)
                    sum += light;
                }
                s32 shade = 2 * here;
                shade += sum;
                *out++ = (before + shade) >> 4;
                before = here;
                here = sum;
                columnsLeft--;
                const s32 on = columnsLeft == 0 ? 1 - size : 1;
                corner += on;
                b += on;
                c += on;
            }
            if (i < count - 2) {
                if (columnsLeft <= 0) columnsLeft += size;
                const s32 gap = (range[1].mFirst - range->mLast - 1) * 128 >> shift;
                s32 on = gap - 3;
                columnsLeft -= on;
                if (columnsLeft <= 0) on -= size;
                corner += on;
                b += on;
                c += on;
            }
            range++;
        }
        rows--;
        corner = second;
        second = third;
        third += rows == 0 ? (1 - size) * size : size;
    }
}

void HeightLevelShades(u8** shades, s32* widths, s32 level, s32 step, s32 shift, const HeightRange* ranges, s32 count, s32 z,
                       s32 endZ) {
    s32 left, rowsLeft, size;
    HeightCorner* corner;
    fn_7FCC8E64(&corner, &left, &rowsLeft, &size, level, (ranges->mFirst * 128 >> shift) - 1, (z >> shift) - 1);
    widths[3] = 0;
    const HeightRange* range = ranges;
    for (s32 k = 0; k < count; k += 2, range++) {
        widths[3] += ((range->mLast + 1) * 128 >> shift) + 3 - (range->mFirst * 128 >> shift);
    }
    shades[3] = gHeightTerrains.mShades + 2;
    HeightShades(corner, left, rowsLeft, size, shades[3] - 2, step, shift, ranges, count, z, endZ);
    if (level < gHeightTerrains.mLastLevel) {
        shift++;
        step *= 2;
        fn_7FCC8E64(&corner, &left, &rowsLeft, &size, level + 1, (ranges->mFirst * 128 >> shift) - 1, (z >> shift) - 1);
        widths[0] = 0;
        range = ranges;
        for (s32 k = 0; k < count; k += 2, range++) {
            widths[0] += ((range->mLast + 1) * 128 >> shift) + 3 - (range->mFirst * 128 >> shift);
        }
        widths[1] = widths[2] = widths[0];
        shades[0] = gHeightTerrains.mNextShades + 2;
        shades[1] = shades[0] + 1;
        shades[2] = shades[0] + widths[0];
        HeightShades(corner, left, rowsLeft, size, shades[0] - 2, step, shift, ranges, count, z, endZ);
    }
}

// Draws the squares of a level that lie in the ranges of one row of blocks. A corner of this level is kept as number 3; the
// next level's three around it are 0 to 2: that level's squares are twice as big, so those move on after every second square.
// The ground sinks with the square of the distance; from square to square two differences are added, in parts of 2^27.
void HeightLevelDraw(HeightDrawSquare draw, HeightDrawEdge drawEdge, HeightDrawInner drawInner, s32 level, s32 step,
                     const HeightRange* ranges, s32 row, s32 count, f32 sinkStart, f32 sinkScale) {
    s32 left[4], rowLeft[4], rowsLeft[4], sizes[4], widths[4];
    HeightCorner* corners[4];
    HeightCorner* rowCorners[4];
    u8* shades[4];
    u8* rowShades[4];
    s32 odd = 0;
    const s32 firstZ = row * 128;
    const s32 endZ = (row + 1) * 128;
    const f32 eyeX = gHeightWalk.mEye.x;
    const f32 eyeZ = gHeightWalk.mEye.z;
    const s32 shift = 7 - (gHeightTerrains.mLastLevel - level);

    HeightLevelShades(rowShades, widths, level, step, shift, ranges, count, firstZ, endZ);
    s32 x = ranges->mFirst * 128 >> shift;
    s32 z = firstZ >> shift;
    // Addresses as numbers: the compiler doesn't share these with the loop below.
    fn_7FCC8E64((HeightCorner**)(s32(rowCorners) + 12), (s32*)(s32(rowLeft) + 12), (s32*)(s32(rowsLeft) + 12),
                (s32*)(s32(sizes) + 12), level, x, z);
    if (level < gHeightTerrains.mLastLevel) {
        x >>= 1;
        z >>= 1;
        fn_7FCC8E64(&rowCorners[0], &rowLeft[0], &rowsLeft[0], &sizes[0], level + 1, x, z);
        fn_7FCC8E64(&rowCorners[1], &rowLeft[1], &rowsLeft[1], &sizes[1], level + 1, x + 1, z);
        fn_7FCC8E64(&rowCorners[2], &rowLeft[2], &rowsLeft[2], &sizes[2], level + 1, x, z + 1);
    }

    for (s32 top = firstZ; top <= endZ; top += step, odd ^= 2) {
        for (s32 i = 3; i >= 0; i--) {
            corners[i] = rowCorners[i];
            left[i] = rowLeft[i];
            shades[i] = rowShades[i];
        }
        const f32 square = sinkScale * f32(step * step);
        const f32 wayZ = f32(top) - eyeZ;
        const HeightRange* range = ranges;
        for (s32 i = 0; i < count; i += 2) {
            const s32 firstX = range->mFirst * 128;
            const s32 endX = (range->mLast + 1) * 128;
            const f32 wayX = f32(firstX) - eyeX;
            s32 sinkStep, sink;
            sink = 134217728.0f * (sinkScale * (wayX * wayX + wayZ * wayZ - sinkStart));
            sinkStep = 134217728.0f * (square + sinkScale * (f32(step) * (2.0f * wayX)));
            const s32 sinkStep2 = 268435456.0f * square;
            if (lbl_80093D9E && drawEdge) {
                const s32 squares = (endX - firstX >> level + 4) + 1;
                if (odd & 2) {
                    drawInner(firstX, top, squares, step, step, sink, sinkStep, sinkStep2, corners, sizes, left, shades);
                } else {
                    drawEdge(firstX, top, squares, step, (top - firstZ & 0x7F) == 0 ? top == firstZ ? -step : step : 0, sink,
                             sinkStep, sinkStep2, corners, sizes, left, shades);
                }
            } else {
                for (s32 at = firstX; at <= endX; at += step, odd ^= 1) {
                    draw(corners, shades, firstX, firstZ, at, top, step, odd, sink);
                    sink += sinkStep;
                    sinkStep += sinkStep2;
                    for (s32 k = 3; k >= (odd & 1 ? 0 : 3); k--) {
                        left[k]--;
                        corners[k] += left[k] == 0 ? 1 - sizes[k] : 1;
                        shades[k]++;
                    }
                }
                odd &= ~1;
            }
            if (i < count - 2) {
                for (s32 k = 3; k >= 0; k--) {
                    if (left[k] <= 0) left[k] += sizes[k];
                    const s32 gap = (range[1].mFirst - range->mLast - 1) * 128 >> shift;
                    s32 on = k == 3 ? gap - 1 : gap >> 1;
                    left[k] -= on;
                    if (left[k] <= 0) on -= sizes[k];
                    corners[k] += on;
                    shades[k] += k == 3 ? 2 : 3;        // the shades of a range go one corner further to both sides
                }
            }
            range++;
        }
        for (s32 i = 3; i >= (odd & 2 ? 0 : 3); i--) {
            rowsLeft[i]--;
            rowCorners[i] += rowsLeft[i] == 0 ? (1 - sizes[i]) * sizes[i] : sizes[i];
            rowShades[i] += widths[i];
        }
    }
}

// ---- The vertices of the blocks in sight, and drawing them

extern s16 lbl_80093D9C;        // the ground's height at the far end, in 128ths of a step: the bottom
extern bool lbl_80095FCC;
extern f32 lbl_80095FBC;

static void (*kDrawBlock[4])(u32 first, u32 stride) = {HeightDrawBlock8, HeightDrawBlock4, HeightDrawBlock2, HeightDrawBlock1};

#define MAX_RANGES 8

// Lays the corners of a row of blocks into the vertex buffer, first the runs to the left of the camera, from the last one on, then
// those to the right. Returns how many it took, or -1 if there is no room.
s32 HeightRowGround(HeightWalk::Runs* runs, s32 first, s32 level, s32 step, s32 squares) {
    s32 i, total, count;
    s32 ranges[2 * MAX_RANGES];
    count = total = 0;
    for (i = runs->mCount - 1; i >= runs->mStart; i--) {
        ranges[count++] = runs->mRuns[i].mLast + 1;
        ranges[count++] = runs->mRuns[i].mFirst;
        total += squares * (ranges[count - 1] + 1 - ranges[count - 2]) + 1;
    }
    runs->mRight = first + total;
    runs->mLeft = runs->mRight - (squares + 1);
    i = 0;
    if (count > 0) {
        const s32 last = ranges[count - 1];
        if (runs->mRuns[0].mFirst == last + 1) {
            i = 1;
            const s32 end = runs->mRuns[0].mLast - 1;
            ranges[count - 1] = end;
            total += squares * (end - last);
            runs->mRight--;
        }
    }
    for (; i < runs->mStart; i++) {
        ranges[count++] = runs->mRuns[i].mFirst;
        ranges[count++] = runs->mRuns[i].mLast - 1;
        total += squares * (ranges[count - 1] + 1 - ranges[count - 2]) + 1;
    }
    runs->mStride = total;
    const s32 size = total * (squares + 1);
    if (first + size >= gHeightTerrains.mMaxVertices) return -1;
    if (level == gHeightTerrains.mLastLevel) {
        HeightLevelDraw(HeightCornerLast, HeightRowLast, HeightRowLast, level, step, (const HeightRange*)ranges, runs->mRow, count,
                        gHeightTerrains.x06c_, gHeightTerrains.x070_);
    } else {
        HeightLevelDraw(HeightCornerNear, HeightRowOuter, HeightRowInner, level, step, (const HeightRange*)ranges, runs->mRow, count,
                        gHeightTerrains.mMorphStarts[level], gHeightTerrains.mMorphScales[level]);
    }
    return size;
}

s32 HeightRowWater(HeightWalk::Runs* runs, s32 first, s32 level, s32 step, s32 squares) {
    s32 i, total, count;
    s32 ranges[2 * MAX_RANGES];
    count = total = 0;
    for (i = runs->mOtherCount - 1; i >= runs->mOtherStart; i--) {
        ranges[count++] = runs->mOther[i].mLast + 1;
        ranges[count++] = runs->mOther[i].mFirst;
        total += squares * (ranges[count - 1] + 1 - ranges[count - 2]) + 1;
    }
    runs->mOtherRight = first + total;
    runs->mOtherLeft = runs->mOtherRight - (squares + 1);
    i = 0;
    if (count > 0) {
        const s32 last = ranges[count - 1];
        if (runs->mOther[0].mFirst == last + 1) {
            i = 1;
            const s32 end = runs->mOther[0].mLast - 1;
            ranges[count - 1] = end;
            total += squares * (end - last);
            runs->mOtherRight--;
        }
    }
    for (; i < runs->mOtherStart; i++) {
        ranges[count++] = runs->mOther[i].mFirst;
        ranges[count++] = runs->mOther[i].mLast - 1;
        total += squares * (ranges[count - 1] + 1 - ranges[count - 2]) + 1;
    }
    runs->mOtherStride = total;
    const s32 size = total * (squares + 1);
    if (first + size >= gHeightTerrains.mMaxVertices) return -1;
    if (level == gHeightTerrains.mLastLevel) {
        HeightLevelDraw(WaterCornerLast, WaterRowLast, WaterRowLast, level, step, (const HeightRange*)ranges, runs->mRow, count,
                        gHeightTerrains.x06c_, gHeightTerrains.x070_);
    } else {
        HeightLevelDraw(WaterCornerNear, WaterRowOuter, WaterRowInner, level, step, (const HeightRange*)ranges, runs->mRow, count,
                        gHeightTerrains.mMorphStarts[level], gHeightTerrains.mMorphScales[level]);
    }
    return size;
}

// Fills this frame's vertex buffer. The stores to the graphics chip go there meanwhile.
void HeightTerrainVertices(const HeightTerrain* terrain) {
    s32 level, step, squares, count;
    SAVE_QUANTIZERS
    SET_QUANTIZER(1, 0x0807, 0x0804)
    SET_QUANTIZER(2, 0x0707, 0x0807)
    SET_QUANTIZER(3, 0x0104, 0x0104)
    SET_QUANTIZER(4, 0x0106, 0x0106)
    SET_QUANTIZER(5, 0x0004, 0x0004)
    SET_QUANTIZER(6, 0x1005, 0x0707)
    SET_QUANTIZER(7, 0x0006, 0x0006)
    fn_80031A44(gHeightTerrains.mVertices);
    for (level = 0, count = 0; level <= gHeightTerrains.mLastLevel; level++) {
        squares = terrain->mBlockCells >> level;
        step = gHeightTerrains.mStep << level;
        for (HeightWalk::Runs* runs = gHeightWalk.mFirstRows[level]; runs < gHeightWalk.mRows[level]; runs++) {
            s32 size;
            if (runs->mCount > 0) {
                size = HeightRowGround(runs, count, level, step, squares);
                if (size >= 0)
                    count += size;
                else
                    gHeightWalk.mRows[level] = runs;
            }
            if (runs->mOtherCount > 0) {
                size = HeightRowWater(runs, count, level, step, squares);
                if (size >= 0)
                    count += size;
                else
                    gHeightWalk.mRows[level] = runs;
            }
        }
    }
    fn_80031B48();
    DCInvalidateRange(u32(gHeightTerrains.mVertices), count * HeightVertex::kSize);
    RESTORE_QUANTIZERS
}

#define FLUSH_GX() if (*(u32*)((u8*)gGx + 0x4F0)) fn_800330A4()

static inline void LightsOff() {
    if (gHeightTerrains.mLightsOn) {
        fn_7FD2F168();
        gHeightTerrains.mLightsOn = false;
    }
}

static inline f32 HalfHeight(const HeightBlock* block) { return 0.5f * (block->mHigh - block->mLow); }

// Turns on the lights that reach the ball around a block.
static inline void LightBlock(const HeightTerrain* terrain, s32 x, s32 z, const Mtx34* place, f32 radiusSq) {
    Vec3 center, at;
    const HeightBlock* block = &terrain->mBlocks[x + z * terrain->mColumns];
    center.x = x * 128 + 64;
    center.y = 0.0f;
    center.z = z * 128 + 64;
    const f32 half = HalfHeight(block);
    const f32 height = half * terrain->mCell.y;
    const f32 radius = fn_7FC8E954(radiusSq + height * height);
    center.y = block->mLow + half;
    fn_7FC8F9F0(&at, place, &center);
    fn_7FD2F26C(&at, radius);
    gHeightTerrains.mLightsOn = true;
}

#define IS_LIT(x, z) (gHeightTerrains.mLit[((x) >> 5) + (z) * gHeightTerrains.mLitWords] & (1 << ((x) & 31)))

// The water on one block, or what lies in its place off the map.
void HeightDrawWaterBlock(const HeightTerrain* terrain, s32 level, u32 first, u32 stride, s32 x, s32 z, const Mtx34* place,
                          f32 radiusSq) {
    if (x < 0 || z < 0 || x >= terrain->mColumns || z >= terrain->mRows) {
        LightsOff();
        FLUSH_GX();
        kDrawBlock[level](first, stride);
        return;
    }
    if (IS_LIT(x, z)) {
        LightBlock(terrain, x, z, place, radiusSq);
    } else {
        LightsOff();
    }
    FLUSH_GX();
    kDrawBlock[level](first, stride);
}

static inline void PutRow(f32 x, f32 y, f32 z, f32 move) {
    gGxFifo.mF32 = x;
    gGxFifo.mF32 = y;
    gGxFifo.mF32 = z;
    gGxFifo.mF32 = move;
}

// The matrix that lays a block's own picture on it goes out a row at a time. 1 / 64 of the picture is left at each side.
#define PICTURE_SCALE (0.96875f / 128.0f)
#define PICTURE_MOVE(n) ((2.0f + -0.96875f * f32((n) * 128)) / 128.0f)

void HeightDrawItem(const HeightItem* item, u32 look, const HeightTerrain* terrain, const Mtx34* place, f32 radiusSq) {
    const s32 x = item->mColumn;
    const s32 z = item->mRow;
    if (IS_LIT(x, z)) {
        LightBlock(terrain, x, z, place, radiusSq);
    } else {
        LightsOff();
    }
    if ((look & 3) >= 2) {
        const s32 picture = (gHeightTerrains.mPictures[x + z * terrain->mColumns] & 0xFFFF0000) >> 16;
        if (gHeightWalk.mLastRow == z) {
            gGxFifo.mU8 = 0x10;
            gGxFifo.mU32 = HeightMatrixId(terrain->mNumTextures) * 4 | 0x30000;
            const f32 moveX = PICTURE_MOVE(x);
            PutRow(PICTURE_SCALE, 0.0f, 0.0f, moveX);
        } else {
            gGxFifo.mU8 = 0x10;
            gGxFifo.mU32 = HeightMatrixId(terrain->mNumTextures) * 4 | 0x70000;
            const f32 moveX = PICTURE_MOVE(x);
            PutRow(PICTURE_SCALE, 0.0f, 0.0f, moveX);
            PutRow(0.0f, 0.0f, PICTURE_SCALE, PICTURE_MOVE(z));
            gHeightWalk.mLastRow = z;
        }
        if (gHeightWalk.mLastPicture != picture) {
            gGxFifo.mU8 = 0x61;
            gGxFifo.mU32 = (gHeightTerrains.mTextures[picture].mImage3 & 0xFFFFFF) | 0x94000000;
            gHeightWalk.mLastPicture = picture;
        }
    }
    FLUSH_GX();
    kDrawBlock[item->mLevel](item->mVertex, item->mStride);
}

// The matrix for the corners, 16 to a block's side, and how far the middle of a block is from its corners, squared.
#define GROUND_PLACE                                                                                                        \
    const f32 side = 64.0f * terrain->mCell.x / 16.0f;                                                                      \
    const f32 radiusSq = 2.0f * side * side;                                                                                \
    fn_7FC8FE8C(&place, terrain->mCell.x / 16.0f, terrain->mCell.y, terrain->mCell.z / 16.0f);                              \
    fn_7FC907C8(&place, &terrain->mPos);                                                                                    \
    fn_7FC90610(&place, &camera->mWorld, &place);

#define ADD_ITEM(x)                                                                                                         \
    bucket = &gHeightTerrains.mBuckets[first | gHeightTerrains.mLooks[x + row * terrain->mColumns]];                        \
    if (bucket->mFirst == 0) {                                                                                              \
        bucket->mFirst = count;                                                                                             \
    } else {                                                                                                                \
        gHeightTerrains.mItems[bucket->mLast].mNext = count;                                                                \
    }                                                                                                                       \
    bucket->mLast = count;                                                                                                  \
    item = &gHeightTerrains.mItems[count];                                                                                  \
    item->mLevel = level;                                                                                                   \
    item->mColumn = x;                                                                                                      \
    item->mRow = row;                                                                                                       \
    item->mVertex = vertex;                                                                                                 \
    item->mStride = runs->mStride;                                                                                          \
    item->mNext = 0;                                                                                                        \
    count++;

// Sorts the blocks in sight by their looks and draws them.
void HeightTerrainTiles(const Camera* camera, const HeightTerrain* terrain) {
    Mtx34 place;
    HeightBucket* bucket;
    HeightItem* item;
    s32 row, near, squares, x, vertex, i, level, count;
    for (long k = 0; k < HeightBucket::kNumLooks; k++) {
        gHeightTerrains.mBuckets[k].mFirst = 0;
        gHeightTerrains.mBuckets[k + HeightBucket::kNumLooks].mFirst = 0;
        gHeightTerrains.mBuckets[k + 2 * HeightBucket::kNumLooks].mFirst = 0;
    }
    gHeightTerrains.mLightsOn = false;
    count = 1;
    GROUND_PLACE
    for (level = 0; level <= gHeightTerrains.mLastLevel; level++) {
        squares = terrain->mBlockCells >> level;
        near = level <= 2 ? level : 2;
        const s32 first = near << 7;
        for (HeightWalk::Runs* runs = gHeightWalk.mFirstRows[level]; runs < gHeightWalk.mRows[level]; runs++) {
            row = runs->mRow;
            vertex = runs->mRight;
            for (i = 0; i < runs->mStart; i++, vertex++) {
                for (x = runs->mRuns[i].mFirst; x < runs->mRuns[i].mLast; x++, vertex += squares) {
                    ADD_ITEM(x)
                }
            }
            vertex = runs->mLeft;
            for (; i < runs->mCount; i++, vertex--) {
                for (x = runs->mRuns[i].mFirst; x > runs->mRuns[i].mLast; x--, vertex -= squares) {
                    ADD_ITEM(x)
                }
            }
        }
    }
    gHeightWalk.mLastPicture = -0x8000;
    gHeightWalk.mLastRow = -0x8000;
    for (i = 0; i < HeightBucket::kNumNear * HeightBucket::kNumLooks; i++) {
        bucket = &gHeightTerrains.mBuckets[i];
        if (bucket->mFirst == 0) continue;
        near = i >> 7;
        item = &gHeightTerrains.mItems[bucket->mFirst];
        HeightSetLook(terrain, item, bucket->mLook, near == 0, near >= 1, near == 1);
        while (item) {
            HeightDrawItem(item, bucket->mLook, terrain, &place, radiusSq);
            item = item->mNext ? &gHeightTerrains.mItems[item->mNext] : nullptr;
        }
    }
}

// A plane in the water's color far below the ground, so that no hole shows beyond the map. It lies deeper the higher the camera is.
void fn_7FCC0F24(const Camera* camera, const HeightTerrain* terrain) {
    if (gGame.mMission != kMissionKothlis || lbl_80095FCC) return;
    const Color white = {255, 255, 255, 255};
    MissionFogOff();
    Material material;
    MemClear(&material, sizeof(material));
    material.mKind = 1;
    material.mColor.r = terrain->mWater->mRed;
    material.mColor.g = terrain->mWater->mGreen;
    material.mColor.b = terrain->mWater->mBlue;
    material.mColor.a = 255;
    fn_7FD34A78();
    fn_7FD2F168();
    fn_7FD34F94(&material, reinterpret_cast<const GXColor*>(&white), 0, nullptr, 0, 0, 0.0f);
    fn_7FD34F20(3, true);
    fn_80032340(0, 9, 1, 4, 0);
    fn_80032340(0, 10, 0, 4, 0);
    const Mtx34* const place = &camera->mWorld;
    fn_8003785C(0);
    fn_8003777C(place, 0);
    fn_800377E8(place, 0);
    fn_800322F4();
    fn_80031E54(9, 1);
    fn_80031E54(10, 1);
    const f32 part = (280.0f + camera->mPlace.mPos.y) / 1780.0f;
    f32 depth = -600.0f * part + -128.5f * (1.0f - part);
    depth = AT_MOST(depth, -128.5f);
    const f32 border = terrain->mCell.x * f32(terrain->mBlockCells * 63);
    const f32 left = terrain->mPos.x - border;
    const f32 y = terrain->mPos.y + depth * terrain->mCell.y;
    const f32 front = terrain->mPos.z - border;
    const f32 width = 2.0f * border + terrain->mCell.x * f32(terrain->mColumns * terrain->mBlockCells);
    const f32 length = 2.0f * border + terrain->mCell.z * f32(terrain->mRows * terrain->mBlockCells);
    fn_80033130(0x80, 0, 4);
    GXPosition3f32(left, y, front);
    GXPosition3f32(0.0f, 1.0f, 0.0f);
    GXPosition3f32(left + width, y, front);
    GXPosition3f32(0.0f, 1.0f, 0.0f);
    GXPosition3f32(left + width, y, front + length);
    GXPosition3f32(0.0f, 1.0f, 0.0f);
    GXPosition3f32(left, y, front + length);
    GXPosition3f32(0.0f, 1.0f, 0.0f);
    MissionFogOn(1.0f);
}

// Draws the blocks of water in sight.
void HeightTerrainWater(const Camera* camera, const HeightTerrain* terrain) {
    Mtx34 place;
    s32 x, row, squares, i, level;
    gHeightTerrains.mLightsOn = false;
    GROUND_PLACE
    for (level = 0; level <= gHeightTerrains.mLastLevel; level++) {
        squares = terrain->mBlockCells >> level;
        for (HeightWalk::Runs* runs = gHeightWalk.mFirstRows[level]; runs < gHeightWalk.mRows[level]; runs++) {
            row = runs->mRow;
            s32 vertex = runs->mOtherRight;
            for (i = 0; i < runs->mOtherStart; i++, vertex++) {
                for (x = runs->mOther[i].mFirst; x < runs->mOther[i].mLast; x++, vertex += squares) {
                    HeightDrawWaterBlock(terrain, level, vertex, runs->mOtherStride, x, row, &place, radiusSq);
                }
            }
            vertex = runs->mOtherLeft;
            for (; i < runs->mOtherCount; i++, vertex--) {
                for (x = runs->mOther[i].mFirst; x > runs->mOther[i].mLast; x--, vertex -= squares) {
                    HeightDrawWaterBlock(terrain, level, vertex, runs->mOtherStride, x, row, &place, radiusSq);
                }
            }
        }
    }
}

// The renderer calls this for each light: the blocks around it, unless they lie below, are drawn with lights.
void fn_7FCC13E4(const Vec3* pos, f32 radius) {
    s32 firstX, firstZ, lastX, lastZ, high, word;
    Vec3 at, size, reach;
    s32 x, z;
    const HeightTerrain* const terrain = gHeightTerrains.mTerrains;
    reach.x = radius;
    reach.y = radius;
    reach.z = radius;
    fn_7FC8F9F0(&at, &terrain->mToGrid, pos);
    fn_7FC8FBEC(&size, &terrain->mToGrid, &reach);
    firstX = AT_LEAST(fn_7FC8F94C(at.x - size.x), 0);
    firstZ = AT_LEAST(fn_7FC8F94C(at.z - size.z), 0);
    lastX = AT_MOST(fn_7FC8F94C(at.x + size.x), terrain->mColumns - 1);
    lastZ = AT_MOST(fn_7FC8F94C(at.z + size.z), terrain->mRows - 1);
    for (z = firstZ; z <= lastZ; z++) {
        for (x = firstX; x <= lastX; x++) {
            high = terrain->mBlocks[x + z * terrain->mColumns].mHigh;
            if (high > at.y - size.y) {
                word = (x >> 5) + z * gHeightTerrains.mLitWords;
                gHeightTerrains.mLit[word] |= 1 << (x & 31);
            }
        }
    }
}

// Before a frame: no lights.
void fn_7FCC15DC(Camera* camera) {
    if (gHeightTerrains.mCount != 0) {
        MemClear(gHeightTerrains.mLit, gHeightTerrains.mLitWords * gHeightTerrains.mTerrains->mRows * 4);
        gHeightTerrains.x0a0_ = 0;
        gHeightTerrains.x088_ = 0;
    }
}

// Draws the ground.
void fn_7FCC163C(Camera* camera) {
    for (s32 i = 0; i < gHeightTerrains.mCount; i++) {
        const HeightTerrain* terrain = &gHeightTerrains.mTerrains[i];
        HeightTerrainView(camera->mPoints, terrain);
        fn_7FCC0F24(camera, terrain);
        fn_7FCC8E10(gHeightWalk.mVolume.mPoints);
        HeightTerrainSpans();
        HeightTerrainWalk(terrain);
        HeightTerrainVertices(terrain);
        fn_7FCC1888(camera);
        HeightTexturesStart(terrain);
        HeightTerrainTiles(camera, terrain);
        HeightTexturesEnd();
        if (gHeightTerrains.x088_ != 0) HeightDecalsDraw(terrain);
    }
}

// Then its water, and the next vertex buffer.
void fn_7FCC1704(Camera* camera) {
    for (s32 i = 0; i < gHeightTerrains.mCount; i++) {
        const HeightTerrain* terrain = &gHeightTerrains.mTerrains[i];
        if (terrain->mHasWater) {
            fn_7FCC1888(camera);
            WaterLookSet(terrain);
            Mtx34 normals = *fn_7FD33C40(lbl_80096200);
            normals.m[0][1] *= -1.0f;
            normals.m[1][1] *= -1.0f;
            normals.m[2][1] *= -1.0f;
            fn_800377E8(&normals, 0);
            HeightTerrainWater(camera, terrain);
            if (gHeightTerrains.x0a0_ > 0) HeightWaterDecalsDraw(terrain);
            fn_7FD34C0C();
        }
        gHeightTerrains.mVertices += gHeightTerrains.mMaxVertices;
        if (gHeightTerrains.mVertices == gHeightTerrains.mBuffers + 3 * gHeightTerrains.mMaxVertices) {
            gHeightTerrains.mVertices = gHeightTerrains.mBuffers;
        }
    }
}

#define LOOSE_VERTEX(x, y, z)       \
    GXPosition3s16(x, y, z);        \
    GXNormal3s8(0, 127, 0);         \
    GXNormal3s8(127, 0, 0);         \
    GXNormal3s8(0, 0, 127);

// Sets up drawing blocks out of the vertex buffer: the matrices and where the chip finds the vertices.
void fn_7FCC1888(const Camera* camera) {
    Mtx34 place, scale, normals;
    fn_7FC8FE8C(&scale, gHeightTerrains.mTerrains->mCell.x / 16.0f, gHeightTerrains.mTerrains->mCell.y / 128.0f,
                gHeightTerrains.mTerrains->mCell.z / 16.0f);
    fn_7FC907C8(&scale, &gHeightTerrains.mTerrains->mPos);
    fn_7FC90610(&place, &camera->mWorld, &scale);
    fn_80032340(0, 9, 1, 3, 0);
    fn_80032340(0, 10, 0, 1, 7);
    fn_80032340(0, 11, 1, 5, 0);
    fn_80032340(0, 12, 1, 5, 0);
    fn_80032340(1, 9, 1, 3, 0);
    fn_80032340(1, 25, 1, 1, 7);
    fn_8003785C(0);
    fn_8003777C(&place, 0);
    normals = camera->mWorld;
    fn_7FC9077C(&normals, lbl_80095FBC * HeightNormalScale());
    fn_800377E8(&normals, 0);

    // A triangle that nobody sees, for the binormals and tangents that the vertices lack: the chip keeps the last ones.
    fn_800322F4();
    fn_80031E54(9, 1);
    fn_80031E54(25, 1);
    fn_800333A4(3);
    fn_80033130(0x90, 1, 3);
    LOOSE_VERTEX(0, 0, 0)
    LOOSE_VERTEX(0, 10, 0)
    LOOSE_VERTEX(10, 10, 0)

    fn_800322F4();
    fn_80031E54(9, 3);
    fn_80031E54(10, 3);
    fn_80031E54(11, 3);
    fn_80031E54(12, 3);
    const u8* const vertices = gHeightTerrains.mVertices->mData;
    fn_80032738(9, vertices, HeightVertex::kSize);
    fn_80032738(11, vertices + 4, HeightVertex::kSize);
    fn_80032738(12, vertices + 3, HeightVertex::kSize);
    fn_80032738(10, vertices + 8, HeightVertex::kSize);
    fn_800333A4(1);
}

// Draws a block of any level by itself, clipped.
void fn_7FCC1B8C(const HeightTerrain* terrain, s32 level, s32 column, s32 row, s32 first, s32 stride) {
    s32 firstZ;
    s32 firstX;
    s32 lastX;
    s32 endZ;
    s32 z;
    s32 step;
    s32 count;
    firstX = column * 128;
    count = terrain->mBlockCells >> level;
    count = (count + 1) * 2;
    lastX = firstX + 128;
    firstZ = row * 128;
    endZ = firstZ + 128;
    step = gHeightTerrains.mStep << level;
    fn_80037BB4(0);
    for (z = firstZ; z < endZ; z += step, first += stride) {
        fn_80033130(0x98, 0, count);
        u16 a = u16(first);
        u16 b = a + stride;
        for (s32 x = firstX; x <= lastX; x += step) {
            gGxFifo.mU16 = a;
            gGxFifo.mU16 = a;
            gGxFifo.mU16 = a;
            a++;
            gGxFifo.mU16 = b;
            gGxFifo.mU16 = b;
            gGxFifo.mU16 = b;
            b++;
        }
    }
}

// Which vertices a block has got in this frame; false if it isn't drawn.
static inline bool FindBlock(const HeightTerrain* terrain, s32 x, s32 z, s32* level, s32* vertex, s32* stride) {
    const s32 below = z - gHeightWalk.mRow;
    const s32 span = gHeightWalk.mCameraSpan + below;
    if (span < gHeightWalk.mFirstSpan || span > gHeightWalk.mLastSpan || x < gHeightWalk.mSpans[span].mFirst ||
        x > gHeightWalk.mSpans[span].mLast)
        return false;
    const s32 right = x - gHeightWalk.mColumn;
    for (*level = 0; *level <= gHeightTerrains.mLastLevel; (*level)++) {
        const HeightWalk::Runs* low = below > 0 ? gHeightWalk.mMiddleRows[*level] : gHeightWalk.mFirstRows[*level];
        const HeightWalk::Runs* high = below > 0 ? gHeightWalk.mRows[*level] : gHeightWalk.mMiddleRows[*level];
        const HeightWalk::Runs* runs;
        while (low < high) {
            runs = low + ((high - low) >> 1);
            if (z == runs->mRow) goto found;
            if (below > 0 ? z > runs->mRow : z < runs->mRow)
                low = runs + 1;
            else
                high = runs;
        }
        continue;
    found:
        const s32 squares = terrain->mBlockCells >> *level;
        if (right >= 0) {
            if (runs->mStart == 0 || x >= runs->mRuns[runs->mStart - 1].mLast) continue;
            *vertex = runs->mRight;
            for (s32 i = 0; i < runs->mStart; i++) {
                if (x < runs->mRuns[i].mFirst) return false;
                if (x < runs->mRuns[i].mLast) {
                    *stride = runs->mStride;
                    *vertex += squares * (x - runs->mRuns[i].mFirst);
                    return true;
                }
                *vertex += squares * (runs->mRuns[i].mLast - runs->mRuns[i].mFirst) + 1;
            }
        } else {
            if (runs->mCount == runs->mStart || x <= runs->mRuns[runs->mCount - 1].mLast) continue;
            *vertex = runs->mLeft;
            for (s32 i = runs->mStart; i < runs->mCount; i++) {
                if (x > runs->mRuns[i].mFirst) return false;
                if (x > runs->mRuns[i].mLast) {
                    *stride = runs->mStride;
                    *vertex -= squares * (runs->mRuns[i].mFirst - x);
                    return true;
                }
                *vertex -= squares * (runs->mRuns[i].mFirst - runs->mRuns[i].mLast) + 1;
            }
        }
    }
    return false;
}

// Draws the ground around a place once more, for a mark on it.
void fn_7FCC1C6C(const Vec3* pos, f32 radius) {
    s32 firstX, firstZ, lastX, lastZ;
    Vec3 at, size;
    s32 x, z;
    const HeightTerrain* const terrain = gHeightTerrains.mTerrains;
    size.x = radius;
    size.y = radius;
    size.z = radius;
    fn_7FC8FBEC(&size, &terrain->mToGrid, &size);
    fn_7FC8F9F0(&at, &terrain->mToGrid, pos);
    firstX = AT_LEAST(fn_7FC8F94C(at.x - size.x), 0);
    firstZ = AT_LEAST(fn_7FC8F94C(at.z - size.z), 0);
    lastX = AT_MOST(fn_7FC8F94C(at.x + size.x), terrain->mColumns - 1);
    lastZ = AT_MOST(fn_7FC8F94C(at.z + size.z), terrain->mRows - 1);
    for (z = firstZ; z <= lastZ; z++) {
        for (x = firstX; x <= lastX; x++) {
            s32 level, vertex, stride;
            if (FindBlock(terrain, x, z, &level, &vertex, &stride)) fn_7FCC1B8C(terrain, level, x, z, vertex, stride);
        }
    }
}


// The squares of a block of level 0, 1, 2 or 3, given its first corner and how many corners a row of blocks has. A corner is
// four indices, which are all the same: they go out as two words.
static inline void DrawStrips(u32 first, u32 stride, s32 squares) {
    first = first << 16 | (first & 0xFFFF);
    stride = stride << 16 | (stride & 0xFFFF);
    for (s32 row = 0; row < squares; row++) {
        u32 near = first;
        u32 far = first + stride;
        gGxFifo.mU8 = 0x98;
        gGxFifo.mU16 = (squares + 1) * 2;
        for (s32 i = 0; i <= squares; i++) {
            gGxFifo.mU32 = near;
            gGxFifo.mU32 = near;
            near += 0x10001;
            gGxFifo.mU32 = far;
            gGxFifo.mU32 = far;
            far += 0x10001;
        }
        first += stride;
    }
}

void HeightDrawBlock8(u32 first, u32 stride) { DrawStrips(first, stride, 8); }
void HeightDrawBlock4(u32 first, u32 stride) { DrawStrips(first, stride, 4); }
void HeightDrawBlock2(u32 first, u32 stride) { DrawStrips(first, stride, 2); }
void HeightDrawBlock1(u32 first, u32 stride) { DrawStrips(first, stride, 1); }

// ---- The corners. Up to kMorphed a corner of one level moves to where the next one's ground is: to the nearest corner of that, or
// between two. In the last level all of them move to the bottom.

enum { kMorphed = 0x8000000 };

#define PUT_VERTEX(x, height, z, shade, alpha, nx, ny, nz)              \
    gGxFifo.mU32 = (x) << 16 | ((height) & 0xFFFF);                     \
    gGxFifo.mU32 = (z) << 16 | (shade) << 8 | (alpha);                  \
    gGxFifo.mU16 = (nx) << 8 | ((ny) & 0xFF);                           \
    gGxFifo.mS8 = nz;

void HeightCornerLast(HeightCorner* const* corners, u8* const* shades, s32 left, s32 top, s32 x, s32 z, s32 step, s32 odd,
                      s32 morph) {
    const HeightCorner* const corner = corners[3];
    const u8 shade = *shades[3];
    s32 height = corner->mHeight << 7;
    if (morph > 0) {
        if (morph < kMorphed) {
            morph >>= 11;
            morph = u32(morph * morph) >> 16;
            height += morph * (lbl_80093D9C - height) >> 16;
        } else {
            height = lbl_80093D9C;
        }
    }
    PUT_VERTEX(x, height, z, shade, 0xFF, corner->mNormal[0], corner->mNormal[1], corner->mNormal[2])
}

struct CornerNormal {
    s32 mX;
    s32 mY;
    s32 mZ;
};

#define READ_NORMAL(normal, corner)         \
    normal.mX = (corner)->mNormal[0];       \
    normal.mY = (corner)->mNormal[1];       \
    normal.mZ = (corner)->mNormal[2];

#define COPY_GROUND(from)               \
    height = from##Height;              \
    shade = from##Shade;                \
    normal.mX = from##Normal.mX;        \
    normal.mY = from##Normal.mY;        \
    normal.mZ = from##Normal.mZ;

// Heights are in 128ths of a step here and for the water.
void HeightCornerNear(HeightCorner* const* corners, u8* const* shades, s32 left, s32 top, s32 x, s32 z, s32 step, s32 odd,
                      s32 morph) {
    CornerNormal aNormal;
    s32 aHeight, aShade;
    s32 part = morph;
    CornerNormal toNormal;
    s32 toHeight, toShade;
    CornerNormal normal;
    s32 height, shade;
    CornerNormal bNormal;
    s32 bHeight, bShade;
    if (part < kMorphed) {
        const HeightCorner* const corner = corners[3];
        height = corner->mHeight << 7;
        shade = *shades[3];
        READ_NORMAL(normal, corner)
        if (part <= 0) {
            part = 0;
            goto put;
        }
    }
    if (odd == 0) {
        const HeightCorner* const to = corners[0];
        toHeight = to->mHeight << 7;
        toShade = *shades[0];
        READ_NORMAL(toNormal, to)
    } else {
        s32 half = odd >> 1;
        const s32 first = odd & half;
        half++;
        const HeightCorner* const a = corners[first];
        aHeight = a->mHeight << 7;
        READ_NORMAL(aNormal, a)
        aShade = *shades[first];
        const HeightCorner* const b = corners[half];
        bHeight = b->mHeight << 7;
        bShade = *shades[half];
        READ_NORMAL(bNormal, b)
        toNormal.mX = (aNormal.mX + bNormal.mX) >> 1;
        toNormal.mY = (aNormal.mY + bNormal.mY) >> 1;
        toNormal.mZ = (aNormal.mZ + bNormal.mZ) >> 1;
        toShade = (aShade + bShade) >> 1;
        toHeight = (bHeight + aHeight) >> 1;
    }
    if (part >= kMorphed) {
        part = 0xFF00;
        if ((x - left & 0x7F) == 0 && odd == 2) {
            if (x == left) {
                COPY_GROUND(a)
                z -= step;
            } else {
                COPY_GROUND(b)
                z += step;
            }
        } else if ((z - top & 0x7F) == 0 && odd == 1) {
            if (z == top) {
                COPY_GROUND(a)
                x -= step;
            } else {
                COPY_GROUND(b)
                x += step;
            }
        } else {
            COPY_GROUND(to)
        }
    } else {
        part >>= 11;
        height += part * (toHeight - height) >> 16;
        shade += part * (toShade - shade) >> 16;
        normal.mX += part * (toNormal.mX - normal.mX) >> 16;
        normal.mY += part * (toNormal.mY - normal.mY) >> 16;
        normal.mZ += part * (toNormal.mZ - normal.mZ) >> 16;
    }
put:
    PUT_VERTEX(x, height, z, shade, 0xFF - (part >> 8), normal.mX, normal.mY, normal.mZ)
}

// The water's height at a corner, in 128ths of a step.
static inline s32 WaveIndex(s32 x, s32 z) {
    return gHeightTerrains.mWavePlaces[(z & 0xF0) | (x >> 4 & 0xF)] ^ gHeightTerrains.mWaveBlocks[(z & 0xF00) >> 4 | (x >> 8 & 0xF)];
}
static inline s32 Wave(s32 x, s32 z) { return gHeightTerrains.mWaves[gHeightWalk.mWaterTime + (WaveIndex(x, z) >> 1)]; }

static inline s32 WaterAlpha(s32 depth) {
    if (depth <= 0) return 0;
    if (depth >= gHeightWalk.x20c_) return 0xFF;
    return depth * gHeightWalk.x208_ >> 16;
}

// The same for the corners around one, where the index is shifted without a sign.
static inline s32 WaveNear(s32 x, s32 z) {
    const u16 place = gHeightTerrains.mWavePlaces[(z & 0xF0) | (x >> 4 & 0xF)];
    const u16 block = gHeightTerrains.mWaveBlocks[(z & 0xF00) >> 4 | (x >> 8 & 0xF)];
    return gHeightTerrains.mWaves[gHeightWalk.mWaterTime + (u32(place ^ block) >> 1)];
}

// The water's normals are kept as (-the way, the falls in x and z over it).
static inline void WaveNormal(CornerNormal* out, s32 x, s32 z, s32 way) {
    const s32 far = z + way;
    const s32 near = z - way;
    const s32 right = x + way;
    const s32 left = x - way;
    out->mX = -way;
    out->mY = (WaveNear(left, z) - WaveNear(right, z)) >> 1;
    out->mZ = (WaveNear(x, near) - WaveNear(x, far)) >> 1;
}

void WaterCornerLast(HeightCorner* const* corners, u8* const* shades, s32 left, s32 top, s32 x, s32 z, s32 step, s32 odd,
                     s32 morph) {
    s32 ground, height, shade, alpha;
    CornerNormal normal;
    const HeightCorner* const corner = corners[3];
    shade = *shades[3];
    height = Wave(x, z);
    WaveNormal(&normal, x, z, step);
    ground = corner->mHeight << 7;
    if (morph > 0) {
        if (morph < kMorphed) {
            morph >>= 11;
            morph = u32(morph * morph) >> 16;
            ground += morph * (lbl_80093D9C - ground) >> 16;
            height += morph * (lbl_80093D9C - height) >> 16;
        } else {
            ground = lbl_80093D9C;
            height = ground;
        }
    }
    alpha = WaterAlpha(height - ground);
    PUT_VERTEX(x, height, z, shade, alpha, normal.mX, normal.mY, normal.mZ)
}

// How far the two corners between which this one lies are from it in z.
#define SIDE(odd) ((odd) >= 2 ? step : 0)

#define COPY_WATER(from)                \
    ground = from##Ground;              \
    height = from##Height;              \
    shade = from##Shade;                \
    normal.mX = from##Normal.mX;        \
    normal.mY = from##Normal.mY;        \
    normal.mZ = from##Normal.mZ;

void WaterCornerNear(HeightCorner* const* corners, u8* const* shades, s32 left, s32 top, s32 x, s32 z, s32 step, s32 odd,
                     s32 morph) {
    s32 ground, height, shade, alpha;
    s32 toGround, toHeight, toShade;
    s32 aGround, aHeight, aShade;
    s32 bGround, bHeight, bShade;
    CornerNormal normal, toNormal, aNormal, bNormal;
    const s32 here = Wave(x, z);
    if (morph < kMorphed) {
        ground = corners[3]->mHeight << 7;
        shade = *shades[3];
        height = here;
        WaveNormal(&normal, x, z, step);
        if (morph <= 0) goto put;
    }
    if (odd == 0) {
        toGround = corners[0]->mHeight << 7;
        toShade = *shades[0];
        toHeight = here;
        WaveNormal(&toNormal, x, z, step * 2);
    } else {
        const s32 half = odd >> 1;
        const s32 first = odd & half;
        const s32 second = half + 1;
        aHeight = Wave(x + step * (odd - 2), z - SIDE(odd));
        bHeight = Wave(x - step * (odd - 2), z + SIDE(odd));
        aGround = corners[first]->mHeight << 7;
        aShade = *shades[first];
        WaveNormal(&aNormal, x + step * (odd - 2), z - SIDE(odd), step * 2);
        bGround = corners[second]->mHeight << 7;
        bShade = *shades[second];
        WaveNormal(&bNormal, x - step * (odd - 2), z + SIDE(odd), step * 2);
        toNormal.mX = (aNormal.mX + bNormal.mX) >> 1;
        toNormal.mY = (aNormal.mY + bNormal.mY) >> 1;
        toNormal.mZ = (aNormal.mZ + bNormal.mZ) >> 1;
        toGround = (aGround + bGround) >> 1;
        toHeight = (aHeight + bHeight) >> 1;
        toShade = (aShade + bShade) >> 1;
    }
    if (morph >= kMorphed) {
        if ((x - left & 0x7F) == 0 && odd == 2) {
            if (x == left) {
                COPY_WATER(a)
                z -= step;
            } else {
                COPY_WATER(b)
                z += step;
            }
        } else if ((z - top & 0x7F) == 0 && odd == 1) {
            if (z == top) {
                COPY_WATER(a)
                x -= step;
            } else {
                COPY_WATER(b)
                x += step;
            }
        } else {
            COPY_WATER(to)
        }
    } else {
        morph >>= 11;
        ground += morph * (toGround - ground) >> 16;
        height += morph * (toHeight - height) >> 16;
        shade += morph * (toShade - shade) >> 16;
        normal.mX += morph * (toNormal.mX - normal.mX) >> 16;
        normal.mY += morph * (toNormal.mY - normal.mY) >> 16;
        normal.mZ += morph * (toNormal.mZ - normal.mZ) >> 16;
    }
put:
    alpha = WaterAlpha(height - ground);
    PUT_VERTEX(x, height, z, shade, alpha, normal.mX, normal.mY, normal.mZ)
}

// ---- The same for a range of squares at once. All of this was paired-single assembly in the original.

struct Corner {
    f32 mHeight;                    // in steps of height
    f32 mShade;                     // these two to 255
    f32 mAlpha;
    f32 mNormal[3];
};

// As the chip stores a float in a smaller type.
static inline s32 Quantize(f32 x, s32 low, s32 high) {
    if (!(x >= f32(low))) return low;
    return x > f32(high) ? high : s32(x);
}

static inline f32 Mix(f32 from, f32 to, f32 part) {
#ifndef __MWERKS__
#pragma clang fp contract(on)
#endif
    return (to - from) * part + from;
}

static inline f32 MorphPart(s32 morph) { return f32(u16(morph >> 11)) / 65536.0f; }

static inline void MixCorner(Corner* out, const Corner* to, s32 morph) {
    const f32 part = MorphPart(morph);
    out->mHeight = Mix(out->mHeight, to->mHeight, part);
    out->mShade = Mix(out->mShade, to->mShade, part);
    out->mAlpha = Mix(out->mAlpha, to->mAlpha, part);
    out->mNormal[0] = Mix(out->mNormal[0], to->mNormal[0], part);
    out->mNormal[1] = Mix(out->mNormal[1], to->mNormal[1], part);
    out->mNormal[2] = Mix(out->mNormal[2], to->mNormal[2], part);
}

// Halfway between two.
static inline void MiddleCorner(Corner* out, const Corner* a, const Corner* b) {
    out->mHeight = 0.5f * a->mHeight + 0.5f * b->mHeight;
    out->mShade = 0.5f * a->mShade + 0.5f * b->mShade;
    out->mAlpha = 0.5f * a->mAlpha + 0.5f * b->mAlpha;
    out->mNormal[0] = 0.5f * a->mNormal[0] + 0.5f * b->mNormal[0];
    out->mNormal[1] = 0.5f * a->mNormal[1] + 0.5f * b->mNormal[1];
    out->mNormal[2] = 0.5f * a->mNormal[2] + 0.5f * b->mNormal[2];
}

// Two bytes that go out as a pair.
static inline void PutPair(s32 a, s32 b) {
    volatile u8* const fifo = &gGxFifo.mU8;
    fifo[0] = a;
    fifo[1] = b;
}

static inline void PutNormal(const Corner* corner) {
    gGxFifo.mU8 = Quantize(corner->mNormal[0], -0x80, 0x7F);
    PutPair(Quantize(corner->mNormal[1], -0x80, 0x7F), Quantize(corner->mNormal[2], -0x80, 0x7F));
}

static inline void PutGround(s32 x, s32 z, const Corner* corner) {
    gGxFifo.mU16 = x;
    gGxFifo.mU16 = Quantize(128.0f * corner->mHeight, -0x8000, 0x7FFF);
    gGxFifo.mU16 = z;
    gGxFifo.mU8 = Quantize(corner->mShade, 0, 0xFF);
    gGxFifo.mU8 = Quantize(corner->mAlpha, 0, 0xFF);
    PutNormal(corner);
}

static inline void PutWater(s32 x, s32 z, const Corner* corner) {
    gGxFifo.mU16 = x;
    gGxFifo.mU16 = Quantize(128.0f * corner->mHeight, -0x8000, 0x7FFF);
    gGxFifo.mU16 = z;
    PutPair(Quantize(corner->mShade, 0, 0xFF), Quantize(corner->mAlpha, 0, 0xFF));
    PutNormal(corner);
}

// alpha: 256 for a corner of its own level, 0 for one of the next.
static inline void GroundCorner(Corner* out, const HeightCorner* corner, const u8* shade, f32 alpha) {
    out->mHeight = corner->mHeight;
    out->mShade = *shade;
    out->mAlpha = alpha;
    out->mNormal[0] = corner->mNormal[0];
    out->mNormal[1] = corner->mNormal[1];
    out->mNormal[2] = corner->mNormal[2];
}

// The waves here, and what serves as their height for the normals: a byte 512 entries further on.
static inline const s16* WavePlace(s32 x, s32 z) {
    return reinterpret_cast<const s16*>(reinterpret_cast<const u8*>(gHeightTerrains.mWaves + gHeightWalk.mWaterTime) + WaveIndex(x, z));
}
static inline f32 WaveSlope(s32 x, s32 z) { return *reinterpret_cast<const s8*>(WavePlace(x, z) + 0x200); }

static inline void WaterCorner(Corner* out, s32 x, s32 z, s32 way, const HeightCorner* corner, const u8* shade) {
    out->mHeight = *WavePlace(x, z) / 128.0f;
    out->mShade = *shade;
    out->mAlpha = (out->mHeight - corner->mHeight) * gHeightWalk.x204_;
    out->mNormal[1] = WaveSlope(x - way, z) - WaveSlope(x + way, z);
    out->mNormal[2] = WaveSlope(x, z - way) - WaveSlope(x, z + way);
}

// How far on the current row of a level is: a corner, its shade, and how many corners are left before the row starts again.
struct RowPlace {
    const HeightCorner* mCorner;
    const u8* mShade;
    s32 mLeft;
    s32 mSize;

    void Start(HeightCorner** corners, const s32* sizes, const s32* left, u8** shades, s32 n) {
        mCorner = corners[n];
        mShade = shades[n];
        mLeft = left[n];
        mSize = sizes[n];
    }
    void Next() {
        mCorner++;
        mShade++;
        mLeft--;
    }
    void NextAround() {
        Next();
        if (mLeft == 0) mCorner -= mSize;
    }
};

#define KEEP(place, n)                                          \
    corners[n] = const_cast<HeightCorner*>(place.mCorner);      \
    shades[n] = const_cast<u8*>(place.mShade);                  \
    left[n] = place.mLeft;

#define NEXT_MORPH          \
    x += step;              \
    morph += morphStep;     \
    morphStep += morphStep2;

// A row of the last level. x and z are in 128ths of a block.
void HeightRowLast(s32 x, s32 z, s32 count, s32 step, s32 stepZ, s32 morph, s32 morphStep, s32 morphStep2, HeightCorner** corners,
                   s32* sizes, s32* left, u8** shades) {
    RowPlace own;
    own.Start(corners, sizes, left, shades, 3);
    do {
        const HeightCorner* const corner = own.mCorner;
        f32 height = corner->mHeight;
        if (morph > 0) {
            f32 part = MorphPart(morph);
            part *= part;
            height = Mix(height, -256.0f, part);
        }
        gGxFifo.mU16 = x;
        gGxFifo.mU16 = Quantize(128.0f * height, -0x8000, 0x7FFF);
        gGxFifo.mU16 = z;
        gGxFifo.mU16 = *own.mShade << 8 | 0xFF;
        gGxFifo.mU8 = corner->mNormal[0];
        PutPair(corner->mNormal[1], corner->mNormal[2]);
        NEXT_MORPH
        own.NextAround();
    } while (--count);
    KEEP(own, 3)
}

// A row that the next level has as well: every other corner has one of its own there. Where the row is the edge of its block, side
// is a step to the left or the right for the others.
void HeightRowOuter(s32 x, s32 z, s32 count, s32 step, s32 side, s32 morph, s32 morphStep, s32 morphStep2, HeightCorner** corners,
                s32* sizes, s32* left, u8** shades) {
    RowPlace own, next;
    Corner corner, a, b, to;
    own.Start(corners, sizes, left, shades, 3);
    next.Start(corners, sizes, left, shades, 1);
    const HeightCorner* to0 = corners[0];
    const u8* shade0 = shades[0];
    for (s32 i = 0; i <= count >> 1; i++) {
        GroundCorner(&a, to0, shade0, 0.0f);
        if (morph >= kMorphed) {
            corner = a;
        } else {
            GroundCorner(&corner, own.mCorner, own.mShade, 256.0f);
            if (morph > 0) MixCorner(&corner, &a, morph);
        }
        PutGround(x, z, &corner);
        own.Next();
        if (i == count >> 1) break;
        NEXT_MORPH

        GroundCorner(&b, next.mCorner, next.mShade, 0.0f);
        MiddleCorner(&to, &a, &b);
        if (morph >= kMorphed) {
            PutGround(x + side, z, side == 0 ? &to : side > 0 ? &b : &a);
        } else {
            GroundCorner(&corner, own.mCorner, own.mShade, 256.0f);
            if (morph > 0) MixCorner(&corner, &to, morph);
            PutGround(x, z, &corner);
        }
        NEXT_MORPH
        to0 = next.mCorner;
        shade0++;
        next.NextAround();
        own.NextAround();
    }
    corners[0] = const_cast<HeightCorner*>(to0);
    shades[0] = const_cast<u8*>(shade0);
    KEEP(next, 1)
    KEEP(own, 3)
}

// A row between two of the next level.
void HeightRowInner(s32 x, s32 z, s32 count, s32 step, s32 stepZ, s32 morph, s32 morphStep, s32 morphStep2, HeightCorner** corners,
                 s32* sizes, s32* left, u8** shades) {
    RowPlace own, above, below;
    Corner corner, a, b, to;
    own.Start(corners, sizes, left, shades, 3);
    above.Start(corners, sizes, left, shades, 0);
    below.Start(corners, sizes, left, shades, 2);
    below.mSize = above.mSize;
    const s32 last = count >> 1;
    for (s32 i = 0; i <= last; i++) {
        GroundCorner(&a, above.mCorner, above.mShade, 0.0f);
        GroundCorner(&b, below.mCorner, below.mShade, 0.0f);
        MiddleCorner(&to, &a, &b);
        if (morph >= kMorphed) {
            if (i == 0)
                PutGround(x, z - stepZ, &a);
            else if (i == last)
                PutGround(x, z + stepZ, &b);
            else
                PutGround(x, z, &to);
        } else {
            GroundCorner(&corner, own.mCorner, own.mShade, 256.0f);
            if (morph > 0) MixCorner(&corner, &to, morph);
            PutGround(x, z, &corner);
        }
        own.Next();
        if (i == last) break;
        NEXT_MORPH
        above.NextAround();

        GroundCorner(&a, above.mCorner, above.mShade, 0.0f);
        MiddleCorner(&to, &a, &b);
        if (morph >= kMorphed) {
            corner = to;
        } else {
            GroundCorner(&corner, own.mCorner, own.mShade, 256.0f);
            if (morph > 0) MixCorner(&corner, &to, morph);
        }
        PutGround(x, z, &corner);
        NEXT_MORPH
        below.NextAround();
        own.NextAround();
    }
    KEEP(above, 0)
    KEEP(below, 2)
    KEEP(own, 3)
}

void WaterRowLast(s32 x, s32 z, s32 count, s32 step, s32 stepZ, s32 morph, s32 morphStep, s32 morphStep2, HeightCorner** corners,
                  s32* sizes, s32* left, u8** shades) {
    RowPlace own;
    Corner corner;
    own.Start(corners, sizes, left, shades, 3);
    corner.mNormal[0] = s8(-step);
    do {
        WaterCorner(&corner, x, z, step, own.mCorner, own.mShade);
        if (morph > 0) {
            f32 part = MorphPart(morph);
            part *= part;
            corner.mHeight = Mix(corner.mHeight, -256.0f, part);
        }
        PutWater(x, z, &corner);
        NEXT_MORPH
        own.NextAround();
    } while (--count);
    KEEP(own, 3)
}

void WaterRowOuter(s32 x, s32 z, s32 count, s32 step, s32 side, s32 morph, s32 morphStep, s32 morphStep2, HeightCorner** corners,
               s32* sizes, s32* left, u8** shades) {
    RowPlace own, next;
    Corner corner, a, b, to;
    const s32 wide = step + step;
    own.Start(corners, sizes, left, shades, 3);
    next.Start(corners, sizes, left, shades, 1);
    const HeightCorner* to0 = corners[0];
    const u8* shade0 = shades[0];
    const f32 way = s8(-step);
    a.mNormal[0] = b.mNormal[0] = way + way;
    for (s32 i = 0; i <= count >> 1; i++) {
        WaterCorner(&a, x, z, wide, to0, shade0);
        if (morph >= kMorphed) {
            corner = a;
        } else {
            corner.mNormal[0] = way;
            WaterCorner(&corner, x, z, step, own.mCorner, own.mShade);
            if (morph > 0) MixCorner(&corner, &a, morph);
        }
        PutWater(x, z, &corner);
        own.Next();
        if (i == count >> 1) break;
        NEXT_MORPH

        WaterCorner(&a, x - step, z, wide, to0, shade0);
        WaterCorner(&b, x + step, z, wide, next.mCorner, next.mShade);
        MiddleCorner(&to, &a, &b);
        if (morph >= kMorphed) {
            PutWater(x + side, z, side == 0 ? &to : side > 0 ? &b : &a);
        } else {
            corner.mNormal[0] = way;
            WaterCorner(&corner, x, z, step, own.mCorner, own.mShade);
            if (morph > 0) MixCorner(&corner, &to, morph);
            PutWater(x, z, &corner);
        }
        NEXT_MORPH
        to0 = next.mCorner;
        shade0++;
        next.NextAround();
        own.NextAround();
    }
    corners[0] = const_cast<HeightCorner*>(to0);
    shades[0] = const_cast<u8*>(shade0);
    KEEP(next, 1)
    KEEP(own, 3)
}

void WaterRowInner(s32 x, s32 z, s32 count, s32 step, s32 stepZ, s32 morph, s32 morphStep, s32 morphStep2, HeightCorner** corners,
                s32* sizes, s32* left, u8** shades) {
    RowPlace own, above, below;
    Corner corner, a, b, to;
    const s32 wide = step + step;
    own.Start(corners, sizes, left, shades, 3);
    above.Start(corners, sizes, left, shades, 0);
    below.Start(corners, sizes, left, shades, 2);
    below.mSize = above.mSize;
    const f32 way = s8(-step);
    a.mNormal[0] = b.mNormal[0] = way + way;
    const s32 last = count >> 1;
    for (s32 i = 0; i <= last; i++) {
        WaterCorner(&a, x, z - step, wide, above.mCorner, above.mShade);
        WaterCorner(&b, x, z + step, wide, below.mCorner, below.mShade);
        MiddleCorner(&to, &a, &b);
        if (morph >= kMorphed) {
            if (i == 0)
                PutWater(x, z - stepZ, &a);
            else if (i == last)
                PutWater(x, z + stepZ, &b);
            else
                PutWater(x, z, &to);
        } else {
            corner.mNormal[0] = way;
            WaterCorner(&corner, x, z, step, own.mCorner, own.mShade);
            if (morph > 0) MixCorner(&corner, &to, morph);
            PutWater(x, z, &corner);
        }
        own.Next();
        if (i == last) break;
        NEXT_MORPH
        above.NextAround();

        WaterCorner(&a, x + step, z - step, wide, above.mCorner, above.mShade);
        WaterCorner(&b, x - step, z + step, wide, below.mCorner, below.mShade);
        MiddleCorner(&to, &a, &b);
        if (morph >= kMorphed) {
            corner = to;
        } else {
            corner.mNormal[0] = way;
            WaterCorner(&corner, x, z, step, own.mCorner, own.mShade);
            if (morph > 0) MixCorner(&corner, &to, morph);
        }
        PutWater(x, z, &corner);
        NEXT_MORPH
        below.NextAround();
        own.NextAround();
    }
    KEEP(above, 0)
    KEEP(below, 2)
    KEEP(own, 3)
}

// ---- Loading and unloading

extern f32 lbl_80095FB8;        // how often the near texture repeats, see TerrainShading.cpp; mission tables set these four
extern f32 lbl_80095FC0;        // and the far one
extern f32 lbl_80095FC4;        // see HeightNormalScale


static inline f32 Squared(f32 x) { return x * x; }
#define SQUARE(x) ((x) * (x))
static inline s32 Rounded(f32 x) { return fn_7FC8F94C(0.5f + x); }
static inline void SetVec(Vec3* v, f32 x, f32 y, f32 z) {
    v->x = x;
    v->y = y;
    v->z = z;
}

template <class T>
static inline void Locate(T*& pointer, u32 start) {
    pointer = reinterpret_cast<T*>(reinterpret_cast<u32>(pointer) + start);
}

void HeightTerrainLocate(HeightTerrain* terrain) {
    const u32 start = reinterpret_cast<u32>(gHeightTerrains.mTerrains);
    Locate(terrain->mHeights, start);
    Locate(terrain->mBlocks, start);
    Locate(terrain->mRepeats, start);
    Locate(terrain->mWater, start);
    terrain->mWater->mRows = reinterpret_cast<u16*>(reinterpret_cast<u32>(terrain->mWater->mRows) + reinterpret_cast<u32>(terrain->mWater));
    for (s32 i = 0; i < 4; i++) {
        for (s32 j = 0; j < 4; j++) Locate(terrain->mLevels[i].mHeights[j], start);
    }
}

void HeightTerrainRoundOff(HeightTerrain* terrain) {
    if (gGame.mMission != kMissionBespin && gGame.mMission != kMissionEndurance && gGame.mMission != kMissionDefence) return;
    s32 column, row;
    Vec3 middle, at;
    const f32 start = 3.95f * terrain->mBlockCells;
    const f32 end = 18.0f * terrain->mBlockCells;
    SetVec(&middle, 0.5f * terrain->mColumns * terrain->mBlockCells, 0.0f, 0.5f * terrain->mRows * terrain->mBlockCells);
    for (row = 0; row < terrain->mHeightRows; row++) {
        for (column = 0; column < terrain->mStride; column++) {
            SetVec(&at, column, 0.0f, row);
            VecSub(&at, &at, &middle);
            const f32 range = end - start;
            const f32 way = fn_7FC90A9C(&at) - start;
            s32 height = Rounded(127.0f + -255.0f * way / range);
            height = AT_MOST(height, 127);
            height = AT_LEAST(height, -128);
            terrain->mHeights[column + row * terrain->mStride] = Rounded(height);
        }
    }

    const u16 columns = terrain->mColumns;
    const u16 rows = terrain->mRows;
    const f32 halfZ = 0.5f * rows;
    SetVec(&middle, 0.5f * columns, 0.0f, halfZ);
    for (row = 0; row < rows; row++) {
        for (column = 0; column < columns; column++) {
            s8 low = 127;
            s8 high = -128;
            SetVec(&at, 0.5f + column, 0.0f, 0.5f + row);
            VecSub(&at, &at, &middle);
            const f32 distance = fn_7FC90A9C(&at);
            if ((low != terrain->mBlocks[column + row * columns].mLow || high != terrain->mBlocks[column + row * columns].mHigh) &&
                distance > 3.25f && distance < 18.1f) {
                s32 x, z;
                for (z = row * terrain->mBlockCells; z <= (row + 1) * terrain->mBlockCells; z++) {
                    for (x = column * terrain->mBlockCells; x <= (column + 1) * terrain->mBlockCells; x++) {
                        const s32 atX = AT_MOST(x, terrain->mStride - 1);
                        const s32 atZ = AT_MOST(z, terrain->mHeightRows - 1);
                        low = AT_MOST(low, terrain->mHeights[atX + atZ * terrain->mStride]);
                        high = AT_LEAST(high, terrain->mHeights[atX + atZ * terrain->mStride]);
                    }
                }
            }
            terrain->mBlocks[column + row * columns].mLow = low;
            terrain->mBlocks[column + row * columns].mHigh = high;
        }
    }
}

void HeightTerrainLevels(const HeightTerrain* terrain) {
    s32 i;
    const f32 half = terrain->mBlockCells * terrain->mCell.x * fn_7FC8E954(2.0f) / 2.0f;
    if (gGame.mMission == kMissionBespin || gGame.mMission == kMissionEndurance || gGame.mMission == kMissionDefence) {
        gHeightTerrains.mLastLevel = 3;
        gHeightTerrains.x01c_ = 105;
        gHeightTerrains.mStep = 16;
        gHeightTerrains.x024_ = 0;
        gHeightTerrains.mLevelReach[0] = 500.0f;
        gHeightTerrains.mLevelReach[1] = 2000.0f;
        gHeightTerrains.mLevelReach[2] = 6000.0f;
        gHeightTerrains.mLevelReach[3] = 20470.0f;
    } else {
        gHeightTerrains.mLastLevel = 3;
        gHeightTerrains.x01c_ = 16;
        gHeightTerrains.mStep = 16;
        gHeightTerrains.x024_ = 0;
        gHeightTerrains.mLevelReach[0] = 1000.0f;
        gHeightTerrains.mLevelReach[1] = 2000.0f;
        gHeightTerrains.mLevelReach[2] = 4000.0f;
        gHeightTerrains.mLevelReach[3] = 8500.0f;
    }

    f32 starts[5];
    for (i = gHeightTerrains.mLastLevel; i >= 1; i--) starts[i] = gHeightTerrains.mLevelReach[i - 1] + half;
    starts[0] = 0.0f;
    for (i = gHeightTerrains.mLastLevel; i >= 0; i--) {
        gHeightTerrains.mLevelEnds[i] = SQUARE(16.0f * starts[i] / terrain->mCell.x);
        f32 start;
        if (i == 0)
            start = 0.0f;
        else
            start = 16.0f * (half + starts[i]) / terrain->mCell.x;
        gHeightTerrains.mMorphStarts[i] = start * start;
        f32 end = 16.0f * gHeightTerrains.mLevelReach[i] / terrain->mCell.x;
        gHeightTerrains.mMorphScales[i] = 1.0f / (end * end - gHeightTerrains.mMorphStarts[i]);
    }
    if (gGame.mMission == kMissionBespin || gGame.mMission == kMissionEndurance || gGame.mMission == kMissionDefence) {
        gHeightTerrains.x06c_ = 0.0f;
        gHeightTerrains.x070_ = 0.0f;
        gHeightTerrains.mLevelEnds[4] = 1e37f;
    } else {
        i = gHeightTerrains.mLastLevel;
        gHeightTerrains.x06c_ = gHeightTerrains.mMorphStarts[i];
        gHeightTerrains.x070_ = 1.0f / (SQUARE(gHeightTerrains.mLevelReach[i]) - gHeightTerrains.mMorphStarts[i]);
        gHeightTerrains.mLevelEnds[4] = SQUARE(gHeightTerrains.mLevelReach[3] - (5.0f + half));
    }
}

void HeightTerrainSetup() {
    s32 i;
    s32 starts[5];
    gHeightTerrains.mBuffers = gHeightTerrains.mVertices =
        static_cast<HeightVertex*>(HeapAlloc(gHeightTerrains.mMaxVertices * 3 * sizeof(HeightVertex), 0));
    MemClear(&gHeightWalk, sizeof(gHeightWalk));

    f32 smallest = 1e37f;
    for (i = 0; i < gHeightTerrains.mCount; i++) {
        const HeightTerrain* const terrain = &gHeightTerrains.mTerrains[i];
        const f32 block = terrain->mBlockCells * AT_MOST(terrain->mCell.x, terrain->mCell.z);
        smallest = AT_MOST(smallest, block);
    }
    gHeightWalk.mMaxSpans = TerrainRows(smallest);

    s32 count = 0;
    for (i = 0; i <= gHeightTerrains.mLastLevel + 1; i++) {
        starts[i] = count;
        if (i < gHeightTerrains.mLastLevel) {
            const s32 rows = fn_7FC8F94C(2.0f * fn_7FC8E954(gHeightTerrains.mLevelEnds[i + 1]) / 128.0f) + 2;
            count = 1 + AT_MOST(rows, gHeightWalk.mMaxSpans) + count;
        } else {
            count = gHeightWalk.mMaxSpans + count;
            count++;
        }
    }
    const s32 spans = gHeightWalk.mMaxSpans * (sizeof(TerrainSpan) + sizeof(HeightBlock));
    const s32 runs = count * sizeof(HeightWalk::Runs);
    gHeightWalk.mSpans = static_cast<TerrainSpan*>(HeapAlloc(spans + runs, 0));
    gHeightWalk.mNoBlocks = reinterpret_cast<HeightBlock*>(gHeightWalk.mSpans + gHeightWalk.mMaxSpans);
    gHeightWalk.mNoBlocksBack = &gHeightWalk.mNoBlocks[gHeightWalk.mMaxSpans - 1];
    for (i = 0; i < gHeightWalk.mMaxSpans; i++) {
        reinterpret_cast<s8*>(gHeightWalk.mNoBlocks)[2 * i] = 1;        // lower above higher
        reinterpret_cast<s8*>(gHeightWalk.mNoBlocks)[2 * i + 1] = 0;
    }
    for (i = 0; i <= gHeightTerrains.mLastLevel + 1; i++) {
        gHeightWalk.mFirstRows[i] =
            reinterpret_cast<HeightWalk::Runs*>(reinterpret_cast<u8*>(gHeightWalk.mSpans) + spans) + starts[i];
    }
}

void HeightTerrainLoad() {
    gHeightTerrains.mCount = gLevel.mData->x58_;
    gHeightTerrains.mTerrains = reinterpret_cast<HeightTerrain*>(gLevel.mData->x5c_);
    gHeightTerrains.mWaterOn = false;
    if (gHeightTerrains.mCount == 0) {
        gHeightTerrains.mTerrains = nullptr;
        return;
    }
    fn_7FC08578(&gHeightTerrains.mMaxVertices);
    for (s32 i = 0; i < gHeightTerrains.mCount; i++) {
        HeightTerrain* const terrain = &gHeightTerrains.mTerrains[i];
        HeightTerrainLocate(terrain);

        Vec3 up;
        Mtx34 move, grid;
        fn_7FC8FC40(&up, &terrain->mAhead, &terrain->mRight);
        fn_7FC8FD08(&grid, &terrain->mRight, &up, &terrain->mAhead);
        fn_7FC90730(&grid, 1.0f / (terrain->mBlockCells * terrain->mCell.x), 1.0f / terrain->mCell.y,
                    1.0f / (terrain->mBlockCells * terrain->mCell.z));
        fn_7FC8FF44(&move, -terrain->mPos.x, -terrain->mPos.y, -terrain->mPos.z);
        fn_7FC90610(&terrain->mToGrid, &grid, &move);
        terrain->mMiddle.x = 0.5f * terrain->mColumns;
        terrain->mMiddle.y = -0.5f;
        terrain->mMiddle.z = 0.5f * terrain->mRows;
        terrain->mHalf.x = 0.5f * terrain->mColumns - 0.5f * terrain->mColumns / 400000.0f;     // a little less
        terrain->mHalf.y = 127.5f + 127.5f / 400000.0f;
        terrain->mHalf.z = 0.5f * terrain->mRows - 0.5f * terrain->mRows / 400000.0f;

        HeightTerrainLevels(terrain);
        HeightTerrainRoundOff(terrain);
        gHeightTerrains.mLitWords = (terrain->mColumns + 31) / 32;
        gHeightTerrains.mLit = static_cast<u32*>(HeapAlloc(gHeightTerrains.mLitWords * terrain->mRows * 4, 0));
        gHeightTerrains.mDecals = static_cast<HeightDecal*>(HeapAlloc(HeightDecal::kMax * sizeof(HeightDecal), 0));
        gHeightTerrains.mWaterDecals = static_cast<HeightDecal*>(HeapAlloc(32 * sizeof(HeightDecal), 0));
        gHeightTerrains.mShades = static_cast<u8*>(HeapAlloc(0x780, 0));
        gHeightTerrains.mNextShades = gHeightTerrains.mShades + 0x600;
        HeightTerrainLoadRepeats(terrain);
        HeightTerrainLoadMixes(terrain);
        HeightTerrainLists(terrain);
        HeightTerrainLoadImages(terrain);
    }
    HeightTerrainSetup();
    RaysAddGround(HeightRay, HeightSphereRay);
    fn_7FD342E4(lbl_80096200, fn_7FCC13E4);
    fn_7FD345E0(lbl_80096200, HeightDecalAdd);
    fn_7FD346E8(lbl_80096200, HeightWaterDecalAdd);
    HeightWaterLoad();
    HeightShadowsLoad();
    HeightSquaresLoad();
    lbl_80095FB8 = fn_7FC0806C();
    lbl_80095FBC = fn_7FC08090();
    lbl_80095FC0 = fn_7FC080F8();
    lbl_80095FC4 = fn_7FC080B4();
}

void HeightTerrainUnload() {
    if (gHeightTerrains.mCount == 0) return;
    if (gHeightTerrains.mRepeats) HeapFree(gHeightTerrains.mRepeats);
    if (gHeightTerrains.mTextures) HeapFree(gHeightTerrains.mTextures);
    if (gHeightTerrains.mMatrices) HeapFree(gHeightTerrains.mMatrices);
    HeapFree(gHeightTerrains.mBuckets);
    HeapFree(gHeightTerrains.mItems + 1);
    HeapFree(gHeightTerrains.mLooks);
    HeightSquaresFree();
    HeightShadowsFree();
    HeightWaterFree();
    fn_7FD34300(lbl_80096200, fn_7FCC13E4);
    fn_7FD345FC(lbl_80096200, HeightDecalAdd);
    fn_7FD34704(lbl_80096200, HeightWaterDecalAdd);
    RaysRemoveGround(HeightRay, HeightSphereRay);
    HeapFree(gHeightWalk.mSpans);
    HeapFree(gHeightTerrains.mBuffers);
    HeapFree(gHeightTerrains.mShades);
    HeapFree(gHeightTerrains.mDecals);
    HeapFree(gHeightTerrains.mWaterDecals);
    HeapFree(gHeightTerrains.mLit);
    MemClear(&gHeightTerrains, sizeof(gHeightTerrains));
}

// Numbers the different pictures of the blocks, from the lowest one on.
void HeightTerrainLists(const HeightTerrain* terrain) {
    enum { kItems = 0x1000 };
    gHeightTerrains.mBuckets =
        static_cast<HeightBucket*>(HeapAlloc(3 * HeightBucket::kNumLooks * sizeof(HeightBucket), 0));
    gHeightTerrains.mItems = static_cast<HeightItem*>(HeapAlloc(kItems * sizeof(HeightItem), 0));
    MemClear(gHeightTerrains.mBuckets, 3 * HeightBucket::kNumLooks * sizeof(HeightBucket));
    MemClear(gHeightTerrains.mItems, kItems * sizeof(HeightItem));
    gHeightTerrains.mItems--;

    s32 x, z, i;
    u32 last, next;
    bool found;
    s32 count = 0;
    next = 0;
    last = 0;
    while (true) {
        found = false;
        for (z = 0; z < terrain->mRows; z++) {
            for (x = 0; x < terrain->mColumns; x++) {
                const u32 look = gHeightTerrains.mPictures[x + z * terrain->mColumns] & 0xFFFF;
                if (!found) {
                    if (look > last) {
                        next = look;
                        found = true;
                    }
                } else if (look > last && look < next) {
                    next = look;
                }
            }
        }
        last = next;
        if (!found) break;
        gHeightTerrains.mBuckets[count].mLook = next;
        gHeightTerrains.mBuckets[count + HeightBucket::kNumLooks].mLook = next;
        gHeightTerrains.mBuckets[count + 2 * HeightBucket::kNumLooks].mLook = next;
        count++;
    }
    gHeightTerrains.mNumLooks = count;
    gHeightTerrains.mLooks = static_cast<u8*>(HeapAlloc(terrain->mColumns * terrain->mRows, 0));
    for (z = 0; z < terrain->mRows; z++) {
        for (x = 0; x < terrain->mColumns; x++) {
            const u32 look = gHeightTerrains.mPictures[x + z * terrain->mColumns];
            for (i = 0; i < count; i++) {
                if (u16(look) == gHeightTerrains.mBuckets[i].mLook) {
                    gHeightTerrains.mLooks[x + z * terrain->mColumns] = i;
                    break;
                }
            }
        }
    }
}

void HeightTerrainLoadMixes(const HeightTerrain* terrain) {
    if (!terrain->mNumTextures) return;
    u32 i;
    const u32 count = gHeightTerrains.mMixInfo->mCount;
    const u32 size = count * sizeof(GXTexObj);
    if (size) {
        gHeightTerrains.mTextures = static_cast<GXTexObj*>(HeapAlloc(size, 0));
        MemClear(gHeightTerrains.mTextures, size);
    } else {
        gHeightTerrains.mTextures = nullptr;
    }
    for (i = 0; i < count; i++) {
        GXTexObj* const texture = &gHeightTerrains.mTextures[i];
        const u32 offset = gHeightTerrains.mMixInfo->mOffsets[i];
        u8* const image = gHeightTerrains.mMixes + (offset & ~HeightMixInfo::kIA4);
        const s32 format = offset & HeightMixInfo::kIA4 ? 2 : 0;
        fn_80034C34(texture, image, 32, 32, format, 0, 0, 1);
        fn_80034ED0(texture, 5, 1, 0.0f, 2.0f, 0.0f, 1, 0, 0);
        fn_7FD40B54(texture, 13);
    }
}

void HeightTerrainLoadRepeats(const HeightTerrain* terrain) {
    u32 dataSize, infoSize;
    char data[64];
    char info[64];
    char look[64];
    Mtx34 m, move;
    ImageHash images[10];
    HeightTextureMatrix* last;
    s32 i, j;
    if (!terrain->mNumTextures) return;
    fn_80051498(data, "mixmaps/Data_0");
    fn_80051498(info, "mixmaps/MixInfo_0");
    fn_80051498(look, "mixmaps/MetaInfo_0");
    gHeightTerrains.mPictures = static_cast<const u32*>(fn_7FD5A8A4(look, nullptr));
    gHeightTerrains.mMixes = static_cast<u8*>(fn_7FD5A8A4(data, &dataSize));
    gHeightTerrains.mMixInfo = static_cast<HeightMixInfo*>(fn_7FD5A8A4(info, &infoSize));

    gHeightTerrains.mNumRepeats = 0;
    for (i = 0; i < terrain->mNumTextures; i++) {
        const ImageHash* const image = &terrain->mRepeats[i].mImage;
        for (j = 0; j < gHeightTerrains.mNumRepeats; j++) {
            if (fn_8005106C(&images[j], image, sizeof(ImageHash)) == 0) break;
        }
        if (j == gHeightTerrains.mNumRepeats) {
            gHeightTerrains.mLookTextures[i] = j;
            gHeightTerrains.mRepeatOwners[j] = i;
            gHeightTerrains.mNumRepeats++;
            MemCopy(&images[j], image, sizeof(ImageHash));
        } else {
            gHeightTerrains.mLookTextures[i] = j;
        }
    }

    const u32 size = gHeightTerrains.mNumRepeats * sizeof(GXTexObj);
    gHeightTerrains.mRepeats = static_cast<GXTexObj*>(HeapAlloc(size, 0));
    MemClear(gHeightTerrains.mRepeats, size);
    for (i = 0; i < gHeightTerrains.mNumRepeats; i++) {
        const HeightRepeat* const repeat = &terrain->mRepeats[gHeightTerrains.mRepeatOwners[i]];
        fn_7FD2C54C(&repeat->mImage, &gHeightTerrains.mRepeats[i], nullptr, repeat->mWidth, repeat->mHeight, 14, repeat->mLevels,
                    nullptr, 0, 1, 1);
        fn_7FD40B54(&gHeightTerrains.mRepeats[i], i + 3);
    }

    gHeightTerrains.mMatrices =
        static_cast<HeightTextureMatrix*>(HeapAlloc((terrain->mNumTextures + 1) * sizeof(HeightTextureMatrix), 0));
    gHeightTerrains.mBlendLook = -1;
    for (i = 0; i < terrain->mNumTextures; i++) {
        const HeightRepeat* const repeat = &terrain->mRepeats[i];
        HeightTextureMatrix* const matrix = &gHeightTerrains.mMatrices[i];
        if (repeat->mBlend) gHeightTerrains.mBlendLook = i;
        fn_7FC8FE8C(&m, 8.0f * repeat->mScaleX, 8.0f * repeat->mScaleZ, 1.0f);
        fn_7FC90960(&m, repeat->mAngle);
        m.m[0][2] = m.m[0][1];
        m.m[1][2] = m.m[1][1];
        m.m[1][1] = 0.0f;
        m.m[0][1] = 0.0f;
        m.m[1][0] *= -1.0f;
        m.m[1][2] *= -1.0f;
        fn_7FC9077C(&m, 1.0f / 128.0f);
        fn_7FC907F8(&m, repeat->mMoveX, repeat->mMoveZ, 0.0f);
        fn_7FC8FF44(&move, -terrain->mTextureX, 0.0f, -terrain->mTextureZ);
        fn_7FC90610(&m, &m, &move);
        MemCopy(matrix, &m, sizeof(HeightTextureMatrix));
    }
    last = &gHeightTerrains.mMatrices[i];
    fn_7FC8FC80(&m);
    m.m[1][1] = 0.0f;
    m.m[0][0] = m.m[1][2] = 31.0f / 4096.0f;
    MemCopy(last, &m, sizeof(HeightTextureMatrix));
}

void HeightTerrainLoadImages(const HeightTerrain* terrain) {
    gHeightTerrains.x10b_ = terrain->mNearWidth != 0;
    gHeightTerrains.x12c_ = terrain->mFarWidth != 0;
    gHeightTerrains.x150_ = terrain->mWindWidth != 0;
    if (gHeightTerrains.x10b_) {
        fn_7FD2C54C(&terrain->mNearImage, &gHeightTerrains.x10c_, nullptr, terrain->mNearWidth, terrain->mNearHeight, 0,
                    terrain->mNearLevels, nullptr, 5, 1, 1);
    }
    if (gHeightTerrains.x12c_) {
        fn_7FD2C54C(&terrain->mFarImage, &gHeightTerrains.x130_, nullptr, terrain->mFarWidth, terrain->mFarHeight, 14,
                    terrain->mFarLevels, nullptr, 5, 1, 1);
    }
    if (gHeightTerrains.x150_) {
        fn_7FD2C54C(&terrain->mWindImage, &gHeightTerrains.x154_, nullptr, terrain->mWindWidth, terrain->mWindHeight, 0,
                    terrain->mWindLevels, nullptr, 5, 1, 1);
    }
    fn_7FD40B54(&gHeightTerrains.x10c_, 0);
    fn_7FD40B54(&gHeightTerrains.x130_, 1);
    fn_7FD40B54(&gHeightTerrains.x154_, 2);
}
