#include "Game/TerrainRay.hpp"

#include "Engine/Math.hpp"
#include "Engine/TileTerrain.hpp"
#include "Game/CameraView.hpp"
#include "Game/RayCast.hpp"
#include "Game/RayTests.hpp"

// A thick ray against a box; in the first half of Game/RayCast.

RayTile gRayTiles[RayTile::kMaxTiles];
s32 gNumRayTiles;
Mtx34* gHitTurn;

#define SMALLER(a, b) ((a) <= (b) ? (a) : (b))
#define LARGER(a, b) ((a) >= (b) ? (a) : (b))

static inline void VecSet(Vec3* out, f32 x, f32 y, f32 z) {
    out->x = x;
    out->y = y;
    out->z = z;
}

// What is left of a ray, first to last, between the two sides of a box; pos counts from its middle.
inline bool ClipSlab(f32* first, f32* last, f32 pos, f32 way, f32 half) {
    if (0.0f == way) return pos <= half && pos >= -half;
    f32 part = (half - pos) / way;
    if (way < 0.0f) {
        if (part > *last) return false;
        if (part > *first) *first = part;
        part = (-half - pos) / way;
        if (part < *first) return false;
        if (part < *last) *last = part;
        return true;
    } else {
        if (part < *first) return false;
        if (part < *last) *last = part;
        part = (-half - pos) / way;
        if (part > *last) return false;
        if (part > *first) *first = part;
        return true;
    }
}

bool TerrainClipRay(const TerrainPatch* patch, Vec3* from, Vec3* way) {
    f32 first = 0.0f;
    f32 last = 1.0f;
    for (int i = 0; i < 3; i++) {
        const f32 step = (&way->x)[i];
        if (!ClipSlab(&first, &last, (&from->x)[i] - (&patch->mMiddle.x)[i], step, (&patch->mHalf.x)[i])) return false;
    }
    if (first > 0.0f) VecAddScaled(from, from, way, first);
    if (first > 0.0f || last < 1.0f) VecScale(way, way, last - first);
    return true;
}

bool TerrainClipSphereRay(const TerrainPatch* patch, Vec3* from, Vec3* way, f32 radius) {
    Vec3 half;
    half.x = patch->mHalf.x + radius / patch->mCell.x;
    half.y = patch->mHalf.y + radius / patch->mCell.y;
    half.z = patch->mHalf.z + radius / patch->mCell.z;
    f32 first = 0.0f;
    f32 last = 1.0f;
    for (int i = 0; i < 3; i++) {
        const f32 pos = (&from->x)[i] - (&patch->mMiddle.x)[i];
        const f32 side = (&half.x)[i];
        const f32 step = (&way->x)[i];
        if (!ClipSlab(&first, &last, pos, step, side)) return false;
    }
    if (first > 0.0f) VecAddScaled(from, from, way, first);
    if (first > 0.0f || last < 1.0f) VecScale(way, way, last - first);
    return true;
}

// ClipSlab that also notes the side where the ray comes in: the axis from 1, negative at the far end
static inline bool ClipSlabSide(f32* first, f32* last, s32* side, f32 pos, f32 half, f32 way, s32 axis) {
    if (0.0f == way) return pos <= half && pos >= -half;
    f32 part = (half - pos) / way;
    if (way < 0.0f) {
        if (part > *last) return false;
        if (part > *first) {
            *first = part;
            *side = axis + 1;
        }
        part = (-half - pos) / way;
        if (part < *first) return false;
        if (part < *last) *last = part;
        return true;
    } else {
        if (part < *first) return false;
        if (part < *last) *last = part;
        part = (-half - pos) / way;
        if (part > *last) return false;
        if (part > *first) {
            *first = part;
            *side = -(axis + 1);
        }
        return true;
    }
}

bool RayBoxSide(const Vec3* from, const Vec3* way, const Vec3* middle, const Vec3* half, RayHit* hit, f32 length) {
    f32 first = 0.0f;
    f32 last = 1.0f;
    s32 i;                                  // an axis
    s32 side = 0;
    for (i = 0; i < 3; i++) {
        if (!ClipSlabSide(&first, &last, &side, (&from->x)[i] - (&middle->x)[i], (&half->x)[i], length * (&way->x)[i], i))
            return false;
    }
    hit->mPart = first;
    VecZero(&hit->mNormal);
    if (side == 0) side = 2;                // it begins inside: as if from above
    if (side > 0) {
        i = side - 1;
        (&hit->mNormal.x)[i] = 1.0f;
    } else {
        i = -side - 1;
        (&hit->mNormal.x)[i] = -1.0f;
    }
    return true;
}

