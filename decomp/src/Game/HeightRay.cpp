#include "Game/HeightRay.hpp"

#include "Engine/Math.hpp"
#include "Game/CameraView.hpp"
#include "Game/Game.hpp"
#include "Game/RayCast.hpp"
#include "Game/RayTests.hpp"

#define AT_LEAST(a, b) ((a) >= (b) ? (a) : (b))
#define AT_MOST(a, b) ((a) <= (b) ? (a) : (b))
#define LARGER(a, b) ((a) > (b) ? (a) : (b))

// The level of a block is the larger of its column's and its row's.
#define LEVELS_AT(level, terrain, column, row)                                                       \
    if (column >= HeightTerrain::kFirst && column < HeightTerrain::kLast && row >= HeightTerrain::kFirst && \
        row < HeightTerrain::kLast) {                                                                \
        forColumn = terrain->mColumnLevels[column - HeightTerrain::kFirst];                          \
        forRow = terrain->mRowLevels[row - HeightTerrain::kFirst];                                   \
        level = forColumn | forRow;                                                                  \
    } else {                                                                                         \
        level = HeightTerrain::kOutside;                                                             \
    }

#define FULL_HEIGHT(terrain, x, z) \
    terrain->mHeights[(x - terrain->mFirstColumn * 8) + terrain->mStride * (z - terrain->mFirstRow * 8)]

// The height at a corner of the grid, in steps. Beside the map it is that of the edge.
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

// What is left of a ray, first to last, between the two sides of a box; pos counts from its middle.
static inline bool ClipAxis(HeightGridRay* ray, f32 half, f32 pos, f32 way) {
    if (0.0f == way) return pos <= half && pos >= -half;
    f32 part = (half - pos) / way;
    if (way < 0.0f) {
        if (part > ray->mLast) return false;
        if (part > ray->mFirst) ray->mFirst = part;
        part = (-half - pos) / way;
        if (part < ray->mFirst) return false;
        if (part < ray->mLast) ray->mLast = part;
        return true;
    } else {
        if (part < ray->mFirst) return false;
        if (part < ray->mLast) ray->mLast = part;
        part = (-half - pos) / way;
        if (part > ray->mLast) return false;
        if (part > ray->mFirst) ray->mFirst = part;
        return true;
    }
}

bool HeightClipRay(const HeightTerrain* terrain, HeightGridRay* ray, f32 above) {
    Vec3 half;
    half.x = terrain->mHalf.x;
    half.y = terrain->mHalf.y + above;
    half.z = terrain->mHalf.z;
    ray->mFirst = 0.0f;
    ray->mLast = 1.0f;
    for (int i = 0; i < 3; i++) {
        if (!ClipAxis(ray, (&half.x)[i], (&ray->mFrom.x)[i] - (&terrain->mMiddle.x)[i], (&ray->mWay.x)[i])) {
            ray->mFirst = 0.0f;
            ray->mLast = 1.0f;
            return false;
        }
    }
    if (ray->mFirst > 0.0f) VecAddScaled(&ray->mFrom, &ray->mFrom, &ray->mWay, ray->mFirst);
    if (ray->mFirst > 0.0f || ray->mLast < 1.0f) VecScale(&ray->mWay, &ray->mWay, ray->mLast - ray->mFirst);
    return true;
}

// Whether the ray passes the cell's diagonal, which goes from the high x corner to the high z corner, below the ground there.
static inline bool PassesUnderDiagonal(const Vec3* from, const Vec3* way, f32 x, f32 z, f32 highX, f32 highZ) {
    if (0.0f == way->x + way->z) return 0.0f == way->x;
    const f32 slope = 8.0f * (highX - highZ);
    f32 side;
    if (FAbs(way->z) > FAbs(way->x))
        side = (way->x + way->z) * ((highX - from->y) - slope * (from->z - z)) -
               (way->y + slope * way->z) * (0.125f + ((x - from->x) + (z - from->z)));
    else
        side = (way->x + way->z) * ((highZ - from->y) + slope * (from->x - x)) -
               (way->y - slope * way->x) * (0.125f + ((x - from->x) + (z - from->z)));
    if (way->x + way->z > 0.0f) return side >= 0.0f;
    return side <= 0.0f;
}

// The two halves of a cell; both have the corner highZ.
#define SET_LOW_HALF()                      \
    normal.x = 8.0f * (corner - highX);     \
    normal.y = 1.0f;                        \
    normal.z = 8.0f * (corner - highZ)
#define SET_HIGH_HALF()                     \
    normal.x = 8.0f * (highZ - highBoth);   \
    normal.y = 1.0f;                        \
    normal.z = 8.0f * (highX - highBoth)
#define PLANE_PART()                                                                                                       \
    part = (normal.z * (0.125f + z - from->z) + (normal.x * (x - from->x) + (highZ - from->y))) /                          \
           (way->y + normal.x * way->x + normal.z * way->z)
// Whether the ray is under an edge of the cell where it leaves
#define UNDER_EDGE_X(a, b) (a + 8.0f * (b - a) * ((from->x - x) + way->x * part) >= heightOut)
#define UNDER_EDGE_Z(a, b) (a + 8.0f * (b - a) * ((from->z - z) + way->z * part) >= heightOut)

