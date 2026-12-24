#pragma once

#include "Sdk/OS.hpp"

// Threads and the locks they hold.

struct OSThread;

struct OSMutex {
    OSThreadQueue mWaiting;
    OSThread* mOwner;               // +0x08
    s32 mCount;                     // +0x0C: how often the owner has taken it
    OSMutex* mNext;                 // +0x10: in the owner's list
    OSMutex* mPrev;
};
CHECK_SIZEOF(OSMutex, 0x18);

struct OSMutexList {
    OSMutex* mFirst;
    OSMutex* mLast;
};

struct OSThreadLink {
    OSThread* mNext;
    OSThread* mPrev;
};

struct OSThread {
    enum State { kFree = 0, kReady = 1, kRunning = 2, kWaiting = 4, kFinished = 8 };
    enum { kDetached = 1 };         // nobody will ask for its result
    enum { kPriorities = 32, kSuspendedPriority = 32 };

    OSContext mContext;
    u16 mState;                     // +0x2C8: a State
    u16 mAttributes;                // +0x2CA
    s32 mSuspended;                 // +0x2CC: how many times
    s32 mPriority;                  // +0x2D0: 0 comes first; raised while a more urgent one waits for its lock
    s32 mOwnPriority;               // +0x2D4
    void* mResult;                  // +0x2D8
    OSThreadQueue* mQueue;          // +0x2DC: the one it stands in
    OSThreadLink mInQueue;          // +0x2E0
    OSThreadQueue mJoining;         // +0x2E8: those that wait for its end
    OSMutex* mWanted;               // +0x2F0
    OSMutexList mHeld;              // +0x2F4
    OSThreadLink mInAll;            // +0x2FC
    u8* mStackTop;                  // +0x304
    u32* mStackEnd;                 // +0x308: a mark there shows an overflow
};
CHECK_OFFSETOF(OSThread, mState, 0x2C8);
CHECK_OFFSETOF(OSThread, mWanted, 0x2F0);
CHECK_SIZEOF(OSThread, 0x310);

typedef void* (*OSThreadEntry)(void* argument);

void OSInitThreads();                                       // makes the running program the first thread
OSThread* OSGetCurrentThread();
s32 OSDisableScheduler();                                   // the count of these calls before this one
s32 OSEnableScheduler();
s32 OSGetEffectivePriority(OSThread* thread);
void OSReschedule();
void OSYieldThread();
BOOL OSCreateThread(OSThread* thread, OSThreadEntry entry, void* argument, void* stackTop, u32 stackSize, s32 priority,
                    u16 attributes);
void OSExitThread(void* result);
void OSCancelThread(OSThread* thread);
s32 OSResumeThread(OSThread* thread);                       // both: how many times it was suspended before
s32 OSSuspendThread(OSThread* thread);
void OSUnlockAllMutex(OSThread* thread);