// Out of the grid's directions into those of a tile, which is turned by quarters. Macros, or the registers differ.
#define INTO_TURN(pos, way, from, turn)                     \
    switch (turn) {                                         \
        case 0:                                             \
            way = from;                                     \
            break;                                          \
        case 1:                                             \
            VecSet(&pos, -pos.z, pos.y, pos.x);             \
            VecSet(&way, -from.z, from.y, from.x);          \
            break;                                          \
        case 2:                                             \
            VecSet(&pos, -pos.x, pos.y, -pos.z);            \
            VecSet(&way, -from.x, from.y, -from.z);         \
            break;                                          \
        case 3:                                             \
            VecSet(&pos, pos.z, pos.y, -pos.x);             \
            VecSet(&way, from.z, from.y, -from.x);          \
            break;                                          \
    }

// And back, for a box
#define BOX_FROM_TURN(middle, half, turn)                   \
    switch (turn) {                                         \
        case 1:                                             \
            VecSet(&half, half.z, half.y, half.x);          \
            VecSet(&middle, middle.z, middle.y, -middle.x); \
            break;                                          \
        case 2:                                             \
            VecSet(&middle, -middle.x, middle.y, -middle.z); \
            break;                                          \
        case 3:                                             \
            VecSet(&half, half.z, half.y, half.x);          \
            VecSet(&middle, -middle.z, middle.y, middle.x); \
            break;                                          \
    }

static inline bool ClipTower(const TerrainTower* tower, const Vec3* from, const Vec3* way, f32 length, f32 radius) {
    f32 first = 0.0f;
    f32 last = 1.0f;
    for (int i = 0; i < 3; i++) {
        const f32 pos = (&from->x)[i] - (&tower->mMiddle.x)[i];
        if (!ClipSlab(&first, &last, pos, length * (&way->x)[i], (&tower->mSize.x)[i] + radius)) return false;
    }
    return true;
}