bool HeightRayCell(const HeightTerrain* terrain, const HeightGridRay* ray, const Vec3* way, f32 part, f32 heightOut,
                   f32 heightIn, s32 column, s32 row, s32 sideIn, s32 sideOut, RayHit* hit) {
    const Vec3* from = &ray->mFrom;
    const f32 corner = HeightAt(terrain, column, row);
    const f32 highX = HeightAt(terrain, column + 1, row);
    const f32 highZ = HeightAt(terrain, column, row + 1);
    const f32 highBoth = HeightAt(terrain, column + 1, row + 1);
    if (AT_MOST(heightOut, heightIn) > AT_LEAST(AT_LEAST(corner, highX), AT_LEAST(highZ, highBoth))) return false;
    Vec3 normal;
    const f32 x = 0.125f * column;
    const f32 z = 0.125f * row;
    // The side it leaves by is given as the one where it comes into the next cell.
    switch (sideIn) {
        case HeightGridRay::kLowX:
            if (sideOut == HeightGridRay::kHighZ) {
                if (UNDER_EDGE_X(corner, highX)) {
                    SET_LOW_HALF();
                    PLANE_PART();
                } else {
                    return false;
                }
            } else if (PassesUnderDiagonal(from, way, x, z, highX, highZ)) {
                SET_LOW_HALF();
                PLANE_PART();
            } else if (sideOut == HeightGridRay::kLowX) {
                if (UNDER_EDGE_Z(highX, highBoth)) {
                    SET_HIGH_HALF();
                    PLANE_PART();
                } else {
                    return false;
                }
            } else {
                if (UNDER_EDGE_X(highZ, highBoth)) {
                    SET_HIGH_HALF();
                    PLANE_PART();
                } else {
                    return false;
                }
            }
            break;
        case HeightGridRay::kLowZ:
            if (sideOut == HeightGridRay::kHighX) {
                if (UNDER_EDGE_Z(corner, highZ)) {
                    SET_LOW_HALF();
                    PLANE_PART();
                } else {
                    return false;
                }
            } else if (PassesUnderDiagonal(from, way, x, z, highX, highZ)) {
                SET_LOW_HALF();
                PLANE_PART();
            } else if (sideOut == HeightGridRay::kLowZ) {
                if (UNDER_EDGE_X(highZ, highBoth)) {
                    SET_HIGH_HALF();
                    PLANE_PART();
                } else {
                    return false;
                }
            } else {
                if (UNDER_EDGE_Z(highX, highBoth)) {
                    SET_HIGH_HALF();
                    PLANE_PART();
                } else {
                    return false;
                }
            }
            break;
        case HeightGridRay::kHighX:
            if (sideOut == HeightGridRay::kLowZ) {
                if (UNDER_EDGE_X(highZ, highBoth)) {
                    SET_HIGH_HALF();
                    PLANE_PART();
                } else {
                    return false;
                }
            } else if (PassesUnderDiagonal(from, way, x, z, highX, highZ)) {
                SET_HIGH_HALF();
                PLANE_PART();
            } else if (sideOut == HeightGridRay::kHighX) {
                if (UNDER_EDGE_Z(corner, highZ)) {
                    SET_LOW_HALF();
                    PLANE_PART();
                } else {
                    return false;
                }
            } else {
                if (UNDER_EDGE_X(corner, highX)) {
                    SET_LOW_HALF();
                    PLANE_PART();
                } else {
                    return false;
                }
            }
            break;
        case HeightGridRay::kHighZ:
            if (sideOut == HeightGridRay::kLowX) {
                if (UNDER_EDGE_Z(highX, highBoth)) {
                    SET_HIGH_HALF();
                    PLANE_PART();
                } else {
                    return false;
                }
            } else if (PassesUnderDiagonal(from, way, x, z, highX, highZ)) {
                SET_HIGH_HALF();
                PLANE_PART();
            } else if (sideOut == HeightGridRay::kHighZ) {
                if (UNDER_EDGE_X(corner, highX)) {
                    SET_LOW_HALF();
                    PLANE_PART();
                } else {
                    return false;
                }
            } else {
                if (UNDER_EDGE_Z(corner, highZ)) {
                    SET_LOW_HALF();
                    PLANE_PART();
                } else {
                    return false;
                }
            }
            break;
    }
    if (part > 1.0f) return false;
    hit->mPart = part;
    hit->mNormal = normal;
    return true;
}

