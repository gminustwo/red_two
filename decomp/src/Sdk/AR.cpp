#include "Sdk/Audio.hpp"

#include "Sdk/Hardware.hpp"
#include "Sdk/Mem.hpp"
#include "Sdk/OSTime.hpp"

enum {                                      // gDspRegs
    kControl = 5,
    kSize = 9,
    kMode = 11,
    kRefresh = 13,
    kMainHigh = 16,
    kMainLow,
    kSoundHigh,
    kSoundLow,
    kLengthHigh,
    kLengthLow
};
enum { kArInterrupt = 0x20, kOtherInterrupts = 0x88, kDmaRuns = 0x200 };        // gDspRegs[kControl]
enum { kToMain = 0x8000 };                                                      // gDspRegs[kLengthHigh]

enum { kFirstFree = 0x4000 };               // the sound processor's own programs keep what lies before
enum { kProbe = 0x20 };                     // bytes

ARCallback gArCallback;
u32 gArSize;
u32 gArTop;
u32 gArFreeBlocks;
u32* gArBlockLengths;
BOOL gArInitialized;

// The debugger reads it, so it goes past the cache
#define gArSizeForDebugger (*reinterpret_cast<u32*>(0xC00000D0))

void ARInterrupt(s16 interrupt, OSContext* context);
void ARCheckSize();

ARCallback ARRegisterDMACallback(ARCallback callback) {
    const ARCallback old = gArCallback;
    const BOOL enabled = OSDisableInterrupts();
    gArCallback = callback;
    OSRestoreInterrupts(enabled);
    return old;
}

u32 ARGetDMAStatus() {
    const BOOL enabled = OSDisableInterrupts();
    const u32 status = gDspRegs[kControl] & kDmaRuns;
    OSRestoreInterrupts(enabled);
    return status;
}

void ARStartDMA(u32 type, u32 mainAddress, u32 aramAddress, u32 size) {
    const BOOL enabled = OSDisableInterrupts();
    gDspRegs[kMainHigh] = (gDspRegs[kMainHigh] & ~0x3FF) | mainAddress >> 16;
    gDspRegs[kMainLow] = (gDspRegs[kMainLow] & ~0xFFE0) | (mainAddress & 0xFFFF);
    gDspRegs[kSoundHigh] = (gDspRegs[kSoundHigh] & ~0x3FF) | aramAddress >> 16;
    gDspRegs[kSoundLow] = (gDspRegs[kSoundLow] & ~0xFFE0) | (aramAddress & 0xFFFF);
    gDspRegs[kLengthHigh] = (gDspRegs[kLengthHigh] & ~kToMain) | type << 15;
    gDspRegs[kLengthHigh] = (gDspRegs[kLengthHigh] & ~0x3FF) | size >> 16;
    gDspRegs[kLengthLow] = (gDspRegs[kLengthLow] & ~0xFFE0) | (size & 0xFFFF);
    OSRestoreInterrupts(enabled);
}

u32 ARInit(u32* blockSizes, u32 blocks) {
    if (gArInitialized == true) return kFirstFree;
    const BOOL enabled = OSDisableInterrupts();
    gArCallback = nullptr;
    OSSetInterruptHandler(6, ARInterrupt);
    OSUnmaskInterrupts(0x2000000);
    gArTop = kFirstFree;
    gArFreeBlocks = blocks;
    gArBlockLengths = blockSizes;
    gDspRegs[kRefresh] = (gDspRegs[kRefresh] & ~0xFF) | (int(196.0f * (f32(gBusClock) / 202500000.0f)) & 0xFF);
    ARCheckSize();
    gArInitialized = true;
    OSRestoreInterrupts(enabled);
    return gArTop;
}

u32 ARGetBaseAddress() { return kFirstFree; }

u32 ARGetSize() { return gArSize; }

void ARInterrupt(s16 interrupt, OSContext* context) {
    OSContext own;
    const u16 control = gDspRegs[kControl];
    gDspRegs[kControl] = (control & ~kOtherInterrupts) | kArInterrupt;
    OSClearContext(&own);
    OSSetCurrentContext(&own);
    if (gArCallback != nullptr) gArCallback();
    OSClearContext(&own);
    OSSetCurrentContext(context);
}

static void WaitForDma() {
    while (gDspRegs[kControl] & kDmaRuns) {}
}

static void Write(const u32* from, u32 to, u32 bytes) {
    gDspRegs[kMainHigh] = (gDspRegs[kMainHigh] & ~0x3FF) | u16(u32(from) >> 16);
    gDspRegs[kMainLow] = (gDspRegs[kMainLow] & ~0xFFE0) | u16(u32(from) & 0xFFFF);
    gDspRegs[kSoundHigh] = (gDspRegs[kSoundHigh] & ~0x3FF) | u16(to >> 16);
    gDspRegs[kSoundLow] = (gDspRegs[kSoundLow] & ~0xFFE0) | u16(to & 0xFFFF);
    gDspRegs[kLengthHigh] = gDspRegs[kLengthHigh] & ~kToMain;
    gDspRegs[kLengthHigh] = (gDspRegs[kLengthHigh] & ~0x3FF) | u16(bytes >> 16);
    gDspRegs[kLengthLow] = (gDspRegs[kLengthLow] & ~0xFFE0) | u16(bytes & 0xFFFF);
    WaitForDma();
}

