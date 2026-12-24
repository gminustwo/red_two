#include "Sdk/TrkVectors.hpp"
#include "Sdk/Trk.hpp"
#include "Sdk/TrkState.hpp"

void* fn_80003320(void* to, const void* from, u32 size) {
    const u8* in = static_cast<const u8*>(from) - 1;
    u8* out = static_cast<u8*>(to) - 1;
    for (size++; --size;) *++out = *++in;
    return to;
}

// The vectors: assembly in the game. There is no C++ for them, so the test runs know nothing of these.
#ifdef __MWERKS__

// Keeps r2, r3 and r4 in the registers that are free for that, and turns the translation of addresses on.
#define VECTOR(number) \
    mtspr SPRG1, r2; \
    mtspr SPRG2, r3; \
    mtspr SPRG3, r4; \
    mfspr r2, SRR0; \
    mfspr r4, SRR1; \
    mfmsr r3; \
    ori r3, r3, 0x30; \
    mtspr SRR1, r3; \
    lis r3, TrkInterrupt@h; \
    ori r3, r3, TrkInterrupt@l; \
    mtspr SRR0, r3; \
    li r3, number; \
    rfi

// The registers that shadow r0 to r3 in these exceptions go away first.
#define MISS_VECTOR(number) \
    nofralloc; \
    mtspr SPRG1, r2; \
    mfcr r2; \
    mtspr SPRG2, r2; \
    mfmsr r2; \
    andis. r2, r2, 2; \
    beq normal; \
    mfmsr r2; \
    xoris r2, r2, 2; \
    sync; \
    mtmsr r2; \
    sync; \
    mtspr SPRG1, r2; \
normal: \
    mfspr r2, SPRG2; \
    mtcrf 0xFF, r2; \
    mfspr r2, SPRG1; \
    VECTOR(number)

asm void TrkVector0200() {
    nofralloc
    mtspr SPRG1, r2
    mfspr r2, SRR0
    icbi 0, r2
    mfdar r2
    dcbi 0, r2
    mfspr r2, SPRG1
    VECTOR(0x200)
}

asm void TrkVector0300() { nofralloc; VECTOR(0x300) }
asm void TrkVector0400() { nofralloc; VECTOR(0x400) }
asm void TrkVector0500() { nofralloc; VECTOR(0x500) }
asm void TrkVector0600() { nofralloc; VECTOR(0x600) }
asm void TrkVector0700() { nofralloc; VECTOR(0x700) }
asm void TrkVector0800() { nofralloc; VECTOR(0x800) }
asm void TrkVector0900() { nofralloc; VECTOR(0x900) }
asm void TrkVector0C00() { nofralloc; VECTOR(0xC00) }
asm void TrkVector0D00() { nofralloc; VECTOR(0xD00) }
asm void TrkVector0E00() { nofralloc; VECTOR(0xE00) }

asm void TrkVector0F00Far() { nofralloc; VECTOR(0xF00) }

asm void TrkVector0F00() {
    nofralloc
    b TrkVector0F00Far
    opword 0
    opword 0
    opword 0
    opword 0
    opword 0
    opword 0
    opword 0
    VECTOR(0xF20)
}

asm void TrkVector1000() { MISS_VECTOR(0x1000) }
asm void TrkVector1100() { MISS_VECTOR(0x1100) }
asm void TrkVector1200() { MISS_VECTOR(0x1200) }
asm void TrkVector1300() { nofralloc; VECTOR(0x1300) }
asm void TrkVector1400() { nofralloc; VECTOR(0x1400) }
asm void TrkVector1600() { nofralloc; VECTOR(0x1600) }
asm void TrkVector1700() { nofralloc; VECTOR(0x1700) }
asm void TrkVector1C00() { nofralloc; VECTOR(0x1C00) }
asm void TrkVector1D00() { nofralloc; VECTOR(0x1D00) }
asm void TrkVector1E00() { nofralloc; VECTOR(0x1E00) }
asm void TrkVector1F00() { nofralloc; VECTOR(0x1F00) }

#endif

void fn_80005278() { fn_8004CD00(); }
