#include "Sdk/Hardware.hpp"
#include "Sdk/Mem.hpp"
#include "Sdk/OS.hpp"

enum {
    kReset = 1, kInterruptCpu = 2, kHalt = 4, kAramDone = 0x20, kDmaBusy = 0x200, kBooting = 0x400, kBootFromIpl = 0x800,
    kNoInterrupts = 0x8AC
};

#define DSP_CONTROL gDspRegs[5]
#define MAIL_FROM_DSP (gDspRegs[2] << 16 | gDspRegs[3])

// A program for the sound chip that says hello and stops.
extern u8 gDspHello[128];

static inline void WaitTicks(s32 ticks) {
    const u32 start = OSGetTick();
    while (s32(OSGetTick() - start) < ticks) {}
}

void OSInitAudioSystem() {
    fn_8000538C(reinterpret_cast<void*>(0x81000000), gDspHello, sizeof(gDspHello));
    DCFlushRange(reinterpret_cast<void*>(0x81000000), sizeof(gDspHello));

    gDspRegs[9] = 0x43;
    DSP_CONTROL = kNoInterrupts;
    DSP_CONTROL |= kReset;
    while (DSP_CONTROL & kReset) {}
    gDspRegs[0] = 0;
    while (MAIL_FROM_DSP & 0x80000000) {}

    // Twice, 32 bytes from there to the start of ARAM.
    *reinterpret_cast<volatile u32*>(&gDspRegs[16]) = 0x1000000;
    *reinterpret_cast<volatile u32*>(&gDspRegs[18]) = 0;
    *reinterpret_cast<volatile u32*>(&gDspRegs[20]) = 32;
    u16 control = DSP_CONTROL;
    while (!(control & kAramDone)) control = DSP_CONTROL;
    DSP_CONTROL = control;
    WaitTicks(0x892);
    *reinterpret_cast<volatile u32*>(&gDspRegs[16]) = 0x1000000;
    *reinterpret_cast<volatile u32*>(&gDspRegs[18]) = 0;
    *reinterpret_cast<volatile u32*>(&gDspRegs[20]) = 32;
    control = DSP_CONTROL;
    while (!(control & kAramDone)) control = DSP_CONTROL;
    DSP_CONTROL = control;

    DSP_CONTROL &= ~kBootFromIpl;
    while (DSP_CONTROL & kBooting) {}
    DSP_CONTROL &= ~kHalt;
    u16 high = gDspRegs[2];
    while (!(high & 0x8000)) high = gDspRegs[2];
    const u32 mail = high << 16 | gDspRegs[3];         // read, but not looked at
    DSP_CONTROL |= kHalt;
    DSP_CONTROL = kNoInterrupts;
    DSP_CONTROL |= kReset;
    while (DSP_CONTROL & kReset) {}
}

void OSStopAudioSystem() {
    DSP_CONTROL = kBootFromIpl | kHalt;
    u16 control = gDspRegs[27];
    gDspRegs[27] = control & ~0x8000;
    control = DSP_CONTROL;
    while (control & kBooting) control = DSP_CONTROL;
    control = DSP_CONTROL;
    while (control & kDmaBusy) control = DSP_CONTROL;
    DSP_CONTROL = kNoInterrupts;
    gDspRegs[0] = 0;
    while (MAIL_FROM_DSP & 0x80000000) {}
    WaitTicks(0x2C);
    DSP_CONTROL |= kReset;
    control = DSP_CONTROL;
    while (control & kReset) control = DSP_CONTROL;
}
