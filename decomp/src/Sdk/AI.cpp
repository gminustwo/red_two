#include "Sdk/Audio.hpp"

#include "Sdk/Hardware.hpp"
#include "Sdk/OSTime.hpp"

enum { kDspControl = 5, kDmaAddressHigh = 24, kDmaAddressLow, kDmaBlocks = 27 };       // gDspRegs
enum { kStreamInterrupt = 0x8, kOtherInterrupts = 0xA0 };       // gDspRegs[kDspControl]
enum { kDmaRuns = 0x8000 };                                     // gDspRegs[kDmaBlocks]

enum { kControl, kVolume, kSamples, kTrigger };                 // gAiRegs
enum {                                                          // gAiRegs[kControl]
    kPlay = 0x1,
    kStream48 = 0x2,
    kTriggered = 0x8,
    kClearSamples = 0x20,
    kDsp32 = 0x40
};

typedef void (*AISCallback)(u32 samples);

AISCallback gAiStreamCallback;
AIDCallback gAiDmaCallback;
u8* gAiCallbackStack;
u8* gAiOldStack;
BOOL gAiInitialized;
s64 gAiTicks32;                     // from one sample to the other's when the rate changes, one way
s64 gAiTicks48;                     // and the other
s64 gAiShortWait;
s64 gAiLongWait;
s64 gAiTolerance;

void AISrcInit();
void AICallOnStack(AIDCallback callback);

AIDCallback AIRegisterDMACallback(AIDCallback callback) {
    const AIDCallback old = gAiDmaCallback;
    const BOOL enabled = OSDisableInterrupts();
    gAiDmaCallback = callback;
    OSRestoreInterrupts(enabled);
    return old;
}

void AIInitDMA(u32 address, u32 bytes) {
    const BOOL enabled = OSDisableInterrupts();
    gDspRegs[kDmaAddressHigh] = (gDspRegs[kDmaAddressHigh] & ~0x3FF) | address >> 16;
    gDspRegs[kDmaAddressLow] = (gDspRegs[kDmaAddressLow] & ~0xFFE0) | (address & 0xFFFF);
    gDspRegs[kDmaBlocks] = (gDspRegs[kDmaBlocks] & ~0x7FFF) | u16(bytes >> 5);
    OSRestoreInterrupts(enabled);
}

void AIStartDMA() { gDspRegs[kDmaBlocks] = gDspRegs[kDmaBlocks] | kDmaRuns; }

void AIStopDMA() { gDspRegs[kDmaBlocks] = gDspRegs[kDmaBlocks] & ~kDmaRuns; }

void AISetStreamPlayState(u32 state) {
    if (state == AIGetStreamPlayState()) return;
    if (AIGetStreamSampleRate() == 0 && state == 1) {
        BOOL enabled;
        const u8 right = AIGetStreamVolRight();
        const u8 left = AIGetStreamVolLeft();
        AISetStreamVolRight(0);
        AISetStreamVolLeft(0);
        enabled = OSDisableInterrupts();
        AISrcInit();
        gAiRegs[kControl] = (gAiRegs[kControl] & ~kClearSamples) | kClearSamples;
        gAiRegs[kControl] = (gAiRegs[kControl] & ~kPlay) | kPlay;
        OSRestoreInterrupts(enabled);
        AISetStreamVolLeft(right);
        AISetStreamVolRight(left);
    } else {
        gAiRegs[kControl] = (gAiRegs[kControl] & ~kPlay) | state;
    }
}

u32 AIGetStreamPlayState() { return gAiRegs[kControl] & kPlay; }

void AISetDSPSampleRate(u32 rate) {
    if (rate == AIGetDSPSampleRate()) return;
    gAiRegs[kControl] = gAiRegs[kControl] & ~kDsp32;
    if (rate == 0) {
        const u8 left = AIGetStreamVolLeft();
        const u8 right = AIGetStreamVolRight();
        u32 streamRate;
        const u32 state = AIGetStreamPlayState();
        streamRate = AIGetStreamSampleRate();
        AISetStreamVolLeft(0);
        AISetStreamVolRight(0);
        const BOOL enabled = OSDisableInterrupts();
        AISrcInit();
        gAiRegs[kControl] = (gAiRegs[kControl] & ~kClearSamples) | kClearSamples;
        gAiRegs[kControl] = (gAiRegs[kControl] & ~kStream48) | streamRate << 1;
        gAiRegs[kControl] = (gAiRegs[kControl] & ~kPlay) | state;
        gAiRegs[kControl] = gAiRegs[kControl] | kDsp32;
        OSRestoreInterrupts(enabled);
        AISetStreamVolLeft(left);
        AISetStreamVolRight(right);
    }
}

u32 AIGetDSPSampleRate() { return (gAiRegs[kControl] >> 6 & 1) ^ 1; }

void AISetStreamSampleRate(u32 rate) {
    if (rate == AIGetStreamSampleRate()) return;
    BOOL enabled;
    const u32 state = AIGetStreamPlayState();
    const u8 left = AIGetStreamVolLeft();
    const u8 right = AIGetStreamVolRight();
    AISetStreamVolRight(0);
    AISetStreamVolLeft(0);
    const u32 dspRate = gAiRegs[kControl] & kDsp32;
    gAiRegs[kControl] = gAiRegs[kControl] & ~kDsp32;
    enabled = OSDisableInterrupts();
    AISrcInit();
    gAiRegs[kControl] = gAiRegs[kControl] | dspRate;
    gAiRegs[kControl] = (gAiRegs[kControl] & ~kClearSamples) | kClearSamples;
    gAiRegs[kControl] = (gAiRegs[kControl] & ~kStream48) | rate << 1;
    OSRestoreInterrupts(enabled);
    AISetStreamPlayState(state);
    AISetStreamVolLeft(left);
    AISetStreamVolRight(right);
}

