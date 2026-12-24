#pragma once

#include "types.h"

// (0x7FD2AACC to 0x7FD2AD30) The pattern that is blended with the picture to hide the steps of its few colors.
// fn_7FD2ABDC in Engine/Material.hpp adds it to a material.

void fn_7FD2AACC();                         // makes its texture
void fn_7FD2AB48(s32 kind, u32 width);      // sends it, for so many pixels: one of two sizes, 0 or 1
