#include "Sdk/Audio.hpp"

#include "Sdk/Hardware.hpp"

enum { kControl = 5 };              // gDspRegs
enum { kDspInterrupt = 0x80, kOtherInterrupts = 0x28 };

// What the sound processor says
enum {
    kSaysStarted = 0xDCD10000,
    kSaysResumed,
    kSaysYields,
    kSaysDone,
    kSaysRequest
};

// What it is told
enum {
    kSwitchTask = 0xCDD10001,
    kStop,                          // back to its own program
    kGoOn
};
enum {
    kBootCodeAddress = 0x80F3A001,
    kBootCodeLength,
    kBootDataLength = 0x80F3B002,
    kBootDspAddress = 0x80F3C002,
    kBootStart = 0x80F3D001
};

BOOL gDspSwitchPending;
DSPTask* gDspSwitchTo;
DSPTask* gDspTemporaryTask;
DSPTask* gDspLastTask;
DSPTask* gDspFirstTask;
DSPTask* gDspTask;

#define SEND(mail)              \
    DSPSendMailToDSP(mail);     \
    while (DSPCheckMailToDSP()) {}

void DSPInterrupt(s16 interrupt, OSContext* context) {
    u32 mail;
    u16 answer;
    OSContext own;
    const u16 control = gDspRegs[kControl];
    answer = (control & ~kOtherInterrupts) | kDspInterrupt;
    gDspRegs[kControl] = answer;
    OSClearContext(&own);
    OSSetCurrentContext(&own);

    while (!DSPCheckMailFromDSP()) {}
    mail = DSPReadMailFromDSP();
    if ((gDspTask->mFlags & DSPTask::kCanceled) && mail == kSaysYields) mail = kSaysDone;

    switch (mail) {
    case kSaysStarted:
        gDspTask->mState = DSPTask::kRuns;
        if (gDspTask->mOnInit != nullptr) gDspTask->mOnInit(gDspTask);
        break;
    case kSaysResumed:
        gDspTask->mState = DSPTask::kRuns;
        if (gDspTask->mOnResume != nullptr) gDspTask->mOnResume(gDspTask);
        break;
    case kSaysYields:
        if (gDspSwitchPending) {
            if (gDspTask == gDspSwitchTo) {
                SEND(kGoOn);
                gDspSwitchTo = nullptr;
                gDspSwitchPending = false;
                if (gDspTask->mOnResume != nullptr) gDspTask->mOnResume(gDspTask);
            } else {
                SEND(kSwitchTask);
                DSPSwitchTask(gDspTask, gDspSwitchTo);
                gDspTask->mState = DSPTask::kWaits;
                gDspTask = gDspSwitchTo;
                gDspSwitchPending = false;
                gDspSwitchTo = nullptr;
            }
        } else if (gDspTask->mNext == nullptr) {
            if (gDspTask == gDspFirstTask) {
                SEND(kGoOn);
                if (gDspTask->mOnResume != nullptr) gDspTask->mOnResume(gDspTask);
            } else {
                SEND(kSwitchTask);
                DSPSwitchTask(gDspTask, gDspFirstTask);
                gDspTask->mState = DSPTask::kWaits;
                gDspTask = gDspFirstTask;
            }
        } else {
            SEND(kSwitchTask);
            DSPSwitchTask(gDspTask, gDspTask->mNext);
            gDspTask->mState = DSPTask::kWaits;
            gDspTask = gDspTask->mNext;
        }
        break;
    case kSaysDone:
        if (gDspSwitchPending) {
            if (gDspTask->mOnDone != nullptr) gDspTask->mOnDone(gDspTask);
            SEND(kSwitchTask);
            DSPSwitchTask(nullptr, gDspSwitchTo);
            DSPRemoveTask(gDspTask);
            gDspTask = gDspSwitchTo;
            gDspSwitchPending = false;
            gDspSwitchTo = nullptr;
        } else if (gDspTask->mNext == nullptr) {
            if (gDspTask == gDspFirstTask) {
                if (gDspTask->mOnDone != nullptr) gDspTask->mOnDone(gDspTask);
                SEND(kStop);
                gDspTask->mState = DSPTask::kDone;
                DSPRemoveTask(gDspTask);
            } else {
                if (gDspTask->mOnDone != nullptr) gDspTask->mOnDone(gDspTask);
                SEND(kSwitchTask);
                gDspTask->mState = DSPTask::kDone;
                DSPSwitchTask(nullptr, gDspFirstTask);
                gDspTask = gDspFirstTask;
                DSPRemoveTask(gDspLastTask);
            }
        } else {
            if (gDspTask->mOnDone != nullptr) gDspTask->mOnDone(gDspTask);
            SEND(kSwitchTask);
            gDspTask->mState = DSPTask::kDone;
            DSPSwitchTask(nullptr, gDspTask->mNext);
            gDspTask = gDspTask->mNext;
            DSPRemoveTask(gDspTask->mPrev);
        }
        break;
    case kSaysRequest:
        if (gDspTask->mOnRequest != nullptr) gDspTask->mOnRequest(gDspTask);
        break;
    }

    OSClearContext(&own);
    OSSetCurrentContext(context);
}