bool TerrainRayTile(const TerrainPatch* patch, s32 kind, s32 turn, s32 column, s32 row, const Vec3* from, const Vec3* way,
                    u32 what, RayHit* hit, f32 low, f32 high, f32 length) {
    Vec3 tilePos;                           // the middle of the tile, in units
    Vec3 pos;                               // the ray for the tile
    Vec3 towerPos;                          // and for the tower
    Vec3 dir;
    Vec3 towerDir;
    Vec3 middle;
    Vec3 half;
    RayHit found;

    VecSet(&tilePos, (0.5f + column) * patch->mCell.x, 0.0f, (0.5f + row) * patch->mCell.z);
    switch (turn) {
        case 0:
            VecSet(&pos, from->x - tilePos.x, from->y, from->z - tilePos.z);
            VecSet(&dir, way->x, way->y, way->z);
            break;
        case 1:
            VecSet(&pos, -(from->z - tilePos.z), from->y, from->x - tilePos.x);
            VecSet(&dir, -way->z, way->y, way->x);
            break;
        case 2:
            VecSet(&pos, -(from->x - tilePos.x), from->y, -(from->z - tilePos.z));
            VecSet(&dir, -way->x, way->y, -way->z);
            break;
        case 3:
            VecSet(&pos, from->z - tilePos.z, from->y, -(from->x - tilePos.x));
            VecSet(&dir, way->z, way->y, -way->x);
            break;
    }

    bool any = false;
    const f32 top = SMALLER(high, gTileTerrain.mKinds[kind].mTop);
    const f32 bottom = LARGER(low, gTileTerrain.mKinds[kind].mBottom);
    if (bottom <= top) {
        if (what & kRayKeepShape) {
            VecSet(&middle, 0.0f, 0.5f * (gTileTerrain.mKinds[kind].mBottom + gTileTerrain.mKinds[kind].mTop), 0.0f);
            VecSet(&half, 0.5f * patch->mCell.x, 0.5f * (gTileTerrain.mKinds[kind].mTop - gTileTerrain.mKinds[kind].mBottom),
                   0.5f * patch->mCell.z);
            any = RayBoxSide(&pos, &dir, &middle, &half, hit, length);
            VecAdd(&middle, &middle, &tilePos);
            gLastHitShape.mBox.mPos = middle;
            gLastHitShape.mBox.x30_ = half;
            VecSet(&hit->mNormal, 0.0f, 1.0f, 0.0f);
        } else {
            any = StaticModelRay(&pos, &dir, gTileTerrain.mKinds[kind].mModels[0], what, 0, hit, length);
        }
        if (any) {
            hit->mWhat = 1;
            hit->x44_ = gTileTerrain.mKinds[kind].mVolume;
            gHitTurn = const_cast<Mtx34*>(&patch->mTurns[turn]);
        }
    }

    const TerrainSpot* spot = &gTileTerrain.mSpots[gTileTerrain.mKinds[kind].mFirstSpot];
    for (int i = 0; i < gTileTerrain.mTowerLists[kind].mCount; i++, spot++) {
        const s32 number = gTileTerrain.mTowerLists[kind].mTowers[i];
        const TerrainTower* tower = &gTileTerrain.mTowers[number];
        const s32 towerTurn = spot->mTurn;
        const f32 towerTop = SMALLER(high, tower->mTop + spot->mPos.y);
        const f32 towerBottom = LARGER(low, tower->mBottom + spot->mPos.y);
        if (towerBottom <= towerTop) {
            VecSub(&towerPos, &pos, &spot->mPos);
            INTO_TURN(towerPos, towerDir, dir, towerTurn);
            if (what & kRayKeepShape) {
                VecSet(&middle, tower->mMiddle.x, tower->mMiddle.y, tower->mMiddle.z);
                VecSet(&half, tower->mSize.x, tower->mSize.y, tower->mSize.z);
                if (RayBoxSide(&towerPos, &towerDir, &middle, &half, &found, length) && found.mPart < hit->mPart) {
                    BOX_FROM_TURN(middle, half, towerTurn);
                    VecAdd(&middle, &middle, &spot->mPos);
                    BOX_FROM_TURN(middle, half, turn);
                    VecAdd(&middle, &middle, &tilePos);
                    any = true;
                    gLastHitShape.mBox.mPos = middle;
                    gLastHitShape.mBox.x30_ = half;
                    hit->mPart = found.mPart;
                    hit->mNormal = found.mNormal;
                    hit->mWhat = 2;
                    hit->x44_ = tower->mVolume;
                    gHitTurn = const_cast<Mtx34*>(&patch->mTurns[(turn + towerTurn) & 3]);
                }
            } else if (ClipTower(&gTileTerrain.mTowers[number], &towerPos, &towerDir, length, 0.0f) &&
                       StaticModelRay(&towerPos, &towerDir, tower->mModels[0], what, 0, &found, length) &&
                       found.mPart < hit->mPart) {
                *hit = found;
                hit->mWhat = 2;
                hit->x44_ = tower->mVolume;
                gHitTurn = const_cast<Mtx34*>(&patch->mTurns[(turn + towerTurn) & 3]);
                any = true;
            }
        }
    }
    return any;
}

