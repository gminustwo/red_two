#include "Engine/Geometry.hpp"
#include "Engine/Math.hpp"

// Each row is stored before the next one is worked out, so out must not be v.
void MtxMulVec4(Vec4* out, const Mtx44* m, const Vec4* v) {
    out->x = m->m[0][3] * v->w + (m->m[0][2] * v->z + (m->m[0][0] * v->x + m->m[0][1] * v->y));
    out->y = m->m[1][3] * v->w + (m->m[1][2] * v->z + (m->m[1][0] * v->x + m->m[1][1] * v->y));
    out->z = m->m[2][3] * v->w + (m->m[2][2] * v->z + (m->m[2][0] * v->x + m->m[2][1] * v->y));
    out->w = m->m[3][3] * v->w + (m->m[3][2] * v->z + (m->m[3][0] * v->x + m->m[3][1] * v->y));
}

void MtxMulPoint(Vec4* out, const Mtx44* m, const Vec3* v) {
    out->x = m->m[0][3] + (m->m[0][2] * v->z + (m->m[0][0] * v->x + m->m[0][1] * v->y));
    out->y = m->m[1][3] + (m->m[1][2] * v->z + (m->m[1][0] * v->x + m->m[1][1] * v->y));
    out->z = m->m[2][3] + (m->m[2][2] * v->z + (m->m[2][0] * v->x + m->m[2][1] * v->y));
    out->w = m->m[3][3] + (m->m[3][2] * v->z + (m->m[3][0] * v->x + m->m[3][1] * v->y));
}

// The squared length of the first column.
static inline f32 ScaleSq(const Mtx34* m) {
    return m->m[2][0] * m->m[2][0] + (m->m[0][0] * m->m[0][0] + m->m[1][0] * m->m[1][0]);
}

// The product of two rotations without the scale of the second (which must be the same along all its axes) and
// without any translation.
Mtx34* MtxMulUnscaled(Mtx34* out, const Mtx34* a, const Mtx34* b) {
    int i, j;
    const Mtx34 l = *a;
    const Mtx34 r = *b;
    const f32 scale = 1.0f / fn_7FC8E954(ScaleSq(b));
    for (i = 0; i < 3; i++)
        for (j = 0; j < 3; j++)
            out->m[i][j] = scale * (r.m[2][j] * l.m[i][2] + (r.m[1][j] * l.m[i][1] + l.m[i][0] * r.m[0][j]));
    out->m[2][3] = 0.0f;
    out->m[1][3] = 0.0f;
    out->m[0][3] = 0.0f;
    return out;
}

Mtx34* MtxRemoveScale(Mtx34* out, const Mtx34* m) {
    const f32 scale = 1.0f / fn_7FC8E954(ScaleSq(m));
    for (int i = 0; i < 3; i++)
        for (int j = 0; j < 3; j++) out->m[i][j] = scale * m->m[i][j];
    if (out != m) {
        out->m[0][3] = m->m[0][3];
        out->m[1][3] = m->m[1][3];
        out->m[2][3] = m->m[2][3];
    }
    return out;
}

// Ritter's bounding sphere: the pair of points farthest apart along an axis gives a first sphere, which then grows
// just enough for every point still outside. Returns the radius.
f32 BoundingSphere(Vec3* center, const Vec3* points, s32 count) {
    Vec3 minX, maxX, minY, maxY, minZ, maxZ;
    Vec3 a, b, across, mid;
    minX.x = minY.y = minZ.z = 1e30f;
    maxX.x = maxY.y = maxZ.z = -1e30f;
    for (s32 i = 0; i < count; i++) {
        if (points[i].x < minX.x) minX = points[i];
        if (points[i].x > maxX.x) maxX = points[i];
        if (points[i].y < minY.y) minY = points[i];
        if (points[i].y > maxY.y) maxY = points[i];
        if (points[i].z < minZ.z) minZ = points[i];
        if (points[i].z > maxZ.z) maxZ = points[i];
    }

    VecSub(&across, &maxX, &minX);
    f32 widest = VecLengthSq(&across);
    VecSub(&across, &maxY, &minY);
    const f32 spanY = VecLengthSq(&across);
    VecSub(&across, &maxZ, &minZ);
    const f32 spanZ = VecLengthSq(&across);
    a = minX;
    b = maxX;
    if (spanY > widest) {
        widest = spanY;
        a = minY;
        b = maxY;
    }
    if (spanZ > widest) {
        a = minZ;
        b = maxZ;
    }

    VecScaledSum(&mid, &a, &b, 0.5f);
    VecSub(&across, &b, &mid);
    f32 radius, radiusSq;
    radiusSq = VecLengthSq(&across);
    radius = fn_7FC8E954(radiusSq);
    for (s32 i = 0; i < count; i++) {
        VecSub(&across, &points[i], &mid);
        const f32 distSq = VecLengthSq(&across);
        if (distSq > radiusSq) {
            const f32 dist = fn_7FC8E954(distSq);
            radius = 0.5f * (radius + dist);
            radiusSq = radius * radius;
            const f32 rest = dist - radius;
            mid.x = (radius * mid.x + rest * points[i].x) / dist;
            mid.y = (radius * mid.y + rest * points[i].y) / dist;
            mid.z = (radius * mid.z + rest * points[i].z) / dist;
        }
    }
    *center = mid;
    return radius;
}

// How much of the smaller sphere's width lies inside the larger one: 0 apart, 1 all of it.
f32 SphereOverlap(const Vec3* a, const Vec3* b, f32 radiusA, f32 radiusB) {
    f32 small, large;
    if (radiusA > radiusB) {
        large = radiusA;
        small = radiusB;
    } else {
        large = radiusB;
        small = radiusA;
    }
    Vec3 between;
    VecSub(&between, a, b);
    const f32 dist = fn_7FC90A9C(&between);
    if (dist > large + small) return 0.0f;
    if (dist < large - small) return 1.0f;
    return 0.5f * (large + (small - dist)) / small;
}

// t is held between 0 and 1 first; what is not a number counts as 1.
f32 EaseInOut(f32 t) {
    t = FClamp(t, 0.0f, 1.0f);
    if (t <= 0.5f) return 2.0f * t * t;
    t = 1.0f - t;
    return 1.0f - 2.0f * t * t;
}
