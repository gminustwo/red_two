#include "Sdk/PPCArch.hpp"

// Assembly in the game: C++ has no words for these registers. The bodies for clang are the compiler's own functions for them.
#ifdef __MWERKS__

asm u32 PPCMfmsr() {
    nofralloc
    mfmsr r3
    blr
}

asm void PPCMtmsr(register u32 value) {
    nofralloc
    mtmsr value
    blr
}

asm u32 PPCMfhid0() {
    nofralloc
    mfspr r3, HID0
    blr
}

asm u32 PPCMfl2cr() {
    nofralloc
    mfspr r3, L2CR
    blr
}

asm void PPCMtl2cr(register u32 value) {
    nofralloc
    mtspr L2CR, value
    blr
}

asm void PPCMtdec(register u32 value) {
    nofralloc
    mtdec value
    blr
}

asm void PPCSync() {
    nofralloc
    sc
    blr
}

asm void PPCHalt() {
    nofralloc
    sync
loop:
    nop
    li r3, 0
    nop
    b loop
}

asm u32 PPCMfhid2() {
    nofralloc
    mfspr r3, 920
    blr
}

asm void PPCMthid2(register u32 value) {
    nofralloc
    mtspr 920, value
    blr
}

asm u32 PPCMfwpar() {
    nofralloc
    sync
    mfspr r3, WPAR
    blr
}

asm void PPCMtwpar(register u32 value) {
    nofralloc
    mtspr WPAR, value
    blr
}

#else

u32 PPCMfmsr() { return __builtin_ppc_mfmsr(); }
void PPCMtmsr(u32 value) { __builtin_ppc_mtmsr(value); }
u32 PPCMfhid0() { return __builtin_ppc_mfspr(1008); }
u32 PPCMfl2cr() { return __builtin_ppc_mfspr(1017); }
void PPCMtl2cr(u32 value) { __builtin_ppc_mtspr(1017, value); }
void PPCMtdec(u32 value) { __builtin_ppc_mtspr(22, value); }
void PPCSync() { __builtin_ppc_sync(); }        // stands in for `sc`, which clang has no function for

void PPCHalt() {
    for (;;) __builtin_ppc_sync();
}

u32 PPCMfhid2() { return __builtin_ppc_mfspr(920); }
void PPCMthid2(u32 value) { __builtin_ppc_mtspr(920, value); }

u32 PPCMfwpar() {
    __builtin_ppc_sync();
    return __builtin_ppc_mfspr(921);
}

void PPCMtwpar(u32 value) { __builtin_ppc_mtspr(921, value); }

#endif
