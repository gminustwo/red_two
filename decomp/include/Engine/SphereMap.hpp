#pragma once

#include "Engine/Vec.hpp"
#include "types.h"

// Texture matrices that turn the way of a surface, as the camera sees it, into a place in a picture of the surroundings or
// of the highlights.
void fn_7FD2F774(Mtx34* m, u8 fromCorner, f32 scale);
void fn_7FD2F7F0(Mtx34* m, const Vec3* toSun, f32 shine);       // for a highlight; shine 0 to 1: how small it is
