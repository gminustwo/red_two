#include "Sdk/OSThread.hpp"
#include "Sdk/Start.hpp"

// Memory that the console's start-up code and the SDK share
#ifdef __MWERKS__
OSContext* gCurrentContext : 0x800000D8;
OSThreadQueue gAllThreads : 0x800000DC;
OSThread* gCurrentThread : 0x800000E4;
#else
#define gCurrentContext (*reinterpret_cast<OSContext**>(0x800000D8))
#define gAllThreads (*reinterpret_cast<OSThreadQueue*>(0x800000DC))
#define gCurrentThread (*reinterpret_cast<OSThread**>(0x800000E4))
#endif

const u32 kStackMark = 0xDEADBABE;

#ifndef __MWERKS__
static inline s32 __cntlzw(u32 bits) { return bits != 0 ? __builtin_clz(bits) : 32; }
#endif

volatile u32 gRunBits;              // which queues hold a thread, the most urgent one in the highest bit
volatile BOOL gRunHint;             // another thread may have to run now
volatile s32 gSchedulerOff;

OSThreadQueue gRunQueues[OSThread::kPriorities];
OSThread gIdleThread;               // nothing uses it
OSThread gFirstThread;
OSContext gIdleContext;

// The lists are written out in every function.
#define ADD_LAST(queue, thread, link) { \
    OSThread* prev = (queue)->mLast; \
    if (prev == nullptr) (queue)->mFirst = (thread); \
    else prev->link.mNext = (thread); \
    (thread)->link.mPrev = prev; \
    (thread)->link.mNext = nullptr; \
    (queue)->mLast = (thread); }

#define ADD_BY_PRIORITY(queue, thread, link) { \
    OSThread* next; \
    for (next = (queue)->mFirst; next != nullptr && next->mPriority <= (thread)->mPriority; next = next->link.mNext) {} \
    if (next == nullptr) { \
        ADD_LAST(queue, thread, link) \
    } else { \
        (thread)->link.mNext = next; \
        OSThread* prev = next->link.mPrev; \
        next->link.mPrev = (thread); \
        (thread)->link.mPrev = prev; \
        if (prev == nullptr) (queue)->mFirst = (thread); \
        else prev->link.mNext = (thread); \
    } }

#define REMOVE(queue, thread, link) { \
    OSThread* next = (thread)->link.mNext; \
    OSThread* prev = (thread)->link.mPrev; \
    if (next == nullptr) (queue)->mLast = prev; \
    else next->link.mPrev = prev; \
    if (prev == nullptr) (queue)->mFirst = next; \
    else prev->link.mNext = next; }

#define TAKE_FIRST(queue, thread, link) { \
    OSThread* next = (thread)->link.mNext; \
    if (next == nullptr) (queue)->mLast = nullptr; \
    else next->link.mPrev = nullptr; \
    (queue)->mFirst = next; }

void OSInitThreads() {
    OSThread* thread = &gFirstThread;
    thread->mState = OSThread::kRunning;
    thread->mAttributes = OSThread::kDetached;
    thread->mPriority = thread->mOwnPriority = 16;
    thread->mSuspended = 0;
    thread->mResult = reinterpret_cast<void*>(-1);
    thread->mWanted = nullptr;
    OSInitThreadQueue(&thread->mJoining);
    thread->mHeld.mFirst = thread->mHeld.mLast = nullptr;
    gCurrentContext = &thread->mContext;
    OSClearContext(&thread->mContext);
    OSSetCurrentContext(&thread->mContext);
    thread->mStackTop = lbl_800AC1D8;
    thread->mStackEnd = reinterpret_cast<u32*>(lbl_8009C1D4);
    *thread->mStackEnd = kStackMark;

    gCurrentThread = thread;
    gRunBits = 0;
    gRunHint = false;
    for (s32 i = 0; i <= OSThread::kPriorities - 1; i++) OSInitThreadQueue(&gRunQueues[i]);

    OSInitThreadQueue(&gAllThreads);
    ADD_LAST(&gAllThreads, thread, mInAll)
    OSClearContext(&gIdleContext);
    gSchedulerOff = 0;
}

void OSInitThreadQueue(OSThreadQueue* queue) { queue->mFirst = queue->mLast = nullptr; }

OSThread* OSGetCurrentThread() { return gCurrentThread; }

s32 OSDisableScheduler() {
    const BOOL enabled = OSDisableInterrupts();
    const s32 count = gSchedulerOff++;
    OSRestoreInterrupts(enabled);
    return count;
}

s32 OSEnableScheduler() {
    const BOOL enabled = OSDisableInterrupts();
    const s32 count = gSchedulerOff--;
    OSRestoreInterrupts(enabled);
    return count;
}

static void SetRun(OSThread* thread) {
    thread->mQueue = &gRunQueues[thread->mPriority];
    ADD_LAST(thread->mQueue, thread, mInQueue)
    gRunBits |= 1 << (31 - thread->mPriority);
    gRunHint = true;
}