bool TerrainRayPatch(const TerrainPatch* patch, const Vec3* from, const Vec3* way, const Vec3* fullFrom, const Vec3* fullWay,
                     u32 what, RayHit* hit, f32 length) {
    const s32 right = way->x >= 0.0f ? 1 : 0;
    const s32 down = way->z >= 0.0f ? 1 : 0;
    // From one line of the grid to the next, in parts of the ray and in height
    const f32 stepX = 0.0f != way->x ? 1.0f / way->x : 1e12f;
    const f32 stepZ = 0.0f != way->z ? 1.0f / way->z : 1e12f;
    const f32 riseX = way->y * stepX;
    const f32 riseZ = way->y * stepZ;
    s32 column = fn_7FC8F94C(from->x);
    s32 row = fn_7FC8F94C(from->z);
    f32 nextX = stepX * (column + right - from->x);
    f32 nextZ = stepZ * (row + down - from->z);
    f32 heightX = from->y + way->y * nextX;
    f32 heightZ = from->y + way->y * nextZ;
    f32 height = from->y;
    f32 low, high;
    for (;;) {
        while (nextX <= nextZ) {
            const u32 tile = patch->mTiles[column + row * patch->mColumns];
            const u32 kind = tile & TerrainPatch::kKindMask;
            low = SMALLER(heightX, height);
            high = LARGER(heightX, height);
            if (kind != TerrainPatch::kNoTile) {
                if (LARGER(low, gTileTerrain.mKinds[kind].mLow) <= SMALLER(high, gTileTerrain.mKinds[kind].mHigh)) {
                    if (TerrainRayTile(patch, kind, tile >> TerrainPatch::kTurnShift, column, row, fullFrom, fullWay, what, hit,
                                       low, high, length))
                        return true;
                }
            }
            if (nextX > 1.0f) return false;
            height = heightX;
            if (right) {
                nextX += stepX;
                column++;
                heightX += riseX;
            } else {
                nextX -= stepX;
                column--;
                heightX -= riseX;
            }
        }
        while (nextZ <= nextX) {
            const u32 tile = patch->mTiles[row * patch->mColumns + column];
            const u32 kind = tile & TerrainPatch::kKindMask;
            low = SMALLER(heightZ, height);
            high = LARGER(heightZ, height);
            if (kind != TerrainPatch::kNoTile) {
                if (LARGER(low, gTileTerrain.mKinds[kind].mLow) <= SMALLER(high, gTileTerrain.mKinds[kind].mHigh)) {
                    if (TerrainRayTile(patch, kind, tile >> TerrainPatch::kTurnShift, column, row, fullFrom, fullWay, what, hit,
                                       low, high, length))
                        return true;
                }
            }
            if (nextZ > 1.0f) return false;
            height = heightZ;
            if (down) {
                nextZ += stepZ;
                row++;
                heightZ += riseZ;
            } else {
                nextZ -= stepZ;
                row--;
                heightZ -= riseZ;
            }
        }
    }
}

bool TerrainRay(const Vec3* from, const Vec3* way, u32 what, RayHit* hit, f32 length) {
    if (!(what & kRayGround)) return false;
    int i;
    const TerrainPatch* patch;
    hit->mPart = 1.0f;
    for (i = 0; i < gTileTerrain.mNumPatches; i++) {
        patch = &gTileTerrain.mPatches[i];
        Vec3 gridFrom;
        Vec3 gridWay;
        Vec3 fullFrom;
        Vec3 fullWay;
        fn_7FC8F9F0(&gridFrom, &patch->mToGrid, from);
        fn_7FC8FBEC(&gridWay, &patch->mToGrid, way);
        VecSet(&fullFrom, gridFrom.x * patch->mCell.x, gridFrom.y, gridFrom.z * patch->mCell.z);
        VecSet(&fullWay, gridWay.x * patch->mCell.x, gridWay.y, gridWay.z * patch->mCell.z);
        VecScale(&gridWay, &gridWay, length);
        if (TerrainClipRay(patch, &gridFrom, &gridWay))
            TerrainRayPatch(patch, &gridFrom, &gridWay, &fullFrom, &fullWay, what, hit, length);
    }
    if (hit->mPart < 1.0f) {
        if (what & kRayKeepShape) {
            hit->mShape = kHitAroundKept;
            gLastHitShape.mKind = HitShape::kBox;
            Placement* box = &gLastHitShape.mBox;
            patch = gTileTerrain.mPatches;
            VecAdd(&box->mPos, &box->mPos, &patch->mPos);
            box->mAxis.x = patch->mAcross;
            box->mAxis.z = patch->mAlong;
            fn_7FC8FC40(&box->mAxis.y, &box->mAxis.z, &box->mAxis.x);
        }
        hit->mObject = gRayShapes.mGround;
        hit->x5c_ = 0;
        hit->x54_ = 0;
        hit->mDistance = length * hit->mPart;
        VecAddScaled(&hit->mSpot, from, way, hit->mDistance);
        fn_7FC8FBEC(&hit->mNormal, gHitTurn, &hit->mNormal);
        hit->x48_ = hit->x44_;
        hit->x18_ = hit->mSpot;
        hit->mPos = hit->x18_;
        hit->x30_ = hit->mNormal;
        return true;
    }
    return false;
}

