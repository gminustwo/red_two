#include "Sdk/Hardware.hpp"
#include "Sdk/Mem.hpp"
#include "Sdk/OSThread.hpp"
#include "Sdk/SaveRegisters.hpp"

// The interrupts, in groups that share a mask register. Bit 31 - n of a mask stands for interrupt n.
enum {
    kMem0, kMem1, kMem2, kMem3, kMemAddress,
    kDspStream, kDspAram, kDspSelf,
    kAudio,
    kExi0Device, kExi0Transfer, kExi0Card,
    kExi1Device, kExi1Transfer, kExi1Card,
    kExi2Device, kExi2Transfer,
    kCommands, kPixelToken, kPixelFinish, kSerial, kDisc, kReset, kError, kVideo, kDebug, kPort,
    kNumInterrupts = 32
};

#define BIT(interrupt) (0x80000000u >> (interrupt))

#define MASK_MEM 0xF8000000u
#define MASK_DSP 0x07000000u
#define MASK_AUDIO 0x00800000u
#define MASK_EXI0 0x00700000u
#define MASK_EXI1 0x000E0000u
#define MASK_EXI2 0x00018000u
#define MASK_PI 0x00007FE0u

// In low memory: the interrupts that are off, by the system's will and by the running thread's.
#ifdef __MWERKS__
volatile u32 gInterruptMask : 0x800000C4;
volatile u32 gThreadInterruptMask : 0x800000C8;
#define LEADING_ZEROS(x) __cntlzw(x)
#else
#define gInterruptMask (*reinterpret_cast<volatile u32*>(0x800000C4))
#define gThreadInterruptMask (*reinterpret_cast<volatile u32*>(0x800000C8))
#define LEADING_ZEROS(x) ((x) ? __builtin_clz(x) : 32)
#endif

extern OSInterruptHandler* gInterruptHandlers;

void InterruptException(u8 exception, OSContext* context);

#ifdef __MWERKS__

asm BOOL OSDisableInterrupts() {
    nofralloc
    mfmsr r3
    rlwinm r4, r3, 0, 17, 15
    mtmsr r4
    rlwinm r3, r3, 17, 31, 31
    entry OSDisableInterruptsEnd
    blr
}

asm BOOL OSEnableInterrupts() {
    nofralloc
    mfmsr r3
    ori r4, r3, 0x8000
    mtmsr r4
    rlwinm r3, r3, 17, 31, 31
    blr
}

asm BOOL OSRestoreInterrupts(register BOOL enabled) {
    nofralloc
    cmpwi enabled, 0
    mfmsr r4
    beq off
    ori r5, r4, 0x8000
    b set
off:
    rlwinm r5, r4, 0, 17, 15
set:
    mtmsr r5
    rlwinm r4, r4, 17, 31, 31
    blr
}

#else

BOOL OSDisableInterrupts() {
    const u32 state = PPCMfmsr();
    PPCMtmsr(state & ~0x8000);
    return state >> 15 & 1;
}

BOOL OSEnableInterrupts() {
    const u32 state = PPCMfmsr();
    PPCMtmsr(state | 0x8000);
    return state >> 15 & 1;
}

// The game leaves the old state in the wrong register: what it returns is what it was given.
BOOL OSRestoreInterrupts(BOOL enabled) {
    const u32 state = PPCMfmsr();
    PPCMtmsr(enabled ? state | 0x8000 : state & ~0x8000);
    return enabled;
}

#endif

OSInterruptHandler OSSetInterruptHandler(s16 interrupt, OSInterruptHandler handler) {
    const OSInterruptHandler old = gInterruptHandlers[interrupt];
    gInterruptHandlers[interrupt] = handler;
    return old;
}

OSInterruptHandler OSGetInterruptHandler(s16 interrupt) { return gInterruptHandlers[interrupt]; }

void OSInitInterrupts() {
    gInterruptHandlers = reinterpret_cast<OSInterruptHandler*>(0x80003040);
    fn_80005298(gInterruptHandlers, 0, kNumInterrupts * sizeof(OSInterruptHandler));
    gInterruptMask = 0;
    gThreadInterruptMask = 0;
    gPiRegs[1] = 0xF0;
    OSMaskInterrupts(MASK_MEM | MASK_DSP | MASK_AUDIO | MASK_EXI0 | MASK_EXI1 | MASK_EXI2 | MASK_PI);
    OSSetExceptionHandler(4, InterruptException);
}

