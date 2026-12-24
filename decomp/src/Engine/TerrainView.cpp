#include "Engine/TerrainView.hpp"

#include "Engine/Math.hpp"
#include "Game/MissionTables.hpp"
#include "System/Memory.hpp"

// Whether the way from a over b to c turns left, seen in x and z.
static inline bool TurnsLeft(const Vec3& a, const Vec3& b, const Vec3& c) {
    return (b.x - a.x) * (c.z - a.z) > (b.z - a.z) * (c.x - a.x);
}

// The convex outline of the view volume seen from above.
void TerrainHull(const ViewVolume* view, Vec3* hull, TerrainOutline* outline) {
    Vec3 swap;
    ViewVolume sorted;
    MemCopy(&sorted, view, sizeof(sorted));
    for (int last = ViewVolume::kNumPoints - 1; last >= 1; last--) {
        for (int i = 0; i < last; i++) {
            if (sorted.mPoints[i].z > sorted.mPoints[i + 1].z ||
                (sorted.mPoints[i].z == sorted.mPoints[i + 1].z && sorted.mPoints[i].x > sorted.mPoints[i + 1].x)) {
                swap = sorted.mPoints[i];
                sorted.mPoints[i] = sorted.mPoints[i + 1];
                sorted.mPoints[i + 1] = swap;
            }
        }
    }

    hull[0] = sorted.mPoints[0];
    hull[1] = sorted.mPoints[1];
    int n = 2;
    for (int i = 2; i < ViewVolume::kNumPoints; i++) {
        hull[n++] = sorted.mPoints[i];
        while (n > 2 && !TurnsLeft(hull[n - 3], hull[n - 2], hull[n - 1])) {
            hull[n - 2] = hull[n - 1];
            n--;
        }
    }
    outline->mUpFirst = 0;
    outline->mDownFirst = n - 1;
    outline->mUpLast = n - 1;

    const int down = n++;
    hull[down] = sorted.mPoints[3];
    for (int i = 2; i >= 0; i--) {
        hull[n++] = sorted.mPoints[i];
        while (n > outline->mUpLast + 2 && !TurnsLeft(hull[n - 3], hull[n - 2], hull[n - 1])) {
            hull[n - 2] = hull[n - 1];
            n--;
        }
    }
    outline->mDownLast = n - 1;
}

// Adds the plane through a corner and along two edges, unless it is upright.
static inline void AddPlane(const Vec3& corner, const Vec3& edgeA, const Vec3& edgeB, s32 column, s32 row, s32* numDown,
                            s32* numUp, f32* heights, f32* slopesX, f32* slopesZ) {
    Vec3 normal;
    fn_7FC8F8B4(&normal, &edgeA, &edgeB);
    const f32 distance = VecDot(&normal, &corner);
    if (normal.y == 0.0f) return;

    const bool up = normal.y > 0.0f;
    const s32 i = up ? ViewVolume::kNumPoints - 1 - (*numUp)++ : (*numDown)++;
    slopesX[i] = -normal.x / normal.y;
    slopesZ[i] = -normal.z / normal.y;
    f32 height = distance / normal.y + (f32(column) * slopesX[i] + f32(row) * slopesZ[i]);
    if (up ? slopesX[i] > 0.0f : slopesX[i] < 0.0f) height += slopesX[i];
    if (up ? slopesZ[i] > 0.0f : slopesZ[i] < 0.0f) height += slopesZ[i];
    heights[i] = height;
}

// The five planes of the view volume as heights over the grid: the height at a cell's corner and what each column and
// row adds. Planes facing down fill the arrays from the front, planes facing up from the back; upright ones are left
// out. The height is taken at one corner of the cell: where a plane facing up is highest, one facing down lowest.
void TerrainPlanes(const ViewVolume* view, s32 column, s32 row, s32* numDown, s32* numUp, f32* heights, f32* slopesX,
                   f32* slopesZ) {
    *numUp = 0;
    *numDown = 0;

    const Vec3* const p = view->mPoints;
    Vec3 edgeA, edgeB;
    VecSub(&edgeA, &p[2], &p[1]);
    VecSub(&edgeB, &p[4], &p[1]);
    AddPlane(p[1], edgeA, edgeB, column, row, numDown, numUp, heights, slopesX, slopesZ);
    for (int i = 1; i <= 4; i++) {
        VecSub(&edgeA, &p[i % 4 + 1], &p[0]);
        VecSub(&edgeB, &p[i], &p[0]);
        AddPlane(p[0], edgeA, edgeB, column, row, numDown, numUp, heights, slopesX, slopesZ);
    }
}

// How many rows of cells the view can span: the longer of a side edge and the far edge of a view reaching 41 degrees
// to each side, and two more.
s32 TerrainRows(f32 cellSize) {
    const f32 distance = MissionTerrainDistance();
    Vec3 left, right, across;
    left.x = -fn_80053800(0.715585f);
    left.y = 0.0f;
    left.z = -1.0f;
    right.x = fn_80053800(0.715585f);
    right.y = 0.0f;
    right.z = -1.0f;
    VecScale(&left, &left, distance);
    VecScale(&right, &right, distance);
    VecSub(&across, &right, &left);
    const f32 side = fn_7FC90A9C(&left) / cellSize;
    const f32 far = fn_7FC90A9C(&across) / cellSize;
    return fn_7FC8F94C(side >= far ? side : far) + 2;
}
