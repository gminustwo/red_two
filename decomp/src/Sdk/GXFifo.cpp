#include "Sdk/GXFifo.hpp"

#include "Sdk/OS.hpp"
#include "Sdk/OSThread.hpp"
#include "Sdk/PPCArch.hpp"

#ifndef __MWERKS__
static inline void __sync() { __builtin_ppc_sync(); }
#endif

// gGxPi
enum { kWriteBase = 3, kWriteTop = 4, kWriteAt = 5 };
const u32 kWrapped = 0x4000000;             // in kWriteAt

// gGxCp; an address takes two, the low half first
enum {
    kStatus = 0,
    kEnable = 1,
    kClear = 2,
    kBase = 16,
    kTop = 18,
    kHigh = 20,
    kLow = 22,
    kDistance = 24,
    kChipWriteAt = 26,
    kReadAt = 28,
    kBreakpoint = 30
};

const u32 kWriteGather = 0x0C008000;        // where the processor collects 32 bytes before it sends them

OSThread* gGxThread;
u8 gGxLinked;
BOOL gGxThreadWaits;
void (*gGxBreakCallback)();
u32 gGxOverflows;
void* gGxBreakpoint;
GXFifoObj* gGxGpFifo;
GXFifoObj* gGxCpuFifo;

#define SetBits(bits, mask, value) (bits) = ((bits) & ~(mask)) | (value)
#define Physical(address) (reinterpret_cast<u32>(address) & 0x3FFFFFFF)
#define Virtual(physical) reinterpret_cast<u8*>((physical) + 0x80000000)
#define CpRead(index) (gGxCp[(index) + 1] << 16 | gGxCp[index])

void GXCommandInterrupt(s16 interrupt, OSContext* context) {
    gGx->mCpStatus = gGxCp[kStatus];
    if ((gGx->mCpEnable >> 3 & 1) && (gGx->mCpStatus >> 1 & 1)) {
        OSResumeThread(gGxThread);
        gGxThreadWaits = false;
        GXInterruptStatusReset(1, 1);
        GXWriteGatherInterruptEnable(1, 0);
    }
    if ((gGx->mCpEnable >> 2 & 1) && (gGx->mCpStatus & 1)) {
        gGxOverflows++;
        GXWriteGatherInterruptEnable(0, 1);
        GXInterruptStatusReset(1, 0);
        gGxThreadWaits = true;
        OSSuspendThread(gGxThread);
    }
    if ((gGx->mCpEnable >> 5 & 1) && (gGx->mCpStatus >> 4 & 1)) {
        SetBits(gGx->mCpEnable, 0x20, 0);
        gGxCp[kEnable] = gGx->mCpEnable;
        if (gGxBreakCallback != nullptr) {
            OSContext own;
            OSClearContext(&own);
            OSSetCurrentContext(&own);
            gGxBreakCallback();
            OSClearContext(&own);
            OSSetCurrentContext(context);
        }
    }
}

void fn_80031128(GXFifoObj* fifo, void* memory, u32 size) {
    fifo->mBase = static_cast<u8*>(memory);
    fifo->mTop = static_cast<u8*>(memory) + size - 4;
    fifo->mSize = size;
    fifo->mDistance = 0;
    fn_80031204(fifo, size - 0x4000, size >> 1 & ~31);
    GXInitFifoPtrs(fifo, memory, memory);
}

void GXInitFifoPtrs(GXFifoObj* fifo, void* read, void* write) {
    const BOOL enabled = OSDisableInterrupts();
    fifo->mRead = static_cast<u8*>(read);
    fifo->mWrite = static_cast<u8*>(write);
    s32 distance = static_cast<u8*>(write) - static_cast<u8*>(read);
    fifo->mDistance = distance;
    if (fifo->mDistance < 0) fifo->mDistance += fifo->mSize;
    OSRestoreInterrupts(enabled);
}

void fn_80031204(GXFifoObj* fifo, u32 high, u32 low) {
    fifo->mHigh = high;
    fifo->mLow = low;
}

#define SendCpuFifo(fifo)                                \
    do {                                                 \
        gGxPi[kWriteBase] = Physical((fifo)->mBase);     \
        gGxPi[kWriteTop] = Physical((fifo)->mTop);       \
        u32 at = Physical((fifo)->mWrite) & ~31;         \
        at &= ~kWrapped;                                 \
        gGxPi[kWriteAt] = at;                            \
    } while (0)

void fn_80031210(GXFifoObj* fifo) {
    const BOOL enabled = OSDisableInterrupts();
    gGxCpuFifo = fifo;
    if (fifo == gGxGpFifo) {
        SendCpuFifo(fifo);
        gGxLinked = 1;
        GXInterruptStatusReset(1, 1);
        GXWriteGatherInterruptEnable(1, 0);
        GXFifoLink(1);
    } else {
        if (gGxLinked) {
            GXFifoLink(0);
            gGxLinked = 0;
        }
        GXWriteGatherInterruptEnable(0, 0);
        SendCpuFifo(fifo);
    }
    __sync();
    OSRestoreInterrupts(enabled);
}

