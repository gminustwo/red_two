#include "System/Runtime.hpp"

// What the compiler calls for arithmetic the processor doesn't have. All of it is assembly in the game; the test runs
// check the C++ further down against it, never the assembly itself.

extern const f64 gUnsignedLimits[3] = {0.0, 4294967296.0, 2147483648.0};

#ifdef __MWERKS__

asm u32 fn_8004F5DC(f64 x) {
    nofralloc
    stwu r1, -0x10(r1)
    lis r4, gUnsignedLimits@h
    ori r4, r4, gUnsignedLimits@l
    li r3, 0
    lfd f0, 0(r4)
    lfd f3, 8(r4)
    lfd f4, 0x10(r4)
    fcmpu cr0, f1, f0
    fcmpu cr6, f1, f3
    blt done
    addi r3, r3, -1
    bge cr6, done
    fcmpu cr7, f1, f4
    fmr f2, f1
    blt cr7, small
    fsub f2, f1, f4
small:
    fctiwz f2, f2
    stfd f2, 8(r1)
    lwz r3, 0xc(r1)
    blt cr7, done
    addis r3, r3, 0x8000
done:
    addi r1, r1, 0x10
    blr
}

// a / b: the quotient grows from the right into the register pair that a leaves on the left
asm u64 fn_8004F638(u64 a, u64 b) {
    nofralloc
    cmpwi r3, 0
    cntlzw r0, r3
    cntlzw r9, r4
    bne aCounted
    addi r0, r9, 0x20
aCounted:
    cmpwi r5, 0
    cntlzw r9, r5
    cntlzw r10, r6
    bne bCounted
    addi r9, r10, 0x20
bCounted:
    cmpw r0, r9
    subfic r10, r0, 0x40
    bgt zero
    addi r9, r9, 1
    subfic r9, r9, 0x40
    add r0, r0, r9
    subf r9, r9, r10
    mtctr r9
    cmpwi r9, 0x20
    addi r7, r9, -0x20
    blt under32
    srw r8, r3, r7
    li r7, 0
    b restSet
under32:
    srw r8, r4, r9
    subfic r7, r9, 0x20
    slw r7, r3, r7
    or r8, r8, r7
    srw r7, r3, r9
restSet:
    cmpwi r0, 0x20
    addic r9, r0, -0x20
    blt under32Left
    slw r3, r4, r9
    li r4, 0
    b quotientSet
under32Left:
    slw r3, r3, r0
    subfic r9, r0, 0x20
    srw r9, r4, r9
    or r3, r3, r9
    slw r4, r4, r0
quotientSet:
    li r10, -1
    addic r7, r7, 0
nextBit:
    adde r4, r4, r4
    adde r3, r3, r3
    adde r8, r8, r8
    adde r7, r7, r7
    subfc r0, r6, r8
    subfe. r9, r5, r7
    blt keepRest
    mr r8, r0
    mr r7, r9
    addic r0, r10, 1
keepRest:
    bdnz nextBit
    adde r4, r4, r4
    adde r3, r3, r3
    blr
zero:
    li r4, 0
    li r3, 0
    blr
}

asm s64 fn_8004F724(s64 a, s64 b) {
    nofralloc
    stwu r1, -0x10(r1)
    rlwinm. r9, r3, 0, 0, 0
    beq aPositive
    subfic r4, r4, 0
    subfze r3, r3
aPositive:
    stw r9, 8(r1)
    rlwinm. r9, r5, 0, 0, 0
    beq bPositive
    subfic r6, r6, 0
    subfze r5, r5
bPositive:
    stw r9, 0xc(r1)
    cmpwi r3, 0
    cntlzw r0, r3
    cntlzw r9, r4
    bne aCounted
    addi r0, r9, 0x20
aCounted:
    cmpwi r5, 0
    cntlzw r9, r5
    cntlzw r10, r6
    bne bCounted
    addi r9, r10, 0x20
bCounted:
    cmpw r0, r9
    subfic r10, r0, 0x40
    bgt zero
    addi r9, r9, 1
    subfic r9, r9, 0x40
    add r0, r0, r9
    subf r9, r9, r10
    mtctr r9
    cmpwi r9, 0x20
    addi r7, r9, -0x20
    blt under32
    srw r8, r3, r7
    li r7, 0
    b restSet
under32:
    srw r8, r4, r9
    subfic r7, r9, 0x20
    slw r7, r3, r7
    or r8, r8, r7
    srw r7, r3, r9
restSet:
    cmpwi r0, 0x20
    addic r9, r0, -0x20
    blt under32Left
    slw r3, r4, r9
    li r4, 0
    b quotientSet
under32Left:
    slw r3, r3, r0
    subfic r9, r0, 0x20
    srw r9, r4, r9
    or r3, r3, r9
    slw r4, r4, r0
quotientSet:
    li r10, -1
    addic r7, r7, 0
nextBit:
    adde r4, r4, r4
    adde r3, r3, r3
    adde r8, r8, r8
    adde r7, r7, r7
    subfc r0, r6, r8
    subfe. r9, r5, r7
    blt keepRest
    mr r8, r0
    mr r7, r9
    addic r0, r10, 1
keepRest:
    bdnz nextBit
    adde r4, r4, r4
    adde r3, r3, r3
    lwz r9, 8(r1)
    lwz r10, 0xc(r1)
    xor. r7, r9, r10
    beq sameSign
    cmpwi r9, 0
    subfic r4, r4, 0
    subfze r3, r3
sameSign:
    b done
zero:
    li r4, 0
    li r3, 0
done:
    addi r1, r1, 0x10
    blr
}

