#pragma once

#include "Game/MissionTables.hpp"
#include "Sdk/GX.hpp"
#include "types.h"

// The four constant colors of the graphics chip, sent only when they change.

void TevColorsInit();
void fn_7FD2CA50(s32 reg, u8 alpha);
void TevColorSetRgb(s32 reg, u8 r, u8 g, u8 b);
void TevColorSetParts(s32 reg, u8 r, u8 g, u8 b, u8 a);
void fn_7FD2CBA4(s32 reg, const Color* color);
