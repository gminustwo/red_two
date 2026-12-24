#pragma once

#include "Sdk/OS.hpp"

// The controllers. A set of them is a word whose highest bit stands for the first one.

struct PADStatus {
    u16 mButtons;
    s8 mStickX, mStickY;    // +0x02
    s8 mCStickX, mCStickY;  // +0x04
    u8 mLeft, mRight;       // +0x06: triggers
    u8 mAnalogA, mAnalogB;  // +0x08
    s8 mError;              // +0x0A: 0 for a reading, -1 for no controller
};
CHECK_SIZEOF(PADStatus, 0xC);

enum { kPadNumChannels = 4 };
enum { kPadNone = 0, kPadNoController = -1, kPadNotReady = -2, kPadTransfer = -3 };     // PADStatus::mError
enum { kPadMotorStop, kPadMotorRumble, kPadMotorStopHard };

u32 PADRead(PADStatus* status);                 // four of them; returns the controllers that can rumble
void PADClamp(PADStatus* status);               // four of them: takes out the dead zones and what is out of reach
BOOL PADReset(u32 pads);
void PADSetSamplingRate(u32 milliseconds);      // 0: once for every picture; at most 11
void PADControlMotor(s32 pad, u32 command);
