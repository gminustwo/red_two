#include "Engine/TileTerrain.hpp"

#include "Engine/HeightTerrain.hpp"
#include "Engine/MaterialStages.hpp"
#include "Engine/Math.hpp"
#include "Engine/ModelFrame.hpp"
#include "Engine/ModelPackage.hpp"
#include "Engine/ModelTextures.hpp"
#include "Engine/PointLights.hpp"
#include "Engine/Renderer.hpp"
#include "Engine/ShadingImage.hpp"
#include "Engine/TileFlicker.hpp"
#include "Game/CameraView.hpp"
#include "Game/Game.hpp"
#include "Game/GroundMarks.hpp"
#include "Game/MissionTables.hpp"
#include "Game/Packages.hpp"
#include "Game/RayTests.hpp"
#include "Game/TerrainRay.hpp"
#include "Sdk/GX.hpp"
#include "Sdk/OS.hpp"
#include "Sdk/Printf.hpp"
#include "System/Heap.hpp"
#include "System/Memory.hpp"
#include "System/Random.hpp"

#define AT_LEAST(a, b) ((a) >= (b) ? (a) : (b))
#define AT_MOST(a, b) ((a) <= (b) ? (a) : (b))

// What lights the level; Game/VolFog.cpp has more of it.

TileTerrain gTileTerrain;
TerrainWalk gTerrainWalk;
Vec3* gSquareLights[3];
TowerFades gTowerFades;
f32 gShadeRange;
f32 gShadeLeast;
s32 gNumSquares;
GroundSquare* gSquares;
s32 gSquareTurn;
u8 (*gSquareCorners)[2];
f32 gTerrainShade;
bool gNoSquares;