bool TerrainSphereRayTile(TerrainPatch* patch, s32 kind, s32 turn, s32 column, s32 row, const Vec3* from, const Vec3* way,
                          u32 what, RayHit* hit, f32 length, f32 radius) {
    bool any;
    Vec3 tilePos;
    Vec3 pos;
    Vec3 towerPos;
    Vec3 dir;
    Vec3 towerDir;
    Vec3 spotPos;
    RayHit found;

    VecSet(&tilePos, (0.5f + column) * patch->mCell.x, 0.0f, (0.5f + row) * patch->mCell.z);
    switch (turn) {
        case 0:
            VecSet(&pos, from->x - tilePos.x, from->y, from->z - tilePos.z);
            VecSet(&dir, way->x, way->y, way->z);
            break;
        case 1:
            VecSet(&pos, -(from->z - tilePos.z), from->y, from->x - tilePos.x);
            VecSet(&dir, -way->z, way->y, way->x);
            break;
        case 2:
            VecSet(&pos, -(from->x - tilePos.x), from->y, -(from->z - tilePos.z));
            VecSet(&dir, -way->x, way->y, -way->z);
            break;
        case 3:
            VecSet(&pos, from->z - tilePos.z, from->y, -(from->x - tilePos.x));
            VecSet(&dir, way->z, way->y, -way->x);
            break;
    }

    any = false;
    if (StaticModelSphereRay(&pos, &dir, gTileTerrain.mKinds[kind].mModels[0], what, 0, hit, length, radius)) {
        hit->mWhat = 1;
        any = true;
        hit->x44_ = gTileTerrain.mKinds[kind].mVolume;
    }
    gHitTurn = &patch->mTurns[turn];
    VecAdd(&tilePos, &tilePos, &patch->mPos);
    fn_7FC8FD64(gHitTurn, &tilePos, 3);

    const TerrainSpot* spot = &gTileTerrain.mSpots[gTileTerrain.mKinds[kind].mFirstSpot];
    for (int i = 0; i < gTileTerrain.mTowerLists[kind].mCount; i++, spot++) {
        const s32 number = gTileTerrain.mTowerLists[kind].mTowers[i];
        const TerrainTower* tower = &gTileTerrain.mTowers[number];
        spotPos = spot->mPos;
        const s32 towerTurn = spot->mTurn;
        VecSub(&towerPos, &pos, &spotPos);
        INTO_TURN(towerPos, towerDir, dir, towerTurn);
        if (ClipTower(tower, &towerPos, &towerDir, length, radius) &&
            StaticModelSphereRay(&towerPos, &towerDir, tower->mModels[0], what, 0, &found, length, radius) &&
            found.mPart < hit->mPart) {
            *hit = found;
            hit->mWhat = 2;
            hit->x44_ = tower->mVolume;
            switch ((turn + towerTurn) & 3) {
                case 1:
                    VecSet(&spotPos, spotPos.z, spotPos.y, -spotPos.x);
                    break;
                case 2:
                    VecSet(&spotPos, -spotPos.x, spotPos.y, -spotPos.z);
                    break;
                case 3:
                    VecSet(&spotPos, -spotPos.z, spotPos.y, spotPos.x);
                    break;
            }
            gHitTurn = &patch->mTurns[(turn + towerTurn) & 3];
            VecAdd(&spotPos, &spotPos, &tilePos);
            fn_7FC8FD64(gHitTurn, &spotPos, 3);
            any = true;
        }
    }
    return any;
}

