#pragma once

#include "Sdk/OS.hpp"

// The sound hardware: what plays (AI), the sound memory and its queue of copies (AR, ARQ) and the sound processor (DSP).

typedef void (*AIDCallback)();
AIDCallback AIRegisterDMACallback(AIDCallback callback);

void AISetStreamPlayState(u32 state);           // 1: plays
u32 AIGetStreamPlayState();
void AISetDSPSampleRate(u32 rate);              // 0: 32 kHz, 1: 48 kHz
u32 AIGetDSPSampleRate();
void AISetStreamSampleRate(u32 rate);           // 1: 48 kHz
u32 AIGetStreamSampleRate();
u8 AIGetStreamVolLeft();
u8 AIGetStreamVolRight();
void AIInitDMA(u32 address, u32 bytes);
void AIStartDMA();
void AIStopDMA();
void AISetStreamVolLeft(u8 volume);
void AISetStreamVolRight(u8 volume);

struct ARQRequest;
typedef void (*ARQCallback)(ARQRequest* request);

struct ARQRequest {
    enum { kToSoundMemory, kToMainMemory };
    enum { kLow, kHigh };

    ARQRequest* mNext;
    u32 mOwner;
    u32 mType;                      // +0x08
    u32 mPriority;
    u32 mSource;                    // +0x10
    u32 mDest;
    u32 mLength;                    // +0x18
    ARQCallback mCallback;
};
CHECK_SIZEOF(ARQRequest, 0x20);

void ARQPostRequest(ARQRequest* request, u32 owner, u32 type, u32 priority, u32 source, u32 dest, u32 length,
                    ARQCallback callback);
typedef void (*ARCallback)();
ARCallback ARRegisterDMACallback(ARCallback callback);
u32 ARGetBaseAddress();
u32 ARGetSize();

struct DSPTask;
typedef void (*DSPCallback)(DSPTask* task);

struct DSPTask {
    enum { kStart, kRuns, kWaits, kDone };      // mState
    enum { kAdded = 1, kCanceled = 2 };        // mFlags

    u32 mState;
    u32 mPriority;                  // the lowest number runs first
    u32 mFlags;                     // +0x08
    u32 mCode;
    u32 mCodeLength;                // +0x10
    u32 mCodeAddress;               // in the sound processor
    u32 mData;                      // +0x18
    u32 mDataLength;
    u32 mDataAddress;               // +0x20
    u16 mInitVector;
    u16 mResumeVector;
    DSPCallback mOnInit;            // +0x28
    DSPCallback mOnResume;
    DSPCallback mOnDone;            // +0x30
    DSPCallback mOnRequest;
    DSPTask* mNext;                 // +0x38
    DSPTask* mPrev;
    s64 mTimeContext;               // +0x40
    s64 mTimeTask;
};
CHECK_OFFSETOF(DSPTask, mOnInit, 0x28);
CHECK_SIZEOF(DSPTask, 0x50);

void DSPInit();
DSPTask* DSPAddTask(DSPTask* task);
u32 DSPCheckMailToDSP();            // whether the last one still waits
u32 DSPCheckMailFromDSP();
u32 DSPReadMailFromDSP();
void DSPDebugPrintf(const char* format, ...);                   // prints nothing
void DSPInterrupt(s16 interrupt, OSContext* context);
void DSPSwitchTask(DSPTask* from, DSPTask* to);                 // from: null to forget its data
void DSPBootTask(DSPTask* task);
void DSPInsertTask(DSPTask* task);
void DSPRemoveTask(DSPTask* task);

// The tasks in their order
extern DSPTask* gDspTemporaryTask;
extern DSPTask* gDspLastTask;
extern DSPTask* gDspFirstTask;
extern DSPTask* gDspTask;           // runs now
void DSPSendMailToDSP(u32 mail);
