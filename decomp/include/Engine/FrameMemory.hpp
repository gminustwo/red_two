#pragma once

#include "types.h"

// (0x7FD27504 to 0x7FD2768C) Memory for what is made anew each frame and read by the graphics chip: two or three equal
// buffers in turn, given out from the bottom up.

struct FrameMemory {
    enum { kMaxBuffers = 3 };

    u8* mBuffers[kMaxBuffers];
    u8 mCurrent;                    // +0x0C
    u8 mCount;
    u32 mUsed;                      // +0x10: of the current one
    u32 mSize;                      // +0x14: of each
};
CHECK_SIZEOF(FrameMemory, 0x18);

extern FrameMemory* gFrameMemory;

void FrameMemoryInit(u32 size, u32 count);
void FrameMemoryClose();
void* FrameMemoryTake(u32 size);        // null when the buffer is full; the size counts as used all the same
void FrameMemoryNext();                 // a new frame
