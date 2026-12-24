#pragma once

#include "Engine/Frustum.hpp"
#include "types.h"

// (0x7FD27DD4 to 0x7FD27EDC) What the models' renderer does for each frame, and what the camera sees.

extern Frustum lbl_7FE05C54;                                // the camera's, for its own space
extern u32 lbl_800960F8;                                    // frames in the making, 2 or 3
extern u32 lbl_800960FC;                                    // counts frames; see ModelBody

void fn_7FD27DD4(u32 r3, u32 flags);
void fn_7FD27DFC();
void fn_7FD27E00();
void fn_7FD27E34();
bool fn_7FD27E54(const Vec3* middle, f32 radius);           // whether the camera sees some of it; from the camera's place
bool fn_7FD27E80(const Vec3* center, const Vec3* axes);     // the same for a box
void fn_7FD27EB0(const Mtx44* projection, f32 near, f32 far);