bool TerrainSphereRayPatch(TerrainPatch* patch, const Vec3* from, const Vec3* way, const Vec3* fullFrom, const Vec3* fullWay,
                           u32 what, RayHit* hit, f32 length, f32 radius) {
    int i;
    s32 firstColumn, firstRow, lastColumn, lastRow;
    Vec3 min;
    Vec3 max;
    RayHit found;
    firstColumn = fn_7FC8F94C((way->x >= 0.0f ? from->x : from->x + way->x) - radius / patch->mCell.x);
    lastColumn = fn_7FC8F94C(radius / patch->mCell.x + (way->x < 0.0f ? from->x : from->x + way->x));
    firstRow = fn_7FC8F94C((way->z >= 0.0f ? from->z : from->z + way->z) - radius / patch->mCell.z);
    lastRow = fn_7FC8F94C(radius / patch->mCell.z + (way->z < 0.0f ? from->z : from->z + way->z));
    firstColumn = firstColumn >= 0 ? firstColumn : 0;
    lastColumn = SMALLER(lastColumn, patch->mColumns - 1);
    firstRow = firstRow >= 0 ? firstRow : 0;
    lastRow = SMALLER(lastRow, patch->mRows - 1);

    gNumRayTiles = 0;
    s32 column, row;
    for (row = firstRow; row <= lastRow; row++) {
        for (column = firstColumn; column <= lastColumn; column++) {
            const u32 kind = patch->mTiles[column + row * patch->mColumns] & TerrainPatch::kKindMask;
            if (kind != TerrainPatch::kNoTile) {
                VecSet(&min, column * patch->mCell.x, gTileTerrain.mKinds[kind].mLow, row * patch->mCell.z);
                VecSet(&max, min.x + patch->mCell.x, gTileTerrain.mKinds[kind].mHigh, min.z + patch->mCell.z);
                if (SphereRayBox(fullFrom, fullWay, &min, &max, &found, length, radius)) {
                    s32 at = gNumRayTiles;
                    for (i = 0; i < gNumRayTiles; i++) {
                        if (found.mPart <= gRayTiles[i].mPart) {
                            at = i;
                            break;
                        }
                    }
                    for (i = gNumRayTiles - 1; i >= at; i--) gRayTiles[i + 1] = gRayTiles[i];
                    gRayTiles[at].mPart = found.mPart;
                    gRayTiles[at].mColumn = column;
                    gRayTiles[at].mRow = row;
                    gNumRayTiles++;
                    if (gNumRayTiles == RayTile::kMaxTiles) goto collected;
                }
            }
        }
    }
collected:
    found.mPart = 1.0f;
    for (i = 0; i < gNumRayTiles; i++) {
        if (hit->mPart <= gRayTiles[i].mPart) return true;
        column = gRayTiles[i].mColumn;
        row = gRayTiles[i].mRow;
        u32 kind = patch->mTiles[column + row * patch->mColumns];
        const u32 tile = kind;
        kind &= TerrainPatch::kKindMask;
        if (kind != TerrainPatch::kNoTile) {
            if (TerrainSphereRayTile(patch, kind, tile >> TerrainPatch::kTurnShift, column, row, fullFrom,
                                     fullWay, what, &found, length, radius) &&
                found.mPart < hit->mPart)
                *hit = found;
        }
    }
    return false;
}

bool TerrainSphereRay(const Vec3* from, const Vec3* way, u32 what, RayHit* hit, f32 length, f32 radius) {
    if (!(what & kRayGround)) return false;
    hit->mPart = 1.0f;
    for (int i = 0; i < gTileTerrain.mNumPatches; i++) {
        TerrainPatch* patch = &gTileTerrain.mPatches[i];
        Vec3 gridFrom;
        Vec3 gridWay;
        Vec3 fullFrom;
        Vec3 fullWay;
        fn_7FC8F9F0(&gridFrom, &patch->mToGrid, from);
        fn_7FC8FBEC(&gridWay, &patch->mToGrid, way);
        VecSet(&fullFrom, gridFrom.x * patch->mCell.x, gridFrom.y, gridFrom.z * patch->mCell.z);
        VecSet(&fullWay, gridWay.x * patch->mCell.x, gridWay.y, gridWay.z * patch->mCell.z);
        VecScale(&gridWay, &gridWay, length);
        if (TerrainClipSphereRay(patch, &gridFrom, &gridWay, radius))
            TerrainSphereRayPatch(patch, &gridFrom, &gridWay, &fullFrom, &fullWay, what, hit, length, radius);
    }
    if (hit->mPart < 1.0f) {
        hit->mObject = gRayShapes.mGround;
        hit->x5c_ = 0;
        hit->x54_ = 0;
        hit->mDistance = length * hit->mPart;
        VecAddScaled(&hit->mPos, from, way, hit->mDistance);
        fn_7FC8F9F0(&hit->mSpot, gHitTurn, &hit->mSpot);
        fn_7FC8F9F0(&hit->x18_, gHitTurn, &hit->x18_);
        fn_7FC8FBEC(&hit->mNormal, gHitTurn, &hit->mNormal);
        fn_7FC8FBEC(&hit->x30_, gHitTurn, &hit->x30_);
        hit->x48_ = hit->x44_;
        return true;
    }
    return false;
}
