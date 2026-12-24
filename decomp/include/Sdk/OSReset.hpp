#pragma once

#include "Sdk/OS.hpp"

// Starting the console again, and its settings.

struct OSResetFunction {
    BOOL (*mFunction)(BOOL last);   // asked until it returns true; the last time all stop for good
    u32 mPriority;
    OSResetFunction* mNext;         // +0x08
    OSResetFunction* mPrev;
};
CHECK_SIZEOF(OSResetFunction, 0x10);

enum { kResetRestart, kResetHot };

void OSRegisterResetFunction(OSResetFunction* function);
void OSResetSystem(s32 how, u32 code, BOOL menu);           // menu: to the console's own menu
void OSDoHotReset(u32 code);
void OSReboot(u32 code, BOOL menu);
BOOL OSGetResetButtonState();

// What the clock's chip keeps while the console is off, 64 bytes in all
struct OSSram {
    enum { kStereo = 0x4, kMenuNext = 0x40, kProgressive = 0x80 };      // mFlags; the lowest two bits: the video mode

    u16 mSum;
    u16 mSumOfInverse;
    u32 x04_[2];
    u32 mCounterBias;               // +0x0C: the sums begin here
    s8 mDisplayOffset;
    u8 x11_;
    u8 mLanguage;
    u8 mFlags;                      // +0x13
};
CHECK_SIZEOF(OSSram, 0x14);

struct OSSramEx {
    u8 mFlashId[2][12];             // of the memory cards last seen
    u32 mKeyboardId;                // +0x18
    u16 mPadIds[4];                 // +0x1C
    u8 mDiscError;                  // +0x24: src/Sdk/DVDError.cpp
    u8 x25_;
    u8 mFlashIdSums[2];             // +0x26: the sum of each of the numbers above, all bits turned over
    u8 x28_[4];
};
CHECK_SIZEOF(OSSramEx, 0x2C);

void OSInitSram();
OSSram* OSLockSram();               // null if somebody has it already
OSSramEx* OSLockSramEx();
BOOL OSUnlockSram(BOOL changed);
BOOL OSUnlockSramEx(BOOL changed);
BOOL OSSyncSram();                  // whether all is written