#ifdef __MWERKS__
#pragma auto_inline off
#endif
void UnsetRun(OSThread* thread) {
    OSThreadQueue* queue = thread->mQueue;
    REMOVE(queue, thread, mInQueue)
    if (queue->mFirst == nullptr) gRunBits &= ~(1 << (31 - thread->mPriority));
    thread->mQueue = nullptr;
}

#ifdef __MWERKS__
#pragma auto_inline on
#endif

s32 OSGetEffectivePriority(OSThread* thread) {
    s32 priority = thread->mOwnPriority;
    for (OSMutex* mutex = thread->mHeld.mFirst; mutex != nullptr; mutex = mutex->mNext) {
        OSThread* waiting = mutex->mWaiting.mFirst;
        if (waiting != nullptr && waiting->mPriority < priority) priority = waiting->mPriority;
    }
    return priority;
}

// The thread whose priority may have to change now too: the owner of the lock this one waits for
OSThread* SetEffectivePriority(OSThread* thread, s32 priority) {
    switch (thread->mState) {
    case OSThread::kReady:
        UnsetRun(thread);
        thread->mPriority = priority;
        SetRun(thread);
        break;
    case OSThread::kWaiting:
        REMOVE(thread->mQueue, thread, mInQueue)
        thread->mPriority = priority;
        ADD_BY_PRIORITY(thread->mQueue, thread, mInQueue)
        if (thread->mWanted != nullptr) return thread->mWanted->mOwner;
        break;
    case OSThread::kRunning:
        gRunHint = true;
        thread->mPriority = priority;
        break;
    }
    return nullptr;
}

static void UpdatePriority(OSThread* thread) {
    do {
        if (thread->mSuspended > 0) break;
        const s32 priority = OSGetEffectivePriority(thread);
        if (thread->mPriority == priority) break;
        thread = SetEffectivePriority(thread, priority);
    } while (thread != nullptr);
}

// Leaves the running thread for the most urgent one. It comes back here only when nothing changes.
OSThread* SelectThread(BOOL yield) {
    if (gSchedulerOff > 0) return nullptr;

    OSContext* context = OSGetCurrentContext();
    OSThread* thread = OSGetCurrentThread();
    if (context != &thread->mContext) return nullptr;      // an interrupt's handler runs

    if (thread != nullptr) {
        if (thread->mState == OSThread::kRunning) {
            if (!yield) {
                const s32 priority = __cntlzw(gRunBits);
                if (thread->mPriority <= priority) return nullptr;
            }
            thread->mState = OSThread::kReady;
            SetRun(thread);
        }
        if (!(thread->mContext.mState & OSContext::kException) && OSSaveContext(&thread->mContext)) return nullptr;
    }

    gCurrentThread = nullptr;
    if (gRunBits == 0) {
        OSSetCurrentContext(&gIdleContext);
        do {
            OSEnableInterrupts();
            while (gRunBits == 0) {}
            OSDisableInterrupts();
        } while (gRunBits == 0);
        OSClearContext(&gIdleContext);
    }

    gRunHint = false;
    const s32 priority = __cntlzw(gRunBits);
    OSThreadQueue* queue = &gRunQueues[priority];
    OSThread* chosen = queue->mFirst;
    TAKE_FIRST(queue, chosen, mInQueue)
    if (queue->mFirst == nullptr) gRunBits &= ~(1 << (31 - priority));
    chosen->mQueue = nullptr;
    chosen->mState = OSThread::kRunning;
    gCurrentThread = chosen;
    OSSetCurrentContext(&chosen->mContext);
    OSLoadContext(&chosen->mContext);
    return chosen;
}

void OSReschedule() {
    if (gRunHint) SelectThread(false);
}

void OSYieldThread() {
    const BOOL enabled = OSDisableInterrupts();
    SelectThread(true);
    OSRestoreInterrupts(enabled);
}

BOOL OSCreateThread(OSThread* thread, OSThreadEntry entry, void* argument, void* stackTop, u32 stackSize, s32 priority,
                    u16 attributes) {
    if (priority < 0 || priority > OSThread::kPriorities - 1) return false;

    thread->mState = OSThread::kReady;
    thread->mAttributes = u16(attributes & OSThread::kDetached);
    thread->mOwnPriority = priority;
    thread->mPriority = priority;
    thread->mSuspended = 1;
    thread->mResult = reinterpret_cast<void*>(-1);
    thread->mWanted = nullptr;
    OSInitThreadQueue(&thread->mJoining);
    thread->mHeld.mFirst = thread->mHeld.mLast = nullptr;

    OSContext* const context = &thread->mContext;
    const u32 stack = reinterpret_cast<u32>(stackTop) & ~7;
    *reinterpret_cast<u32*>(stack - 8) = 0;
    *reinterpret_cast<u32*>(stack - 4) = 0;
    OSInitContext(context, reinterpret_cast<u32>(entry), stack - 8);
    context->mLr = reinterpret_cast<u32>(OSExitThread);
    context->mGpr[3] = reinterpret_cast<u32>(argument);
    thread->mStackTop = static_cast<u8*>(stackTop);
    thread->mStackEnd = reinterpret_cast<u32*>(reinterpret_cast<u32>(stackTop) - stackSize);
    *thread->mStackEnd = kStackMark;

    const BOOL enabled = OSDisableInterrupts();
    ADD_LAST(&gAllThreads, thread, mInAll)
    OSRestoreInterrupts(enabled);
    return true;
}