asm u64 fn_8004F85C(u64 a, u64 b) {
    nofralloc
    cmpwi r3, 0
    cntlzw r0, r3
    cntlzw r9, r4
    bne aCounted
    addi r0, r9, 0x20
aCounted:
    cmpwi r5, 0
    cntlzw r9, r5
    cntlzw r10, r6
    bne bCounted
    addi r9, r10, 0x20
bCounted:
    cmpw r0, r9
    subfic r10, r0, 0x40
    bgt small
    addi r9, r9, 1
    subfic r9, r9, 0x40
    add r0, r0, r9
    subf r9, r9, r10
    mtctr r9
    cmpwi r9, 0x20
    addi r7, r9, -0x20
    blt under32
    srw r8, r3, r7
    li r7, 0
    b restSet
under32:
    srw r8, r4, r9
    subfic r7, r9, 0x20
    slw r7, r3, r7
    or r8, r8, r7
    srw r7, r3, r9
restSet:
    cmpwi r0, 0x20
    addic r9, r0, -0x20
    blt under32Left
    slw r3, r4, r9
    li r4, 0
    b quotientSet
under32Left:
    slw r3, r3, r0
    subfic r9, r0, 0x20
    srw r9, r4, r9
    or r3, r3, r9
    slw r4, r4, r0
quotientSet:
    li r10, -1
    addic r7, r7, 0
nextBit:
    adde r4, r4, r4
    adde r3, r3, r3
    adde r8, r8, r8
    adde r7, r7, r7
    subfc r0, r6, r8
    subfe. r9, r5, r7
    blt keepRest
    mr r8, r0
    mr r7, r9
    addic r0, r10, 1
keepRest:
    bdnz nextBit
    mr r4, r8
    mr r3, r7
    blr
small:
    blr
}

asm s64 fn_8004F940(s64 a, s64 b) {
    nofralloc
    cmpwi cr7, r3, 0
    bge cr7, aPositive
    subfic r4, r4, 0
    subfze r3, r3
aPositive:
    cmpwi r5, 0
    bge bPositive
    subfic r6, r6, 0
    subfze r5, r5
bPositive:
    cmpwi r3, 0
    cntlzw r0, r3
    cntlzw r9, r4
    bne aCounted
    addi r0, r9, 0x20
aCounted:
    cmpwi r5, 0
    cntlzw r9, r5
    cntlzw r10, r6
    bne bCounted
    addi r9, r10, 0x20
bCounted:
    cmpw r0, r9
    subfic r10, r0, 0x40
    bgt small
    addi r9, r9, 1
    subfic r9, r9, 0x40
    add r0, r0, r9
    subf r9, r9, r10
    mtctr r9
    cmpwi r9, 0x20
    addi r7, r9, -0x20
    blt under32
    srw r8, r3, r7
    li r7, 0
    b restSet
under32:
    srw r8, r4, r9
    subfic r7, r9, 0x20
    slw r7, r3, r7
    or r8, r8, r7
    srw r7, r3, r9
restSet:
    cmpwi r0, 0x20
    addic r9, r0, -0x20
    blt under32Left
    slw r3, r4, r9
    li r4, 0
    b quotientSet
under32Left:
    slw r3, r3, r0
    subfic r9, r0, 0x20
    srw r9, r4, r9
    or r3, r3, r9
    slw r4, r4, r0
quotientSet:
    li r10, -1
    addic r7, r7, 0
nextBit:
    adde r4, r4, r4
    adde r3, r3, r3
    adde r8, r8, r8
    adde r7, r7, r7
    subfc r0, r6, r8
    subfe. r9, r5, r7
    blt keepRest
    mr r8, r0
    mr r7, r9
    addic r0, r10, 1
keepRest:
    bdnz nextBit
    mr r4, r8
    mr r3, r7
small:
    bge cr7, done
    subfic r4, r4, 0
    subfze r3, r3
done:
    blr
}

