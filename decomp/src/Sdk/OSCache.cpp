#include "Sdk/OS.hpp"

enum {
    kLockedCache = 0xE0000000,
    kLockedCacheSize = 0x4000,
    kLine = 32,
    kMostBlocks = 128               // that one transfer of the locked cache can take
};

static const u32 kHid0ICache = 0x8000;
static const u32 kHid0DCache = 0x4000;
static const u32 kL2Enable = 0x80000000;
static const u32 kL2Invalidate = 0x00200000;
static const u32 kL2Busy = 1;
static const u32 kDmaFault = 0x00200000;        // in the machine state that a machine check leaves
static const u32 kDmaErrors = 0x00F00000;       // in HID2, one bit for each of these
static const u32 kDmaTagInCache = 0x00800000;
static const u32 kDmaNormalCache = 0x00400000;
static const u32 kDmaCacheMiss = 0x00200000;
static const u32 kDmaOverflow = 0x00100000;

#ifdef __MWERKS__

asm void DCEnable() {
    nofralloc
    sync
    mfspr r3, HID0
    ori r3, r3, 0x4000
    mtspr HID0, r3
    blr
}

// Every cache line that a range touches. The game counts one line too many when the start is not at a line's.
#define EACH_LINE(instruction, address, size, last) \
    nofralloc; \
    cmplwi size, 0; \
    blelr; \
    clrlwi. r5, address, 27; \
    beq aligned; \
    addi size, size, 32; \
aligned: \
    addi size, size, 31; \
    srwi size, size, 5; \
    mtctr size; \
line: \
    instruction r0, address; \
    addi address, address, 32; \
    bdnz line; \
    last; \
    blr

asm void DCInvalidateRange(register u32 address, register u32 size) { EACH_LINE(dcbi, address, size, ) }
asm void DCFlushRange(register void* address, register u32 size) { EACH_LINE(dcbf, address, size, sc) }
asm void DCStoreRange(register u32 address, register u32 size) { EACH_LINE(dcbst, address, size, sc) }
asm void DCFlushRangeNoSync(register void* address, register u32 size) { EACH_LINE(dcbf, address, size, ) }
asm void DCStoreRangeNoSync(register void* address, register u32 size) { EACH_LINE(dcbst, address, size, ) }
asm void DCZeroRange(register void* address, register u32 size) { EACH_LINE(dcbz, address, size, ) }
asm void ICInvalidateRange(register u32 address, register u32 size) { EACH_LINE(icbi, address, size, sync; isync) }

asm void ICFlashInvalidate() {
    nofralloc
    mfspr r3, HID0
    ori r3, r3, 0x800
    mtspr HID0, r3
    blr
}

asm void ICEnable() {
    nofralloc
    isync
    mfspr r3, HID0
    ori r3, r3, 0x8000
    mtspr HID0, r3
    blr
}

#define TWELVE_NOPS nop; nop; nop; nop; nop; nop; nop; nop; nop; nop; nop; nop

asm void LCSetUp() {
    nofralloc
    mfmsr r5
    ori r5, r5, 0x1000              // machine checks
    mtmsr r5
    lis r3, 0x8000
    li r4, 0x400
    mtctr r4
fill:
    dcbt r0, r3
    dcbst r0, r3
    addi r3, r3, 32
    bdnz fill
    mfspr r4, 920
    oris r4, r4, 0x100F
    mtspr 920, r4
    TWELVE_NOPS
    lis r3, 0xE000
    ori r3, r3, 0x0002
    mtspr DBAT3L, r3
    ori r3, r3, 0x01FE
    mtspr DBAT3U, r3
    isync
    lis r3, 0xE000
    li r6, 0x200
    mtctr r6
    li r6, 0
lock:
    dcbz_l r6, r3
    addi r3, r3, 32
    bdnz lock
    TWELVE_NOPS
    blr
}

#else

