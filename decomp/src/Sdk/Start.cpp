#include "Sdk/Start.hpp"

#include "Sdk/Mem.hpp"
#include "Sdk/OS.hpp"
#include "Sdk/Stdlib.hpp"
#include "Sdk/TrkState.hpp"
#include "System/System.hpp"

#ifdef __MWERKS__

// Low memory: +0x34 the end of what the program may use, +0x44, +0xF4 what the loader leaves behind: at +8 the offset of
// main's arguments, at +0xC which debugger there is
asm void __start() {
    nofralloc
    bl InitRegisters
    bl InitHardware
    li r0, -1
    stwu r1, -8(r1)
    stw r0, 4(r1)
    stw r0, 0(r1)
    bl InitData
    li r0, 0
    lis r6, 0x8000
    addi r6, r6, 0x44
    stw r0, 0(r6)
    lis r6, 0x8000
    addi r6, r6, 0xF4
    lwz r6, 0(r6)
    cmplwi r6, 0
    beq started
    lwz r7, 0xC(r6)
    li r5, 0
    cmplwi r7, 2
    beq debugger
    cmplwi r7, 3
    bne started
    li r5, 1
debugger:
    lis r6, fn_8004CBE0@ha
    addi r6, r6, fn_8004CBE0@l
    mtlr r6
    blrl
started:
    lis r6, 0x8000
    addi r6, r6, 0xF4
    lwz r5, 0(r6)
    cmplwi r5, 0
    beq+ none
    lwz r6, 8(r5)
    cmplwi r6, 0
    beq+ none
    add r6, r5, r6
    lwz r14, 0(r6)
    cmplwi r14, 0
    beq none
    addi r15, r6, 4
    mtctr r14
next:
    addi r6, r6, 4
    lwz r7, 0(r6)
    add r7, r7, r5
    stw r7, 0(r6)
    bdnz next
    lis r5, 0x8000
    addi r5, r5, 0x34
    rlwinm r7, r15, 0, 0, 26
    stw r7, 0(r5)
    b run
none:
    li r14, 0
    li r15, 0
run:
    bl DBInit
    bl OSInit
    bl SysInit
    mr r3, r14
    mr r4, r15
    bl main
    b fn_8004FD38
}

asm void InitRegisters() {
    nofralloc
    lis r1, lbl_800AC1D8@h
    ori r1, r1, lbl_800AC1D8@l
    lis r2, lbl_8009EA20@h
    ori r2, r2, lbl_8009EA20@l
    lis r13, lbl_8009ADA0@h
    ori r13, r13, lbl_8009ADA0@l
    blr
}

#endif

static inline void CopyPart(void* to, const void* from, u32 size) {
    if (size && to != from) {
        fn_8000538C(to, from, size);
        CodeFlush(to, size);
    }
}

static inline void ClearPart(void* data, u32 size) {
    if (size) fn_80005298(data, 0, size);
}

void InitData() {
    const StartCopy* copy = gStartCopies;
    while (true) {
        if (copy->mSize == 0) break;
        CopyPart(copy->mTo, copy->mFrom, copy->mSize);
        copy++;
    }
    const StartClear* clear = gStartClears;
    while (true) {
        if (clear->mSize == 0) break;
        ClearPart(clear->mData, clear->mSize);
        clear++;
    }
}

#ifdef __MWERKS__

asm void InitHardware() {
    nofralloc
    mfmsr r0
    ori r0, r0, 0x2000
    mtmsr r0
    mflr r31
    bl OSInitPairedSingles
    bl OSInitCache
    mtlr r31
    blr
}

asm void CodeFlush(register void* code, register u32 size) {
    nofralloc
    lis r5, 0xFFFF
    ori r5, r5, 0xFFF1
    and r5, r5, code
    subf r3, r5, code
    add r4, size, r3
next:
    dcbst 0, r5
    sync
    icbi 0, r5
    addic r5, r5, 8
    addic. r4, r4, -8
    bge next
    isync
    blr
}

#endif
