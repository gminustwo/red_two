#include "Musyx/Reverb.hpp"

// The part of the larger reverb that runs for every 5 ms of sound. The code that sets one up lies before it in the program.

enum { kNumSamples = 160 };

static const f32 kRightGain = 0.6f;
static const f32 kMiddleGain = 0.3f;

#ifdef __MWERKS__

static const f64 kSignedZero = 4503601774854144.0;          // 0x43300000 80000000, to make floats of integers

// Two samples in each round; the results are rounded to the nearest.
asm void ReverbHiCrosstalk(register s32* left, register s32* right, register f32 other, register f32 own) {
    nofralloc
    stwu r1, -0x30(r1)
    stfd f14, 0x28(r1)
    lis r5, kSignedZero@ha
    lfd f0, kSignedZero@l(r5)
    lis r5, 0x4330
    stw r5, 8(r1)
    stw r5, 0x10(r1)
    stw r5, 0x18(r1)
    stw r5, 0x20(r1)
    ps_merge00 f3, f2, f1
    ps_merge00 f4, f1, f2
    lis r5, kRightGain@ha
    lfs f5, kRightGain@l(r5)
    li r5, 79
    mtctr r5
    li r10, -8
    li r11, -4
    ps_muls0 f4, f4, f5
    lwz r6, 0(r3)
    lwz r7, 0(r4)
    xoris r6, r6, 0x8000
    lwz r8, 4(r3)
    xoris r7, r7, 0x8000
    lwz r9, 4(r4)
    xoris r8, r8, 0x8000
    stw r6, 0xc(r1)
    xoris r9, r9, 0x8000
    stw r7, 0x14(r1)
    stw r8, 0x1c(r1)
    stw r9, 0x24(r1)
    lfd f5, 8(r1)
    lfd f6, 0x10(r1)
    fsubs f5, f5, f0
    lfd f7, 0x18(r1)
    fsubs f6, f6, f0
    lfd f8, 0x20(r1)
    fsubs f7, f7, f0
    fsubs f8, f8, f0
pair:
    ps_merge00 f9, f5, f6
    lwzu r6, 8(r3)
    ps_merge00 f10, f7, f8
    lwzu r7, 8(r4)
    xoris r6, r6, 0x8000
    lwz r8, 4(r3)
    ps_mul f11, f9, f3
    xoris r7, r7, 0x8000
    ps_mul f12, f9, f4
    lwz r9, 4(r4)
    ps_mul f13, f10, f3
    xoris r8, r8, 0x8000
    ps_mul f14, f10, f4
    stw r6, 0xc(r1)
    ps_sum0 f11, f11, f11, f11
    xoris r9, r9, 0x8000
    ps_sum0 f12, f12, f12, f12
    stw r7, 0x14(r1)
    ps_sum0 f13, f13, f13, f13
    stw r8, 0x1c(r1)
    ps_sum0 f14, f14, f14, f14
    stw r9, 0x24(r1)
    fctiw f11, f11
    lfd f5, 8(r1)
    fctiw f12, f12
    lfd f6, 0x10(r1)
    fctiw f13, f13
    fsubs f5, f5, f0
    fctiw f14, f14
    lfd f7, 0x18(r1)
    stfiwx f11, r10, r3
    fsubs f6, f6, f0
    stfiwx f12, r10, r4
    lfd f8, 0x20(r1)
    stfiwx f13, r11, r3
    fsubs f7, f7, f0
    stfiwx f14, r11, r4
    fsubs f8, f8, f0
    bdnz pair
    ps_merge00 f9, f5, f6
    addi r3, r3, 8
    ps_merge00 f10, f7, f8
    addi r4, r4, 8
    ps_mul f11, f9, f3
    ps_mul f12, f9, f4
    ps_mul f13, f10, f3
    ps_mul f14, f10, f4
    ps_sum0 f11, f11, f11, f11
    ps_sum0 f12, f12, f12, f12
    ps_sum0 f13, f13, f13, f13
    ps_sum0 f14, f14, f14, f14
    fctiw f11, f11
    fctiw f12, f12
    fctiw f13, f13
    fctiw f14, f14
    stfiwx f11, r10, r3
    stfiwx f12, r10, r4
    stfiwx f13, r11, r3
    stfiwx f14, r11, r4
    lfd f14, 0x28(r1)
    addi r1, r1, 0x30
    blr 
}