// The next edge of the outline, on one side of it: 0 the way down, 1 the way up.
void TerrainSpanEdge(s32 side, f32* x, f32* z, f32* stepX, f32* stepZ, s16* column, s16* other, s16* row, s16* right,
                     s32* point) {
    if (point[side] == -1) {
        point[side] = (&gTerrainWalk.mOutline.mUpFirst)[1 - side];
        column[side] = other[side] = fn_7FC8F94C(gTerrainWalk.mHull[point[side]].x);
        *row = fn_7FC8F94C(gTerrainWalk.mHull[point[side]].z);
    }
    s32 to, at;
    at = point[side];
    to = side == 0 ? --point[side] : ++point[side];
    if (at == gTerrainWalk.mOutline.mUpLast) {
        x[side] = z[side] = stepZ[side] = 0.0f;
        return;
    }

    Vec3 from, way;
    from.x = gTerrainWalk.mHull[at].x;
    from.z = gTerrainWalk.mHull[at].z;
    way.x = gTerrainWalk.mHull[to].x - from.x;
    way.z = gTerrainWalk.mHull[to].z - from.z;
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

static inline f32 EyeY() { return gTerrainWalk.mVolume.mPoints[0].y; }
void fn_7FCBA8F4(const TerrainPatch* patch, TerrainSpan* columns, s32* firstRow, s32* lastRow) {
    columns->Set(0, patch->mColumns - 1);
    *firstRow = 0;
    *lastRow = patch->mRows - 1;
    // Below the surface the camera is in the trench, and only sees that.
    if ((gGame.mMission == kMissionDs1 && gGame.mMissionPart == 2) || (gGame.mMission == kMission16 && gGame.mMissionPart == 1)) {
        if (EyeY() < -4.0f) {
            *firstRow = s32(6000.0f / patch->mCell.z) - 1;
            *lastRow = patch->mRows - s32(6000.0f / patch->mCell.z);
            if (EyeY() < -8.0f) {
                ++*firstRow;
                --*lastRow;
                if (EyeY() < -12.0f) {
                    ++*firstRow;
                    --*lastRow;
                }
            }
        }
    }
}

// Which tiles the outline touches, row by row.
void TerrainSpans(const TerrainPatch* patch) {
    f32 x[2], z[2], stepX[2], stepZ[2];
    s16 column[2], other[2], row, right[2];
    s32 point[2];
    s32 firstRow, lastRow;
    TerrainSpan columns;
    s32 i, side, first, count, last, at;

    for (last = 1; last >= 0; last--) {
        x[last] = z[last] = 1.0f;
        point[last] = -1;
    }
    first = fn_7FC8F94C(gTerrainWalk.mHull[gTerrainWalk.mOutline.mDownLast].z);
    last = fn_7FC8F94C(gTerrainWalk.mHull[gTerrainWalk.mOutline.mUpLast].z);
    gTerrainWalk.mCameraSpan = gTerrainWalk.mRow - first;
    gTerrainWalk.mFirstSpan = 0;
    gTerrainWalk.mLastSpan = last - first;
    count = last - first + 1;
    gTerrainWalk.mCameraSpan = AT_MOST(AT_LEAST(gTerrainWalk.mCameraSpan, gTerrainWalk.mFirstSpan), gTerrainWalk.mLastSpan);
    fn_7FCBA8F4(patch, &columns, &firstRow, &lastRow);

    for (i = 0, at = first; i < count; i++, at++, row++) {
        other[0] = column[0];
        other[1] = column[1];
        for (side = 0; side < 2; side++) {
            while (x[side] < z[side]) {
                x[side] += stepX[side];
                column[side] += 2 * right[side] - 1;
            }
            if (x[side] >= 1.0f && z[side] >= 1.0f) {
                TerrainSpanEdge(side--, x, z, stepX, stepZ, column, other, &row, right, point);
            }
        }
        if (at < firstRow || at > lastRow) {
            TerrainSpan* span = &gTerrainWalk.mSpans[i];
            span->Set(1, 0);
        } else {
            gTerrainWalk.mSpans[i].Set(AT_MOST(other[0], column[0]), AT_LEAST(other[1], column[1]));
            TerrainSpan* span = &gTerrainWalk.mSpans[i];
            span->mFirst = AT_LEAST(span->mFirst, columns.mFirst);
            span->mLast = AT_MOST(span->mLast, columns.mLast);
        }
        z[0] = AT_MOST(z[0] + stepZ[0], 1.0f);
        z[1] = AT_MOST(z[1] + stepZ[1], 1.0f);
    }
}

static inline void VecSet(Vec3* v, f32 x, f32 y, f32 z) {
    v->x = x;
    v->y = y;
    v->z = z;
}

static inline void StartRow(s32 step, s32 column, s32 row, f32* low, f32* high, Vec3* pos) {
    s32 i;
    const f32 across = gTerrainWalk.mColumnStep > 0 ? column - gTerrainWalk.mColumn : -(column - gTerrainWalk.mColumn);
    const f32 along = row - gTerrainWalk.mRow;
    for (i = 0; i < TerrainWalk::kNumPlanes; i++)
        gTerrainWalk.mNow[i] = gTerrainWalk.mHeights[i] + across * gTerrainWalk.mSlopesX[i] + along * gTerrainWalk.mSlopesZ[i];
    *low = gTerrainWalk.mNow[0];
    *high = gTerrainWalk.mNow[TerrainWalk::kNumPlanes - 1];
    for (i = 1; i < gTerrainWalk.mNumDown; i++) *low = AT_LEAST(*low, gTerrainWalk.mNow[i]);
    for (i = TerrainWalk::kNumPlanes - 2; i > TerrainWalk::kNumPlanes - 1 - gTerrainWalk.mNumUp; i--) *high = AT_MOST(*high, gTerrainWalk.mNow[i]);
    VecSet(pos, column, 0.0f, row);
    fn_7FC8F9F0(pos, &gTerrainWalk.mPlace, pos);
    if (gTerrainWalk.mColumnStep != step) {
        gTerrainWalk.mColumnStep = step;
        VecNeg(&gTerrainWalk.mWay, &gTerrainWalk.mWay);
        for (i = 0; i < TerrainWalk::kNumPlanes; i++) gTerrainWalk.mSlopesX[i] = -gTerrainWalk.mSlopesX[i];
    }
}

// low and high are what the camera sees over the tile: nothing below low, nothing above high.
bool TerrainNextTile(s32* column, s32* row, f32* low, f32* high, Vec3* pos) {
    s32 i;
    const s32 numDown = gTerrainWalk.mNumDown;
    const s32 lastUp = TerrainWalk::kNumPlanes - 1 - gTerrainWalk.mNumUp;
    for (i = 0; i < TerrainWalk::kNumPlanes; i++) gTerrainWalk.mNow[i] += gTerrainWalk.mSlopesX[i];
    *low = gTerrainWalk.mNow[0];
    *high = gTerrainWalk.mNow[TerrainWalk::kNumPlanes - 1];
    for (i = 1; i < numDown; i++) *low = AT_LEAST(*low, gTerrainWalk.mNow[i]);
    for (i = TerrainWalk::kNumPlanes - 2; i > lastUp; i--) *high = AT_MOST(*high, gTerrainWalk.mNow[i]);
    *column += gTerrainWalk.mColumnStep;
    VecSet(pos, *column, 0.0f, *row);
    fn_7FC8F9F0(pos, &gTerrainWalk.mPlace, pos);
    if (*column != gTerrainWalk.mEndColumn) return true;

    s32 step;
    if (gTerrainWalk.mColumnStep > 0 && gTerrainWalk.mSpans[gTerrainWalk.mSpan].mFirst < gTerrainWalk.mColumn) {
        // The other half of the row, on the camera's other side.
        *column = AT_MOST(gTerrainWalk.mSpans[gTerrainWalk.mSpan].mLast, gTerrainWalk.mColumn - 1);
        step = -1;
        gTerrainWalk.mEndColumn = gTerrainWalk.mSpans[gTerrainWalk.mSpan].mFirst - 1;
    } else {
        do {
            *row += gTerrainWalk.mRowStep;
            gTerrainWalk.mSpan += gTerrainWalk.mRowStep;
            if (gTerrainWalk.mSpan == gTerrainWalk.mEndSpan) {
                if (gTerrainWalk.mRowStep > 0 || (gTerrainWalk.mRowStep < 0 && gTerrainWalk.mLastSpan == gTerrainWalk.mCameraSpan)) return false;
                gTerrainWalk.mRowStep = 1;
                gTerrainWalk.mEndSpan = gTerrainWalk.mLastSpan + 1;
                gTerrainWalk.mSpan = gTerrainWalk.mCameraSpan + 1;
                *row = gTerrainWalk.mRow + 1;
            }
        } while (gTerrainWalk.mSpans[gTerrainWalk.mSpan].mFirst > gTerrainWalk.mSpans[gTerrainWalk.mSpan].mLast);
        if (gTerrainWalk.mSpans[gTerrainWalk.mSpan].mLast >= gTerrainWalk.mColumn) {
            *column = AT_LEAST(gTerrainWalk.mSpans[gTerrainWalk.mSpan].mFirst, gTerrainWalk.mColumn);
            step = 1;
            gTerrainWalk.mEndColumn = gTerrainWalk.mSpans[gTerrainWalk.mSpan].mLast + 1;
        } else {
            *column = AT_MOST(gTerrainWalk.mSpans[gTerrainWalk.mSpan].mLast, gTerrainWalk.mColumn - 1);
            step = -1;
            gTerrainWalk.mEndColumn = gTerrainWalk.mSpans[gTerrainWalk.mSpan].mFirst - 1;
        }
    }
    StartRow(step, *column, *row, low, high, pos);
    return true;
}

static inline f32 Square(f32 x) { return x * x; }
static inline f32 Sink(f32 x, f32 z) { return gHeightTerrains.x070_ * (x * x + z * z - gHeightTerrains.x06c_); }
static inline f32 Sink2(f32 x, f32 z) { return (x * x + z * z - gHeightTerrains.x06c_) * gHeightTerrains.x070_; }
static inline void SquareCorner(s32 x, s32 z, s32 square, u32 corner) {
    gGxFifo.mU16 = x;
    gGxFifo.mU16 = z;
    gGxFifo.mU16 = square;
    gGxFifo.mU8 = corner;
}

void TerrainDrawSquares(const TerrainPatch* patch, const Mtx34* place) {
    if (gNumSquares == 0) return;
    Mtx34 normals, m;
    s32 column, column2;
    u32 turn;
    s32 row2, i, square, row;
    u32 turn2;
    fn_7FD34A78();
    fn_7FD2F168();
    DCStoreRange(reinterpret_cast<u32>(gSquareLights[gSquareTurn]), gNumSquares * sizeof(Vec3));
    fn_7FC8FC80(&normals);
    f32 bottom, eyeX, eyeZ;
    if (gTileTerrain.mOverHeights) {
        eyeX = gGame.mCamera.mPoints[0].x - patch->mPos.x;
        eyeZ = gGame.mCamera.mPoints[0].z - patch->mPos.z;
        bottom = (patch->mPos.y - gHeightTerrains.mTerrains->mPos.y) / gHeightTerrains.mTerrains->mCell.y;
        fn_7FC8FC80(&m);
        m.m[1][1] = gHeightTerrains.mTerrains->mCell.y * 0.0078125f;
        fn_80032340(0, 9, 1, 3, 0);
    } else {
        MemClear(&m, sizeof(m));
        m.m[0][0] = m.m[1][2] = m.m[2][1] = 1.0f;
        m.m[1][3] = -0.2f;
        fn_80032340(0, 9, 0, 3, 0);
    }
    fn_7FC906DC(&m, &patch->mCell);
    fn_7FC90610(&m, place, &m);
    fn_8003777C(&m, 0);
    fn_800377E8(&normals, 0);
    fn_8003785C(0);
    fn_80032340(0, 10, 0, 4, 0);
    fn_80032340(0, 13, 1, 1, 0);
    fn_800322F4();
    fn_80031E54(9, 1);
    fn_80031E54(10, 3);
    fn_80031E54(13, 2);
    fn_80032738(10, gSquareLights[gSquareTurn], sizeof(Vec3));
    fn_80032738(13, gSquareCorners, 2);

    for (i = 0; i < gTileTerrain.mNumKinds; i++) {
        TerrainTile* tile = &gTileTerrain.mKinds[i];
        if ((square = tile->mFirst) < 0) continue;
        fn_7FC12240(tile->mModels[1]);
        if (gTileTerrain.mOverHeights) {
            for (;;) {
                // Near the camera the corners sink below the heightmap.
                column = gSquares[square].mColumn;
                row = gSquares[square].mRow;
                turn = gSquares[square].mTurn;
                fn_80033130(0x80, 0, 4);
                for (int k = 0; k < 4; k++) {
                    const s32 x = column + ((k >> 1) ^ (k & 1));
                    const s32 z = row + (k >> 1);
                    const f32 wayX = f32(x * 128) - eyeX;
                    const f32 wayZ = f32(z * 128) - eyeZ;
                    const f32 part = gHeightTerrains.x070_ * (wayX * wayX + wayZ * wayZ - gHeightTerrains.x06c_);
                    s32 height;
                    if (part <= 0.0f)
                        height = 0;
                    else
                        height = 128.0f * ((part < 1.0f ? bottom + (-256.0f - bottom) * (part * part) : -256.0f) - bottom);
                    gGxFifo.mU16 = s16(x);
                    gGxFifo.mU16 = s16(height);
                    gGxFifo.mU16 = s16(z);
                    gGxFifo.mU16 = u16(square);
                    gGxFifo.mU8 = turn + k;
                }
                if (square == tile->mLast) break;
                square = gSquares[square].mNext;
            }
        } else {
            for (;;) {
                column2 = gSquares[square].mColumn;
                row2 = gSquares[square].mRow;
                turn2 = gSquares[square].mTurn;
                fn_80033130(0x80, 0, 4);
                SquareCorner(column2, row2, square, turn2);
                SquareCorner(column2 + 1, row2, square, turn2 + 1);
                SquareCorner(column2 + 1, row2 + 1, square, turn2 + 2);
                SquareCorner(column2, row2 + 1, square, turn2 + 3);
                if (square == tile->mLast) break;
                square = gSquares[square].mNext;
            }
        }
    }
    gSquareTurn = (gSquareTurn + 1) % 3;
}

void TerrainAddSquare(f32 distanceSq, s32 column, s32 row, TerrainTile* tile, u32 turn, const TileSphere* sphere,
                      const Mtx34* place, const Vec3* light, const Vec3* normal, const Vec3* way, bool dark) {
    if (!tile->mFlat) {
        TilesAdd(&tile->mMaterials[1].mList, tile->mModels[1], place, dark ? 0 : 255, sphere);
        return;
    }
    if (tile->mFirst < 0)
        tile->mFirst = gNumSquares;
    else
        gSquares[tile->mLast].mNext = gNumSquares;
    tile->mLast = gNumSquares;

    // The normal that gives the square the light it should have.
    Vec3 lit;
    f32 shine = VecDot(light, way) * FRootEstimate(distanceSq);
    const f32 most = gTileTerrain.mShine / (1.0f + gTileTerrain.mShineFall * AT_LEAST(gTerrainWalk.mVolume.mPoints[0].y, 0.0f));
    shine = gTileTerrain.mShineLeast + shine * most;
    VecScale(&lit, normal, 1.0f - FAbs(shine));
    VecAddScaled(&lit, &lit, light, -shine);
    if (gNumSquares < gTileTerrain.mMaxSquares) {
        gSquares[gNumSquares].mColumn = column;
        gSquares[gNumSquares].mRow = row;
        gSquares[gNumSquares].mTurn = turn;
        gSquareLights[gSquareTurn][gNumSquares++] = lit;
    }
}

static inline void GetAxes(const Mtx34* m, Vec3* axes) {
    VecSet(&axes[0], m->m[0][0], m->m[1][0], m->m[2][0]);
    VecSet(&axes[1], m->m[0][1], m->m[1][1], m->m[2][1]);
    VecSet(&axes[2], m->m[0][2], m->m[1][2], m->m[2][2]);
}

void TerrainAddTowers(f32 low, f32 high, s32 kind, s32 turn, bool lit, const Mtx34* place, const Vec3* pos, const Vec3* way,
                      bool dark) {
    const TerrainSpot* spot = &gTileTerrain.mSpots[gTileTerrain.mKinds[kind].mFirstSpot];
    const s32* towers = gTileTerrain.mTowerLists[kind].mTowers;
    const s32 count = gTileTerrain.mTowerLists[kind].mCount;
    for (s32 i = 0; i < count; i++, spot++) {
        const s32 which = towers[i];
        const TerrainTower* tower = &gTileTerrain.mTowers[which];
        const TowerFade* fades = gTowerFades.mLevels[tower->mFade];
        const f32 top = tower->mTop + spot->mPos.y;
        const f32 bottom = tower->mBottom + spot->mPos.y;
        if (!(low <= top && high >= bottom)) continue;

        Vec3 at;
        Vec3 axes[3];
        Mtx34 m = gTerrainWalk.mTurns[(turn + spot->mTurn) & 3];
        VecSet(&at, spot->mPos.x, 0.0f, spot->mPos.z);
        fn_7FC8FBEC(&at, place, &at);
        VecAdd(&at, &at, way);
        const f32 distanceSq = VecLengthSq(&at);
        fn_7FC8FBEC(&at, place, &spot->mPos);
        VecAdd(&at, &at, pos);
        fn_7FC8FD64(&m, &at, 3);
        GetAxes(&m, axes);
        VecScale(&axes[0], &axes[0], 2.0f * tower->mSize.x);
        VecScale(&axes[1], &axes[1], 2.0f * tower->mSize.y);
        VecScale(&axes[2], &axes[2], 2.0f * tower->mSize.z);
        if (!fn_7FD27E80(&at, axes)) continue;

        TileSphere sphere;
        if (lit) {
            fn_7FC8F9F0(&sphere.mCenter, place, &gTileTerrain.mKinds[kind].mSphere.mCenter);
            sphere.mRadius = gTileTerrain.mKinds[kind].mSphere.mRadius;
        } else {
            sphere.mRadius = -1.0f;
        }
        const u8 shade = dark ? 0 : (reinterpret_cast<const u8*>(spot)[3] & 0x3F) + 0xC0;        // some number for each
        s32 level = 0;
        s32 part = 0;
        while (level < TowerFades::kNumLevels && distanceSq >= fades[level].mEnd) level++;
        if (level < tower->mNumModels - 1 && distanceSq > fades[level].mStart) {
            part = (distanceSq - fades[level].mStart) * fades[level].mScale;
            if (part < 256)
                TilesAddFading(&tower->mMaterials[level + 1].mList, tower->mModels[level + 1], &m, part, 3, shade, &sphere);
            else
                TilesAddFading(&tower->mMaterials[level].mList, tower->mModels[level], &m, 511 - part, 1, shade, &sphere);
        }
        s32 shown = part < 256 ? level : level + 1;
        shown = AT_MOST(shown, tower->mNumModels - 1);
        TilesAdd(&tower->mMaterials[shown].mList, tower->mModels[shown], &m, shade, &sphere);
    }
}

void TerrainPrepare(const Camera* camera, const TerrainPatch* patch, Vec3* light, Mtx34* place, Vec3* normal, f32* nearSq,
                    f32* scale) {
    s32 i;
    gTileTerrain.x4c_ = true;
    const Vec3* sun = &lbl_800961A0->mToSun;
    gNumSquares = 0;
    gTerrainShade = TerrainShade();
    VecSet(light, sun->x, 0.0f, sun->z);
    fn_7FC90D50(light);
    fn_7FC8FBEC(light, &camera->mWorld, light);
    for (i = 0; i < gTileTerrain.mNumKinds; i++) gTileTerrain.mKinds[i].mFirst = -1;
    for (i = 0; i < 4; i++) {
        Mtx34 m = patch->mTurns[i];
        fn_7FC8FD64(&m, &patch->mPos, 3);
        fn_7FC90610(&gTerrainWalk.mTurns[i], &camera->mWorld, &m);
    }
    *place = gTerrainWalk.mTurns[0];
    fn_7FC8FE8C(&gTerrainWalk.mPlace, patch->mCell.x, 0.0f, patch->mCell.z);
    fn_7FC907F8(&gTerrainWalk.mPlace, 0.5f * patch->mCell.x, 0.0f, 0.5f * patch->mCell.z);
    fn_7FC90610(&gTerrainWalk.mPlace, &gTerrainWalk.mTurns[0], &gTerrainWalk.mPlace);
    VecSet(&gTerrainWalk.mEye, gTerrainWalk.mVolume.mPoints[0].x * patch->mCell.x, 0.0f, gTerrainWalk.mVolume.mPoints[0].z * patch->mCell.z);
    fn_7FC8F9F0(&gTerrainWalk.mEye, &gTerrainWalk.mTurns[0], &gTerrainWalk.mEye);
    fn_7FC8FC40(normal, &patch->mAlong, &patch->mAcross);
    fn_7FC8FBEC(normal, &camera->mWorld, normal);
    *nearSq = gTileTerrain.mFadeStart * gTileTerrain.mFadeStart;
    *scale = 255.0f / (gTileTerrain.mFadeEnd * gTileTerrain.mFadeEnd - *nearSq);
}

static inline bool IsLit(s32 column, s32 row) {
    return gTileTerrain.mLit[(column >> 5) + row * gTileTerrain.mLitWords] & (1 << (column & 31));
}

void TerrainDrawPatch(const Camera* camera, const TerrainPatch* patch) {
    s32 column, row;
    f32 nearSq, scale;
    f32 low, high;
    Vec3 pos, normal, way, light;
    Mtx34 place;
    TileSphere sphere;
    s32 step;
    bool dark;
    s32 near;
    u32 what;
    u32 turn;
    Mtx34* m;
    bool lit;
    TerrainTile* tile;

    TilesClear();
    TerrainPrepare(camera, patch, &light, &place, &normal, &nearSq, &scale);
    step = 1;
    gTerrainWalk.mSpan = gTerrainWalk.mCameraSpan;
    gTerrainWalk.mColumnStep = step;
    gTerrainWalk.mRowStep = -1;
    VecSet(&gTerrainWalk.mWay, 1.0f, 0.0f, 0.0f);
    fn_7FC8FBEC(&gTerrainWalk.mWay, &gTerrainWalk.mPlace, &gTerrainWalk.mWay);
    column = AT_LEAST(gTerrainWalk.mColumn, gTerrainWalk.mSpans[gTerrainWalk.mSpan].mFirst);
    row = gTerrainWalk.mRow;
    gTerrainWalk.mEndSpan = gTerrainWalk.mFirstSpan - 1;
    gTerrainWalk.mEndColumn = AT_LEAST(column, gTerrainWalk.mSpans[gTerrainWalk.mSpan].mLast + 1);
    if (gTerrainWalk.mSpans[gTerrainWalk.mSpan].mFirst > gTerrainWalk.mSpans[gTerrainWalk.mSpan].mLast) {
        step = -1;
        gTerrainWalk.mEndColumn = column;
    }
    column -= step;
    TerrainStartRow(step, column, row, &low, &high, &pos);
    while (TerrainNextTile(&column, &row, &low, &high, &pos)) {
        what = patch->mTiles[column + row * patch->mColumns];
        if (what == TerrainPatch::kNoTile) continue;
        VecSub(&way, &pos, &gTerrainWalk.mEye);
        const f32 distanceSq = VecLengthSq(&way);
        turn = what >> TerrainPatch::kTurnShift;
        m = &gTerrainWalk.mTurns[turn];
        near = 255 - s32(scale * (distanceSq - nearSq));
        fn_7FC8FD64(m, &pos, 3);
        dark = what & TerrainPatch::kDark;
        what &= TerrainPatch::kKindMask;
        tile = &gTileTerrain.mKinds[what];
        gTileTerrain.x4d_ = false;
        lit = IsLit(column, row);
        if (near > 0 || !tile->mFlat) {
            if (lit) {
                fn_7FC8F9F0(&sphere.mCenter, m, &tile->mSphere.mCenter);
                sphere.mRadius = tile->mSphere.mRadius;
            } else {
                sphere.mRadius = -1.0f;
            }
        }
        if (gTileTerrain.mTowerLists[what].mCount) TerrainAddTowers(low, high, what, turn, lit, m, &pos, &way, dark);
        if (low <= tile->mTop && high >= tile->mBottom) {
            if (near >= 255) {
                TilesAdd(&tile->mMaterials[0].mList, tile->mModels[0], m, dark ? 0 : 255, &sphere);
            } else {
                TerrainAddSquare(distanceSq, column, row, tile, turn, &sphere, m, &light, &normal, &way, dark);
                if (near > 0)
                    TilesAddFading(&tile->mMaterials[0].mList, tile->mModels[0], m, near, 3, dark ? 0 : 255, &sphere);
            }
        }
    }
    TilesDraw(gTerrainShade);
    if (!gNoSquares) TerrainDrawSquares(patch, &place);
}

void TerrainStartRow(s32 step, s32 column, s32 row, f32* low, f32* high, Vec3* pos) {
    StartRow(step, column, row, low, high, pos);
}

static inline bool InSpans(s32 column, s32 row) {
    const s32 along = row - gTerrainWalk.mRow;
    const s32 span = gTerrainWalk.mCameraSpan + along;
    if (span < gTerrainWalk.mFirstSpan || span > gTerrainWalk.mLastSpan || column < gTerrainWalk.mSpans[span].mFirst ||
        column > gTerrainWalk.mSpans[span].mLast)
        return false;
    return true;
}

void TerrainDrawDecals(const TerrainPatch* patch) {
    s32 column, row, i;
    Mtx34* m;
    const TerrainDecal* decal = gTileTerrain.mDecals;
    const Material* material = &lbl_80096218->mDecal;
    fn_7FD34A78();
    fn_7FD34F94(material, &material->mColor, 0, reinterpret_cast<const Shadow*>(decal->mTexture), 0, 0, 0.0f);
    fn_7FD3B49C(decal->mTexture);
    for (i = 0; i < gTileTerrain.mNumDecals; i++, decal++) {
        if (i != 0) fn_7FD3B420(decal->mTexture);
        for (row = decal->mFirstRow; row <= decal->mLastRow; row++) {
            for (column = decal->mFirstColumn; column <= decal->mLastColumn; column++) {
                const u32 what = patch->mTiles[column + row * patch->mColumns];
                if (what == TerrainPatch::kNoTile) continue;
                Vec3 pos, way;
                VecSet(&pos, column, 0.0f, row);
                fn_7FC8F9F0(&pos, &gTerrainWalk.mPlace, &pos);
                VecSub(&way, &pos, &gTerrainWalk.mEye);
                m = &gTerrainWalk.mTurns[what >> TerrainPatch::kTurnShift];
                fn_7FC8FD64(m, &pos, 3);
                const s32 kind = what & TerrainPatch::kKindMask;
                if (InSpans(column, row)) StaticModelDraw(gTileTerrain.mKinds[kind].mModels[0], m, 0, 0x88);
            }
        }
    }
    fn_7FD3B5A8();
}

void TerrainSetFog(f32 fog) { gTerrainWalk.mFog = fog; }

void TerrainAddLight(const Vec3* pos, f32 radius) {
    s32 firstColumn, firstRow, lastColumn, lastRow;
    s32 column, row, kind;
    f32 bottom;
    TerrainPatch* patch = gTileTerrain.mPatches;
    Vec3 center, size, around;
    VecSet(&around, radius, radius, radius);
    fn_7FC8F9F0(&center, &patch->mToGrid, pos);
    fn_7FC8FBEC(&size, &patch->mToGrid, &around);
    bottom = center.y - size.y;
    if (patch->mHeight <= bottom) return;
    firstColumn = AT_LEAST(fn_7FC8F94C(center.x - size.x), 0);
    firstRow = AT_LEAST(fn_7FC8F94C(center.z - size.z), 0);
    lastColumn = AT_MOST(fn_7FC8F94C(center.x + size.x), patch->mColumns - 1);
    lastRow = AT_MOST(fn_7FC8F94C(center.z + size.z), patch->mRows - 1);
    for (row = firstRow; row <= lastRow; row++) {
        for (column = firstColumn; column <= lastColumn; column++) {
            kind = patch->mTiles[column + row * patch->mColumns] & TerrainPatch::kKindMask;
            if (gTileTerrain.mKinds[kind].mHigh > center.y - size.y)
                gTileTerrain.mLit[(column >> 5) + row * gTileTerrain.mLitWords] |= 1 << (column & 31);
        }
    }
}

void TerrainAddDecal(const Vec3* pos, void* texture, f32 radius) {
    s32 firstColumn, firstRow, lastColumn, lastRow;
    TerrainPatch* patch = gTileTerrain.mPatches;
    Vec3 center, size, around;
    VecSet(&around, radius, radius, radius);
    fn_7FC8F9F0(&center, &patch->mToGrid, pos);
    fn_7FC8FBEC(&size, &patch->mToGrid, &around);
    firstColumn = AT_LEAST(fn_7FC8F94C(center.x - size.x), 0);
    firstRow = AT_LEAST(fn_7FC8F94C(center.z - size.z), 0);
    lastColumn = AT_MOST(fn_7FC8F94C(center.x + size.x), patch->mColumns - 1);
    lastRow = AT_MOST(fn_7FC8F94C(center.z + size.z), patch->mRows - 1);
    if (gTileTerrain.mNumDecals < TileTerrain::kMaxDecals) {
        TerrainDecal* decal = &gTileTerrain.mDecals[gTileTerrain.mNumDecals++];
        decal->mFirstColumn = firstColumn;
        decal->mFirstRow = firstRow;
        decal->mLastColumn = lastColumn;
        decal->mLastRow = lastRow;
        decal->mTexture = texture;
    }
}

void fn_7FCBCC68(Camera*) {
    if (gTileTerrain.mNumPatches) {
        MemClear(gTileTerrain.mLit, gTileTerrain.mLitWords * gTileTerrain.mPatches->mRows * 4);
        gTileTerrain.mNumDecals = 0;
    }
}

void TerrainDraw(Camera* camera) {
    if (gTerrainWalk.mFog != 1.0f) {
        if (gTerrainWalk.mFog <= 0.0f) return;
        MissionFogOn(gTerrainWalk.mFog);
    }
    for (s32 i = 0; i < gTileTerrain.mNumPatches; i++) {
        TerrainPatch* patch = &gTileTerrain.mPatches[i];
        TileFlickersUpdate(patch);
        fn_7FC8FAD4(gTerrainWalk.mVolume.mPoints, &patch->mToGrid, camera->mPoints, ViewVolume::kNumPoints);
        gTerrainWalk.mColumn = fn_7FC8F94C(gTerrainWalk.mVolume.mPoints[0].x);
        gTerrainWalk.mRow = fn_7FC8F94C(gTerrainWalk.mVolume.mPoints[0].z);
        TerrainHull(&gTerrainWalk.mVolume, gTerrainWalk.mHull, &gTerrainWalk.mOutline);
        TerrainPlanes(&gTerrainWalk.mVolume, gTerrainWalk.mColumn, gTerrainWalk.mRow, &gTerrainWalk.mNumDown, &gTerrainWalk.mNumUp,
                      gTerrainWalk.mHeights, gTerrainWalk.mSlopesX, gTerrainWalk.mSlopesZ);
        TerrainSpans(patch);
        TerrainDrawPatch(camera, patch);
    }
    if (gTerrainWalk.mFog != 1.0f) MissionFogOn(1.0f);
}

void fn_7FCBCDF8() {
    if (gTileTerrain.mNumPatches) {
        if (gTerrainWalk.mFog != 1.0f) {
            if (gTerrainWalk.mFog <= 0.0f) return;
            MissionFogOn(gTerrainWalk.mFog);
        }
        fn_7FD34414(lbl_80096200, true);
        TilesDrawFading(gTerrainShade);
        fn_7FD34414(lbl_80096200, false);
        if (gTileTerrain.mNumDecals) TerrainDrawDecals(gTileTerrain.mPatches);
        if (gTerrainWalk.mFog != 1.0f) MissionFogOn(1.0f);
    }
}

f32 TerrainShade() {
    Vec3 way;
    Vec4 turn;
    RayHit hit;
    f32 nearest = 1e10f;
    for (s32 i = -1; i <= 1; i++) {
        fn_7FC8EAD4(&turn, &gGame.mCamera.mPlace.mAxis.y, 20.0f * f32(i));
        fn_7FC8E9E0(&way, &gGame.mCamera.mPlace.mAxis.z, &turn);
        way.x *= 0.7f;
        way.y = 0.7f * way.y + -0.3f;
        way.z *= 0.7f;
        if (TerrainRay(&gGame.mCamera.mPlace.mPos, &way, 0xC, &hit, 550.0f) && hit.mDistance < nearest) nearest = hit.mDistance;
    }
    const f32 far = nearest - 85.0f;
    f32 part = far < 0.0f ? 0.0f : far > 450.0f ? 450.0f : far;
    part /= 450.0f;
    part = gShadeLeast + part * gShadeRange;
    return part;
}

// Loading it

static inline f32 AtMost(f32 a, f32 b) { return a <= b ? a : b; }
static inline f32 AtLeast(f32 a, f32 b) { return a >= b ? a : b; }

void TerrainFindBounds() {
    s32 i, j;
    for (i = 0; i < gTileTerrain.mNumKinds; i++) {
        f32 low = gTileTerrain.mKinds[i].mBottom;
        f32 high = gTileTerrain.mKinds[i].mTop;
        for (j = 0; j < gTileTerrain.mTowerLists[i].mCount; j++) {
            const s32 tower = gTileTerrain.mTowerLists[i].mTowers[j];
            const s32 spot = gTileTerrain.mKinds[i].mFirstSpot + j;
            f32 y = gTileTerrain.mTowers[tower].mBottom + gTileTerrain.mSpots[spot].mPos.y;
            low = AT_MOST(low, y);
            y = gTileTerrain.mTowers[tower].mTop + gTileTerrain.mSpots[spot].mPos.y;
            high = AT_LEAST(high, y);
        }
        gTileTerrain.mKinds[i].mLow = low;
        gTileTerrain.mKinds[i].mHigh = high;
    }
    for (s32 k = 0; k < gTileTerrain.mNumPatches; k++) {
        TerrainPatch* const patch = &gTileTerrain.mPatches[k];
        f32 low = gTileTerrain.mKinds[0].mLow;
        f32 high = gTileTerrain.mKinds[0].mHigh;
        for (j = 1; j < gTileTerrain.mNumKinds; j++) {
            low = AT_MOST(low, gTileTerrain.mKinds[j].mLow);
            high = AT_LEAST(high, gTileTerrain.mKinds[j].mHigh);
        }
        patch->mLow = low;
        patch->mHeight = high;
    }
}

// Turns m by a quarter; x and z are for its columns. A macro, as the two functions that use it keep them in different places.
#define QUARTER_TURN(m, x, z)   \
    fn_7FC90F54(&x, 0, &m);     \
    fn_7FC90F54(&z, 2, &m);     \
    VecNeg(&z, &z);             \
    fn_7FC8FD64(&m, &z, 0);     \
    fn_7FC8FD64(&m, &x, 2)

void TerrainPlacePatches() {
    s32 i, turn;
    TerrainPatch* patch;
    for (i = 0; i < gTileTerrain.mNumPatches; i++) {
        Mtx34 m, move;
        Vec3 up, x, z;
        patch = &gTileTerrain.mPatches[i];
        fn_7FC8FC40(&up, &patch->mAlong, &patch->mAcross);
        fn_7FC8FD08(&m, &patch->mAcross, &up, &patch->mAlong);
        fn_7FC90730(&m, 1.0f / patch->mCell.x, 1.0f / patch->mCell.y, 1.0f / patch->mCell.z);
        fn_7FC8FF44(&move, -patch->mPos.x, -patch->mPos.y, -patch->mPos.z);
        fn_7FC90610(&patch->mToGrid, &m, &move);
        fn_7FC8FDE4(&m, &patch->mAcross, &up, &patch->mAlong, &patch->mPos);
        for (turn = 0; turn < 4; turn++) {
            patch->mTurns[turn] = m;
            QUARTER_TURN(m, x, z);
        }
    }
    // Only for the last one; there never are more.
    patch->mMiddle.x = 0.5f * f32(patch->mColumns);
    patch->mMiddle.y = 0.5f * (patch->mLow + patch->mHeight);
    patch->mMiddle.z = 0.5f * f32(patch->mRows);
    patch->mHalf.x = 0.5f * f32(patch->mColumns) - 0.5f * f32(patch->mColumns) / 400000.0f;
    patch->mHalf.y = AT_LEAST(0.5f * (patch->mHeight - patch->mLow), 1.0f);
    patch->mHalf.z = 0.5f * f32(patch->mRows) - 0.5f * f32(patch->mRows) / 400000.0f;
}

const char* kModelFiles[4] = {"su", "ge", "si", "cl"};

// One of the versions of a tile or tower. The last file is only for the best one.
void TerrainLoadModel(bool sharp, const char* prefix, s32 number, s32 version, void** files, StaticModel** models) {
    void* found[4];
    char name[64];
    ImageFilter filters[2];
    for (s32 i = 0; i < 4; i++) {
        fn_80051498(name, "%s%02d/%04d_%1d_%s", prefix, number, number, version, kModelFiles[i]);
        void* const file = fn_7FD5A8A4(name, nullptr);
        if (i == 3 && (version != 0 || !file)) {
            found[i] = nullptr;
            files[version * 4 + i] = nullptr;
        } else {
            found[i] = file;
            files[version * 4 + i] = file;
        }
    }
    if (sharp && version == 1) {
        fn_7FD33D58(lbl_80096200, filters);
        filters[0].mBias = -1.0f;
        models[version] = StaticModelNew(name, static_cast<ModelSkeleton*>(found[0]), static_cast<ModelGeometry*>(found[1]),
                                         static_cast<ModelTextures*>(found[2]), static_cast<ModelCollision*>(found[3]),
                                         reinterpret_cast<s32>(filters));
    } else {
        models[version] = StaticModelNew(name, static_cast<ModelSkeleton*>(found[0]), static_cast<ModelGeometry*>(found[1]),
                                         static_cast<ModelTextures*>(found[2]), static_cast<ModelCollision*>(found[3]), 0);
    }
}

// The trenches: the kinds of tiles that only stand in the middle
struct TerrainKindFlags {
    u8 mKinds[16];
};

// More of the surface around the map, 6 km to each side, of tiles taken by chance.
void TerrainEnlarge(TerrainPatch* patch) {
    if (!gTileTerrain.x00_) return;
    s32 column, row;
    s32 i, y, count, columns, rows, moreColumns, moreRows;
    const u8* middle = nullptr;
    TerrainKindFlags first, second;
    if (gGame.mMission == kMissionDs1 && gGame.mMissionPart == 2) {
        static const TerrainKindFlags kFirst = {{1, 1, 1, 1, 0, 0, 0, 0, 0, 1, 1, 0, 1, 0, 0, 0}};
        first = kFirst;
        middle = first.mKinds;
    } else if (gGame.mMission == kMission16 && gGame.mMissionPart == 1) {
        static const TerrainKindFlags kSecond = {{1, 1, 1, 1, 0, 0, 0, 0, 0, 1, 1, 0, 0, 0, 0, 1}};
        second = kSecond;
        middle = second.mKinds;
    }
    for (i = 0, count = 0; i < gTileTerrain.mNumKinds; i++) {
        if (!middle || !middle[i]) count++;
    }
    u8* const kinds = static_cast<u8*>(HeapAlloc(count, 0));
    s32 at;
    for (i = 0, at = 0; i < gTileTerrain.mNumKinds; i++) {
        if (!middle || !middle[i]) kinds[at++] = i;
    }
    moreColumns = s32(6000.0f / patch->mCell.x);
    moreRows = s32(6000.0f / patch->mCell.z);
    columns = patch->mColumns + 2 * moreColumns;
    rows = patch->mRows + 2 * moreRows;
    u8* const tiles = static_cast<u8*>(HeapAlloc(columns * rows, 0));
    VecAddScaled(&patch->mPos, &patch->mPos, &patch->mAcross, f32(-moreColumns) * patch->mCell.x);
    VecAddScaled(&patch->mPos, &patch->mPos, &patch->mAlong, f32(-moreRows) * patch->mCell.z);
    for (y = 0; y < rows; y++) {
        for (i = 0; i < columns; i++) {
            column = i - moreColumns;
            row = y - moreRows;
            if (column >= 0 && column < patch->mColumns && row >= 0 && row < patch->mRows) {
                tiles[i + y * columns] = patch->mTiles[column + row * patch->mColumns];
            } else {
                PseudoDes(reinterpret_cast<u32*>(&column), reinterpret_cast<u32*>(&row));
                column = u32(column) % u32(count);
                tiles[i + y * columns] = ((row >> 8) & 0xC0) | kinds[column];
            }
        }
    }
    patch->mColumns = columns;
    patch->mRows = rows;
    patch->mTiles = tiles;
    HeapFree(kinds);
}

void TerrainLoadTowerLists() {
    s32 i, j;
    gTileTerrain.mTowerLists = static_cast<TerrainTowerList*>(fn_7FD5A8A4("bmap", nullptr));
    for (gTileTerrain.mNumTowers = i = 0; i < gTileTerrain.mNumKinds; i++) {
        for (j = 0; j < gTileTerrain.mTowerLists[i].mCount; j++) {
            if (gTileTerrain.mTowerLists[i].mTowers[j] >= gTileTerrain.mNumTowers)
                gTileTerrain.mNumTowers = gTileTerrain.mTowerLists[i].mTowers[j] + 1;
        }
    }
    gTileTerrain.mTowers = static_cast<TerrainTower*>(HeapAlloc(gTileTerrain.mNumTowers * sizeof(TerrainTower), 0x100));
    for (i = 0; i < gTileTerrain.mNumKinds; i++) {
        for (j = 0; j < gTileTerrain.mTowerLists[i].mCount; j++)
            gTileTerrain.mTowers[gTileTerrain.mTowerLists[i].mTowers[j]].mUsed = true;
    }
}

s32 TerrainQuarterTurns(const Mtx34* place) {
    Vec3 x, z;
    Mtx34 m;
    fn_7FC8FC80(&m);
    s32 i;
    for (i = 0; i < 4; i++) {
        f32 most = 0.0f;
        for (s32 row = 0; row < 3; row++) {
            for (s32 column = 0; column < 3; column++)
                most = AT_LEAST(most, FAbs(m.m[row][column] - place->m[row][column]));
        }
        if (most < 0.00001f) break;
        QUARTER_TURN(m, x, z);
    }
    return i;
}

void TerrainLoadSpots() {
    char name[64];
    s32 i, j, count, first;
    for (i = 0, count = 0; i < gTileTerrain.mNumKinds; i++) count += gTileTerrain.mTowerLists[i].mCount;
    gTileTerrain.mSpots = static_cast<TerrainSpot*>(HeapAlloc(count * sizeof(TerrainSpot), 0));
    first = 0;
    for (i = 0; i < gTileTerrain.mNumKinds; i++) {
        TerrainTile* const tile = &gTileTerrain.mKinds[i];
        if (gTileTerrain.mTowerLists[i].mCount) {
            fn_80051498(name, "_tile%02d/%04d_0_lm", i, i);
            const Mtx34* const places = static_cast<const Mtx34*>(fn_7FD5A8A4(name, nullptr));
            for (j = 0; j < gTileTerrain.mTowerLists[i].mCount; j++) {
                fn_7FC90F78(&gTileTerrain.mSpots[first + j].mPos, &places[j]);
                gTileTerrain.mSpots[first + j].mTurn = TerrainQuarterTurns(&places[j]);
            }
        }
        tile->mFirstSpot = first;
        first += gTileTerrain.mTowerLists[i].mCount;
    }
}

static inline void ModelBounds(StaticModel* model, f32* bottom, f32* top, f32* volume) {
    ModelCorners box;
    StaticModelBox(model, &box);
    *bottom = box.mMin.y;
    *top = box.mMax.y;
    *volume = (box.mMax.x - box.mMin.x) * (box.mMax.y - box.mMin.y) * (box.mMax.z - box.mMin.z);
}

void TerrainLoadTiles() {
    char prefix[32];
    char name[64];
    fn_80051498(prefix, "_tile");
    for (s32 i = 0; i < gTileTerrain.mNumKinds; i++) {
        s32 j;
        TerrainTile* const tile = &gTileTerrain.mKinds[i];
        for (j = 0;; j++) {
            TerrainLoadModel(true, prefix, i, j, tile->mFiles[0], tile->mModels);
            fn_80051498(name, "%s%02d/%04d_%1d_su", prefix, i, i, j + 1);
            if (!fn_7FD5A8A4(name, nullptr)) {
                tile->mNumModels = j + 1;
                break;
            }
        }
        tile->mFlat = fn_7FC12220(tile->mModels[1]);
        ModelBounds(tile->mModels[0], &tile->mBottom, &tile->mTop, &tile->mVolume);
    }
}

static inline void ModelMiddle(TerrainTower* tower) {
    ModelCorners box;
    StaticModelBox(tower->mModels[0], &box);
    tower->mMiddle.x = 0.5f * (box.mMin.x + box.mMax.x);
    tower->mMiddle.y = 0.5f * (box.mMin.y + box.mMax.y);
    tower->mMiddle.z = 0.5f * (box.mMin.z + box.mMax.z);
    tower->mSize.x = 0.5f * (box.mMax.x - box.mMin.x);
    tower->mSize.y = 0.5f * (box.mMax.y - box.mMin.y);
    tower->mSize.z = 0.5f * (box.mMax.z - box.mMin.z);
}

void TerrainLoadTowers() {
    char prefix[32];
    char name[64];
    fn_80051498(prefix, "_bldg");
    for (s32 i = 0; i < gTileTerrain.mNumTowers; i++) {
        TerrainTower* const tower = &gTileTerrain.mTowers[i];
        if (!tower->mUsed) continue;
        for (s32 j = 0;; j++) {
            TerrainLoadModel(false, prefix, i, j, tower->mFiles[0], tower->mModels);
            fn_80051498(name, "%s%02d/%04d_%1d_su", prefix, i, i, j + 1);
            if (!fn_7FD5A8A4(name, nullptr)) {
                tower->mNumModels = j + 1;
                break;
            }
        }
        ModelBounds(tower->mModels[0], &tower->mBottom, &tower->mTop, &tower->mVolume);
        ModelMiddle(tower);
    }
    // How many there are of the mission's towers that fade early, then their numbers.
    const s8* const early = reinterpret_cast<const s8*>(fn_7FC081C4());
    const u32 count = early[0];
    for (s32 at = 0; u32(at) < count; at++) gTileTerrain.mTowers[early[at + 1]].mFade = 1;
}

const f32 kTowerFades[TowerFades::kNumLevels][2] = {{1.3f * 700.0f, 1.3f * 900.0f}, {1.3f * 1200.0f, 1.3f * 1350.0f},
                                                    {1.3f * 1700.0f, 1.3f * 1800.0f}};

static inline void SetTowerFade(s32 level) {
    TowerFade* const usual = &gTowerFades.mLevels[0][level];
    TowerFade* const farther = &gTowerFades.mLevels[1][level];
    usual->mStart = kTowerFades[level][0] * kTowerFades[level][0];
    usual->mEnd = kTowerFades[level][1] * kTowerFades[level][1];
    usual->mScale = 511.99f / (usual->mEnd - usual->mStart);
    farther->mStart = 3.5f * usual->mStart;
    farther->mEnd = 3.5f * usual->mEnd;
    farther->mScale = 511.99f / (farther->mEnd - farther->mStart);
}

void TerrainSetup() {
    const u8 corners[7][2] = {{0, 1}, {1, 1}, {1, 0}, {0, 0}, {0, 1}, {1, 1}, {1, 0}};
    u32 squares, lights;
    MissionGetTerrain(reinterpret_cast<MissionTerrain*>(&gTileTerrain));
    gShadeRange = fn_7FC0811C();
    gShadeLeast = fn_7FC08140();
    for (s32 i = 0; i < 3; i++) SetTowerFade(i);
    const TerrainPatch* const patch = gTileTerrain.mPatches;
    MemClear(&gTerrainWalk, sizeof(gTerrainWalk));
    gTerrainWalk.mMaxSpans = TerrainRows(AT_MOST(patch->mCell.x, patch->mCell.z));
    gTerrainWalk.mFog = 1.0f;
    const u32 size = gTerrainWalk.mMaxSpans * sizeof(TerrainSpan);
    squares = gTileTerrain.mMaxSquares * sizeof(GroundSquare);
    lights = gTileTerrain.mMaxSquares * (3 * sizeof(Vec3));
    gTerrainWalk.mSpans = static_cast<TerrainSpan*>(HeapAlloc(size, 0));
    gSquares = static_cast<GroundSquare*>(HeapAlloc(squares, 0));
    gSquareTurn = 0;
    gSquareLights[0] = static_cast<Vec3*>(HeapAlloc(lights, 0));
    gSquareLights[1] = gSquareLights[0] + gTileTerrain.mMaxSquares;
    gSquareLights[2] = gSquareLights[1] + gTileTerrain.mMaxSquares;
    gSquareCorners = static_cast<u8(*)[2]>(HeapAlloc(sizeof(corners), 0));
    MemCopy(gSquareCorners, corners, sizeof(corners));
}

void TerrainFindMaterials() {
    s32 i, j;
    for (i = 0; i < gTileTerrain.mNumTowers; i++) {
        TerrainTower* const tower = &gTileTerrain.mTowers[i];
        if (tower->mUsed) {
            for (j = 0; j < tower->mNumModels; j++) TilesFindMaterials(&tower->mMaterials[j].mList, tower->mModels[j]);
        }
    }
    for (i = 0; i < gTileTerrain.mNumKinds; i++) {
        TerrainTile* const tile = &gTileTerrain.mKinds[i];
        TilesFindMaterials(&tile->mMaterials[0].mList, tile->mModels[0]);
        if (!tile->mFlat) TilesFindMaterials(&tile->mMaterials[1].mList, tile->mModels[1]);
    }
}

// "tmap"
struct TerrainFile {
    s32 mNumPatches;
    s32 mNumKinds;
    TerrainPatch mPatches[1];
};

void TerrainLoad() {
    s32 i;
    if (!fn_7FD5A8A4("tmap", nullptr)) {
        gTileTerrain.mNumPatches = 0;
        return;
    }
    TerrainFile* const file = static_cast<TerrainFile*>(fn_7FD5A8A4("tmap", nullptr));
    gTileTerrain.mNumPatches = file->mNumPatches;
    gTileTerrain.mNumKinds = file->mNumKinds;
    gTileTerrain.mPatches = file->mPatches;
    for (s32 i = 0; i < gTileTerrain.mNumPatches; i++) {
        TerrainPatch* const patch = &gTileTerrain.mPatches[i];
        patch->mCell.y = 1.0f;
        patch->mTiles = reinterpret_cast<u8*>(reinterpret_cast<u32>(patch->mTiles) + reinterpret_cast<u32>(patch));
    }
    gTileTerrain.mKinds = static_cast<TerrainTile*>(HeapAlloc(gTileTerrain.mNumKinds * sizeof(TerrainTile), 0));
    MemClear(gTileTerrain.mKinds, gTileTerrain.mNumKinds * sizeof(TerrainTile));
    TerrainSetup();
    TerrainLoadTowerLists();
    TerrainLoadSpots();
    TerrainLoadTiles();
    TerrainLoadTowers();
    TerrainPatch* const patch = gTileTerrain.mPatches;
    TerrainEnlarge(patch);
    gTileTerrain.mLitWords = (patch->mColumns + 31) / 32;
    gTileTerrain.mLit = static_cast<u32*>(HeapAlloc(gTileTerrain.mLitWords * patch->mRows * 4, 0));
    gTileTerrain.mDecals = static_cast<TerrainDecal*>(HeapAlloc(TileTerrain::kMaxDecals * sizeof(TerrainDecal), 0));
    TerrainFindBounds();
    for (s32 i = 0; i < gTileTerrain.mNumKinds; i++) {
        TileSphere* const sphere = &gTileTerrain.mKinds[i].mSphere;
        f32 high;
        VecSet(&sphere->mCenter, 0.0f, 0.5f * (gTileTerrain.mKinds[i].mLow + (high = gTileTerrain.mKinds[i].mHigh)), 0.0f);
        Vec3 corner;
        VecSet(&corner, 0.5f * gTileTerrain.mPatches->mCell.x, high, 0.5f * gTileTerrain.mPatches->mCell.z);
        VecSub(&corner, &corner, &sphere->mCenter);
        sphere->mRadius = fn_7FC90A9C(&corner);
    }
    TerrainPlacePatches();
    TerrainFindMaterials();
    RaysAddGround(TerrainRay, TerrainSphereRay);
    fn_7FD342E4(lbl_80096200, TerrainAddLight);
    fn_7FD345E0(lbl_80096200, TerrainAddDecal);
    TileFlickersClear();
}

void TerrainTeardown() {
    s32 i, j;
    if (!gTileTerrain.mNumPatches) return;
    fn_7FD345FC(lbl_80096200, TerrainAddDecal);
    fn_7FD34300(lbl_80096200, TerrainAddLight);
    RaysRemoveGround(TerrainRay, TerrainSphereRay);
    if (gTileTerrain.x00_) HeapFree(gTileTerrain.mPatches->mTiles);
    for (i = gTileTerrain.mNumTowers - 1; i >= 0; i--) {
        if (gTileTerrain.mTowers[i].mUsed) {
            for (j = gTileTerrain.mTowers[i].mNumModels - 1; j >= 0; j--) StaticModelDelete(gTileTerrain.mTowers[i].mModels[j]);
        }
    }
    for (i = gTileTerrain.mNumKinds - 1; i >= 0; i--) {
        for (j = gTileTerrain.mKinds[i].mNumModels - 1; j >= 0; j--) StaticModelDelete(gTileTerrain.mKinds[i].mModels[j]);
    }
    HeapFree(gTileTerrain.mSpots);
    HeapFree(gTileTerrain.mTowers);
    HeapFree(gSquareCorners);
    HeapFree(gSquareLights[0]);
    HeapFree(gSquares);
    HeapFree(gTileTerrain.mDecals);
    HeapFree(gTileTerrain.mLit);
    HeapFree(gTerrainWalk.mSpans);
    HeapFree(gTileTerrain.mKinds);
    MemClear(&gTileTerrain, sizeof(gTileTerrain));
}
