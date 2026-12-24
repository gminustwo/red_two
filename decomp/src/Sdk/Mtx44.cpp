#include "Sdk/MTX.hpp"

#include "Engine/Math.hpp"

const f32 kRadians = 0.017453292f;

void MTXPerspective(Mtx44* m, f32 fovY, f32 aspect, f32 near, f32 far) {
    f32 half = 0.5f * fovY;
    half = half * kRadians;
    const f32 cotangent = 1.0f / fn_80053800(half);
    m->m[0][0] = cotangent / aspect;
    m->m[0][1] = 0.0f;
    m->m[0][2] = 0.0f;
    m->m[0][3] = 0.0f;
    m->m[1][0] = 0.0f;
    m->m[1][1] = cotangent;
    m->m[1][2] = 0.0f;
    m->m[1][3] = 0.0f;
    m->m[2][0] = 0.0f;
    m->m[2][1] = 0.0f;
    const f32 part = 1.0f / (far - near);
    m->m[2][2] = -near * part;
    m->m[2][3] = part * -(far * near);
    m->m[3][0] = 0.0f;
    m->m[3][1] = 0.0f;
    m->m[3][2] = -1.0f;
    m->m[3][3] = 0.0f;
}

void fn_8002FF74(Mtx44* m, f32 top, f32 bottom, f32 left, f32 right, f32 nearZ, f32 farZ) {
    f32 part = 1.0f / (right - left);
    m->m[0][0] = 2.0f * part;
    m->m[0][1] = 0.0f;
    m->m[0][2] = 0.0f;
    m->m[0][3] = part * -(right + left);
    part = 1.0f / (top - bottom);
    m->m[1][0] = 0.0f;
    m->m[1][1] = 2.0f * part;
    m->m[1][2] = 0.0f;
    m->m[1][3] = part * -(top + bottom);
    m->m[2][0] = 0.0f;
    m->m[2][1] = 0.0f;
    part = 1.0f / (farZ - nearZ);
    m->m[2][2] = -1.0f * part;
    m->m[2][3] = -farZ * part;
    m->m[3][0] = 0.0f;
    m->m[3][1] = 0.0f;
    m->m[3][2] = 0.0f;
    m->m[3][3] = 1.0f;
}