// Goes on along the ray through one block. cells keeps its place from block to block until the ray flies over one.
bool HeightRayBlock(const HeightTerrain* terrain, HeightGridRay* ray, HeightRayWalk* blocks, HeightRayWalk* cells, RayHit* hit) {
    if (!cells->mStarted) {
        const f32 x = 8.0f * ray->mFrom.x;
        const f32 z = 8.0f * ray->mFrom.z;
        if (blocks->mStarted) {
            cells->mColumn = fn_7FC8F94C(x + 8.0f * ray->mWay.x * blocks->mAt);
            cells->mRow = fn_7FC8F94C(z + 8.0f * ray->mWay.z * blocks->mAt);
            cells->mNextX = cells->mStepX * (f32(cells->mColumn + ray->mForwardX) - x);
            cells->mNextZ = cells->mStepZ * (f32(cells->mRow + ray->mForwardZ) - z);
            if (x + z < f32(1 + cells->mColumn + cells->mRow))
                cells->mSide = cells->mNextX <= cells->mNextZ ? 1 - ray->mForwardX : ray->mForwardZ;
            else
                cells->mSide = cells->mNextX <= cells->mNextZ ? ray->mForwardX + 2 : 3 - ray->mForwardZ;
            blocks->mStarted = false;
        } else {
            if (blocks->mSide & 1) {
                cells->mColumn = fn_7FC8F94C(x + 8.0f * ray->mWay.x * blocks->mAt);
                cells->mRow = blocks->mRow * 8 + (ray->mForwardZ ? 0 : 7);
            } else {
                cells->mColumn = blocks->mColumn * 8 + (ray->mForwardX ? 0 : 7);
                cells->mRow = fn_7FC8F94C(z + 8.0f * ray->mWay.z * blocks->mAt);
            }
            cells->mNextX = cells->mStepX * (f32(cells->mColumn + ray->mForwardX) - x);
            cells->mNextZ = cells->mStepZ * (f32(cells->mRow + ray->mForwardZ) - z);
            cells->mSide = blocks->mSide;
        }
        cells->mNextXHeight = ray->mFrom.y + ray->mWay.y * cells->mNextX;
        cells->mNextZHeight = ray->mFrom.y + ray->mWay.y * cells->mNextZ;
        cells->mAt = blocks->mAt;
        cells->mHeight = blocks->mHeight;
        cells->mStarted = true;
    }
    for (;;) {
        while (cells->mNextX <= cells->mNextZ) {
            if (HeightRayCell(terrain, ray, &ray->mWay, cells->mNextX, cells->mNextXHeight, cells->mHeight, cells->mColumn,
                              cells->mRow, cells->mSide, ray->mSideX, hit))
                return true;
            if (cells->mNextX > 1.0f) return false;
            cells->mSide = ray->mSideX;
            cells->mAt = cells->mNextX;
            cells->mHeight = cells->mNextXHeight;
            if (ray->mForwardX) {
                cells->mNextX += cells->mStepX;
                cells->mNextXHeight += cells->mStepXHeight;
                cells->mColumn++;
                if (cells->mColumn == (blocks->mColumn + 1) * 8) return false;
            } else {
                cells->mNextX -= cells->mStepX;
                cells->mNextXHeight -= cells->mStepXHeight;
                cells->mColumn--;
                if (cells->mColumn == blocks->mColumn * 8 - 1) return false;
            }
        }
        while (cells->mNextZ <= cells->mNextX) {
            if (HeightRayCell(terrain, ray, &ray->mWay, cells->mNextZ, cells->mNextZHeight, cells->mHeight, cells->mColumn,
                              cells->mRow, cells->mSide, ray->mSideZ, hit))
                return true;
            if (cells->mNextZ > 1.0f) return false;
            cells->mSide = ray->mSideZ;
            cells->mAt = cells->mNextZ;
            cells->mHeight = cells->mNextZHeight;
            if (ray->mForwardZ) {
                cells->mNextZ += cells->mStepZ;
                cells->mNextZHeight += cells->mStepZHeight;
                cells->mRow++;
                if (cells->mRow == (blocks->mRow + 1) * 8) return false;
            } else {
                cells->mNextZ -= cells->mStepZ;
                cells->mNextZHeight -= cells->mStepZHeight;
                cells->mRow--;
                if (cells->mRow == blocks->mRow * 8 - 1) return false;
            }
        }
    }
}

static inline bool FliesThroughBlock(const HeightTerrain* terrain, const HeightRayWalk* blocks) {
    const HeightBlock* block = &terrain->mBlocks[blocks->mColumn + blocks->mRow * terrain->mColumns];
    return AT_LEAST(blocks->mLow, block->mLow) <= AT_MOST(blocks->mHigh, block->mHigh);
}

bool HeightRayBlocks(const HeightTerrain* terrain, HeightGridRay* ray, RayHit* hit) {
    HeightRayWalk blocks;
    HeightRayWalk cells;
    ray->mForwardX = ray->mWay.x >= 0.0f ? 1 : 0;
    ray->mForwardZ = ray->mWay.z >= 0.0f ? 1 : 0;
    ray->mSideX = 2 - ray->mForwardX * 2;
    ray->mSideZ = 3 - ray->mForwardZ * 2;
    blocks.mStepX = 0.0f != ray->mWay.x ? 1.0f / ray->mWay.x : 1e12f;
    blocks.mStepZ = 0.0f != ray->mWay.z ? 1.0f / ray->mWay.z : 1e12f;
    cells.mStepX = 0.125f * blocks.mStepX;
    cells.mStepZ = 0.125f * blocks.mStepZ;
    blocks.mStepXHeight = ray->mWay.y * blocks.mStepX;
    blocks.mStepZHeight = ray->mWay.y * blocks.mStepZ;
    cells.mStepXHeight = ray->mWay.y * cells.mStepX;
    cells.mStepZHeight = ray->mWay.y * cells.mStepZ;
    blocks.mColumn = fn_7FC8F94C(ray->mFrom.x);
    blocks.mRow = fn_7FC8F94C(ray->mFrom.z);
    blocks.mNextX = blocks.mStepX * (f32(blocks.mColumn + ray->mForwardX) - ray->mFrom.x);
    blocks.mNextZ = blocks.mStepZ * (f32(blocks.mRow + ray->mForwardZ) - ray->mFrom.z);
    blocks.mAt = 0.0f;
    blocks.mNextXHeight = ray->mFrom.y + ray->mWay.y * blocks.mNextX;
    blocks.mNextZHeight = ray->mFrom.y + ray->mWay.y * blocks.mNextZ;
    blocks.mHeight = ray->mFrom.y;
    blocks.mStarted = true;
    cells.mStarted = false;
    for (;;) {
        while (blocks.mNextX <= blocks.mNextZ) {
            blocks.mLow = AT_MOST(blocks.mNextXHeight, blocks.mHeight);
            blocks.mHigh = AT_LEAST(blocks.mNextXHeight, blocks.mHeight);
            if (FliesThroughBlock(terrain, &blocks)) {
                if (HeightRayBlock(terrain, ray, &blocks, &cells, hit)) return true;
            } else {
                cells.mStarted = false;
            }
            if (blocks.mNextX > 1.0f) return false;
            blocks.mAt = blocks.mNextX;
            blocks.mHeight = blocks.mNextXHeight;
            blocks.mSide = ray->mSideX;
            if (ray->mForwardX) {
                blocks.mNextX += blocks.mStepX;
                blocks.mNextXHeight += blocks.mStepXHeight;
                blocks.mColumn++;
            } else {
                blocks.mNextX -= blocks.mStepX;
                blocks.mNextXHeight -= blocks.mStepXHeight;
                blocks.mColumn--;
            }
        }
        while (blocks.mNextZ <= blocks.mNextX) {
            blocks.mLow = AT_MOST(blocks.mNextZHeight, blocks.mHeight);
            blocks.mHigh = AT_LEAST(blocks.mNextZHeight, blocks.mHeight);
            if (FliesThroughBlock(terrain, &blocks)) {
                if (HeightRayBlock(terrain, ray, &blocks, &cells, hit)) return true;
            } else {
                cells.mStarted = false;
            }
            if (blocks.mNextZ > 1.0f) return false;
            blocks.mAt = blocks.mNextZ;
            blocks.mHeight = blocks.mNextZHeight;
            blocks.mSide = ray->mSideZ;
            if (ray->mForwardZ) {
                blocks.mNextZ += blocks.mStepZ;
                blocks.mNextZHeight += blocks.mStepZHeight;
                blocks.mRow++;
            } else {
                blocks.mNextZ -= blocks.mStepZ;
                blocks.mNextZHeight -= blocks.mStepZHeight;
                blocks.mRow--;
            }
        }
    }
}