u32 InterruptApplyMask(u32 changed, u32 off) {
    u32 bits;
    switch (LEADING_ZEROS(changed)) {
    case kMem0:
    case kMem1:
    case kMem2:
    case kMem3:
        bits = 0;
        if (!(off & BIT(kMem0))) bits |= 1;
        if (!(off & BIT(kMem1))) bits |= 2;
        if (!(off & BIT(kMem2))) bits |= 4;
        if (!(off & BIT(kMem3))) bits |= 8;
        if (!(off & BIT(kMemAddress))) bits |= 0x10;
        gMiRegs[14] = u16(bits);
        changed &= ~MASK_MEM;
        break;
    case kDspStream:
    case kDspAram:
    case kDspSelf:
        bits = gDspRegs[5];
        bits &= ~0x1F8;
        if (!(off & BIT(kDspStream))) bits |= 0x10;
        if (!(off & BIT(kDspAram))) bits |= 0x40;
        if (!(off & BIT(kDspSelf))) bits |= 0x100;
        gDspRegs[5] = u16(bits);
        changed &= ~MASK_DSP;
        break;
    case kAudio:
        bits = gAiRegs[0];
        bits &= ~0x2C;
        if (!(off & BIT(kAudio))) bits |= 4;
        gAiRegs[0] = bits;
        changed &= ~MASK_AUDIO;
        break;
    case kExi0Device:
    case kExi0Transfer:
    case kExi0Card:
        bits = gExiRegs[0];
        bits &= ~0x2C0F;
        if (!(off & BIT(kExi0Device))) bits |= 1;
        if (!(off & BIT(kExi0Transfer))) bits |= 4;
        if (!(off & BIT(kExi0Card))) bits |= 0x400;
        gExiRegs[0] = bits;
        changed &= ~MASK_EXI0;
        break;
    case kExi1Device:
    case kExi1Transfer:
    case kExi1Card:
        bits = gExiRegs[5];
        bits &= ~0xC0F;
        if (!(off & BIT(kExi1Device))) bits |= 1;
        if (!(off & BIT(kExi1Transfer))) bits |= 4;
        if (!(off & BIT(kExi1Card))) bits |= 0x400;
        gExiRegs[5] = bits;
        changed &= ~MASK_EXI1;
        break;
    case kExi2Device:
    case kExi2Transfer:
        bits = gExiRegs[10];
        bits &= ~0xF;
        if (!(off & BIT(kExi2Device))) bits |= 1;
        if (!(off & BIT(kExi2Transfer))) bits |= 4;
        gExiRegs[10] = bits;
        changed &= ~MASK_EXI2;
        break;
    case kCommands:
    case kPixelToken:
    case kPixelFinish:
    case kSerial:
    case kDisc:
    case kReset:
    case kError:
    case kVideo:
    case kDebug:
    case kPort:
        bits = 0xF0;
        if (!(off & BIT(kCommands))) bits |= 0x800;
        if (!(off & BIT(kSerial))) bits |= 8;
        if (!(off & BIT(kDisc))) bits |= 4;
        if (!(off & BIT(kReset))) bits |= 2;
        if (!(off & BIT(kError))) bits |= 1;
        if (!(off & BIT(kVideo))) bits |= 0x100;
        if (!(off & BIT(kDebug))) bits |= 0x1000;
        if (!(off & BIT(kPixelToken))) bits |= 0x200;
        if (!(off & BIT(kPixelFinish))) bits |= 0x400;
        if (!(off & BIT(kPort))) bits |= 0x2000;
        gPiRegs[1] = bits;
        changed &= ~MASK_PI;
        break;
    }
    return changed;
}

u32 OSMaskInterrupts(u32 mask) {
    const BOOL enabled = OSDisableInterrupts();
    const u32 old = gInterruptMask;
    const u32 thread = gThreadInterruptMask;
    u32 changed = mask & ~(old | thread);
    mask |= old;
    gInterruptMask = mask;
    while (changed) changed = InterruptApplyMask(changed, mask | thread);
    OSRestoreInterrupts(enabled);
    return old;
}

