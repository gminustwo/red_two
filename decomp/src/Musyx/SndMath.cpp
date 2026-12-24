#include "Musyx/SndMath.hpp"

void salApplyMatrix(const SndMatrix* m, const Vec3* v, Vec3* out) {
    out->x = m->m[0][0] * v->x + m->m[0][1] * v->y + m->m[0][2] * v->z + m->t[0];
    out->y = m->m[1][0] * v->x + m->m[1][1] * v->y + m->m[1][2] * v->z + m->t[1];
    out->z = m->m[2][0] * v->x + m->m[2][1] * v->y + m->m[2][2] * v->z + m->t[2];
}

void salNormalizeVector(Vec3* v) {
    const f32 length = Root(v->x * v->x + v->y * v->y + v->z * v->z);
    v->x /= length;
    v->y /= length;
    v->z /= length;
}

void salCrossProduct(Vec3* out, const Vec3* a, const Vec3* b) {
    out->x = a->y * b->z - a->z * b->y;
    out->y = a->z * b->x - a->x * b->z;
    out->z = a->x * b->y - a->y * b->x;
}

// The inverse from the cofactors.
void salInvertMatrix(SndMatrix* out, const SndMatrix* m) {
    const f32 xx = m->m[1][1] * m->m[2][2] - m->m[2][1] * m->m[1][2];
    const f32 yx = -(m->m[1][0] * m->m[2][2] - m->m[2][0] * m->m[1][2]);
    const f32 zx = m->m[1][0] * m->m[2][1] - m->m[2][0] * m->m[1][1];
    const f32 det = 1.0f / (m->m[0][0] * xx + m->m[0][1] * yx + m->m[0][2] * zx);

    out->m[0][0] = det * xx;
    out->m[1][0] = det * yx;
    out->m[2][0] = det * zx;
    out->m[0][1] = -det * (m->m[0][1] * m->m[2][2] - m->m[2][1] * m->m[0][2]);
    out->m[1][1] = det * (m->m[0][0] * m->m[2][2] - m->m[2][0] * m->m[0][2]);
    out->m[2][1] = -det * (m->m[0][0] * m->m[2][1] - m->m[2][0] * m->m[0][1]);
    out->m[0][2] = det * (m->m[0][1] * m->m[1][2] - m->m[1][1] * m->m[0][2]);
    out->m[1][2] = -det * (m->m[0][0] * m->m[1][2] - m->m[1][0] * m->m[0][2]);
    out->m[2][2] = det * (m->m[0][0] * m->m[1][1] - m->m[1][0] * m->m[0][1]);

    out->t[0] = -m->t[0] * out->m[0][0] - m->t[1] * out->m[0][1] - m->t[2] * out->m[0][2];
    out->t[1] = -m->t[0] * out->m[1][0] - m->t[1] * out->m[1][1] - m->t[2] * out->m[1][2];
    out->t[2] = -m->t[0] * out->m[2][0] - m->t[1] * out->m[2][1] - m->t[2] * out->m[2][2];
}