// Whether the ray meets the water, coming from above, before the ground.
static inline bool WaterRay(const HeightTerrain* terrain, const HeightGridRay* ray, RayHit* hit, f32 above) {
    if (terrain->mHasWater && ray->mWay.y < 0.0f) {
        const f32 part = (terrain->mWater->mHeight + above - ray->mFrom.y) / ray->mWay.y;
        const f32 whole = ray->mFirst + part * (ray->mLast - ray->mFirst);
        if ((0.0f == above ? part : whole) < hit->mPart && whole >= 0.0f && whole < 1.0f) {
            const s32 column = fn_7FC8F94C(ray->mFrom.x + part * ray->mWay.x);
            const s32 row = fn_7FC8F94C(ray->mFrom.z + part * ray->mWay.z);
            if (row >= -HeightTerrain::kWaterBorder && row < terrain->mRows + HeightTerrain::kWaterBorder) {
                const u16* rows = terrain->mWater->mRows;
                const s32 first = rows[row];
                const HeightWater::Span* span = reinterpret_cast<const HeightWater::Span*>(rows) + first;
                const s32 count = rows[row + 1] - first;
                for (s32 i = 0; i < count; i++, span++) {
                    if (column <= span->mLast) {
                        if (column >= span->mFirst) {
                            hit->mPart = whole;
                            return true;
                        }
                        return false;
                    }
                }
            }
        }
    }
    return false;
}

// With several pieces of ground the last one's ray and size serve them all.
bool HeightRay(const Vec3* from, const Vec3* way, u32 what, RayHit* hit, f32 length) {
    HeightGridRay ray;
    const HeightTerrain* terrain;
    hit->mPart = 1e37f;
    for (s32 i = 0; i < gHeightTerrains.mCount; i++) {
        terrain = &gHeightTerrains.mTerrains[i];
        fn_7FC8F9F0(&ray.mFrom, &terrain->mToGrid, from);
        fn_7FC8FBEC(&ray.mWay, &terrain->mToGrid, way);
        VecScale(&ray.mWay, &ray.mWay, length);
        if (HeightClipRay(terrain, &ray, 0.0f)) HeightRayBlocks(terrain, &ray, hit);
    }
    if ((what & kRayWater) && WaterRay(terrain, &ray, hit, 0.0f)) {
        hit->mWhat = kHitWater;
        hit->mNormal.x = 0.0f;
        hit->mNormal.y = 1.0f;
        hit->mNormal.z = 0.0f;
    } else if ((what & kRayGround) && hit->mPart < 1.0f) {
        hit->mPart = ray.mFirst + hit->mPart * (ray.mLast - ray.mFirst);
        hit->mWhat = kHitTerrain;
        hit->mNormal.x = hit->mNormal.x * (terrain->mCell.y * terrain->mCell.z);
        hit->mNormal.y = 8.0f * terrain->mCell.x * terrain->mCell.z;
        hit->mNormal.z = hit->mNormal.z * (terrain->mCell.x * terrain->mCell.y);
        fn_7FC90D50(&hit->mNormal);
    } else {
        goto none;
    }
    hit->mDistance = length * hit->mPart;
    VecAddScaled(&hit->mSpot, from, way, hit->mDistance);
    hit->mShape = 1;
    hit->mObject = gRayShapes.mGround;
    hit->x5c_ = 0;
    hit->x54_ = 0;
    hit->x44_ = 0.0f;
    hit->x48_ = 0.0f;
    hit->x18_ = hit->mSpot;
    hit->mPos = hit->x18_;
    hit->x30_ = hit->mNormal;
    return true;
none:
    return false;
}

// A bit for each edge that the spot, on the triangle's plane, is beyond.
static inline u32 EdgesBefore(const Vec3* points, const Vec3* normal, const Vec3* spot) {
    static const s32 kCorners[4] = {0, 1, 2, 0};
    s32 i;
    u32 edges = 0;
    for (i = 0; i < 3; i++) {
        Vec3 across, relative;
        VecSub(&across, &points[kCorners[i]], &points[kCorners[i + 1]]);
        fn_7FC8FC40(&across, &across, normal);
        VecSub(&relative, &points[kCorners[i]], spot);
        if (VecDot(&relative, &across) < 0.0f) edges |= 1 << i;
    }
    return edges;
}

