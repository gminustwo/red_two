#include "Engine/HeightCorners.hpp"

#include "Engine/HeightShadow.hpp"
#include "Engine/HeightTerrain.hpp"
#include "Engine/Math.hpp"
#include "Game/CraftCamera.hpp"
#include "System/Heap.hpp"

#define AT_LEAST(a, b) ((a) >= (b) ? (a) : (b))
#define AT_MOST(a, b) ((a) <= (b) ? (a) : (b))
#define LARGER(a, b) ((a) > (b) ? (a) : (b))

HeightSquares gHeightSquares;

// The level of a block is the larger of its column's and its row's.
#define LEVELS_AT(level, terrain, column, row)                                                              \
    if (column >= HeightTerrain::kFirst && column < HeightTerrain::kLast && row >= HeightTerrain::kFirst && \
        row < HeightTerrain::kLast) {                                                                       \
        forColumn = terrain->mColumnLevels[column - HeightTerrain::kFirst];                                 \
        forRow = terrain->mRowLevels[row - HeightTerrain::kFirst];                                          \
        level = forColumn | forRow;                                                                         \
    } else {                                                                                                \
        level = HeightTerrain::kOutside;                                                                    \
    }

#define FULL_HEIGHT(terrain, x, z) \
    terrain->mHeights[(x - terrain->mFirstColumn * 8) + terrain->mStride * (z - terrain->mFirstRow * 8)]

// The height at a corner of the grid, in steps. Beside the map it is that of the edge. The same as in Game/HeightRay.cpp.
static inline s32 HeightAt(const HeightTerrain* terrain, s32 x, s32 z) {
    long column = x >> HeightTerrain::kBlockShift;
    long row = z >> HeightTerrain::kBlockShift;
    s32 forColumn;
    s32 forRow;
    s32 level;
    LEVELS_AT(level, terrain, column, row)
    if (level == 0) return FULL_HEIGHT(terrain, x, z);
    if (level & HeightTerrain::kOutside) {
        x = AT_MOST(AT_LEAST(x, 0L), terrain->mColumns * 8);
        z = AT_MOST(AT_LEAST(z, 0L), terrain->mRows * 8);
        column = AT_MOST(AT_LEAST(column, 0L), terrain->mColumns - 1);
        row = AT_MOST(AT_LEAST(row, 0L), terrain->mRows - 1);
        LEVELS_AT(level, terrain, column, row)
        if (level & HeightTerrain::kOutside) return -0x80;
        if (level == 0) return FULL_HEIGHT(terrain, x, z);
    }
    level = LARGER(forColumn, forRow);
    const s32 number = level >> 5;
    const s32 piece = (level >> 3) & 3;
    const HeightLevel* heights = &terrain->mLevels[number];
    x -= heights->mFirstColumn[piece] * 8;
    z -= heights->mFirstRow[piece] * 8;
    const s32 stride = heights->mStride[piece];
    const s8* at = heights->mHeights[piece];
    const s32 shift = number + 1;
    s32 mask = 1 << shift;
    at += x >> shift;
    at += stride * (z >> shift);
    mask--;
    const s32 finer = 7 - number;
    const s32 partX = (x & mask) << finer;
    const s32 partZ = ((z & mask) << finer) - 0x100;
    s32 low;
    s32 slopeX;
    s32 slopeZ;
    if (partX + partZ <= 0) {
        const s32 corner = at[0];
        low = at[stride];
        const s32 right = at[1];
        slopeX = corner - right;
        slopeZ = corner - low;
    } else {
        low = at[stride];
        const s32 corner = at[stride + 1];
        const s32 right = at[1];
        slopeX = low - corner;
        slopeZ = right - corner;
    }
    return low - ((slopeX * partX + slopeZ * partZ) >> 8);
}

// The normal is the mean of the six triangles around the corner.
void HeightCornerMake(HeightCorner* corner, s32 level, s32 x, s32 z) {
    const HeightTerrain* terrain = gHeightTerrains.mTerrains;
    const s32 step = 1 << level;
    corner->mHeight = HeightAt(terrain, x, z);
    const s32 back = HeightAt(terrain, x, z - step);
    const s32 backRight = HeightAt(terrain, x + step, z - step);
    const s32 left = HeightAt(terrain, x - step, z);
    const s32 right = HeightAt(terrain, x + step, z);
    const s32 frontLeft = HeightAt(terrain, x - step, z + step);
    const s32 front = HeightAt(terrain, x, z + step);
    const f32 nx = f32((frontLeft - front) + 2 * (left - right) - (backRight - back)) * (terrain->mCell.y * terrain->mCell.z);
    const f32 ny = f32(6 * step) * (terrain->mCell.x * terrain->mCell.z);
    const f32 nz = f32((backRight - right) + 2 * (back - front) - (frontLeft - left)) * (terrain->mCell.x * terrain->mCell.y);
    Vec3 normal;
    normal.x = nx;
    normal.y = ny;
    normal.z = nz;
    fn_7FC90D50(&normal);
    corner->mNormal[0] = fn_7FC8F94C(0.5f + 127.0f * normal.x);
    corner->mNormal[1] = fn_7FC8F94C(0.5f + 127.0f * normal.y);
    corner->mNormal[2] = fn_7FC8F94C(0.5f + 127.0f * normal.z);
    HeightCornerShadow(corner, terrain, x, z, step);
}

static inline s32 Distance(s32 a, s32 b) { return a - b >= 0 ? a - b : -(a - b); }
static inline s32 Least(const s32& a, const s32& b) { return a <= b ? a : b; }

// A place in the square's memory after a step, for a step that is not too far below 0
#define WRAPPED(a, size) ((((size) << 16) + (a)) % (size))
static inline s32 Moved(s32 at, s32 by, const s32& size) { return (at + (size << 16) + by) % size; }

