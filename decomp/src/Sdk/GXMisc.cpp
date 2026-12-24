#include "Sdk/GXCommand.hpp"
#include "Sdk/GXFifo.hpp"
#include "Sdk/OS.hpp"
#include "Sdk/OSThread.hpp"
#include "Sdk/OSTime.hpp"
#include "Sdk/PPCArch.hpp"

#ifdef __MWERKS__
#pragma bool off                         // it was C
#endif

// Waiting for the chip and starting it over, and what the processor may set in the last stage directly.

// gGxPi
enum { kReset = 6 };
// gGxPe
enum { kDepth = 0, kColor = 1, kConstantAlpha = 2, kAlphaMode = 3, kAlphaRead = 4, kInterrupts = 5, kToken = 7 };

void (*gGxTokenCallback)(u16 token);
GXDrawDoneCallback gGxDrawDoneCallback;
u8 gGxDrawDone;
OSThreadQueue gGxDrawDoneQueue;

void fn_80032AEC(s32 what, u32 value) {
    switch (what) {
    case 1:
        gGx->mFlushVertices = value;
        if (gGx->mFlushVertices != 0) gGx->mDirty |= 8;
        break;
    case 0:
        break;
    case 2:
        gGx->mSaveDisplayList = value != 0;
        break;
    }
}

void fn_80032B44() {
    if (gGx->mDirty != 0) fn_800330A4();
    for (int i = 32; i > 0; i--) gGxFifo.mU8 = 0;
    PPCSync();
}

void fn_80032BAC() {
    while (PPCMfwpar() & 1) {}
    PPCMtwpar(0x0C008000);
}

static inline void WaitTicks(s64 ticks) {
    const s64 start = OSGetTime();
    while (OSGetTime() - start <= ticks) {}
}

void fn_80032BE0() {
    gGxPi[kReset] = 1;
    WaitTicks(50);
    gGxPi[kReset] = 0;
    WaitTicks(5);
    GXCleanGPFifo();
}

void fn_80032CAC() {
    const BOOL enabled = OSDisableInterrupts();
    SendNewBp(0x45000002);
    fn_80032B44();
    gGxDrawDone = 0;
    OSRestoreInterrupts(enabled);
}

void fn_80032D4C() {
    SendBp(gGx->mPixel);
    gGx->mNoFlush = 1;
}

void fn_80032D70() {
    SendBp(0x63000000);
    gGx->mNoFlush = 1;
}

void fn_80032D94(s32 function, u8 threshold) {
    gGxPe[kAlphaMode] = function << 8 | threshold;
}

void fn_80032DA8(s32 mode) {
    u32 read = mode;
    SetBits(read, 4, 4);
    gGxPe[kAlphaRead] = read;
}

void fn_80032DBC(u8 on) { SetBits(gGxPe[kColor], 0x10, on << 4); }

void fn_80032DD8(s32 type, s32 source, s32 destination, s32 op) {
    u32 mode = gGxPe[kColor];
    SetBits(mode, 1, type == 1 || type == 3);
    SetBits(mode, 0x800, (type == 3) << 11);
    SetBits(mode, 2, (type == 2) << 1);
    SetBits(mode, 0xF000, op << 12);
    SetBits(mode, 0x700, source << 8);
    SetBits(mode, 0xE0, destination << 5);
    SetNumber(mode, 0x41);
    gGxPe[kColor] = mode;
}

void fn_80032E60(u8 on) { SetBits(gGxPe[kColor], 8, on << 3); }

void fn_80032E7C(u8 on, u8 alpha) {
    u32 mode = 0;
    SetBits(mode, 0xFF, alpha);
    SetBits(mode, 0x100, on << 8);
    gGxPe[kConstantAlpha] = mode;
}

void fn_80032E90(u8 on) { SetBits(gGxPe[kColor], 4, on << 2); }

void fn_80032EAC(u8 test, s32 function, u8 write) {
    u32 mode = 0;
    SetBits(mode, 1, test);
    SetBits(mode, 0xE, function << 1);
    SetBits(mode, 0x10, write << 4);
    gGxPe[kDepth] = mode;
}

// The commands had a number for the program
void GXTokenInterrupt(s16 interrupt, OSContext* context) {
    const u16 token = gGxPe[kToken];
    if (gGxTokenCallback != nullptr) {
        OSContext own;
        OSClearContext(&own);
        OSSetCurrentContext(&own);
        gGxTokenCallback(token);
        OSClearContext(&own);
        OSSetCurrentContext(context);
    }
    SetBits(gGxPe[kInterrupts], 4, 4);
}

GXDrawDoneCallback fn_80032F5C(GXDrawDoneCallback function) {
    const GXDrawDoneCallback before = gGxDrawDoneCallback;
    const BOOL enabled = OSDisableInterrupts();
    gGxDrawDoneCallback = function;
    OSRestoreInterrupts(enabled);
    return before;
}

void GXDrawDoneInterrupt(s16 interrupt, OSContext* context) {
    SetBits(gGxPe[kInterrupts], 8, 8);
    gGxDrawDone = 1;
    if (gGxDrawDoneCallback != nullptr) {
        OSContext own;
        OSClearContext(&own);
        OSSetCurrentContext(&own);
        gGxDrawDoneCallback();
        OSClearContext(&own);
        OSSetCurrentContext(context);
    }
    OSWakeupThread(&gGxDrawDoneQueue);
}

void fn_80033024() {
    OSSetInterruptHandler(18, GXTokenInterrupt);
    OSSetInterruptHandler(19, GXDrawDoneInterrupt);
    OSInitThreadQueue(&gGxDrawDoneQueue);
    OSUnmaskInterrupts(0x2000);
    OSUnmaskInterrupts(0x1000);
    u32 interrupts = gGxPe[kInterrupts];
    SetBits(interrupts, 4, 4);          // the token's is dealt with
    SetBits(interrupts, 8, 8);
    SetBits(interrupts, 1, 1);          // and may come
    SetBits(interrupts, 2, 2);
    gGxPe[kInterrupts] = interrupts;
}