static void Read(u32* to, u32 from, u32 bytes) {
    gDspRegs[kMainHigh] = (gDspRegs[kMainHigh] & ~0x3FF) | u16(u32(to) >> 16);
    gDspRegs[kMainLow] = (gDspRegs[kMainLow] & ~0xFFE0) | u16(u32(to) & 0xFFFF);
    gDspRegs[kSoundHigh] = (gDspRegs[kSoundHigh] & ~0x3FF) | u16(from >> 16);
    gDspRegs[kSoundLow] = (gDspRegs[kSoundLow] & ~0xFFE0) | u16(from & 0xFFFF);
    gDspRegs[kLengthHigh] = gDspRegs[kLengthHigh] | kToMain;
    gDspRegs[kLengthHigh] = (gDspRegs[kLengthHigh] & ~0x3FF) | u16(bytes >> 16);
    gDspRegs[kLengthLow] = (gDspRegs[kLengthLow] & ~0xFFE0) | u16(bytes & 0xFFFF);
    WaitForDma();
}

#define CLEAR(buffer)                   \
    fn_80005298(buffer, 0, kProbe);     \
    DCFlushRange(buffer, kProbe)

#define READ(buffer, from)              \
    CLEAR(buffer);                      \
    Read(buffer, from, kProbe);                 \
    DCInvalidateRange(u32(buffer), kProbe)

#define ALIGNED(buffer) reinterpret_cast<u32*>((u32(buffer) + 31) & ~31)

// Where memory ends or its address lines are wired differently, a write shows up again at another address. The built-in
// memory is tried first, then what may be plugged in behind it.
void ARCheckSize() {
    u8 mark[63];
    u8 other[63];
    u8 readBack[63];
    u32* const marks = ALIGNED(mark);
    u32* const others = ALIGNED(other);
    u32* const got = ALIGNED(readBack);
    u32 mode = 0;
    u32 size = 0;
    for (int i = 0; i < 8; i++) {
        marks[i] = 0xDEADBEEF;
        others[i] = 0xBAD0BAD0;
    }
    DCFlushRange(marks, kProbe);
    DCFlushRange(others, kProbe);

    while (!(gDspRegs[kMode] & 1)) {}
    gDspRegs[kSize] = (gDspRegs[kSize] & ~0x3F) | 0x24;

    Write(others, 0, kProbe);
    Write(others, 0x200000, kProbe);
    Write(others, 0x200, kProbe);
    Write(others, 0x1000000, kProbe);
    Write(others, 0x400000, kProbe);
    CLEAR(got);
    Write(marks, 0, kProbe);
    Read(got, 0, kProbe);
    DCInvalidateRange(u32(got), kProbe);
    if (got[0] == marks[0]) {
        READ(got, 0x200000);
        if (got[0] == marks[0]) {
            mode = 0;
            size = 0x200000;
        } else {
            READ(got, 0x1000000);
            if (got[0] == marks[0]) {
                mode = 1;
                size = 0x400000;
            } else {
                READ(got, 0x200);
                if (got[0] == marks[0]) {
                    mode = 2;
                    size = 0x800000;
                } else {
                    READ(got, 0x400000);
                    if (got[0] == marks[0]) {
                        mode = 3;
                        size = 0x1000000;
                    } else {
                        mode = 4;
                        size = 0x2000000;
                    }
                }
            }
        }
    }
    gDspRegs[kSize] = (gDspRegs[kSize] & ~0x3F) | 0x20 | mode;

    Write(others, size, kProbe);
    Write(others, size + 0x200000, kProbe);
    Write(others, size + 0x1000000, kProbe);
    Write(others, size + 0x200, kProbe);
    Write(others, size + 0x400000, kProbe);
    CLEAR(got);
    Write(marks, size, kProbe);
    Read(got, size, kProbe);
    DCInvalidateRange(u32(got), kProbe);
    if (got[0] == marks[0]) {
        READ(got, size + 0x200000);
        if (got[0] == marks[0]) {
            size += 0x200000;
        } else {
            READ(got, size + 0x1000000);
            if (got[0] == marks[0]) {
                mode |= 1 << 3;
                size += 0x400000;
            } else {
                READ(got, size + 0x200);
                if (got[0] == marks[0]) {
                    mode |= 2 << 3;
                    size += 0x800000;
                } else {
                    READ(got, size + 0x400000);
                    if (got[0] == marks[0]) {
                        mode |= 3 << 3;
                        size += 0x1000000;
                    } else {
                        mode |= 4 << 3;
                        size += 0x2000000;
                    }
                }
            }
        }
        gDspRegs[kSize] = (gDspRegs[kSize] & ~0x3F) | mode;
    }
    gArSizeForDebugger = size;
    gArSize = size;
}
