#pragma once

#include "types.h"

// One light in the place of the nearby PointLights with kMainPart: bumps are lit by it, a guess from fn_7FD2DB6C's callers.

void fn_7FD2D79C(u8 on);
void fn_7FD2D7BC();                     // each frame: moves it to the middle of those lights, or toward the sun
s32 fn_7FD2DB6C();                      // the number of the light that bumps are lit by: this one's, or the sun's
u8 fn_7FD2DBA4();                       // whether it is on
void fn_7FD2DBAC();                     // sends it
