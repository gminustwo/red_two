#pragma once

#include "Engine/Vec.hpp"

// The SDK's matrices, which take column vectors. Angles are in radians, fields of view in degrees.

void MTXIdentity(Mtx34* m);
void MTXConcat(const Mtx34* a, const Mtx34* b, Mtx34* out);
void MTXRotRad(Mtx34* m, char axis, f32 angle);             // axis: 'x', 'y' or 'z'
void MTXRotTrig(Mtx34* m, char axis, f32 sine, f32 cosine);
void fn_8002FBEC(Mtx34* m, f32 x, f32 y, f32 z);            // MTXTrans
void fn_8002FC28(const Mtx34* m, Mtx34* out, f32 x, f32 y, f32 z);      // MTXScaleApply
// Projections for the coordinates of textures
void MTXLightFrustum(Mtx34* m, f32 top, f32 bottom, f32 left, f32 right, f32 nearZ, f32 scaleS, f32 scaleT, f32 moveS, f32 moveT);
void MTXLightPerspective(Mtx34* m, f32 fovY, f32 aspect, f32 scaleS, f32 scaleT, f32 moveS, f32 moveT);
void fn_8002FE1C(Mtx34* m, f32 top, f32 bottom, f32 left, f32 right, f32 scaleS, f32 scaleT, f32 moveS,        // MTXLightOrtho
                 f32 moveT);
// Projections for the picture
void MTXPerspective(Mtx44* m, f32 fovY, f32 aspect, f32 near, f32 far);
void fn_8002FF74(Mtx44* m, f32 top, f32 bottom, f32 left, f32 right, f32 nearZ, f32 farZ);      // MTXOrtho
