#include "Sdk/OSReset.hpp"

#include "Sdk/Hardware.hpp"
#include "Sdk/OSThread.hpp"

#ifdef __MWERKS__
OSThreadQueue gAllThreads : 0x800000DC;
#else
#define gAllThreads (*reinterpret_cast<OSThreadQueue*>(0x800000DC))
#endif

struct ResetFunctions {
    OSResetFunction* mFirst;
    OSResetFunction* mLast;
};
ResetFunctions gResetFunctions;

void OSRegisterResetFunction(OSResetFunction* function) {
    OSResetFunction* next;
    for (next = gResetFunctions.mFirst; next != nullptr && next->mPriority <= function->mPriority; next = next->mNext) {}
    if (next == nullptr) {
        OSResetFunction* prev = gResetFunctions.mLast;
        if (prev == nullptr) gResetFunctions.mFirst = function;
        else prev->mNext = function;
        function->mPrev = prev;
        function->mNext = nullptr;
        gResetFunctions.mLast = function;
    } else {
        function->mNext = next;
        OSResetFunction* prev = next->mPrev;
        next->mPrev = function;
        function->mPrev = prev;
        if (prev == nullptr) gResetFunctions.mFirst = function;
        else prev->mNext = function;
    }
}

// Assembly in the game: the memory stops working at the end, so all of it has to be in the instruction cache. The jumps go
// through the whole function once before the first real step. The body for clang is a stand-in without them.
#ifdef __MWERKS__
asm void ResetRun(register u32 code) {
    nofralloc
    b load1
start:
    mfspr r8, HID0
    ori r8, r8, 8
    mtspr HID0, r8
    isync
    sync
    nop
    b wait
load1:
    b load2
wait:
    mftb r5, 268
again:
    mftb r6, 268
    subf r7, r5, r6
    cmplwi r7, 0x1124
    blt again
    nop
    b press
load2:
    b load3
press:
    lis r8, 0xCC00
    ori r8, r8, 0x3000
    li r4, 3
    stw r4, 0x24(r8)
    stw code, 0x24(r8)
    nop
    b stop
load3:
    b load4
stop:
    nop
    b stop
load4:
    b start
}
#else
void ResetRun(u32 code) {
    __builtin_ppc_mtspr(1008, __builtin_ppc_mfspr(1008) | 8);
    __builtin_ppc_isync();
    __builtin_ppc_sync();
    const u32 start = OSGetTick();
    while (OSGetTick() - start < 0x1124) {}
    gPiRegs[9] = 3;
    gPiRegs[9] = code;
    for (;;) {}
}
#endif

void OSDoHotReset(u32 code) {
    OSDisableInterrupts();
    gViRegs[1] = 0;
    ICFlashInvalidate();
    ResetRun(code * 8);
}

static inline BOOL CallResetFunctions(BOOL last) {
    ResetFunctions* const list = &gResetFunctions;
    OSResetFunction* function;
    BOOL busy = false;
    for (function = list->mFirst; function != nullptr;) {
        busy |= !function->mFunction(last);
        function = function->mNext;
    }
    busy |= !OSSyncSram();
    if (busy) return false;
    return true;
}

static inline void CancelThreads() {
    for (OSThread* thread = gAllThreads.mFirst; thread != nullptr;) {
        OSThread* next = thread->mInAll.mNext;
        switch (thread->mState) {
        case OSThread::kReady:
        case OSThread::kWaiting:
            OSCancelThread(thread);
            break;
        }
        thread = next;
    }
}

void OSResetSystem(s32 how, u32 code, BOOL menu) {
    OSDisableScheduler();
    OSStopAudioSystem();
    while (!CallResetFunctions(false)) {}
    if (how != kResetRestart && menu) {
        OSSram* const sram = OSLockSram();
        sram->mFlags |= OSSram::kMenuNext;
        OSUnlockSram(true);
        while (!OSSyncSram()) {}
    }

    const BOOL enabled = OSDisableInterrupts();
    CallResetFunctions(true);
    if (how == kResetHot) {
        OSDoHotReset(code);
    } else {
        CancelThreads();
        OSEnableScheduler();
        OSReboot(code, menu);
    }
    OSRestoreInterrupts(enabled);
    OSEnableScheduler();
}
