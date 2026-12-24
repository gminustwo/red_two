#include "System/VM.hpp"

#include "System/Memory.hpp"

// How a fault at an address of the paged memory gets to the pager. The processor goes on at a fixed place in low
// memory, where a jump to the stub is put; the stub is copied behind the vector there.

// What they keep on the stack is an OSContext, but the pairs' second halves lie at +0x1C4, 4 bytes before their place in
// one, and the mode and state are not set.

OSErrorHandler gDsiHandler;
OSErrorHandler gIsiHandler;

// Assembly in the game: registers and vectors that C++ doesn't know. The test runs can check none of it.
#ifdef __MWERKS__

#define EACH_FLOAT(X) \
    X(0); X(1); X(2); X(3); X(4); X(5); X(6); X(7); X(8); X(9); X(10); X(11); X(12); X(13); X(14); X(15); \
    X(16); X(17); X(18); X(19); X(20); X(21); X(22); X(23); X(24); X(25); X(26); X(27); X(28); X(29); X(30); X(31)
#define EACH_FORMAT(X) \
    X(0, 0x390); X(1, 0x391); X(2, 0x392); X(3, 0x393); X(4, 0x394); X(5, 0x395); X(6, 0x396); X(7, 0x397)
#define STORE_FLOAT(n) stfd f##n, 0x90 + 8 * n(r4)
#define STORE_PAIR(n) psq_st f##n, 0x1C4 + 8 * n(r4), 0, 0
#define STORE_FORMAT(n, spr) mfspr r6, spr; stw r6, 0x1A4 + 4 * n(r4)
#define LOAD_FLOAT(n) lfd f##n, 0x90 + 8 * n(r3)
#define LOAD_PAIR(n) psq_l f##n, 0x1C4 + 8 * n(r3), 0, 0
#define LOAD_FORMAT(n, spr) lwz r6, 0x1A4 + 4 * n(r3); mtspr spr, r6

// The context is in r4.
asm void VMSaveFloats() {
    nofralloc
    EACH_FLOAT(STORE_FLOAT)
    mffs f0
    stfd f0, 0x190(r4)
    mfspr r6, 920
    andis. r6, r6, 0x2000                       // paired singles are on
    beqlr
    EACH_FORMAT(STORE_FORMAT)
    li r6, 0
    mtspr 0x390, r6
    EACH_FLOAT(STORE_PAIR)
    blr
}

// The context is in r3.
asm void VMLoadFloats() {
    nofralloc
    mfspr r6, 920
    andis. r6, r6, 0x2000
    beq floats
    li r6, 0
    mtspr 0x390, r6
    EACH_FLOAT(LOAD_PAIR)
    EACH_FORMAT(LOAD_FORMAT)
floats:
    lfd f0, 0x190(r3)
    mtfsf 0xFF, f0
    EACH_FLOAT(LOAD_FLOAT)
    blr
}

// With translation on again: r2 the address that was interrupted, r3 the machine state there, the rest as it was.
#define ENTRY(error, handler) \
    nofralloc; \
    stwu r1, -0x2CC(r1); \
    stw r2, 4(r1); \
    addi r4, r1, 8; \
    stw r2, 0x198(r4); \
    stw r3, 0x19C(r4); \
    mflr r3; \
    stw r3, 0x84(r4); \
    mfctr r3; \
    stw r3, 0x88(r4); \
    mfcr r3; \
    stw r3, 0x80(r4); \
    mfxer r3; \
    stw r3, 0x8C(r4); \
    stw r0, 0(r4); \
    lwz r3, 0(r1); \
    stw r3, 4(r4); \
    mfspr r2, SPRG1; \
    stw r2, 8(r4); \
    mfspr r3, SPRG2; \
    stw r3, 0xC(r4); \
    mfspr r3, SPRG3; \
    stw r3, 0x10(r4); \
    stmw r5, 0x14(r4); \
    lwz r3, 0x19C(r4); \
    andi. r3, r3, 0x2000; \
    bnel VMSaveFloats; \
    lis r5, handler@ha; \
    lwz r5, handler@l(r5); \
    li r3, error; \
    mtlr r5; \
    blrl; \
    addi r3, r1, 8; \
    lwz r4, 0x19C(r3); \
    andi. r4, r4, 0x2000; \
    bnel VMLoadFloats; \
    lwz r4, 0x88(r3); \
    mtctr r4; \
    lwz r4, 0x84(r3); \
    mtlr r4; \
    lwz r4, 0x80(r3); \
    mtcrf 0xFF, r4; \
    lwz r4, 0x8C(r3); \
    mtxer r4; \
    mfmsr r4; \
    rlwinm r4, r4, 0, 31, 29; \
    mtmsr r4; \
    isync; \
    lwz r4, 0x198(r3); \
    mtspr SRR0, r4; \
    lwz r4, 0x19C(r3); \
    mtspr SRR1, r4; \
    lmw r0, 0(r3); \
    rfi

