#pragma once

#include "Game/MissionTables.hpp"
#include "Sdk/GX.hpp"
#include "types.h"

void fn_7FD2A5AC(GXColor* out, const GXColor* a, const GXColor* b, f32 part);       // a * part + b * (1 - part)
// The color at `part`, 0 to 1, of a row of them.
void fn_7FD2A6D8(Color* out, const Color* colors, s32 count, f32 part);
s32 ColorDistance(const GXColor* a, const GXColor* b);      // the sum of the differences