void fn_80031320(GXFifoObj* fifo) {
    const BOOL enabled = OSDisableInterrupts();
    GXFifoReadDisable();
    GXWriteGatherInterruptEnable(0, 0);
    gGxGpFifo = fifo;
    gGxCp[kBase] = reinterpret_cast<u32>(fifo->mBase);
    gGxCp[kTop] = reinterpret_cast<u32>(fifo->mTop);
    gGxCp[kDistance] = fifo->mDistance;
    gGxCp[kChipWriteAt] = reinterpret_cast<u32>(fifo->mWrite);
    gGxCp[kReadAt] = reinterpret_cast<u32>(fifo->mRead);
    gGxCp[kHigh] = fifo->mHigh;
    gGxCp[kLow] = fifo->mLow;
    gGxCp[kBase + 1] = Physical(fifo->mBase) >> 16;
    gGxCp[kTop + 1] = Physical(fifo->mTop) >> 16;
    gGxCp[kDistance + 1] = fifo->mDistance >> 16;
    gGxCp[kChipWriteAt + 1] = Physical(fifo->mWrite) >> 16;
    gGxCp[kReadAt + 1] = Physical(fifo->mRead) >> 16;
    gGxCp[kHigh + 1] = fifo->mHigh >> 16;
    gGxCp[kLow + 1] = fifo->mLow >> 16;
    __sync();
    if (gGxCpuFifo == gGxGpFifo) {
        gGxLinked = 1;
        GXWriteGatherInterruptEnable(1, 0);
        GXFifoLink(1);
    } else {
        gGxLinked = 0;
        GXWriteGatherInterruptEnable(0, 0);
        GXFifoLink(0);
    }
    GXInterruptStatusReset(1, 1);
    GXFifoReadEnable();
    OSRestoreInterrupts(enabled);
}

void fn_80031498(GXFifoObj* fifo) { GXSaveCpuFifo(fifo); }

void GXSaveCpuFifo(GXFifoObj* fifo) {
    const BOOL enabled = OSDisableInterrupts();
    fn_80032B44();
    fifo->mBase = Virtual(gGxPi[kWriteBase]);
    fifo->mTop = Virtual(gGxPi[kWriteTop]);
    fifo->mWrite = Virtual(gGxPi[kWriteAt] & ~kWrapped);
    if (gGxLinked) {
        u32 at = CpRead(kReadAt);
        fifo->mRead = Virtual(at);
        fifo->mDistance = CpRead(kDistance);
    } else {
        fifo->mDistance = fifo->mWrite - fifo->mRead;
        if (fifo->mDistance < 0) fifo->mDistance += fifo->mSize;
    }
    OSRestoreInterrupts(enabled);
}

void fn_80031594(GXFifoObj* fifo) {
    u32 at = CpRead(kReadAt);
    fifo->mRead = Virtual(at);
    fifo->mDistance = CpRead(kDistance);
}

void fn_800315C4(u8* overHigh, u8* underLow, u8* readIdle, u8* commandIdle, u8* breakpoint) {
    gGx->mCpStatus = gGxCp[kStatus];
    *overHigh = gGx->mCpStatus & 1;
    *underLow = gGx->mCpStatus >> 1 & 1;
    *readIdle = gGx->mCpStatus >> 2 & 1;
    *commandIdle = gGx->mCpStatus >> 3 & 1;
    *breakpoint = gGx->mCpStatus >> 4 & 1;
}

void fn_80031628(GXFifoObj* fifo, void** read, void** write) {
    if (fifo == gGxCpuFifo) fifo->mWrite = Virtual(gGxPi[kWriteAt] & ~kWrapped);
    if (fifo == gGxGpFifo) {
        u32 at = CpRead(kReadAt);
        fifo->mRead = Virtual(at);
        fifo->mDistance = CpRead(kDistance);
    } else {
        fifo->mDistance = fifo->mWrite - fifo->mRead;
        if (fifo->mDistance < 0) fifo->mDistance += fifo->mSize;
    }
    *read = fifo->mRead;
    *write = fifo->mWrite;
}

void* fn_800316C0(const GXFifoObj* fifo) { return fifo->mBase; }

u32 fn_800316C8(const GXFifoObj* fifo) { return fifo->mSize; }