// A ball against the edges and corners of a triangle; normal is not used. Only the edges in the mask. Returns 0, or
// RayHit::mShape: 2 for an edge, 3 for a corner, 5 and 6 if it begins at one.
s32 HeightSphereRayEdges(const Vec3* from, const Vec3* way, u32 edges, const Vec3* points, const Vec3* normal, RayHit* hit,
                         f32 length, f32 radius) {
    static const s32 kCorners[4] = {0, 1, 2, 0};
    s32 found = 0;
    f32 best = 1e37f;
    f32 reach;
    const f32 reached = radius * radius;
    for (s32 i = 0; edges != 0; edges >>= 1, i++) {
        Vec3 across, relative, spot, at, edge, between, other;
        if (!(edges & 1)) continue;
        const Vec3* a = &points[kCorners[i]];
        const Vec3* b = &points[kCorners[i + 1]];
        VecSub(&edge, b, a);
        fn_7FC8FC40(&across, &edge, way);
        if (0.0f == fn_7FC90D50(&across)) continue;
        VecSub(&relative, from, a);
        const f32 distance = FAbs(VecDot(&across, &relative));
        if (!(distance < radius)) continue;
        f32 speed;
        const f32 square = distance * distance;
        const f32 size = fn_7FC90D50(&edge);
        fn_7FC8FC40(&spot, &edge, &across);
        speed = -VecDot(&spot, way);
        reach = VecDot(&spot, &relative) / speed;
        f32 back = reached - square;
        back = fn_7FC8E954(back) / speed;
        reach -= back;
        if (reach > length) continue;
        if (reach < 0.0f) {
            // It is that close to the endless line already. Close to the edge too?
            const f32 along = VecDot(&edge, &relative);
            VecAddScaled(&spot, a, &edge, along);
            VecSub(&between, from, &spot);
            if (VecDot(&between, &between) > reached) continue;
            bool touches = true;
            if (along > size || along < 0.0f) {
                if (along < -radius) {
                    touches = false;
                } else if (along > size + radius) {
                    touches = false;
                } else {
                    VecSub(&other, from, b);
                    if (VecDot(&relative, &relative) > reached && VecDot(&other, &other) > reached)
                        touches = false;
                }
            }
            if (touches) {
                hit->mDistance = 0.0f;
                hit->mPart = 0.0f;
                if (along > size) {
                    hit->mSpot = *b;
                    return 6;
                }
                if (along < 0.0f) {
                    hit->mSpot = *a;
                    return 6;
                }
                hit->mSpot = spot;
                return 5;
            }
            at = *from;
        } else {
            VecAddScaled(&at, from, way, reach);
        }
        VecSub(&spot, &at, a);
        const f32 along = VecDot(&edge, &spot);
        const Vec3* corner = nullptr;
        if (along < 0.0f) {
            corner = a;
        } else if (along > size) {
            corner = b;
        }
        if (corner) {
            VecSub(&spot, corner, from);
            reach = VecDot(way, &spot);
            if (reach < 0.0f || reach > length) continue;
            VecAddScaled(&spot, from, way, reach);
            VecSub(&between, &spot, corner);
            const f32 miss = VecDot(&between, &between);
            if (!(miss < reached)) continue;
            reach -= fn_7FC8E954(reached - miss);
            if (reach < 0.0f) continue;
            if (found == 0 || reach < best) {
                hit->mDistance = reach;
                hit->mPart = reach / length;
                found = 3;
                best = reach;
                hit->mSpot = *corner;
                length *= hit->mPart;
            }
        } else if (found == 0 || reach < best) {
            hit->mDistance = reach;
            hit->mPart = reach / length;
            found = 2;
            best = reach;
            VecAddScaled(&hit->mSpot, a, &edge, along);
            length *= hit->mPart;
        }
    }
    return found;
}