u32 OSUnmaskInterrupts(u32 mask) {
    const BOOL enabled = OSDisableInterrupts();
    const u32 old = gInterruptMask;
    const u32 thread = gThreadInterruptMask;
    u32 changed = mask & (old | thread);
    mask = old & ~mask;
    gInterruptMask = mask;
    while (changed) changed = InterruptApplyMask(changed, mask | thread);
    OSRestoreInterrupts(enabled);
    return old;
}

// Which group comes first when several wait.
static u32 sInterruptOrder[] = {
    BIT(kError), BIT(kDebug), MASK_MEM, BIT(kReset), BIT(kVideo), BIT(kPixelToken) | BIT(kPixelFinish), BIT(kPort),
    MASK_EXI0 | MASK_EXI1 | MASK_EXI2 | MASK_AUDIO | BIT(kDspAram) | BIT(kDspSelf) | BIT(kSerial) | BIT(kDisc),
    BIT(kDspStream), BIT(kCommands), 0xFFFFFFFF
};

void InterruptDispatch(u8 exception, OSContext* context) {
    u32 cause = gPiRegs[0];
    cause &= ~0x10000;                  // whether the reset button is held
    if (!cause || !(cause & gPiRegs[1])) OSLoadContext(context);

    u32 waiting = 0;
    u32 bits;
    if (cause & 0x80) {
        bits = gMiRegs[15];
        if (bits & 1) waiting |= BIT(kMem0);
        if (bits & 2) waiting |= BIT(kMem1);
        if (bits & 4) waiting |= BIT(kMem2);
        if (bits & 8) waiting |= BIT(kMem3);
        if (bits & 0x10) waiting |= BIT(kMemAddress);
    }
    if (cause & 0x40) {
        bits = gDspRegs[5];
        if (bits & 8) waiting |= BIT(kDspStream);
        if (bits & 0x20) waiting |= BIT(kDspAram);
        if (bits & 0x80) waiting |= BIT(kDspSelf);
    }
    if (cause & 0x20) {
        bits = gAiRegs[0];
        if (bits & 8) waiting |= BIT(kAudio);
    }
    if (cause & 0x10) {
        bits = gExiRegs[0];
        if (bits & 2) waiting |= BIT(kExi0Device);
        if (bits & 8) waiting |= BIT(kExi0Transfer);
        if (bits & 0x800) waiting |= BIT(kExi0Card);
        bits = gExiRegs[5];
        if (bits & 2) waiting |= BIT(kExi1Device);
        if (bits & 8) waiting |= BIT(kExi1Transfer);
        if (bits & 0x800) waiting |= BIT(kExi1Card);
        bits = gExiRegs[10];
        if (bits & 2) waiting |= BIT(kExi2Device);
        if (bits & 8) waiting |= BIT(kExi2Transfer);
    }
    if (cause & 0x2000) waiting |= BIT(kPort);
    if (cause & 0x1000) waiting |= BIT(kDebug);
    if (cause & 0x400) waiting |= BIT(kPixelFinish);
    if (cause & 0x200) waiting |= BIT(kPixelToken);
    if (cause & 0x100) waiting |= BIT(kVideo);
    if (cause & 8) waiting |= BIT(kSerial);
    if (cause & 4) waiting |= BIT(kDisc);
    if (cause & 2) waiting |= BIT(kReset);
    if (cause & 0x800) waiting |= BIT(kCommands);
    if (cause & 1) waiting |= BIT(kError);

    const u32 left = waiting & ~(gInterruptMask | gThreadInterruptMask);
    if (left) {
        s16 interrupt;
        for (const u32* group = sInterruptOrder;; group++) {
            if (left & *group) {
                interrupt = LEADING_ZEROS(left & *group);
                break;
            }
        }
        const OSInterruptHandler handler = OSGetInterruptHandler(interrupt);
        if (handler) {
            OSDisableScheduler();
            handler(interrupt, context);
            OSEnableScheduler();
            OSReschedule();
            OSLoadContext(context);
        }
    }
    OSLoadContext(context);
}

#ifdef __MWERKS__
asm void InterruptException(register u8 exception, register OSContext* context) {
    nofralloc
    SAVE_REGISTERS(context)
    b InterruptDispatch
}
#else
void InterruptException(u8 exception, OSContext* context) { InterruptDispatch(exception, context); }    // a stand-in: saves nothing
#endif
