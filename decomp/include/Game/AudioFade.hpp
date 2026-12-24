#pragma once

#include "types.h"

// Fades the music that comes from the disc in the audio track of its own.
extern f32 gStreamFadeTime;         // seconds for all of the way; 0 at once
extern f32 gStreamVolumeTo;         // 0 to 1
extern f32 gStreamVolume;
extern bool gStreamFades;

void StreamFadeUpdate(f32 dt);
