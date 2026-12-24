#include "Sdk/MTX.hpp"

#include "Engine/Math.hpp"

const f32 kRadians = 0.017453292f;

#ifdef __MWERKS__
void MTXIdentity(register Mtx34* m) {
    register f32 zero = 0.0f;
    register f32 one = 1.0f;
    register f32 zeroOne;
    register f32 oneZero;
    asm {
        psq_st zero, 0x08(m), 0, 0
        ps_merge01 zeroOne, zero, one
        psq_st zero, 0x18(m), 0, 0
        ps_merge10 oneZero, one, zero
        psq_st zero, 0x20(m), 0, 0
        psq_st zeroOne, 0x10(m), 0, 0
        psq_st oneZero, 0x00(m), 0, 0
        psq_st oneZero, 0x28(m), 0, 0
    }
}
#else
void MTXIdentity(Mtx34* m) {
    for (int row = 0; row < 3; row++) {
        for (int column = 0; column < 4; column++) m->m[row][column] = row == column ? 1.0f : 0.0f;
    }
}
#endif

f32 gMtxZeroOne[2] = {0.0f, 1.0f};

// Two numbers at a time, in assembly in the game. `out` may be `a` or `b`.
#ifdef __MWERKS__
asm void MTXConcat(register const Mtx34* a, register const Mtx34* b, register Mtx34* out) {
    nofralloc
    stwu r1, -0x40(r1)
    psq_l f0, 0x00(a), 0, 0
    stfd f14, 0x08(r1)
    psq_l f6, 0x00(b), 0, 0
    lis r6, gMtxZeroOne@ha
    psq_l f7, 0x08(b), 0, 0
    stfd f15, 0x10(r1)
    addi r6, r6, gMtxZeroOne@l
    stfd f31, 0x28(r1)
    psq_l f8, 0x10(b), 0, 0
    ps_muls0 f12, f6, f0
    psq_l f2, 0x10(a), 0, 0
    ps_muls0 f13, f7, f0
    psq_l f31, 0(r6), 0, 0
    ps_muls0 f14, f6, f2
    psq_l f9, 0x18(b), 0, 0
    ps_muls0 f15, f7, f2
    psq_l f1, 0x08(a), 0, 0
    ps_madds1 f12, f8, f0, f12
    psq_l f3, 0x18(a), 0, 0
    ps_madds1 f14, f8, f2, f14
    psq_l f10, 0x20(b), 0, 0
    ps_madds1 f13, f9, f0, f13
    psq_l f11, 0x28(b), 0, 0
    ps_madds1 f15, f9, f2, f15
    psq_l f4, 0x20(a), 0, 0
    psq_l f5, 0x28(a), 0, 0
    ps_madds0 f12, f10, f1, f12
    ps_madds0 f13, f11, f1, f13
    ps_madds0 f14, f10, f3, f14
    ps_madds0 f15, f11, f3, f15
    psq_st f12, 0x00(out), 0, 0
    ps_muls0 f2, f6, f4
    ps_madds1 f13, f31, f1, f13
    ps_muls0 f0, f7, f4
    psq_st f14, 0x10(out), 0, 0
    ps_madds1 f15, f31, f3, f15
    psq_st f13, 0x08(out), 0, 0
    ps_madds1 f2, f8, f4, f2
    ps_madds1 f0, f9, f4, f0
    ps_madds0 f2, f10, f5, f2
    lfd f14, 0x08(r1)
    psq_st f15, 0x18(out), 0, 0
    ps_madds0 f0, f11, f5, f0
    psq_st f2, 0x20(out), 0, 0
    ps_madds1 f0, f31, f5, f0
    lfd f15, 0x10(r1)
    psq_st f0, 0x28(out), 0, 0
    lfd f31, 0x28(r1)
    addi r1, r1, 0x40
    blr
}
#else
void MTXConcat(const Mtx34* a, const Mtx34* b, Mtx34* out) {
    f32 to[3][4];
    for (int row = 0; row < 3; row++) {
        const f32* const from = a->m[row];
        for (int column = 0; column < 4; column++) {
            f32 sum = b->m[0][column] * from[0];
            sum = __builtin_fmaf(b->m[1][column], from[1], sum);
            sum = __builtin_fmaf(b->m[2][column], from[2], sum);
            if (column >= 2) sum = __builtin_fmaf(gMtxZeroOne[column - 2], from[3], sum);
            to[row][column] = sum;
        }
    }
    for (int row = 0; row < 3; row++) {
        for (int column = 0; column < 4; column++) out->m[row][column] = to[row][column];
    }
}
#endif

void MTXRotRad(Mtx34* m, char axis, f32 angle) {
    const f32 sine = fn_80053A18(angle);
    const f32 cosine = fn_80053884(angle);
    MTXRotTrig(m, axis, sine, cosine);
}

