#include "System/Ticks.hpp"

#include "Sdk/OS.hpp"
#include "System/Memory.hpp"

FrameTicks gFrameTicks;

bool FrameTicksInit() {
    MemSet(&gFrameTicks, 0, sizeof(gFrameTicks));
    return true;
}

bool FrameTicksClose() { return true; }

void FrameTicksReset() { gFrameTicks.mNow = gFrameTicks.mLength = OSGetTick(); }

void FrameTicksNext() {
    const u32 now = OSGetTick();
    gFrameTicks.mLength = now - gFrameTicks.mNow;
    gFrameTicks.mNow = now;
}