void DSPSwitchTask(DSPTask* from, DSPTask* to) {
    if (from != nullptr) {
        SEND(from->mData);
        SEND(from->mDataLength);
        SEND(from->mDataAddress);
    } else {
        SEND(0);
        SEND(0);
        SEND(0);
    }

    SEND(to->mCode);
    SEND(to->mCodeLength);
    SEND(to->mCodeAddress);
    if (to->mState == DSPTask::kStart) {
        SEND(to->mInitVector);
        SEND(0);
        SEND(0);
        SEND(0);
    } else {
        SEND(to->mResumeVector);
        SEND(to->mData);
        SEND(to->mDataLength);
        SEND(to->mDataAddress);
    }
}

void DSPBootTask(DSPTask* task) {
    while (!DSPCheckMailFromDSP()) {}
    volatile u32 mail = DSPReadMailFromDSP();       // nobody asks what it says

    SEND(kBootCodeAddress);
    SEND(task->mCode);
    SEND(kBootDspAddress);
    SEND(task->mCodeAddress & 0xFFFF);
    SEND(kBootCodeLength);
    SEND(task->mCodeLength);
    SEND(kBootDataLength);
    SEND(0);
    SEND(kBootStart);
    SEND(task->mInitVector);

    DSPDebugPrintf("DSP is booting task: 0x%08X\n", task);
    DSPDebugPrintf("__DSP_boot_task()  : IRAM MMEM ADDR: 0x%08X\n", task->mCode);
    DSPDebugPrintf("__DSP_boot_task()  : IRAM DSP ADDR : 0x%08X\n", task->mCodeAddress);
    DSPDebugPrintf("__DSP_boot_task()  : IRAM LENGTH   : 0x%08X\n", task->mCodeLength);
    DSPDebugPrintf("__DSP_boot_task()  : DRAM MMEM ADDR: 0x%08X\n", task->mDataLength);
    DSPDebugPrintf("__DSP_boot_task()  : Start Vector  : 0x%08X\n", task->mInitVector);
}

void DSPInsertTask(DSPTask* task) {
    DSPTask* other;
    if (gDspFirstTask == nullptr) {
        gDspFirstTask = gDspLastTask = gDspTask = task;
        task->mNext = task->mPrev = nullptr;
        return;
    }
    for (other = gDspFirstTask; other != nullptr; other = other->mNext) {
        if (task->mPriority < other->mPriority) {
            task->mPrev = other->mPrev;
            other->mPrev = task;
            task->mNext = other;
            if (task->mPrev == nullptr) {
                gDspFirstTask = task;
            } else {
                task->mPrev->mNext = task;
            }
            break;
        }
    }
    if (other == nullptr) {
        gDspLastTask->mNext = task;
        task->mNext = nullptr;
        task->mPrev = gDspLastTask;
        gDspLastTask = task;
    }
}

void DSPRemoveTask(DSPTask* task) {
    task->mFlags = 0;
    task->mState = DSPTask::kDone;
    if (gDspFirstTask == task) {
        if (task->mNext != nullptr) {
            gDspFirstTask = task->mNext;
            task->mNext->mPrev = nullptr;
            return;
        }
        gDspFirstTask = gDspLastTask = gDspTask = nullptr;
    } else if (gDspLastTask == task) {
        gDspLastTask = task->mPrev;
        task->mPrev->mNext = nullptr;
        gDspTask = gDspFirstTask;
    } else {
        gDspTask = task->mNext;
        task->mPrev->mNext = task->mNext;
        task->mNext->mPrev = task->mPrev;
    }
}