void MTXRotTrig(Mtx34* m, char axis, f32 sine, f32 cosine) {
    switch (axis) {
    case 'x':
    case 'X':
        m->m[0][0] = 1.0f;
        m->m[0][1] = 0.0f;
        m->m[0][2] = 0.0f;
        m->m[0][3] = 0.0f;
        m->m[1][0] = 0.0f;
        m->m[1][1] = cosine;
        m->m[1][2] = -sine;
        m->m[1][3] = 0.0f;
        m->m[2][0] = 0.0f;
        m->m[2][1] = sine;
        m->m[2][2] = cosine;
        m->m[2][3] = 0.0f;
        break;
    case 'y':
    case 'Y':
        m->m[0][0] = cosine;
        m->m[0][1] = 0.0f;
        m->m[0][2] = sine;
        m->m[0][3] = 0.0f;
        m->m[1][0] = 0.0f;
        m->m[1][1] = 1.0f;
        m->m[1][2] = 0.0f;
        m->m[1][3] = 0.0f;
        m->m[2][0] = -sine;
        m->m[2][1] = 0.0f;
        m->m[2][2] = cosine;
        m->m[2][3] = 0.0f;
        break;
    case 'z':
    case 'Z':
        m->m[0][0] = cosine;
        m->m[0][1] = -sine;
        m->m[0][2] = 0.0f;
        m->m[0][3] = 0.0f;
        m->m[1][0] = sine;
        m->m[1][1] = cosine;
        m->m[1][2] = 0.0f;
        m->m[1][3] = 0.0f;
        m->m[2][0] = 0.0f;
        m->m[2][1] = 0.0f;
        m->m[2][2] = 1.0f;
        m->m[2][3] = 0.0f;
        break;
    }
}

void fn_8002FBEC(Mtx34* m, f32 x, f32 y, f32 z) {
    m->m[0][0] = 1.0f;
    m->m[0][1] = 0.0f;
    m->m[0][2] = 0.0f;
    m->m[0][3] = x;
    m->m[1][0] = 0.0f;
    m->m[1][1] = 1.0f;
    m->m[1][2] = 0.0f;
    m->m[1][3] = y;
    m->m[2][0] = 0.0f;
    m->m[2][1] = 0.0f;
    m->m[2][2] = 1.0f;
    m->m[2][3] = z;
}

void fn_8002FC28(const Mtx34* m, Mtx34* out, f32 x, f32 y, f32 z) {
    out->m[0][0] = m->m[0][0] * x;
    out->m[0][1] = m->m[0][1] * x;
    out->m[0][2] = m->m[0][2] * x;
    out->m[0][3] = m->m[0][3] * x;
    out->m[1][0] = m->m[1][0] * y;
    out->m[1][1] = m->m[1][1] * y;
    out->m[1][2] = m->m[1][2] * y;
    out->m[1][3] = m->m[1][3] * y;
    out->m[2][0] = m->m[2][0] * z;
    out->m[2][1] = m->m[2][1] * z;
    out->m[2][2] = m->m[2][2] * z;
    out->m[2][3] = m->m[2][3] * z;
}

void MTXLightFrustum(Mtx34* m, f32 top, f32 bottom, f32 left, f32 right, f32 nearZ, f32 scaleS, f32 scaleT, f32 moveS, f32 moveT) {
    f32 part = 1.0f / (right - left);
    m->m[0][0] = scaleS * (2.0f * nearZ * part);
    m->m[0][1] = 0.0f;
    m->m[0][2] = scaleS * (part * (right + left)) - moveS;
    m->m[0][3] = 0.0f;
    part = 1.0f / (top - bottom);
    m->m[1][0] = 0.0f;
    m->m[1][1] = scaleT * (2.0f * nearZ * part);
    m->m[1][2] = scaleT * (part * (top + bottom)) - moveT;
    m->m[1][3] = 0.0f;
    m->m[2][0] = 0.0f;
    m->m[2][1] = 0.0f;
    m->m[2][2] = -1.0f;
    m->m[2][3] = 0.0f;
}

void MTXLightPerspective(Mtx34* m, f32 fovY, f32 aspect, f32 scaleS, f32 scaleT, f32 moveS, f32 moveT) {
    f32 half = 0.5f * fovY;
    half = half * kRadians;
    const f32 cotangent = 1.0f / fn_80053800(half);
    m->m[0][0] = scaleS * (cotangent / aspect);
    m->m[0][1] = 0.0f;
    m->m[0][2] = -moveS;
    m->m[0][3] = 0.0f;
    m->m[1][0] = 0.0f;
    m->m[1][1] = cotangent * scaleT;
    m->m[1][2] = -moveT;
    m->m[1][3] = 0.0f;
    m->m[2][0] = 0.0f;
    m->m[2][1] = 0.0f;
    m->m[2][2] = -1.0f;
    m->m[2][3] = 0.0f;
}

void fn_8002FE1C(Mtx34* m, f32 top, f32 bottom, f32 left, f32 right, f32 scaleS, f32 scaleT, f32 moveS, f32 moveT) {
    f32 part = 1.0f / (right - left);
    m->m[0][0] = 2.0f * part * scaleS;
    m->m[0][1] = 0.0f;
    m->m[0][2] = 0.0f;
    m->m[0][3] = moveS + scaleS * (part * -(right + left));
    part = 1.0f / (top - bottom);
    m->m[1][0] = 0.0f;
    m->m[1][1] = 2.0f * part * scaleT;
    m->m[1][2] = 0.0f;
    m->m[1][3] = moveT + scaleT * (part * -(top + bottom));
    m->m[2][0] = 0.0f;
    m->m[2][1] = 0.0f;
    m->m[2][2] = 0.0f;
    m->m[2][3] = 1.0f;
}