u32 AIGetStreamSampleRate() { return gAiRegs[kControl] >> 1 & 1; }

void AISetStreamVolLeft(u8 volume) { gAiRegs[kVolume] = (gAiRegs[kVolume] & ~0xFF) | (volume & 0xFF); }

u8 AIGetStreamVolLeft() { return gAiRegs[kVolume]; }

void AISetStreamVolRight(u8 volume) { gAiRegs[kVolume] = (gAiRegs[kVolume] & ~0xFF00) | (volume & 0xFF) << 8; }

u8 AIGetStreamVolRight() { return gAiRegs[kVolume] >> 8; }

void AIStreamInterrupt(s16 interrupt, OSContext* context);
void AIDmaInterrupt(s16 interrupt, OSContext* context);

#define TICKS_OF_NS(ns) (((ns) * (TICKS_PER_SECOND / 125000)) / 8000)

void AIInit(u8* stack) {
    if (gAiInitialized == true) return;
    gAiTicks32 = TICKS_OF_NS(31524);
    gAiTicks48 = TICKS_OF_NS(42024);
    gAiShortWait = TICKS_OF_NS(42000);
    gAiLongWait = TICKS_OF_NS(63000);
    gAiTolerance = TICKS_OF_NS(3000);
    AISetStreamVolRight(0);
    AISetStreamVolLeft(0);
    gAiRegs[kTrigger] = 0;
    gAiRegs[kControl] = (gAiRegs[kControl] & ~kClearSamples) | kClearSamples;
    AISetStreamSampleRate(1);
    AISetDSPSampleRate(0);
    gAiStreamCallback = nullptr;
    gAiDmaCallback = nullptr;
    gAiCallbackStack = stack;
    OSSetInterruptHandler(5, AIDmaInterrupt);
    OSUnmaskInterrupts(0x4000000);
    OSSetInterruptHandler(8, AIStreamInterrupt);
    OSUnmaskInterrupts(0x800000);
    gAiInitialized = true;
}

void AIStreamInterrupt(s16 interrupt, OSContext* context) {
    OSContext own;
    gAiRegs[kControl] = gAiRegs[kControl] | kTriggered;
    OSClearContext(&own);
    OSSetCurrentContext(&own);
    if (gAiStreamCallback != nullptr) gAiStreamCallback(gAiRegs[kSamples]);
    OSClearContext(&own);
    OSSetCurrentContext(context);
}

void AIDmaInterrupt(s16 interrupt, OSContext* context) {
    OSContext own;
    const u16 control = gDspRegs[kDspControl];
    gDspRegs[kDspControl] = (control & ~kOtherInterrupts) | kStreamInterrupt;
    OSClearContext(&own);
    OSSetCurrentContext(&own);
    if (gAiDmaCallback != nullptr) {
        if (gAiCallbackStack != nullptr) {
            AICallOnStack(gAiDmaCallback);
        } else {
            gAiDmaCallback();
        }
    }
    OSClearContext(&own);
    OSSetCurrentContext(context);
}

#ifdef __MWERKS__
asm void AICallOnStack(register AIDCallback callback) {
    fralloc
    lis r5, gAiOldStack@ha
    addi r5, r5, gAiOldStack@l
    stw r1, 0(r5)
    lis r5, gAiCallbackStack@ha
    addi r5, r5, gAiCallbackStack@l
    lwz r1, 0(r5)
    addi r1, r1, -8
    mtlr callback
    blrl
    lis r5, gAiOldStack@ha
    addi r5, r5, gAiOldStack@l
    lwz r1, 0(r5)
    frfree
    blr
}
#else
// C++ can't change the stack, so the test runs see only the call; that the stack is another one is compared by match.py alone.
void AICallOnStack(AIDCallback callback) { callback(); }
#endif

// The converter from 32 to 48 kHz starts in one of several states. This one switches the rate until the time between two
// samples shows a good one, then waits for the right moment to go on.
void AISrcInit() {
    u32 samples;
    s64 took;
    s64 start = 0;
    s64 end = 0;
    u32 done = 0;
    s64 wait = 0;
    while (!done) {
        gAiRegs[kControl] = (gAiRegs[kControl] & ~kClearSamples) | kClearSamples;
        gAiRegs[kControl] = gAiRegs[kControl] & ~kStream48;
        gAiRegs[kControl] = (gAiRegs[kControl] & ~kPlay) | kPlay;
        samples = gAiRegs[kSamples];
        while (samples == gAiRegs[kSamples]) {}
        start = OSGetTime();

        gAiRegs[kControl] = (gAiRegs[kControl] & ~kStream48) | kStream48;
        gAiRegs[kControl] = (gAiRegs[kControl] & ~kPlay) | kPlay;
        samples = gAiRegs[kSamples];
        while (samples == gAiRegs[kSamples]) {}
        end = OSGetTime();

        took = end - start;
        gAiRegs[kControl] = gAiRegs[kControl] & ~kStream48;
        gAiRegs[kControl] = gAiRegs[kControl] & ~kPlay;
        const s64 shorter = gAiTicks32;
        const s64 tolerance = gAiTolerance;
        if (took < shorter - tolerance) {
            wait = gAiShortWait;
            done = 1;
        } else if (took >= gAiTicks32 + gAiTolerance && took < gAiTicks48 - gAiTolerance) {
            wait = gAiLongWait;
            done = 1;
        } else {
            done = 0;
        }
    }
    while (end + wait > OSGetTime()) {}
}