// Four corners at once: this one and those to its right and below. Places count from the middle.
static inline void MakeFour(HeightSquare* square, const s32& size, s32 column, s32 row) {
    const s32 level = square->mLevel;
    const s32 left = Moved(square->mLeft, column, square->mSize);
    const s32 top = Moved(square->mTop, row, square->mSize);
    s32 number = left + top * size;
    for (u32 i = 0; i < 4; i++) {
        const s32 x = column + (i & 1);
        const s32 z = row + (i >> 1);
        HeightCornerMake(&square->mCorners[number], square->mLevel, square->mColumn + x << level, square->mRow + z << level);
        number += i & 1 ? size - 1 : 1;
    }
}

void HeightSquareMove(HeightSquare* square, bool right, bool down, s32 column, s32 row) {
    const s32 size = square->mSize;
    s32 first, last;                        // the columns that are done already
    const s32 edge = size / 2 - 1;
    const s32 wayX = Distance(column, square->mColumn);
    const s32 wayZ = Distance(row, square->mRow);
    const s32 lastX = Least(wayX, size) - 2;
    const s32 lastZ = Least(wayZ, size) - 2;
    const s32 farX = wayX + edge;
    const s32 farZ = wayZ + edge;
    for (s32 i = 0; i <= lastX; i += 2) {
        for (s32 k = 0; k < size; k += 2) {
            const s32 x = right ? farX - i : -(farX - i);
            const s32 z = down ? farZ - k : -(farZ - k);
            MakeFour(square, size, x, z);
        }
    }
    if (right) {
        last = farX;
        first = farX - lastX;
    } else {
        first = -farX;
        last = -(farX - lastX);
    }
    for (s32 i = 0; i <= lastZ; i += 2) {
        for (s32 k = 0; k < size; k += 2) {
            const s32 x = right ? farX - k : -(farX - k);
            const s32 z = down ? farZ - i : -(farZ - i);
            if (x < first || x > last) MakeFour(square, size, x, z);
        }
    }
}

void HeightSquaresMove(const Vec3* pos, bool right, bool down) {
    const s32 x = fn_7FC8F94C(pos->x * f32(1 << gHeightSquares.mLastLevel));
    const s32 z = fn_7FC8F94C(pos->z * f32(1 << gHeightSquares.mLastLevel));
    for (s32 i = gHeightSquares.mLastLevel; i >= 0; i--) {
        s32 column, row;
        HeightSquare* square = &gHeightSquares.mSquares[i];
        column = x >> i & ~1;
        row = z >> i & ~1;
        HeightSquareMove(square, right, down, column, row);
        square->mLeft = Moved(square->mLeft, column - square->mColumn, square->mSize);
        square->mTop = Moved(square->mTop, row - square->mRow, square->mSize);
        square->mColumn = column;
        square->mRow = row;
    }
    gHeightSquares.mPos = *pos;
}

static inline void MoveTo(const Vec3* pos) {
    HeightSquaresMove(pos, pos->x >= gHeightSquares.mPos.x, pos->z >= gHeightSquares.mPos.z);
}

void fn_7FCC8E10(const Vec3* pos) { MoveTo(pos); }

void fn_7FCC8E64(HeightCorner** cell, s32* left, s32* rowsLeft, s32* size, s32 level, s32 x, s32 z) {
    const HeightSquare* square = &gHeightSquares.mSquares[level];
    const s32 length = square->mSize;
    const s32 column = WRAPPED(square->mLeft - (square->mColumn - x), length);
    const s32 row = WRAPPED(square->mTop - (square->mRow - z), length);
    *cell = &square->mCorners[column + row * length];
    *left = length - column;
    *rowsLeft = length - row;
    *size = length;
}

void HeightSquaresLoad() {
    gHeightSquares.mLastLevel = gHeightTerrains.mLastLevel;
    HeightSquaresForget();
    s32 i;
    u32 bytes = 0;
    for (i = 0; i <= gHeightSquares.mLastLevel; i++) {
        HeightSquare* square = &gHeightSquares.mSquares[i];
        square->mLevel = i;
        square->mSize = 2 * (2 * (fn_7FC8F94C(gHeightTerrains.mLevelReach[i] / f32(gHeightTerrains.x01c_ << (i + 1))) + 2) - 1);
        square->mCorners = reinterpret_cast<HeightCorner*>(bytes);
        bytes += square->mSize * square->mSize * sizeof(HeightCorner);
    }
    const u32 corners = u32(HeapAlloc(bytes, 0));
    for (i = 0; i <= gHeightSquares.mLastLevel; i++) {
        u32* at = reinterpret_cast<u32*>(&gHeightSquares.mSquares[i].mCorners);
        *at = corners + *at;
    }
    Vec3 pos;
    Camera camera;
    CameraGet(&camera);
    fn_7FC8F9F0(&pos, &gHeightTerrains.mTerrains->mToGrid, &camera.mPoints[0]);
    MoveTo(&pos);
}

void HeightSquaresForget() {
    s32 i;
    s32 far;
    gHeightSquares.mPos.x = f32(far = -1000000);
    gHeightSquares.mPos.y = 0.0f;
    gHeightSquares.mPos.z = -1000000.0f;
    for (i = 0; i <= gHeightSquares.mLastLevel; i++) {
        HeightSquare* square = &gHeightSquares.mSquares[i];
        square->mColumn = long(far) >> i;
        square->mRow = far >> i;
        square->mTop = 0;
        square->mLeft = 0;
    }
}

void HeightSquaresFree() { HeapFree(gHeightSquares.mSquares[0].mCorners); }
