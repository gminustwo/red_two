#pragma once

#include "types.h"

// How the game proper is started: the answer to SysGetConfig(kSysGame).
struct SysGame {
    void (*mStart)();
    u32 mStackSize;
    u8 mPriority;           // these two are guesses, nobody reads them here
    u8 x09_[3];
};
CHECK_SIZEOF(SysGame, 0xC);

// How memory is divided: the answer to SysGetConfig(kSysMemory).
struct SysMemory {
    u32 mAramBase;          // the audio memory that backs the paged memory
    u32 mAramSize;
    const void* x08_;       // handed to VMSetup, which ignores it
    u32 mFrameBytes;        // the main memory that holds pages
};
CHECK_SIZEOF(SysMemory, 0x10);

enum { kSysMemory = 0, kSysGame = 1, kSysResources = 2 };     // the last one: the directory of the resource files

u32 SysGetConfig(s32 what, void* out, u32 size);            // the size of the answer, 0 for none

int main(int argc, char** argv);
bool SysIsProgressive();
void SysSetProgressive(bool on);
void SysInit();
