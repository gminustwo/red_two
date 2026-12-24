#pragma once

#include "Engine/Vec.hpp"

void MtxMulVec4(Vec4* out, const Mtx44* m, const Vec4* v);
void MtxMulPoint(Vec4* out, const Mtx44* m, const Vec3* v);
Mtx34* MtxMulUnscaled(Mtx34* out, const Mtx34* a, const Mtx34* b);
Mtx34* MtxRemoveScale(Mtx34* out, const Mtx34* m);
f32 BoundingSphere(Vec3* center, const Vec3* points, s32 count);
f32 SphereOverlap(const Vec3* a, const Vec3* b, f32 radiusA, f32 radiusB);
f32 EaseInOut(f32 t);
