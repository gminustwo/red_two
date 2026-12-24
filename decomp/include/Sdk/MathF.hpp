#pragma once

#include "types.h"

// The C library's functions for floats, 0x800533E8 to 0x80054500 (Sdk/Frexp, Sdk/MathAtan to Sdk/MathLog). Angles are in radians.
f32 fn_80053484(f32 x);                                             // absolute value
f32 fn_8005348C(f32 x);                                             // atan
f32 fn_80053680(f32 y, f32 x);                                      // atan2
f32 floorf(f32 x);
f32 fn_80053800(f32 x);                                             // tangent
f32 fn_80053844(f32 x);                                             // cosine again, for the tangent
f32 fn_80053864(f32 x);                                             // sine again
f32 fn_80053884(f32 x);                                             // cosine
f32 fn_80053A18(f32 x);                                             // sine
f32 fn_80053BEC(f32 x, f32 y);                                      // x to the power y
f32 fn_80054368(f32 x);                                             // natural logarithm

double fn_800533E8(double x, int* exponent);                        // frexp: x as 0.5 to 1 times 2 to the power exponent
