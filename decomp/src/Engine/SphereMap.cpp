#include "Engine/SphereMap.hpp"

#include "Engine/Math.hpp"

void fn_7FD2F774(Mtx34* m, u8 fromCorner, f32 scale) {
    fn_7FC8FEC4(m, 0.5f * scale);
    m->m[1][1] *= -1.0f;
    m->m[0][3] = m->m[1][3] = fromCorner ? 0.0f : 0.5f;
    m->m[2][2] = 0.0f;
    m->m[2][3] = 1.0f;
}

void fn_7FD2F7F0(Mtx34* m, const Vec3* toSun, f32 shine) {
    Vec3 axis, half;
    Vec4 turn;
    shine = -0.65f + 1.9f * FClamp(shine, 0.0f, 1.0f);
    const f32 toward = -toSun->z;
    if (toward <= -1.0f) {
        fn_7FC8FEC4(m, 0.0f);
        return;
    }
    if (toward >= 1.0f) {
        fn_7FC8FC80(m);
    } else {
        // Turns the way halfway to the light toward the camera.
        half.x = -toSun->x;
        half.y = -toSun->y;
        half.z = 1.0f - toSun->z;
        fn_7FC90D50(&half);
        const f32 angle = fn_7FC8DE10(-half.z);
        axis.x = -half.y;
        axis.y = half.x;
        axis.z = 0.0f;
        fn_7FC8EBB0(&turn, &axis, angle);
        fn_7FC8F304(m, &turn);
    }
    fn_7FC9077C(m, 1.5f + 2.0f * shine);
    m->m[0][3] = m->m[1][3] = 0.5f;
    m->m[2][0] = m->m[2][1] = m->m[2][2] = 0.0f;
    m->m[2][3] = 1.0f;
}