// A ball against the two halves of a cell. The four heights are in units: at x and z, at the next x, the next z and both.
bool HeightSphereRayHalves(const Vec3* from, const Vec3* way, RayHit* hit, f32 length, f32 radius, f32 x, f32 z, f32 size,
                           f32 corner, f32 highX, f32 highZ, f32 highBoth) {
    s32 shapes[2];
    RayHit hits[2];
    Vec3 points[3];
    Vec3 normal;
    Vec3 sideB;
    Vec3 sideA;
    Vec3 between;
    bool found[2];

    sideB.x = size;
    sideB.y = highX - corner;
    sideB.z = 0.0f;
    sideA.x = 0.0f;
    sideA.y = highZ - corner;
    sideA.z = size;
    fn_7FC8F8B4(&normal, &sideA, &sideB);
    f32 speed = VecDot(way, &normal);
    points[0].x = x;
    points[0].y = corner;
    points[0].z = z;
    found[0] = false;
    shapes[0] = SphereRayPlane(from, way, &points[0], &normal, &hits[0], length, radius, speed);
    if (shapes[0] != 0) {
        points[1].x = x + size;
        points[1].y = highX;
        points[1].z = z;
        points[2].x = x;
        points[2].y = highZ;
        points[2].z = z + size;
        const u32 edges = EdgesBefore(points, &normal, &hits[0].mSpot);
        if (edges == 0) {
            hits[0].mNormal = normal;
            hits[0].mShape = shapes[0];
            found[0] = true;
        } else {
            shapes[0] = HeightSphereRayEdges(from, way, edges, points, &normal, &hits[0], length, radius);
            switch (shapes[0]) {
                case 1:
                case 4:
                    break;
                case 6:
                    hits[0].mDistance = 0.0f;
                    hits[0].mPart = 0.0f;
                    hits[0].mShape = shapes[0];
                    hits[0].mNormal = normal;
                    hits[0].mPos = *from;
                    found[0] = true;
                    break;
                case 5: {
                    VecSub(&between, from, &hits[0].mSpot);
                    const f32 distance = fn_7FC90A9C(&between);
                    hits[0].mDistance = (radius - distance) * (VecDot(&between, &normal) / distance);
                }
                case 2:
                case 3:
                    hits[0].mShape = shapes[0];
                    hits[0].mPart = hits[0].mDistance / length;
                    hits[0].mNormal = normal;
                    VecAddScaled(&hits[0].mPos, from, way, hits[0].mDistance);
                    found[0] = true;
                    break;
            }
        }
    }
    found[1] = false;
    const f32 whole = length;
    if (found[0]) length *= hits[0].mPart;
    if (length > 0.0f) {
        sideB.x = 0.0f;
        sideB.y = highBoth - highX;
        sideB.z = size;
        sideA.x = -size;
        sideA.y = highZ - highBoth;
        sideA.z = 0.0f;
        fn_7FC8F8B4(&normal, &sideA, &sideB);
        speed = VecDot(way, &normal);
        points[0].x = x + size;
        points[0].y = highX;
        points[0].z = z;
        shapes[1] = SphereRayPlane(from, way, &points[0], &normal, &hits[1], length, radius, speed);
        if (shapes[1] != 0) {
            points[1].x = x + size;
            points[1].y = highBoth;
            points[1].z = z + size;
            points[2].x = x;
            points[2].y = highZ;
            points[2].z = z + size;
            const u32 edges = EdgesBefore(points, &normal, &hits[1].mSpot);
            if (edges == 0) {
                hits[1].mPart = hits[1].mDistance / whole;
                hits[1].mNormal = normal;
                hits[1].mShape = shapes[1];
                found[1] = true;
            } else {
                shapes[1] = HeightSphereRayEdges(from, way, edges, points, &normal, &hits[1], length, radius);
                switch (shapes[1]) {
                    case 1:
                    case 4:
                        break;
                    case 6:
                        hits[1].mDistance = 0.0f;
                        hits[1].mPart = 0.0f;
                        hits[1].mShape = shapes[1];
                        hits[1].mNormal = normal;
                        hits[1].mPos = *from;
                        found[1] = true;
                        break;
                    case 5: {
                        VecSub(&between, from, &hits[1].mSpot);
                        const f32 distance = fn_7FC90A9C(&between);
                        hits[1].mDistance = (radius - distance) * (VecDot(&between, &normal) / distance);
                    }
                        case 2:
                    case 3:
                        hits[1].mShape = shapes[1];
                        hits[1].mPart = hits[1].mDistance / whole;
                        hits[1].mNormal = normal;
                        VecAddScaled(&hits[1].mPos, from, way, hits[1].mDistance);
                        found[1] = true;
                        break;
                }
            }
        }
    }
    if (!found[0] && !found[1]) return false;
    if (found[0] && !found[1]) {
        *hit = hits[0];
        return true;
    }
    if (!found[0] && found[1]) {
        *hit = hits[1];
        return true;
    }
    if (hits[0].mPart < hits[1].mPart)
        *hit = hits[0];
    else
        *hit = hits[1];
    return true;
}

// Blocks, then the cells of one, that the ball may touch, nearest first.
HeightRayTile gHeightRayBlocks[HeightRayTile::kMax];
HeightRayTile gHeightRayCells[HeightRayTile::kMax];

#define INSERT_TILE(tiles, count, part, column, row)            \
    {                                                           \
        s32 place = count;                                      \
        for (s32 i = 0; i < count; i++) {                       \
            if (part <= tiles[i].mPart) {                       \
                place = i;                                      \
                break;                                          \
            }                                                   \
        }                                                       \
        for (s32 i = count - 1; i >= place; i--) tiles[i + 1] = tiles[i]; \
        tiles[place].mPart = part;                              \
        tiles[place].mColumn = column;                          \
        tiles[place].mRow = row;                                \
        count++;                                                \
    }

// A ball against the cells of a block; size: a cell's.
bool HeightSphereRayBlock(const HeightTerrain* terrain, const HeightRayTile* block, const Vec3* from, const Vec3* way,
                          RayHit* hit, f32 size, f32 length, f32 radius) {
    Vec3 min, max;
    RayHit found;
    s32 i;
    const s32 firstX = block->mColumn * 8;
    const s32 firstZ = block->mRow * 8;
    s32 count = 0;
    const f32 step = terrain->mCell.y;
    for (s32 z = firstZ; z < firstZ + 8; z++) {
        for (s32 x = firstX; x < firstX + 8; x++) {
            const f32 corner = step * HeightAt(terrain, x, z);
            const f32 highX = step * HeightAt(terrain, x + 1, z);
            const f32 highZ = step * HeightAt(terrain, x, z + 1);
            const f32 highBoth = step * HeightAt(terrain, x + 1, z + 1);
            const f32 low = AT_MOST(AT_MOST(corner, highX), AT_MOST(highZ, highBoth));
            const f32 high = AT_LEAST(AT_LEAST(corner, highX), AT_LEAST(highZ, highBoth));
            min.x = x * size;
            min.y = low;
            min.z = z * size;
            max.x = min.x + size;
            max.y = high;
            max.z = min.z + size;
            if (SphereRayBox(from, way, &min, &max, &found, length, radius))
                INSERT_TILE(gHeightRayCells, count, found.mPart, x, z)
        }
    }
    found.mPart = 1.0f;
    bool any = false;
    for (i = 0; i < count; i++) {
        if (hit->mPart <= gHeightRayCells[i].mPart) return any;
        const s32 x = gHeightRayCells[i].mColumn;
        const s32 z = gHeightRayCells[i].mRow;
        const f32 corner = step * HeightAt(terrain, x, z);
        const f32 highX = step * HeightAt(terrain, x + 1, z);
        const f32 highZ = step * HeightAt(terrain, x, z + 1);
        const f32 highBoth = step * HeightAt(terrain, x + 1, z + 1);
        if (HeightSphereRayHalves(from, way, &found, length, radius, x * size, z * size, size, corner, highX, highZ, highBoth) &&
            found.mPart < hit->mPart) {
            *hit = found;
            any = true;
        }
    }
    return any;
}