asm u64 fn_8004FA4C(u64 x, s32 by) {
    nofralloc
    subfic r8, r5, 0x20
    addic r9, r5, -0x20
    slw r3, r3, r5
    srw r10, r4, r8
    or r3, r3, r10
    slw r10, r4, r9
    or r3, r3, r10
    slw r4, r4, r5
    blr
}

asm u64 fn_8004FA70(u64 x, s32 by) {
    nofralloc
    subfic r8, r5, 0x20
    addic r9, r5, -0x20
    srw r4, r4, r5
    slw r10, r3, r8
    or r4, r4, r10
    srw r10, r3, r9
    or r4, r4, r10
    srw r3, r3, r5
    blr
}

asm s64 fn_8004FA94(s64 x, s32 by) {
    nofralloc
    subfic r8, r5, 0x20
    addic. r9, r5, -0x20
    srw r4, r4, r5
    slw r10, r3, r8
    or r4, r4, r10
    sraw r10, r3, r9
    ble lowDone
    or r4, r4, r10
lowDone:
    sraw r3, r3, r5
    blr
}

asm f32 fn_8004FABC(s64 x) {
    nofralloc
    stwu r1, -0x10(r1)
    rlwinm. r5, r3, 0, 0, 0
    beq positive
    subfic r4, r4, 0
    subfze r3, r3
positive:
    or. r7, r3, r4
    li r6, 0
    beq done
    cntlzw r7, r3
    cntlzw r8, r4
    rlwinm r9, r7, 0x1a, 0, 4
    srawi r9, r9, 0x1f
    and r9, r9, r8
    add r7, r7, r9
    subfic r8, r7, 0x20
    addic r9, r7, -0x20
    slw r3, r3, r7
    srw r10, r4, r8
    or r3, r3, r10
    slw r10, r4, r9
    or r3, r3, r10
    slw r4, r4, r7
    subf r6, r7, r6
    clrlwi r7, r4, 0x15
    cmpwi r7, 0x400
    addi r6, r6, 0x43e
    blt rounded
    bgt roundUp
    rlwinm. r7, r4, 0, 0x14, 0x14
    beq rounded
roundUp:
    addic r4, r4, 0x800
    addze r3, r3
    addze r6, r6
rounded:
    rotlwi r4, r4, 0x15
    rlwimi r4, r3, 0x15, 0, 0xa
    rlwinm r3, r3, 0x15, 0xc, 0x1f
    slwi r6, r6, 0x14
    or r3, r6, r3
    or r3, r5, r3
done:
    stw r3, 8(r1)
    stw r4, 0xc(r1)
    lfd f1, 8(r1)
    frsp f1, f1
    addi r1, r1, 0x10
    blr
}

asm s64 fn_8004FB70(f64 x) {
    nofralloc
    stwu r1, -0x10(r1)
    stfd f1, 8(r1)
    lwz r3, 8(r1)
    lwz r4, 0xc(r1)
    rlwinm r5, r3, 0xc, 0x15, 0x1f
    cmplwi r5, 0x3ff
    bge atLeastOne
    li r3, 0
    li r4, 0
    b done
atLeastOne:
    mr r6, r3
    clrlwi r3, r3, 0xc
    oris r3, r3, 0x10
    addi r5, r5, -0x433
    cmpwi r5, 0
    bge left
    neg r5, r5
    subfic r8, r5, 0x20
    addic r9, r5, -0x20
    srw r4, r4, r5
    slw r10, r3, r8
    or r4, r4, r10
    srw r10, r3, r9
    or r4, r4, r10
    srw r3, r3, r5
    b sign
left:
    cmpwi r5, 0xa
    ble+ fits
    rlwinm. r6, r6, 0, 0, 0
    beq tooBig
    lis r3, 0x8000
    li r4, 0
    b done
tooBig:
    lis r3, 0x7fff
    ori r3, r3, 0xffff
    li r4, -1
    b done
fits:
    subfic r8, r5, 0x20
    addic r9, r5, -0x20
    slw r3, r3, r5
    srw r10, r4, r8
    or r3, r3, r10
    slw r10, r4, r9
    or r3, r3, r10
    slw r4, r4, r5
sign:
    rlwinm. r6, r6, 0, 0, 0
    beq done
    subfic r4, r4, 0
    subfze r3, r3
done:
    addi r1, r1, 0x10
    blr
}

#else

