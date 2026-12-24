#include "Sdk/Trk.hpp"

#include "Sdk/DebuggerPort.hpp"
#include "Sdk/OS.hpp"
#include "Sdk/OSThread.hpp"

extern s32 lbl_80092990;                        // what the debugger's start came to

u8 fn_8004D144() { return 0x54; }

s32 fn_8004D14C() {
    lbl_80092990 = TrkInit();
    if (lbl_80092990 == 0) {
        TrkGreet();
        TrkMainLoop();
    }
    return lbl_80092990 = TrkTerminate();
}

// Assembly in the game, and no C++ for it: the test runs know nothing of this one.
#ifdef __MWERKS__


asm void fn_8004D194(register void* context, register u32 exception) {
    nofralloc
    lwz r0, OSContext.mGpr[0](context)
    lwz r1, OSContext.mGpr[1](context)
    lwz r2, OSContext.mGpr[2](context)
    lhz r5, OSContext.mState(context)
    rlwinm. r6, r5, 0, 30, 30
    beq some
    rlwinm r5, r5, 0, 31, 29
    sth r5, OSContext.mState(context)
    lmw r5, OSContext.mGpr[5](context)
    b rest
some:
    lmw r13, OSContext.mGpr[13](context)
rest:
    mr r31, context
    mr r3, exception
    lwz r4, OSContext.mCr(r31)
    mtcrf 0xFF, r4
    lwz r4, OSContext.mLr(r31)
    mtlr r4
    lwz r4, OSContext.mCtr(r31)
    mtctr r4
    lwz r4, OSContext.mXer(r31)
    mtxer r4
    mfmsr r4
    rlwinm r4, r4, 0, 17, 15
    rlwinm r4, r4, 0, 31, 29
    mtmsr r4
    mtspr SPRG1, r2
    lwz r4, OSContext.mGpr[3](r31)
    mtspr SPRG2, r4
    lwz r4, OSContext.mGpr[4](r31)
    mtspr SPRG3, r4
    lwz r2, OSContext.mSrr0(r31)
    lwz r4, OSContext.mSrr1(r31)
    lwz r31, OSContext.mGpr[31](r31)
    b TrkInterrupt
}

#endif

void fn_8004D21C(s32, void* context) {
    OSEnableScheduler();
    fn_8004D194(context, 0x500);
}

s32 fn_8004D254(s32 hardware) {
    s32 result;
    if (hardware == 1) {
        result = DbgPortIsStub();
        lbl_80067498.mInit = DbgPortInit;
        lbl_80067498.mEnableInterrupts = DbgPortEnableInterrupts;
        lbl_80067498.mPoll = DbgPortPoll;
        lbl_80067498.mRead = DbgPortRead;
        lbl_80067498.mWrite = DbgPortWrite;
        lbl_80067498.mReserve = DbgPortReserve;
        lbl_80067498.mUnreserve = DbgPortUnreserve;
    } else {
        result = DbgStubIsStub();
        lbl_80067498.mInit = DbgStubInit;
        lbl_80067498.mEnableInterrupts = DbgStubEnableInterrupts;
        lbl_80067498.mPoll = DbgStubPoll;
        lbl_80067498.mRead = DbgStubRead;
        lbl_80067498.mWrite = DbgStubWrite;
        lbl_80067498.mReserve = DbgStubReserve;
        lbl_80067498.mUnreserve = DbgStubUnreserve;
    }
    return result;
}

void fn_8004D33C() {}

s32 fn_8004D340(u32, u32, u32, volatile u8** pending) {
    lbl_80067498.mInit(pending, fn_8004D21C);
    return 0;
}

void fn_8004D380() { lbl_80067498.mEnableInterrupts(); }

s32 fn_8004D3B0() { return lbl_80067498.mPoll(); }

s32 fn_8004D3E0(void* data, u32 size) { return lbl_80067498.mRead(data, size) == 0 ? 0 : -1; }

s32 fn_8004D424(const void* data, u32 size) { return lbl_80067498.mWrite(data, size) == 0 ? 0 : -1; }

void fn_8004D468() { lbl_80067498.mReserve(); }

void fn_8004D498() { lbl_80067498.mUnreserve(); }

void fn_8004D4C8(const char* text) { OSReport(text); }