// The blocks the ball may touch, then their cells. from counts from the ground's origin; size: a block's.
bool HeightSphereRayBlocks(const HeightTerrain* terrain, const HeightGridRay* ray, const Vec3* from, const Vec3* way, RayHit* hit,
                           f32 size, f32 length, f32 radius) {
    Vec3 min, max;
    RayHit found;
    s32 column, row, i, firstColumn, firstRow, lastColumn, lastRow;
    firstColumn = fn_7FC8F94C((ray->mWay.x >= 0.0f ? ray->mFrom.x : ray->mFrom.x + ray->mWay.x) - radius / size);
    lastColumn = fn_7FC8F94C(radius / size + (ray->mWay.x < 0.0f ? ray->mFrom.x : ray->mFrom.x + ray->mWay.x));
    firstRow = fn_7FC8F94C((ray->mWay.z >= 0.0f ? ray->mFrom.z : ray->mFrom.z + ray->mWay.z) - radius / size);
    lastRow = fn_7FC8F94C(radius / size + (ray->mWay.z < 0.0f ? ray->mFrom.z : ray->mFrom.z + ray->mWay.z));
    firstColumn = AT_LEAST(firstColumn, 0);
    lastColumn = AT_MOST(lastColumn, terrain->mColumns * terrain->mBlockCells - 1);
    firstRow = AT_LEAST(firstRow, 0);
    lastRow = AT_MOST(lastRow, terrain->mRows * terrain->mBlockCells - 1);
    s32 count = 0;
    for (row = firstRow; row <= lastRow; row++) {
        for (column = firstColumn; column <= lastColumn; column++) {
            const HeightBlock* block = &terrain->mBlocks[column + row * terrain->mColumns];
            const f32 low = block->mLow * terrain->mCell.y;
            const f32 high = block->mHigh * terrain->mCell.y;
            min.x = column * size;
            min.y = low;
            min.z = row * size;
            max.x = min.x + size;
            max.y = high;
            max.z = min.z + size;
            if (high >= low && SphereRayBox(from, way, &min, &max, &found, length, radius)) {
                INSERT_TILE(gHeightRayBlocks, count, found.mPart, column, row)
                if (count == HeightRayTile::kMax) goto full;
            }
        }
    }
full:
    found.mPart = 1.0f;
    const f32 cellSize = size / 8.0f;
    bool any = false;
    for (i = 0; i < count; i++) {
        if (hit->mPart <= gHeightRayBlocks[i].mPart) return any;
        if (HeightSphereRayBlock(terrain, &gHeightRayBlocks[i], from, way, &found, cellSize, length, radius) &&
            found.mPart < hit->mPart) {
            *hit = found;
            any = true;
        }
    }
    return any;
}

static inline void SetVec(Vec3* out, f32 x, f32 y, f32 z) {
    out->x = x;
    out->y = y;
    out->z = z;
}

// The same as HeightRay for a ball.
bool HeightSphereRay(const Vec3* from, const Vec3* way, u32 what, RayHit* hit, f32 length, f32 radius) {
    Vec3 relative;
    Vec3 whole;
    HeightGridRay ray;
    s32 i;
    const HeightTerrain* terrain;
    hit->mPart = 1e37f;
    for (i = 0; i < gHeightTerrains.mCount; i++) {
        terrain = &gHeightTerrains.mTerrains[i];
        const f32 size = terrain->mBlockCells * terrain->mCell.x;
        fn_7FC8F9F0(&ray.mFrom, &terrain->mToGrid, from);
        fn_7FC8FBEC(&ray.mWay, &terrain->mToGrid, way);
        VecScale(&ray.mWay, &ray.mWay, length);
        VecSub(&relative, from, &terrain->mPos);
        whole = *way;
        if (HeightClipRay(terrain, &ray, radius / terrain->mCell.y))
            HeightSphereRayBlocks(terrain, &ray, &relative, &whole, hit, size, length, radius);
    }
    if ((what & kRayWater) && WaterRay(terrain, &ray, hit, radius / terrain->mCell.y)) {
        VecAddScaled(&hit->mPos, &relative, &whole, hit->mPart * length);
        SetVec(&hit->mSpot, hit->mPos.x, hit->mPos.y - radius, hit->mPos.z);
        SetVec(&hit->mNormal, 0.0f, 1.0f, 0.0f);
        hit->mWhat = kHitWater;
        hit->mShape = 1;
    } else if ((what & kRayGround) && hit->mPart < 1.0f) {
        hit->mWhat = kHitTerrain;
    } else {
        goto none;
    }
    VecAdd(&hit->mSpot, &hit->mSpot, &terrain->mPos);
    VecAdd(&hit->mPos, &hit->mPos, &terrain->mPos);
    if (hit->mShape >= 4 && hit->mShape <= 6)
        VecAdd(&hit->x18_, &hit->x18_, &terrain->mPos);
    else
        hit->x18_ = hit->mSpot;
    hit->x30_ = hit->mNormal;
    hit->mObject = gRayShapes.mGround;
    hit->x5c_ = 0;
    hit->x54_ = 0;
    hit->x44_ = 0.0f;
    hit->x48_ = 0.0f;
    return true;
none:
    return false;
}