// The last sample is worked out behind the loop, as no other is loaded with it.
asm void ReverbHiChannel(register s32* samples, register ReverbHi* reverb, register s32 channel) {
    nofralloc
    stwu r1, -0xc0(r1)
    stmw r14, 8(r1)
    stfd f14, 0x60(r1)
    stfd f15, 0x68(r1)
    stfd f16, 0x70(r1)
    stfd f17, 0x78(r1)
    stfd f18, 0x80(r1)
    stfd f19, 0x88(r1)
    stfd f20, 0x90(r1)
    stfd f21, 0x98(r1)
    stfd f22, 0xa0(r1)
    stfd f23, 0xa8(r1)
    stfd f24, 0xb0(r1)
    stfd f25, 0xb8(r1)
    stw r5, 0x50(r1)
    stw r4, 0x54(r1)
    lis r31, kMiddleGain@ha
    lfs f6, kMiddleGain@l(r31)
    lis r31, kRightGain@ha
    lfs f9, kRightGain@l(r31)
    lis r31, kSignedZero@ha
    lfd f5, kSignedZero@l(r31)
    lfs f2, 0x168(r4)
    lfs f15, 0x1a0(r4)
    lfs f8, 0x19c(r4)
    fmuls f3, f8, f9
    fsubs f4, f9, f3
    slwi r30, r5, 1
    add r30, r30, r5
    mulli r31, r30, 0x14
    addi r29, r4, 0xb4
    add r29, r29, r31
    addi r27, r4, 0
    add r27, r27, r31
    slwi r31, r30, 2
    add r31, r31, r4
    lfs f22, 0x16c(r31)
    lfs f23, 0x170(r31)
    lfs f24, 0x174(r31)
    slwi r31, r5, 2
    add r31, r31, r4
    lfs f25, 0x190(r31)
    lwz r31, 0x1a4(r4)
    lis r30, 0x4330
    stw r30, 0x58(r1)
    addi r22, r31, -1
    slwi r22, r22, 2
    slwi r28, r5, 2
    add r28, r28, r4
    cmpwi cr7, r31, 0
    lwz r21, 0(r29)
    lwz r20, 4(r29)
    lwz r19, 0x14(r29)
    lwz r18, 0x18(r29)
    lwz r17, 0x28(r29)
    lwz r16, 0x2c(r29)
    lfs f16, 0x10(r29)
    lfs f17, 0x24(r29)
    lfs f18, 0x38(r29)
    lwz r25, 8(r29)
    lwz r24, 0x1c(r29)
    lwz r23, 0x30(r29)
    lwz r4, 0xc(r29)
    lwz r5, 0x20(r29)
    lwz r6, 0x34(r29)
    lwz r12, 0(r27)
    lwz r11, 4(r27)
    lwz r10, 0x14(r27)
    lwz r9, 0x18(r27)
    lwz r8, 0x28(r27)
    lwz r7, 0x2c(r27)
    lfs f19, 0x10(r27)
    lfs f20, 0x24(r27)
    lfs f21, 0x38(r27)
    lwz r15, 8(r27)
    lwz r14, 0x1c(r27)
    lwz r30, 0(r3)
    xoris r30, r30, 0x8000
    stw r30, 0x5c(r1)
    lfd f12, 0x58(r1)
    fsubs f12, f12, f5
    li r31, 0x9f
    mtctr r31
sample:
    fmr f13, f12
    beq cr7, noPredelay
    lwz r30, 0x1ac(r28)
    lwz r29, 0x1b8(r28)
    add r31, r22, r30
    addi r29, r29, 4
    lfs f13, -4(r29)
    cmpw r29, r31
    stfs f12, -4(r29)
    bne+ predelayKept
    mr r29, r30
predelayKept:
    stw r29, 0x1b8(r30)
noPredelay:
    fmadds f8, f22, f16, f13
    lwzu r29, 4(r3)
    fmadds f9, f23, f17, f13
    stfsx f8, r4, r21
    addi r21, r21, 4
    stfsx f9, r5, r19
    lfsx f14, r4, r20
    addi r20, r20, 4
    lfsx f17, r5, r18
    cmpw r21, r25
    cmpw cr1, r20, r25
    addi r19, r19, 4
    addi r18, r18, 4
    fmr f16, f14
    cmpw cr5, r19, r24
    fadds f14, f14, f17
    cmpw cr6, r18, r24
    bne+ combIn0Kept
    li r21, 0
combIn0Kept:
    fmadds f8, f24, f18, f13
    bne+ cr1, combOut0Kept
    li r20, 0
combOut0Kept:
    stfsx f8, r6, r17
    addi r17, r17, 4
    bne+ cr5, combIn1Kept
    li r19, 0
combIn1Kept:
    lfsx f18, r6, r16
    addi r16, r16, 4
    cmpw r17, r23
    bne+ cr6, combOut1Kept
    li r18, 0
combOut1Kept:
    fadds f14, f14, f18
    cmpw cr1, r16, r23
    lwz r26, 0xc(r27)
    fmadds f9, f2, f19, f14
    bne+ combIn2Kept
    li r17, 0
combIn2Kept:
    bne+ cr1, combOut2Kept
    li r16, 0
combOut2Kept:
    xoris r29, r29, 0x8000
    stfsx f9, r26, r12
    fnmsubs f14, f2, f9, f19
    addi r12, r12, 4
    lfsx f19, r26, r11
    cmpw cr5, r12, r15
    addi r11, r11, 4
    lwz r26, 0x20(r27)
    cmpw cr6, r11, r15
    fmadds f8, f2, f20, f14
    bne+ cr5, passIn0Kept
    li r12, 0
passIn0Kept:
    stw r29, 0x5c(r1)
    stfsx f8, r26, r10
    fnmsubs f14, f2, f8, f20
    addi r10, r10, 4
    bne+ cr6, passOut0Kept
    li r11, 0
passOut0Kept:
    lfsx f20, r26, r9
    cmpw r10, r14
    fmuls f14, f14, f6
    addi r9, r9, 4
    cmpw cr1, r9, r14
    lfd f10, 0x58(r1)
    fmadds f14, f15, f25, f14
    bne+ passIn1Kept
    li r10, 0
passIn1Kept:
    lwz r26, 0x34(r27)
    fmadds f9, f2, f21, f14
    fmr f25, f14
    bne+ cr1, passOut1Kept
    li r9, 0
passOut1Kept:
    stfsx f9, r26, r8
    fnmsubs f14, f2, f9, f21
    lwz r31, 0x30(r27)
    fmuls f8, f4, f12
    lfsx f21, r26, r7
    addi r8, r8, 4
    addi r7, r7, 4
    fmadds f14, f3, f14, f8
    cmpw cr5, r8, r31
    cmpw cr6, r7, r31
    fctiwz f14, f14
    bne+ cr5, passIn2Kept
    li r8, 0
passIn2Kept:
    bne+ cr6, passOut2Kept
    li r7, 0
passOut2Kept:
    li r31, -4
    fsubs f12, f10, f5
    stfiwx f14, r3, r31
    bdnz sample
    fmr f13, f12
    beq cr7, lastNoPredelay
    lwz r30, 0x1ac(r28)
    lwz r29, 0x1b8(r28)
    add r31, r22, r30
    addi r29, r29, 4
    lfs f13, -4(r29)
    cmpw r29, r31
    stfs f12, -4(r29)
    bne+ lastPredelayKept
    mr r29, r30
lastPredelayKept:
    stw r29, 0x1b8(r30)
lastNoPredelay:
    fmadds f8, f22, f16, f13
    fmadds f9, f23, f17, f13
    stfsx f8, r4, r21
    addi r21, r21, 4
    stfsx f9, r5, r19
    lfsx f14, r4, r20
    addi r20, r20, 4
    lfsx f17, r5, r18
    cmpw r21, r25
    cmpw cr1, r20, r25
    addi r19, r19, 4
    addi r18, r18, 4
    fmr f16, f14
    cmpw cr5, r19, r24
    fadds f14, f14, f17
    cmpw cr6, r18, r24
    bne+ lastCombIn0Kept
    li r21, 0
lastCombIn0Kept:
    fmadds f8, f24, f18, f13
    bne+ cr1, lastCombOut0Kept
    li r20, 0
lastCombOut0Kept:
    stfsx f8, r6, r17
    addi r17, r17, 4
    bne+ cr5, lastCombIn1Kept
    li r19, 0
lastCombIn1Kept:
    lfsx f18, r6, r16
    addi r16, r16, 4
    cmpw r17, r23
    bne+ cr6, lastCombOut1Kept
    li r18, 0
lastCombOut1Kept:
    fadds f14, f14, f18
    cmpw cr1, r16, r23
    lwz r26, 0xc(r27)
    fmadds f9, f2, f19, f14
    bne+ lastCombIn2Kept
    li r17, 0
lastCombIn2Kept:
    bne+ cr1, lastCombOut2Kept
    li r16, 0
lastCombOut2Kept:
    stfsx f9, r26, r12
    fnmsubs f14, f2, f9, f19
    addi r12, r12, 4
    lfsx f19, r26, r11
    cmpw cr5, r12, r15
    addi r11, r11, 4
    lwz r26, 0x20(r27)
    cmpw cr6, r11, r15
    fmadds f8, f2, f20, f14
    bne+ cr5, lastPassIn0Kept
    li r12, 0
lastPassIn0Kept:
    stfsx f8, r26, r10
    fnmsubs f14, f2, f8, f20
    addi r10, r10, 4
    bne+ cr6, lastPassOut0Kept
    li r11, 0
lastPassOut0Kept:
    lfsx f20, r26, r9
    cmpw r10, r14
    fmuls f14, f14, f6
    addi r9, r9, 4
    cmpw cr1, r9, r14
    fmadds f14, f15, f25, f14
    bne+ lastPassIn1Kept
    li r10, 0
lastPassIn1Kept:
    lwz r26, 0x34(r27)
    lwz r5, 0x50(r1)
    lwz r4, 0x54(r1)
    fmadds f9, f2, f21, f14
    fmr f25, f14
    bne+ cr1, lastPassOut1Kept
    li r9, 0
lastPassOut1Kept:
    stfsx f9, r26, r8
    fnmsubs f14, f2, f9, f21
    lwz r29, 0x30(r27)
    fmuls f8, f4, f12
    lfsx f21, r26, r7
    addi r8, r8, 4
    addi r7, r7, 4
    fmadds f14, f3, f14, f8
    cmpw cr5, r8, r29
    cmpw cr6, r7, r29
    fctiwz f14, f14
    bne+ cr5, lastPassIn2Kept
    li r8, 0
lastPassIn2Kept:
    bne+ cr6, lastPassOut2Kept
    li r7, 0
lastPassOut2Kept:
    slwi r30, r5, 1
    add r30, r30, r5
    mulli r31, r30, 0x14
    stfiwx f14, 0, r3
    addi r29, r4, 0xb4
    add r29, r29, r31
    stw r21, 0(r29)
    stw r20, 4(r29)
    stw r19, 0x14(r29)
    stw r18, 0x18(r29)
    stw r17, 0x28(r29)
    stw r16, 0x2c(r29)
    stfs f16, 0x10(r29)
    stfs f17, 0x24(r29)
    stfs f18, 0x38(r29)
    stw r12, 0(r27)
    stw r11, 4(r27)
    stw r10, 0x14(r27)
    stw r9, 0x18(r27)
    stw r8, 0x28(r27)
    stw r7, 0x2c(r27)
    stfs f19, 0x10(r27)
    stfs f20, 0x24(r27)
    stfs f21, 0x38(r27)
    slwi r31, r5, 2
    add r31, r31, r4
    stfs f25, 0x190(r31)
    lfd f14, 0x60(r1)
    lfd f15, 0x68(r1)
    lfd f16, 0x70(r1)
    lfd f17, 0x78(r1)
    lfd f18, 0x80(r1)
    lfd f19, 0x88(r1)
    lfd f20, 0x90(r1)
    lfd f21, 0x98(r1)
    lfd f22, 0xa0(r1)
    lfd f23, 0xa8(r1)
    lfd f24, 0xb0(r1)
    lfd f25, 0xb8(r1)
    lmw r14, 8(r1)
    addi r1, r1, 0xc0
    blr 
}

