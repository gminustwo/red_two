#pragma once

#include "types.h"
#include "Sdk/OS.hpp"

// The disc drive's lowest layer: sends one command, whose end calls back from an interrupt. Lengths and places are in bytes.

enum {                          // why it calls back, as bits
    kDvdDone = 1,
    kDvdError = 2,
    kDvdCoverClosed = 4,
    kDvdStopped = 8,
    kDvdTimeout = 16
};
typedef void (*DVDLowCallback)(u32 why);

void DVDLowInitWA();
void DVDInterrupt(s16 interrupt, OSContext* context);
void DVDLowSetWAType(u32 mode, u32 place);
// All that return a BOOL return true.
BOOL DVDLowRead(void* to, u32 length, u32 offset, DVDLowCallback done);
BOOL DVDLowSeek(u32 offset, DVDLowCallback done);
BOOL DVDLowWaitCoverClose(DVDLowCallback done);
BOOL DVDLowReadDiskID(void* to, DVDLowCallback done);
BOOL DVDLowStopMotor(DVDLowCallback done);
BOOL DVDLowRequestError(DVDLowCallback done);
BOOL DVDLowInquiry(void* to, DVDLowCallback done);
BOOL DVDLowAudioStream(u32 command, u32 length, u32 offset, DVDLowCallback done);
BOOL DVDLowRequestAudioStatus(u32 command, DVDLowCallback done);
BOOL DVDLowAudioBufferConfig(BOOL on, u32 size, DVDLowCallback done);
void DVDLowReset();
BOOL DVDLowBreak();
DVDLowCallback DVDLowClearCallback();       // returns the old one