bool HeightGround(f32* height, Vec3* normal, f32 x, f32 z) {
    if (gHeightTerrains.mCount == 0) return false;
    const HeightTerrain* terrain = gHeightTerrains.mTerrains;
    Vec3 pos;
    pos.x = x;
    pos.y = 0.0f;
    pos.z = z;
    fn_7FC8F9F0(&pos, &terrain->mToGrid, &pos);
    const f32 gridX = 8.0f * pos.x;
    const f32 gridZ = 8.0f * pos.z;
    const s32 column = gridX;
    const s32 row = gridZ;
    const f32 partX = gridX - f32(column);
    const f32 partZ = gridZ - f32(row + 1);
    const f32 right = HeightAt(terrain, column + 1, row);
    const f32 low = HeightAt(terrain, column, row + 1);
    f32 slopeX;
    f32 slopeZ;
    if (partX + partZ < 0.0f) {
        const f32 corner = HeightAt(terrain, column, row);
        slopeX = corner - right;
        slopeZ = corner - low;
    } else {
        const f32 corner = HeightAt(terrain, column + 1, row + 1);
        slopeX = low - corner;
        slopeZ = right - corner;
    }
    *height = terrain->mPos.y + (low - (slopeX * partX + slopeZ * partZ)) * terrain->mCell.y;
    if (normal) {
        normal->x = slopeX * (terrain->mCell.y * terrain->mCell.z);
        normal->y = terrain->mCell.x * terrain->mCell.z;
        normal->z = slopeZ * (terrain->mCell.x * terrain->mCell.y);
        fn_7FC90D50(normal);
    }
    return true;
}

bool HeightGroundAndWater(f32 x, f32 z, f32* height, f32* water, Vec3* normal, Vec3* waterNormal) {
    if (gHeightTerrains.mCount == 0) return false;
    const HeightTerrain* terrain = gHeightTerrains.mTerrains;
    Vec3 pos;
    pos.x = x;
    pos.y = 0.0f;
    pos.z = z;
    fn_7FC8F9F0(&pos, &terrain->mToGrid, &pos);
    const f32 gridX = 8.0f * pos.x;
    const f32 gridZ = 8.0f * pos.z;
    const s32 column = gridX;
    const s32 row = gridZ;
    const f32 partX = gridX - f32(column);
    const f32 partZ = gridZ - f32(row + 1);
    const f32 right = HeightAt(terrain, column + 1, row);
    const f32 low = HeightAt(terrain, column, row + 1);
    f32 slopeX;
    f32 slopeZ;
    if (partX + partZ < 0.0f) {
        const f32 corner = HeightAt(terrain, column, row);
        slopeX = corner - right;
        slopeZ = corner - low;
    } else {
        const f32 corner = HeightAt(terrain, column + 1, row + 1);
        slopeX = low - corner;
        slopeZ = right - corner;
    }
    *height = terrain->mPos.y + (low - (slopeX * partX + slopeZ * partZ)) * terrain->mCell.y;
    if (normal) {
        normal->x = slopeX * (terrain->mCell.y * terrain->mCell.z);
        normal->y = terrain->mCell.x * terrain->mCell.z;
        normal->z = slopeZ * (terrain->mCell.x * terrain->mCell.y);
        fn_7FC90D50(normal);
    }
    *water = *height;
    const s32 blockColumn = column >> HeightTerrain::kBlockShift;
    const s32 blockRow = row >> HeightTerrain::kBlockShift;
    if (terrain->mHasWater && blockRow >= -HeightTerrain::kWaterBorder &&
        blockRow < terrain->mRows + HeightTerrain::kWaterBorder) {
        const u16* rows = terrain->mWater->mRows;
        const s32 first = rows[blockRow];
        const HeightWater::Span* span = reinterpret_cast<const HeightWater::Span*>(rows) + first;
        const s32 count = rows[blockRow + 1] - first;
        for (s32 i = 0; i < count; i++, span++) {
            if (blockColumn <= span->mLast && blockColumn >= span->mFirst)
                *water = terrain->mPos.y + terrain->mWater->mHeight * terrain->mCell.y;
        }
    }
    if (waterNormal) {
        waterNormal->x = 0.0f;
        waterNormal->y = 1.0f;
        waterNormal->z = 0.0f;
    }
    return true;
}

f32 HeightSink(f32 x, f32 z) {
    if (gHeightTerrains.mCount == 0) return 0.0f;
    const HeightTerrain* terrain = gHeightTerrains.mTerrains;
    Vec3 pos;
    const Vec3* camera = &gGame.mCamera.mPoints[0];
    f32 awayX = x - camera->x;
    f32 awayZ = z - camera->z;
    awayX *= awayX;
    awayZ *= awayZ;
    awayZ = awayX + awayZ;
    f32 part = gHeightTerrains.x070_ * (awayZ - gHeightTerrains.x06c_);
    if (part <= 0.0f) return 0.0f;
    pos.x = x;
    pos.y = 0.0f;
    pos.z = z;
    fn_7FC8F9F0(&pos, &terrain->mToGrid, &pos);
    const s32 column = 8.0f * pos.x;
    const s32 row = 8.0f * pos.z;
    const f32 height = HeightAt(terrain, column, row);
    part *= part;
    const f32 sunk = height + (-256.0f - height) * part;
    return terrain->mCell.y * (sunk - height);
}