u32 fn_8004F5DC(f64 x) {
    if (x < gUnsignedLimits[0]) return 0;
    if (!(x < gUnsignedLimits[1])) return 0xFFFFFFFF;    // also what is no number
    if (x < gUnsignedLimits[2]) return s32(x);
    return s32(x - gUnsignedLimits[2]) + 0x80000000;
}

// Shifts as the processor does them: 32 to 63 leave nothing
static u32 Left(u32 x, u32 by) { return by & 0x20 ? 0 : x << (by & 0x1F); }
static u32 Right(u32 x, u32 by) { return by & 0x20 ? 0 : x >> (by & 0x1F); }
static s32 RightSigned(s32 x, u32 by) { return x >> (by & 0x20 ? 0x1F : by & 0x1F); }
static u64 Pair(u32 high, u32 low) { return u64(high) << 32 | low; }

static s32 LeadingZeros(u64 x) {
    s32 count = 0;
    while (count < 64 && !(x >> 63)) {
        x <<= 1;
        count++;
    }
    return count;
}

// a / b, and what is left. For b = 0 the quotient is ones and the rest all of a.
static u64 Divide(u64 a, u64 b, u64* rest) {
    const s32 bits = LeadingZeros(b) - LeadingZeros(a) + 1;
    *rest = a;
    if (bits <= 0) return 0;

    u64 left = bits < 64 ? a >> bits : 0;
    u64 quotient = bits <= 64 ? a << (64 - bits) : 0;
    u32 bit = 0;
    for (s32 i = 0; i < bits; i++) {
        left = left << 1 | quotient >> 63;
        quotient = quotient << 1 | bit;
        bit = left >= b;
        if (bit) left -= b;
    }
    *rest = left;
    return quotient << 1 | bit;
}

u64 fn_8004F638(u64 a, u64 b) {
    u64 rest;
    return Divide(a, b, &rest);
}

s64 fn_8004F724(s64 a, s64 b) {
    u64 rest;
    const u64 quotient = Divide(a < 0 ? -u64(a) : a, b < 0 ? -u64(b) : b, &rest);
    return (a < 0) != (b < 0) ? -quotient : quotient;
}

u64 fn_8004F85C(u64 a, u64 b) {
    u64 rest;
    Divide(a, b, &rest);
    return rest;
}

s64 fn_8004F940(s64 a, s64 b) {
    u64 rest;
    Divide(a < 0 ? -u64(a) : a, b < 0 ? -u64(b) : b, &rest);
    return a < 0 ? -rest : rest;
}

u64 fn_8004FA4C(u64 x, s32 by) {
    const u32 high = x >> 32;
    const u32 low = x;
    return Pair(Left(high, by) | Right(low, 32 - by) | Left(low, by - 32), Left(low, by));
}

u64 fn_8004FA70(u64 x, s32 by) {
    const u32 high = x >> 32;
    const u32 low = x;
    return Pair(Right(high, by), Right(low, by) | Left(high, 32 - by) | Right(high, by - 32));
}

s64 fn_8004FA94(s64 x, s32 by) {
    const s32 high = x >> 32;
    u32 low = Right(x, by) | Left(high, 32 - by);
    if (by > 32) low |= RightSigned(high, by - 32);
    return Pair(RightSigned(high, by), low);
}

union DoubleBits {
    f64 mValue;
    u64 mBits;
};

// To a double by hand, half to even, and from there to a float
f32 fn_8004FABC(s64 x) {
    DoubleBits result;
    result.mBits = 0;
    if (x != 0) {
        u64 number = x < 0 ? -u64(x) : x;
        const s32 zeros = LeadingZeros(number);
        u32 exponent = 0x3FF + 63 - zeros;
        number <<= zeros;
        const u32 lost = number & 0x7FF;
        if (lost > 0x400 || (lost == 0x400 && (number & 0x800))) {
            number += 0x800;
            if (number < 0x800) exponent++;
        }
        result.mBits = u64(x) & 1ULL << 63 | u64(exponent) << 52 | (number >> 11 & 0xFFFFFFFFFFFFFULL);
    }
    return result.mValue;
}

s64 fn_8004FB70(f64 x) {
    DoubleBits number;
    number.mValue = x;
    const bool negative = number.mBits >> 63;
    const u32 exponent = number.mBits >> 52 & 0x7FF;
    if (exponent < 0x3FF) return 0;

    const s32 by = exponent - (0x3FF + 52);
    u64 result = (number.mBits & 0xFFFFFFFFFFFFFULL) | 1ULL << 52;
    if (by > 10) return negative ? 1ULL << 63 : ~0ULL >> 1;
    if (by < 0) {
        result >>= -by;
    } else {
        result <<= by;
    }
    return negative ? -result : result;
}

#endif
