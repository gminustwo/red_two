#pragma once

#include "Sdk/GX.hpp"
#include "types.h"

struct Color;                       // see Game/MissionTables.hpp

// (0x7FD43434 to 0x7FD436D3) A color over the whole picture, and the lens that the picture is drawn with.

void ScreenDarken(s32 brightness);                          // darkens the picture; 255 leaves it alone
void ScreenFill(const Color* color);                        // over the whole picture
void SetLens(f32 fovY, f32 aspect, f32 nearZ, f32 farZ);    // sets the lens
void RestoreLens();                                         // sets it again