void fn_800316D0(void* place) {
    const BOOL enabled = OSDisableInterrupts();
    GXFifoReadDisable();
    gGxCp[kBreakpoint] = reinterpret_cast<u32>(place);
    gGxCp[kBreakpoint + 1] = Physical(place) >> 16;
    SetBits(gGx->mCpEnable, 2, 2);
    SetBits(gGx->mCpEnable, 0x20, 0x20);
    gGxCp[kEnable] = gGx->mCpEnable;
    gGxBreakpoint = place;
    GXFifoReadEnable();
    OSRestoreInterrupts(enabled);
}

void fn_80031768() {
    const BOOL enabled = OSDisableInterrupts();
    SetBits(gGx->mCpEnable, 2, 0);
    SetBits(gGx->mCpEnable, 0x20, 0);
    gGxCp[kEnable] = gGx->mCpEnable;
    gGxBreakpoint = nullptr;
    OSRestoreInterrupts(enabled);
}

void GXFifoInit() {
    OSSetInterruptHandler(17, GXCommandInterrupt);
    OSUnmaskInterrupts(0x4000);
    gGxThread = OSGetCurrentThread();
    gGxThreadWaits = false;
}

void GXFifoReadEnable() {
    SetBits(gGx->mCpEnable, 1, 1);
    gGxCp[kEnable] = gGx->mCpEnable;
}

void GXFifoReadDisable() {
    SetBits(gGx->mCpEnable, 1, 0);
    gGxCp[kEnable] = gGx->mCpEnable;
}

void GXFifoLink(u8 linked) {
    SetBits(gGx->mCpEnable, 0x10, (linked ? 1 : 0) << 4);
    gGxCp[kEnable] = gGx->mCpEnable;
}

void GXWriteGatherInterruptEnable(u8 overHigh, u8 underLow) {
    SetBits(gGx->mCpEnable, 4, overHigh << 2);
    SetBits(gGx->mCpEnable, 8, underLow << 3);
    gGxCp[kEnable] = gGx->mCpEnable;
}

void GXInterruptStatusReset(u8 overHigh, u8 underLow) {
    SetBits(gGx->mCpClear, 1, overHigh);
    SetBits(gGx->mCpClear, 2, underLow << 1);
    gGxCp[kClear] = gGx->mCpClear;
}

// Lets the chip forget what is still in the queue: it is given an empty one for a moment
void GXCleanGPFifo() {
    GXFifoObj empty;
    GXFifoObj* const gp = fn_80031A3C();
    GXFifoObj* const cpu = fn_80031A34();
    void* const base = gp->mBase;
    GXFifoObj* const to = &empty;
    *to = *gp;
    GXInitFifoPtrs(&empty, base, base);
    fn_80031320(&empty);
    if (cpu == gp) fn_80031210(&empty);
    GXInitFifoPtrs(gp, base, base);
    fn_80031320(gp);
    if (cpu == gp) fn_80031210(cpu);
}

GXFifoObj* fn_80031A34() { return gGxCpuFifo; }

GXFifoObj* fn_80031A3C() { return gGxGpFifo; }

volatile void* fn_80031A44(void* buffer) {
    const BOOL enabled = OSDisableInterrupts();
    fn_80032B44();
    while (PPCMfwpar() & 1) {}
    PPCMtwpar(kWriteGather);
    if (gGxLinked) {
        SetBits(gGx->mCpEnable, 0x10, 0);
        gGxCp[kEnable] = gGx->mCpEnable;
        SetBits(gGx->mCpEnable, 4, 0);
        SetBits(gGx->mCpEnable, 8, 0);
        gGxCp[kEnable] = gGx->mCpEnable;
    }
    u32 at = Physical(buffer);
    at = at & ~31;
    at = at & ~kWrapped;
    const u32 written = gGxPi[kWriteAt] & ~kWrapped;
    gGxCpuFifo->mWrite = Virtual(written);
    gGxPi[kWriteBase] = 0;
    gGxPi[kWriteTop] = 0x4000000;
    gGxPi[kWriteAt] = at;
    __sync();
    OSRestoreInterrupts(enabled);
    return &gGxFifo;
}

void fn_80031B48() {
    const BOOL enabled = OSDisableInterrupts();
    for (u32 i = 0; i < 31; i++) gGxFifo.mU8 = 0;
    PPCSync();
    while (PPCMfwpar() & 1) {}
    PPCMtwpar(kWriteGather);
    SendCpuFifo(gGxCpuFifo);
    if (gGxLinked) {
        SetBits(gGx->mCpClear, 1, 1);
        SetBits(gGx->mCpClear, 2, 2);
        gGxCp[kClear] = gGx->mCpClear;
        SetBits(gGx->mCpEnable, 4, 4);
        SetBits(gGx->mCpEnable, 8, 0);
        gGxCp[kEnable] = gGx->mCpEnable;
        SetBits(gGx->mCpEnable, 0x10, 0x10);
        gGxCp[kEnable] = gGx->mCpEnable;
    }
    __sync();
    OSRestoreInterrupts(enabled);
}
