#pragma once

#include "Engine/Vec.hpp"
#include "types.h"

// The little bit of vector math that MusyX's 3D sound brings along.

struct SndMatrix {
    f32 m[3][3];
    f32 t[3];                       // +0x24
};
CHECK_OFFSETOF(SndMatrix, t, 0x24);
CHECK_SIZEOF(SndMatrix, 0x30);

#ifdef __MWERKS__
#define ROOT_ESTIMATE(x) __frsqrte(x)
#else
#define ROOT_ESTIMATE(x) __builtin_ppc_frsqrte(x)
#endif

// Three steps of Newton's method from the processor's estimate; the result is rounded in memory.
static inline f32 Root(f32 x) {
    if (x > 0.0f) {
        f64 guess = ROOT_ESTIMATE(f64(x));
        guess = 0.5 * guess * (3.0 - guess * guess * x);
        guess = 0.5 * guess * (3.0 - guess * guess * x);
        guess = 0.5 * guess * (3.0 - guess * guess * x);
        volatile f32 y = f32(x * guess);
        return y;
    }
    return x;
}

void salApplyMatrix(const SndMatrix* m, const Vec3* v, Vec3* out);
void salNormalizeVector(Vec3* v);
void salCrossProduct(Vec3* out, const Vec3* a, const Vec3* b);
void salInvertMatrix(SndMatrix* out, const SndMatrix* m);
