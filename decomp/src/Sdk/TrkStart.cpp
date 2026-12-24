#include "Sdk/Trk.hpp"

#include "Sdk/TrkVectors.hpp"

extern const u8 lbl_80003344[];                  // the vectors as the debugger wants them (TrkVectors.cpp)
extern u8 lbl_800AE1D8[];                       // the top of the debugger's stack
extern const u32 lbl_80067458[15];              // where the processor's vectors lie

// Assembly in the game, and no C++ for it: the test runs know nothing of this one.
#ifdef __MWERKS__

asm void fn_8004CBE0() {
    nofralloc
    addi r1, r1, -4
    stw r3, 0(r1)
    lis r3, lbl_80092560@h
    ori r3, r3, lbl_80092560@l
    stmw r0, TrkRegisters.mGpr[0](r3)
    lwz r4, 0(r1)
    addi r1, r1, 4
    stw r1, TrkRegisters.mGpr[1](r3)
    stw r4, TrkRegisters.mGpr[3](r3)
    mflr r4
    stw r4, TrkRegisters.mLr(r3)
    stw r4, TrkRegisters.mPc(r3)
    mfcr r4
    stw r4, TrkRegisters.mCr(r3)
    mfmsr r4
    ori r3, r4, 0x8000
    xori r3, r3, 0x8000
    mtmsr r3
    mtspr SRR1, r4
    bl fn_8004CDD4
    lis r3, lbl_80092560@h
    ori r3, r3, lbl_80092560@l
    lmw r0, TrkRegisters.mGpr[0](r3)
    li r0, 0
    mtspr IABR, r0
    mtspr DABR, r0
    lis r1, lbl_800AE1D8@h
    ori r1, r1, lbl_800AE1D8@l
    mr r3, r5
    bl fn_8004D254
    cmpwi r3, 1
    bne start
    lwz r4, TrkRegisters.mLr(r3)
    mtlr r4
    lmw r0, TrkRegisters.mGpr[0](r3)
    blr
start:
    b fn_8004D14C
}

#endif

void fn_8004CC74() { fn_8004D380(); }

void* fn_8004CC94(void* address) { return reinterpret_cast<void*>((u32(address) & 0x3FFFFFFF) | 0x80000000); }

void fn_8004CCA0(u32 offset) {
    void* const to = fn_8004CC94(reinterpret_cast<void*>(offset));
    fn_80003320(to, lbl_80003344 + offset, 0x100);
    TrkFlushCache(to, 0x100);
}

void fn_8004CD00() {
    s32 i;
    const u32 wanted = *static_cast<const u32*>(fn_8004CC94(reinterpret_cast<void*>(0x44)));
    for (i = 0; i <= 14; i++) {
        if (wanted & (1 << i)) fn_8004CCA0(lbl_80067458[i]);
    }
}

s32 fn_8004CD94() {
    lbl_800924B8.mStopped = 1;
    lbl_800924B8.mMsr = TrkGetMsr();
    return 0;
}
