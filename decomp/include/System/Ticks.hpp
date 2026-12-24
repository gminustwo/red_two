#pragma once

#include "types.h"

// The processor's clock, read once a frame.
struct FrameTicks {
    u32 mNow;               // when this frame began
    u32 mLength;            // how long the one before took
};
CHECK_SIZEOF(FrameTicks, 8);

extern FrameTicks gFrameTicks;

bool FrameTicksInit();
bool FrameTicksClose();
void FrameTicksReset();
void FrameTicksNext();