// Without translation: goes on at the entry with it.
#define ENTER(entry) \
    nofralloc; \
    mtcrf 0xFF, r3; \
    mfspr r2, SRR0; \
    mfspr r3, SRR1; \
    lis r4, entry@h; \
    ori r4, r4, entry@l; \
    mtspr SRR0, r4; \
    mfmsr r4; \
    ori r4, r4, 0x2032; \
    mtspr SRR1, r4; \
    rfi

asm void VMDsiEntry() { ENTRY(2, gDsiHandler) }
asm void VMDsiEnter() { ENTER(VMDsiEntry) }

// Is it ours? The nop in the middle becomes the jump to VMDsiEnter; the last two are the instruction that was at the
// vector and the jump back.
asm void VMDsiStub() {
    nofralloc
    mtspr SPRG1, r2
    mtspr SPRG2, r3
    mtspr SPRG3, r4
    mfcr r3
    mfdsisr r2
    andis. r2, r2, 0x4200
    beq other
    mfdar r2
    srwi r2, r2, 28
    cmpwi r2, 7
    bne other
    nop
other:
    mtcrf 0xFF, r3
    mfspr r2, SPRG1
    mfspr r3, SPRG2
    nop
    nop
}

#else

void VMDsiEnter();
void VMDsiStub();
void VMIsiEnter();
void VMIsiStub();

#endif

enum { kJump = 0x48000000, kStubSize = 0x44 };
#define JUMP(from, to) (kJump | (to) - (from) & 0x03FFFFFC)

// 0x300: the vector; +0xBC: the stub's copy, of which three instructions are filled in
#define INSTALL(vector, stub, enter) \
    { \
        first = *reinterpret_cast<u32*>(vector); \
        *reinterpret_cast<u32*>(vector) = JUMP(0, 0xBC); \
        MemCopy(reinterpret_cast<void*>((vector) + 0xBC), reinterpret_cast<const void*>(stub), kStubSize); \
        *reinterpret_cast<u32*>((vector) + 0xF8) = first; \
        *reinterpret_cast<u32*>((vector) + 0xFC) = JUMP(0xFC, 4); \
        *reinterpret_cast<u32*>((vector) + 0xE8) = \
            JUMP((vector) - 0x80000000 + 0xE8, reinterpret_cast<u32>(enter) - 0x80000000); \
        DCFlushRange(reinterpret_cast<void*>(vector), 0x100); \
        ICInvalidateRange(vector, 0x100); \
    }

void VMInstallDsiVector(OSErrorHandler handler) {
    u32 first;
    const BOOL enabled = OSDisableInterrupts();
    gDsiHandler = handler;
    INSTALL(0x80000300, VMDsiStub, VMDsiEnter)
    OSRestoreInterrupts(enabled);
}

#ifdef __MWERKS__

asm void VMIsiEntry() { ENTRY(3, gIsiHandler) }
asm void VMIsiEnter() { ENTER(VMIsiEntry) }

asm void VMIsiStub() {
    nofralloc
    mtspr SPRG1, r2
    mtspr SPRG2, r3
    mtspr SPRG3, r4
    mfcr r3
    mfspr r2, SRR1
    andis. r2, r2, 0x4000
    beq other
    mfspr r2, SRR0
    srwi r2, r2, 28
    cmpwi r2, 7
    bne other
    nop
other:
    mtcrf 0xFF, r3
    mfspr r2, SPRG1
    mfspr r3, SPRG2
    nop
    nop
}

#endif

void VMInstallIsiVector(OSErrorHandler handler) {
    u32 first;
    const BOOL enabled = OSDisableInterrupts();
    gIsiHandler = handler;
    INSTALL(0x80000400, VMIsiStub, VMIsiEnter)
    OSRestoreInterrupts(enabled);
}