#else

void ReverbHiCrosstalk(s32* left, s32* right, f32 other, f32 own) {
    const f32 rightOther = other * kRightGain;
    const f32 rightOwn = own * kRightGain;
    for (s32 i = 0; i < kNumSamples; i++) {
        const f32 l = f32(left[i]);
        const f32 r = f32(right[i]);
        const f32 fromLeft = l * own;
        const f32 fromRight = r * other;
        const f32 toRightFromLeft = l * rightOther;
        const f32 toRightFromRight = r * rightOwn;
        __builtin_ppc_stfiw(reinterpret_cast<int*>(&left[i]), __builtin_ppc_fctiw(fromLeft + fromRight));
        __builtin_ppc_stfiw(reinterpret_cast<int*>(&right[i]), __builtin_ppc_fctiw(toRightFromLeft + toRightFromRight));
    }
}

static inline f32& At(f32* line, s32 offset) { return *reinterpret_cast<f32*>(reinterpret_cast<u8*>(line) + offset); }

static inline f32 Step(ReverbDelay& delay, f32 in) {
    At(delay.mLine, delay.mIn) = in;
    const f32 out = At(delay.mLine, delay.mOut);
    delay.mIn += 4;
    if (delay.mIn == delay.mBytes) delay.mIn = 0;
    delay.mOut += 4;
    if (delay.mOut == delay.mBytes) delay.mOut = 0;
    return out;
}