// The same lines in the same order; `sc` becomes a plain sync.
#define EACH_LINE(instruction, address, size, last) \
    if (size == 0) return; \
    u8* line = reinterpret_cast<u8*>(address); \
    if (u32(address) & (kLine - 1)) size += kLine; \
    u32 lines = (size + kLine - 1) / kLine; \
    do { \
        instruction(line); \
        line += kLine; \
    } while (--lines); \
    last

void DCEnable() {
    __builtin_ppc_sync();
    __builtin_ppc_mtspr(1008, PPCMfhid0() | kHid0DCache);
}

void DCInvalidateRange(u32 address, u32 size) { EACH_LINE(__builtin_dcbf, address, size, ); }       // a stand-in: writes back too
void DCFlushRange(void* address, u32 size) { EACH_LINE(__builtin_dcbf, address, size, __builtin_ppc_sync()); }
void DCStoreRange(u32 address, u32 size) { EACH_LINE(__builtin_ppc_dcbst, address, size, __builtin_ppc_sync()); }
void DCFlushRangeNoSync(void* address, u32 size) { EACH_LINE(__builtin_dcbf, address, size, ); }
void DCStoreRangeNoSync(void* address, u32 size) { EACH_LINE(__builtin_ppc_dcbst, address, size, ); }
void DCZeroRange(void* address, u32 size) { EACH_LINE(__builtin_ppc_dcbz, address, size, ); }
void ICInvalidateRange(u32 address, u32 size) {         // a stand-in: clang has no function for icbi
    EACH_LINE(__builtin_dcbf, address, size, __builtin_ppc_sync());
    __builtin_ppc_isync();
}

void ICFlashInvalidate() { __builtin_ppc_mtspr(1008, PPCMfhid0() | 0x800); }

void ICEnable() {
    __builtin_ppc_isync();
    __builtin_ppc_mtspr(1008, PPCMfhid0() | kHid0ICache);
}

// A stand-in: C++ can switch it on, but not lock its lines (dcbz_l) or map its addresses.
void LCSetUp() {
    PPCMtmsr(PPCMfmsr() | 0x1000);
    PPCMthid2(PPCMfhid2() | 0x100F0000);
}

#endif

void LCEnable() {
    const BOOL enabled = OSDisableInterrupts();
    LCSetUp();
    OSRestoreInterrupts(enabled);
}

#ifdef __MWERKS__

asm void LCDisable() {
    nofralloc
    lis r3, 0xE000
    li r4, 0x200
    mtctr r4
line:
    dcbi r0, r3
    addi r3, r3, 32
    bdnz line
    mfspr r4, 920
    rlwinm r4, r4, 0, 4, 2
    mtspr 920, r4
    blr
}

asm void LCLoadBlocks(register void* cached, register void* address, register u32 blocks) {
    nofralloc
    rlwinm r6, blocks, 30, 27, 31
    clrlwi address, address, 4
    or r6, r6, address
    mtspr DMA_U, r6
    rlwinm r6, blocks, 2, 28, 29
    or r6, r6, cached
    ori r6, r6, 0x12
    mtspr DMA_L, r6
    blr
}

asm void LCStoreBlocks(register void* address, register void* cached, register u32 blocks) {
    nofralloc
    rlwinm r6, blocks, 30, 27, 31
    clrlwi address, address, 4
    or r6, r6, address
    mtspr DMA_U, r6
    rlwinm r6, blocks, 2, 28, 29
    or r6, r6, cached
    ori r6, r6, 2
    mtspr DMA_L, r6
    blr
}

#else

void LCDisable() {                                      // a stand-in: writes back too
    for (u32 line = kLockedCache; line != u32(kLockedCache) + kLockedCacheSize; line += kLine) __builtin_dcbf(reinterpret_cast<void*>(line));
    PPCMthid2(PPCMfhid2() & ~0x10000000);
}

static inline void Transfer(void* address, void* cached, u32 blocks, u32 command) {
    __builtin_ppc_mtspr(922, (blocks >> 2 & 31) | (u32(address) & 0x0FFFFFFF));
    __builtin_ppc_mtspr(923, (blocks << 2 & 12) | u32(cached) | command);
}