void OSExitThread(void* result) {
    const BOOL enabled = OSDisableInterrupts();
    OSThread* thread = OSGetCurrentThread();
    OSClearContext(&thread->mContext);
    if (thread->mAttributes & OSThread::kDetached) {
        REMOVE(&gAllThreads, thread, mInAll)
        thread->mState = OSThread::kFree;
    } else {
        thread->mState = OSThread::kFinished;
        thread->mResult = result;
    }
    OSUnlockAllMutex(thread);
    OSWakeupThread(&thread->mJoining);
    gRunHint = true;
    OSReschedule();
    OSRestoreInterrupts(enabled);
}

void OSCancelThread(OSThread* thread) {
    const BOOL enabled = OSDisableInterrupts();
    switch (thread->mState) {
    case OSThread::kReady:
        if (thread->mSuspended <= 0) UnsetRun(thread);
        break;
    case OSThread::kRunning:
        gRunHint = true;
        break;
    case OSThread::kWaiting:
        REMOVE(thread->mQueue, thread, mInQueue)
        thread->mQueue = nullptr;
        if (thread->mSuspended <= 0 && thread->mWanted != nullptr) UpdatePriority(thread->mWanted->mOwner);
        break;
    default:
        OSRestoreInterrupts(enabled);
        return;
    }

    OSClearContext(&thread->mContext);
    if (thread->mAttributes & OSThread::kDetached) {
        REMOVE(&gAllThreads, thread, mInAll)
        thread->mState = OSThread::kFree;
    } else {
        thread->mState = OSThread::kFinished;
    }
    OSUnlockAllMutex(thread);
    OSWakeupThread(&thread->mJoining);
    OSReschedule();
    OSRestoreInterrupts(enabled);
}

s32 OSResumeThread(OSThread* thread) {
    const BOOL enabled = OSDisableInterrupts();
    const s32 before = thread->mSuspended--;
    if (thread->mSuspended < 0) {
        thread->mSuspended = 0;
    } else if (thread->mSuspended == 0) {
        switch (thread->mState) {
        case OSThread::kReady:
            thread->mPriority = OSGetEffectivePriority(thread);
            SetRun(thread);
            break;
        case OSThread::kWaiting:
            REMOVE(thread->mQueue, thread, mInQueue)
            thread->mPriority = OSGetEffectivePriority(thread);
            ADD_BY_PRIORITY(thread->mQueue, thread, mInQueue)
            if (thread->mWanted != nullptr) UpdatePriority(thread->mWanted->mOwner);
            break;
        }
        OSReschedule();
    }
    OSRestoreInterrupts(enabled);
    return before;
}

s32 OSSuspendThread(OSThread* thread) {
    const BOOL enabled = OSDisableInterrupts();
    const s32 before = thread->mSuspended++;
    if (before == 0) {
        switch (thread->mState) {
        case OSThread::kRunning:
            gRunHint = true;
            thread->mState = OSThread::kReady;
            break;
        case OSThread::kReady:
            UnsetRun(thread);
            break;
        case OSThread::kWaiting:
            REMOVE(thread->mQueue, thread, mInQueue)
            thread->mPriority = OSThread::kSuspendedPriority;
            ADD_LAST(thread->mQueue, thread, mInQueue)
            if (thread->mWanted != nullptr) UpdatePriority(thread->mWanted->mOwner);
            break;
        }
        OSReschedule();
    }
    OSRestoreInterrupts(enabled);
    return before;
}

void OSSleepThread(OSThreadQueue* queue) {
    const BOOL enabled = OSDisableInterrupts();
    OSThread* thread = OSGetCurrentThread();
    thread->mState = OSThread::kWaiting;
    thread->mQueue = queue;
    ADD_BY_PRIORITY(queue, thread, mInQueue)
    gRunHint = true;
    OSReschedule();
    OSRestoreInterrupts(enabled);
}

void OSWakeupThread(OSThreadQueue* queue) {
    const BOOL enabled = OSDisableInterrupts();
    while (queue->mFirst != nullptr) {
        OSThread* thread = queue->mFirst;
        TAKE_FIRST(queue, thread, mInQueue)
        thread->mState = OSThread::kReady;
        if (thread->mSuspended <= 0) SetRun(thread);
    }
    OSReschedule();
    OSRestoreInterrupts(enabled);
}