static inline f32 AllPass(ReverbDelay& delay, f32 in, f32 gain) {
    const f32 kept = gain * delay.mLast + in;
    const f32 out = delay.mLast - gain * kept;
    delay.mLast = Step(delay, kept);
    return out;
}

void ReverbHiChannel(s32* samples, ReverbHi* reverb, s32 channel) {
    ReverbDelay* const comb = reverb->mComb[channel];
    ReverbDelay* const allPass = reverb->mAllPass[channel];
    const f32* const combGain = reverb->mCombGain[channel];
    const f32 gain = reverb->mAllPassGain;
    const f32 wet = reverb->mLevel * kRightGain;
    const f32 dry = kRightGain - wet;
    f32 lowPass = reverb->mLowPass[channel];

    for (s32 n = 0; n < kNumSamples; n++) {
        const f32 in = f32(samples[n]);
        f32 late = in;
        if (reverb->mPreDelaySize != 0) {
            f32* const line = reverb->mPreDelayLine[channel];
            f32* at = reverb->mPreDelayAt[channel];
            late = *at;
            *at++ = in;
            if (at == line + reverb->mPreDelaySize - 1) at = line;
            // A mistake of the original: this should be reverb->mPreDelayAt[channel]. It writes 0x1B8 bytes into the
            // delay line instead, so the place never moves on, and the delay is one sample.
            *reinterpret_cast<f32**>(reinterpret_cast<u8*>(line) + 0x1B8) = at;
        }
        for (s32 i = 0; i < 3; i++) comb[i].mLast = Step(comb[i], combGain[i] * comb[i].mLast + late);
        f32 sum = comb[0].mLast + comb[1].mLast + comb[2].mLast;
        sum = AllPass(allPass[0], sum, gain);
        sum = AllPass(allPass[1], sum, gain) * kMiddleGain;
        sum = lowPass = reverb->mDamping * lowPass + sum;
        sum = AllPass(allPass[2], sum, gain);
        const f32 direct = dry * in;
        samples[n] = s32(wet * sum + direct);
    }
    reverb->mLowPass[channel] = lowPass;
}

#endif

void ReverbHiProcess(s32* left, s32* right, s32* surround, ReverbHi* reverb) {
    for (u8 channel = 0; channel < 3; channel++) {
        switch (channel) {
        case 0:
            if (reverb->mCrosstalk != 0.0f) {
                const f32 other = 0.5f * reverb->mCrosstalk;
                ReverbHiCrosstalk(left, right, other, 1.0f - other);
            }
            ReverbHiChannel(left, reverb, 0);
            break;
        case 1: ReverbHiChannel(right, reverb, 1); break;
        case 2: ReverbHiChannel(surround, reverb, 2); break;
        }
    }
}