void LCLoadBlocks(void* cached, void* address, u32 blocks) { Transfer(address, cached, blocks, 0x12); }
void LCStoreBlocks(void* address, void* cached, u32 blocks) { Transfer(address, cached, blocks, 2); }

#endif

u32 LCStoreData(void* address, void* cached, u32 size) {
    u32 blocks = (size + kLine - 1) / kLine;
    const u32 transfers = (blocks + kMostBlocks - 1) / kMostBlocks;
    while (blocks > 0) {
        if (blocks < kMostBlocks) {
            LCStoreBlocks(address, cached, blocks);
            blocks = 0;
        } else {
            LCStoreBlocks(address, cached, 0);
            blocks -= kMostBlocks;
            address = static_cast<u8*>(address) + kMostBlocks * kLine;
            cached = static_cast<u8*>(cached) + kMostBlocks * kLine;
        }
    }
    return transfers;
}

#ifdef __MWERKS__

asm void LCQueueWait(register u32 length) {
    nofralloc
    addi length, length, 1
wait:
    mfspr r4, 920
    rlwinm r4, r4, 8, 28, 31
    cmpw cr2, r4, length
    bge cr2, wait
    blr
}

#else

void LCQueueWait(u32 length) {
    while (s32(PPCMfhid2() >> 24 & 15) >= s32(length + 1)) {}
}

#endif

static inline void L2Disable() {
    PPC_SYNC();
    PPCMtl2cr(PPCMfl2cr() & ~kL2Enable);
    PPC_SYNC();
}

void L2GlobalInvalidate() {
    L2Disable();
    PPCMtl2cr(PPCMfl2cr() | kL2Invalidate);
    while (PPCMfl2cr() & kL2Busy) {}
    PPCMtl2cr(PPCMfl2cr() & ~kL2Invalidate);
    while (PPCMfl2cr() & kL2Busy) DBPrintf(">>> L2 INVALIDATE : SHOULD NEVER HAPPEN\n");
}

static inline void L2SetUp() {
    const u32 state = PPCMfmsr();
    PPC_SYNC();
    PPCMtmsr(0x30);                 // only address translation
    PPC_SYNC();
    L2Disable();
    L2GlobalInvalidate();
    PPCMtmsr(state);
}

static inline void L2Enable() { PPCMtl2cr((PPCMfl2cr() | kL2Enable) & ~kL2Invalidate); }

void CacheMachineCheck(u16 error, OSContext* context, ...) {
    const u32 hid2 = PPCMfhid2();
    OSReport("Machine check received\n");
    OSReport("HID2 = 0x%x   SRR1 = 0x%x\n", hid2, context->mSrr1);
    if (!(hid2 & kDmaErrors) || !(context->mSrr1 & kDmaFault)) {
        OSReport("Machine check was not DMA/locked cache related\n");
        OSDumpContext(context);
        PPCHalt();
    }
    OSReport("DMAErrorHandler(): An error occurred while processing DMA.\n");
    OSReport("The following errors have been detected and cleared :\n");
    if (hid2 & kDmaTagInCache) OSReport("\t- Requested a locked cache tag that was already in the cache\n");
    if (hid2 & kDmaNormalCache) OSReport("\t- DMA attempted to access normal cache\n");
    if (hid2 & kDmaCacheMiss) OSReport("\t- DMA missed in data cache\n");
    if (hid2 & kDmaOverflow) OSReport("\t- DMA queue overflowed\n");
    PPCMthid2(hid2);
}

void OSInitCache() {
    if (!(PPCMfhid0() & kHid0ICache)) {
        ICEnable();
        DBPrintf("L1 i-caches initialized\n");
    }
    if (!(PPCMfhid0() & kHid0DCache)) {
        DCEnable();
        DBPrintf("L1 d-caches initialized\n");
    }
    if (!(PPCMfl2cr() & kL2Enable)) {
        L2SetUp();
        L2Enable();
        DBPrintf("L2 cache initialized\n");
    }
    OSSetErrorHandler(1, CacheMachineCheck);
    DBPrintf("Locked cache machine check handler installed\n");
}
