#pragma once

#include "Sdk/THP.hpp"

// The THP decoder's inverse cosine transform (AAN's, with the scales in the quantizers), for the functions that unpack a row
// of macroblocks: a block of coefficients in, 8 by 8 pixels of the locked cache out. There the lines are tiles of 8 by 4.
// Transform writes the upper half of 16 lines, TransformLow the lower half. In the game they are inline functions in
// assembly; the test runs compare the C++ below, not that.

#ifdef __MWERKS__

static f32 gThpWork[64];        // 80092C00, between the two passes; this compiler needs to know it as the file's own

static inline void Transform(register const s16* in, register u32 x) {
    register const s16* from = in;
    register f32* work;
    register u8* plane;
    register u32 upper, lower;
    register const f32* quantizer;
    register u32 top, high, middle, bottom, low, width;
    register f32 sqrt2 = 1.41421356f;
    register f32 c2 = 1.847759f;
    register f32 c3 = 1.08239220f;
    register f32 c4 = -2.61312593f;
    register f32 bias = 1024.0f;
    register f32 t13, t12, t11, t10, t9, t8, t7, t6, t5, t4, t3, t2, t1, t0;
    quantizer = gThpQuantizer;
    work = gThpWork - 2;
    asm {
        li low, 8
        mtctr low
    head:
        psq_l t7, 0(from), 0, 5
        psq_l t6, 0(quantizer), 0, 0
        lwz high, 0xc(from)
        lwz low, 8(from)
        ps_mul t7, t7, t6
        lwz middle, 4(from)
    loaded:
        or. high, high, low
        lhz low, 2(from)
        bne full
        ps_merge00 t4, t7, t7
        cmpwi middle, 0
        psq_st t4, 8(work), 0, 0
        bne two
        psq_st t4, 0x10(work), 0, 0
        cmpwi low, 0
        psq_st t4, 0x18(work), 0, 0
        bne one
        addi quantizer, quantizer, 0x20
        psq_stu t4, 0x20(work), 0, 0
        addi from, from, 0x10
        bdnz head
        b done
    one:
        addi from, from, 0x10
        ps_msub t13, t7, c2, t7
        addi quantizer, quantizer, 0x20
        ps_merge00 t2, t7, t7
        lwz middle, 4(from)
        ps_sub t1, c2, c3
        ps_msub t12, t7, sqrt2, t13
        ps_merge11 t10, t7, t13
        psq_l t6, 0(quantizer), 0, 0
        ps_nmsub t11, t7, t1, t12
        ps_add t8, t2, t10
        psq_l t7, 0(from), 0, 5
        ps_merge11 t9, t12, t11
        ps_sub t10, t2, t10
        lwz high, 0xc(from)
        ps_add t3, t2, t9
        lwz low, 8(from)
        ps_sub t9, t2, t9
        psq_stu t8, 8(work), 0, 0
        ps_merge10 t9, t9, t9
        psq_stu t3, 8(work), 0, 0
        ps_merge10 t10, t10, t10
        psq_stu t9, 8(work), 0, 0
        ps_mul t7, t7, t6
        psq_stu t10, 8(work), 0, 0
        bdnz loaded
        b done
    two:
        psq_l t1, 4(from), 0, 5
        psq_l t2, 8(quantizer), 0, 0
        addi from, from, 0x10
        ps_mul t1, t1, t2
        addi quantizer, quantizer, 0x20
        ps_sub t12, t7, t1
        ps_add t13, t7, t1
        lwz high, 0xc(from)
        ps_madd t11, t1, sqrt2, t12
        ps_nmsub t10, t1, sqrt2, t13
        ps_mul t3, t12, c2
        ps_merge00 t11, t13, t11
        lwz low, 8(from)
        ps_nmsub t9, t1, c4, t3
        ps_merge00 t10, t10, t12
        lwz middle, 4(from)
        ps_sub t9, t9, t13
        ps_nmsub t8, t7, c3, t3
        ps_merge11 t13, t13, t9
        ps_msub t3, t12, sqrt2, t9
        psq_l t7, 0(from), 0, 5
        ps_add t2, t11, t13
        ps_sub t8, t8, t3
        psq_l t6, 0(quantizer), 0, 0
        ps_merge11 t12, t3, t8
        ps_sub t11, t11, t13
        psq_stu t2, 8(work), 0, 0
        ps_add t4, t10, t12
        ps_sub t1, t10, t12
        psq_stu t4, 8(work), 0, 0
        ps_merge10 t1, t1, t1
        ps_merge10 t11, t11, t11
        psq_stu t1, 8(work), 0, 0
        ps_mul t7, t7, t6
        psq_stu t11, 8(work), 0, 0
        bdnz loaded
        b done
    full:
        psq_l t2, 4(from), 0, 5
        psq_l t10, 8(quantizer), 0, 0
        ps_mul t2, t2, t10
        psq_l t13, 8(from), 0, 5
        psq_l t9, 0x10(quantizer), 0, 0
        ps_merge01 t4, t7, t2
        psq_l t12, 0xc(from), 0, 5
        ps_merge01 t1, t2, t7
        psq_l t8, 0x18(quantizer), 0, 0
        addi from, from, 0x10
        ps_madd t11, t13, t9, t4
        ps_nmsub t10, t13, t9, t4
        ps_madd t9, t12, t8, t1
        ps_nmsub t8, t12, t8, t1
        addi quantizer, quantizer, 0x20
        ps_add t4, t11, t9
        ps_sub t12, t11, t9
        ps_msub t13, t8, sqrt2, t9
        lwz high, 0xc(from)
        ps_sub t3, t8, t10
        ps_add t1, t10, t13
        ps_sub t13, t10, t13
        ps_mul t3, t3, c2
        lwz low, 8(from)
        ps_merge00 t1, t4, t1
        ps_nmsub t9, t10, c4, t3
        ps_msub t11, t8, c3, t3
        lwz middle, 4(from)
        ps_sub t9, t9, t4
        ps_merge00 t13, t13, t12
        ps_madd t10, t12, sqrt2, t9
        ps_merge11 t8, t4, t9
        psq_l t7, 0(from), 0, 5
        ps_sub t11, t11, t10
        ps_add t12, t1, t8
        psq_l t6, 0(quantizer), 0, 0
        ps_merge11 t11, t10, t11
        ps_sub t4, t1, t8
        ps_mul t7, t7, t6
        ps_add t10, t13, t11
        ps_sub t9, t13, t11
        ps_merge10 t10, t10, t10
        psq_stu t12, 8(work), 0, 0
        ps_merge10 t4, t4, t4
        psq_stu t9, 8(work), 0, 0
        psq_stu t10, 8(work), 0, 0
        psq_stu t4, 8(work), 0, 0
        bdnz loaded
    done:
    }
    plane = gThpPlane;
    work = gThpWork;
    width = gThpWidth;
    asm {
        psq_l t7, 0(work), 0, 0
        slwi x, x, 2
        psq_l t6, 0x80(work), 0, 0
        slwi lower, width, 2
        psq_l t5, 0x40(work), 0, 0
        mr upper, x
        ps_add t9, t7, t6
        psq_l t4, 0xc0(work), 0, 0
        ps_sub t3, t7, t6
        add lower, upper, lower
        ps_add t9, t9, bias
        li low, 3
        ps_add t8, t5, t4
        add top, plane, upper
        ps_sub t2, t5, t4
        ps_add t4, t9, t8
        add bottom, plane, lower
        ps_add t3, t3, bias
        mtctr low
    next:
        psq_l t11, 0x20(work), 0, 0
        ps_msub t2, t2, sqrt2, t8
        psq_l t10, 0x60(work), 0, 0
        ps_sub t12, t9, t8
        ps_add t1, t3, t2
        psq_l t9, 0xa0(work), 0, 0
        ps_sub t13, t3, t2
        psq_l t8, 0xe0(work), 0, 0
        ps_add t3, t9, t10
        ps_sub t9, t9, t10
        addi work, work, 8
        ps_add t2, t11, t8
        ps_sub t11, t11, t8
        psq_l t7, 0(work), 0, 0
        ps_add t8, t2, t3
        ps_sub t10, t2, t3
        ps_add t3, t9, t11
        psq_l t6, 0x80(work), 0, 0
        ps_add t2, t4, t8
        ps_mul t3, t3, c2
        psq_l t5, 0x40(work), 0, 0
        ps_sub t0, t4, t8
        ps_madd t9, t9, c4, t3
        psq_l t4, 0xc0(work), 0, 0
        ps_sub t9, t9, t8
        addi upper, upper, 2
        psq_st t2, 0(top), 0, 6
        ps_msub t11, t11, c3, t3
        ps_add t2, t1, t9
        ps_msub t10, t10, sqrt2, t9
        ps_sub t1, t1, t9
        psq_st t2, 8(top), 0, 6
        ps_add t3, t13, t10
        ps_add t11, t11, t10
        psq_st t3, 0x10(top), 0, 6
        addi lower, lower, 2
        ps_sub t2, t12, t11
        ps_add t3, t12, t11
        psq_st t2, 0x18(top), 0, 6
        ps_sub t2, t13, t10
        ps_add t9, t7, t6
        psq_st t3, 0(bottom), 0, 6
        ps_sub t3, t7, t6
        ps_add t9, t9, bias
        psq_st t2, 8(bottom), 0, 6
        ps_add t8, t5, t4
        ps_sub t2, t5, t4
        psq_st t1, 0x10(bottom), 0, 6
        add top, plane, upper
        ps_add t4, t9, t8
        psq_st t0, 0x18(bottom), 0, 6
        ps_add t3, t3, bias
        add bottom, plane, lower
        bdnz next
        psq_l t11, 0x20(work), 0, 0
        ps_msub t2, t2, sqrt2, t8
        psq_l t10, 0x60(work), 0, 0
        ps_sub t12, t9, t8
        ps_add t1, t3, t2
        psq_l t9, 0xa0(work), 0, 0
        ps_sub t13, t3, t2
        psq_l t8, 0xe0(work), 0, 0
        ps_add t3, t9, t10
        ps_sub t9, t9, t10
        ps_add t2, t11, t8
        ps_sub t11, t11, t8
        ps_add t8, t2, t3
        ps_sub t10, t2, t3
        ps_add t3, t9, t11
        ps_add t2, t4, t8
        ps_mul t3, t3, c2
        ps_sub t0, t4, t8
        ps_madd t9, t9, c4, t3
        psq_st t2, 0(top), 0, 6
        ps_sub t9, t9, t8
        ps_msub t11, t11, c3, t3
        psq_st t0, 0x18(bottom), 0, 6
        ps_add t2, t1, t9
        ps_msub t10, t10, sqrt2, t9
        ps_sub t1, t1, t9
        psq_st t2, 8(top), 0, 6
        ps_add t3, t13, t10
        ps_add t11, t11, t10
        psq_st t1, 0x10(bottom), 0, 6
        psq_st t3, 0x10(top), 0, 6
        ps_sub t2, t12, t11
        ps_add t3, t12, t11
        psq_st t2, 0x18(top), 0, 6
        ps_sub t2, t13, t10
        psq_st t3, 0(bottom), 0, 6
        psq_st t2, 8(bottom), 0, 6
    }
}

static inline void TransformLow(register const s16* in, register u32 x) {
    register f32* work;
    register u8* plane;
    register u32 upper, lower;
    register const f32* quantizer;
    register u32 top, high, middle, bottom, low, width;
    register f32 sqrt2 = 1.41421356f;
    register f32 c2 = 1.847759f;
    register f32 c3 = 1.08239220f;
    register f32 c4 = -2.61312593f;
    register f32 bias = 1024.0f;
    register f32 t13, t12, t11, t10, t9, t8, t7, t6, t5, t4, t3, t2, t1, t0;
    quantizer = gThpQuantizer;
    work = gThpWork - 2;
    asm {
        li bottom, 8
        mtctr bottom
    head:
        psq_l t7, 0(in), 0, 5
        psq_l t6, 0(quantizer), 0, 0
        lwz high, 0xc(in)
        lwz low, 8(in)
        ps_mul t7, t7, t6
        lwz middle, 4(in)
        lhz bottom, 2(in)
        or high, high, low
    loaded:
        cmpwi high, 0
        bne full
        ps_merge00 t4, t7, t7
        cmpwi middle, 0
        psq_st t4, 8(work), 0, 0
        bne two
        psq_st t4, 0x10(work), 0, 0
        cmpwi bottom, 0
        psq_st t4, 0x18(work), 0, 0
        bne one
        addi quantizer, quantizer, 0x20
        psq_stu t4, 0x20(work), 0, 0
        addi in, in, 0x10
        bdnz head
        b done
    one:
        ps_msub t13, t7, c2, t7
        addi in, in, 0x10
        ps_merge00 t2, t7, t7
        addi quantizer, quantizer, 0x20
        ps_sub t1, c2, c3
        lwz middle, 4(in)
        ps_msub t12, t7, sqrt2, t13
        lhz bottom, 2(in)
        ps_merge11 t10, t7, t13
        psq_l t6, 0(quantizer), 0, 0
        ps_nmsub t11, t7, t1, t12
        ps_add t8, t2, t10
        psq_l t7, 0(in), 0, 5
        ps_merge11 t9, t12, t11
        ps_sub t10, t2, t10
        lwz high, 0xc(in)
        ps_add t3, t2, t9
        lwz low, 8(in)
        ps_sub t9, t2, t9
        psq_stu t8, 8(work), 0, 0
        ps_merge10 t9, t9, t9
        psq_stu t3, 8(work), 0, 0
        ps_merge10 t10, t10, t10
        or high, high, low
        psq_stu t9, 8(work), 0, 0
        ps_mul t7, t7, t6
        psq_stu t10, 8(work), 0, 0
        bdnz loaded
        b done
    two:
        psq_l t1, 4(in), 0, 5
        psq_l t2, 8(quantizer), 0, 0
        addi in, in, 0x10
        ps_mul t1, t1, t2
        addi quantizer, quantizer, 0x20
        ps_sub t12, t7, t1
        ps_add t13, t7, t1
        lwz high, 0xc(in)
        ps_madd t11, t1, sqrt2, t12
        ps_nmsub t10, t1, sqrt2, t13
        ps_mul t3, t12, c2
        ps_merge00 t11, t13, t11
        lwz low, 8(in)
        ps_nmsub t9, t1, c4, t3
        ps_merge00 t10, t10, t12
        lwz middle, 4(in)
        ps_sub t9, t9, t13
        ps_nmsub t8, t7, c3, t3
        lhz bottom, 2(in)
        ps_merge11 t13, t13, t9
        ps_msub t3, t12, sqrt2, t9
        psq_l t7, 0(in), 0, 5
        ps_add t2, t11, t13
        ps_sub t8, t8, t3
        psq_l t6, 0(quantizer), 0, 0
        ps_merge11 t12, t3, t8
        ps_sub t11, t11, t13
        psq_stu t2, 8(work), 0, 0
        ps_add t4, t10, t12
        ps_sub t1, t10, t12
        or high, high, low
        psq_stu t4, 8(work), 0, 0
        ps_merge10 t1, t1, t1
        ps_merge10 t11, t11, t11
        psq_stu t1, 8(work), 0, 0
        ps_mul t7, t7, t6
        psq_stu t11, 8(work), 0, 0
        bdnz loaded
        b done
    full:
        psq_l t2, 4(in), 0, 5
        psq_l t10, 8(quantizer), 0, 0
        ps_mul t2, t2, t10
        psq_l t13, 8(in), 0, 5
        psq_l t9, 0x10(quantizer), 0, 0
        ps_merge01 t4, t7, t2
        psq_l t12, 0xc(in), 0, 5
        ps_merge01 t1, t2, t7
        psq_l t8, 0x18(quantizer), 0, 0
        addi in, in, 0x10
        ps_madd t11, t13, t9, t4
        ps_nmsub t10, t13, t9, t4
        ps_madd t9, t12, t8, t1
        ps_nmsub t8, t12, t8, t1
        addi quantizer, quantizer, 0x20
        ps_add t4, t11, t9
        ps_sub t12, t11, t9
        ps_msub t13, t8, sqrt2, t9
        lwz high, 0xc(in)
        ps_sub t3, t8, t10
        ps_add t1, t10, t13
        ps_sub t13, t10, t13
        ps_mul t3, t3, c2
        lwz low, 8(in)
        ps_merge00 t1, t4, t1
        ps_nmsub t9, t10, c4, t3
        ps_msub t11, t8, c3, t3
        lwz middle, 4(in)
        ps_sub t9, t9, t4
        ps_merge00 t13, t13, t12
        lhz bottom, 2(in)
        ps_madd t10, t12, sqrt2, t9
        ps_merge11 t8, t4, t9
        psq_l t7, 0(in), 0, 5
        ps_sub t11, t11, t10
        ps_add t12, t1, t8
        psq_l t6, 0(quantizer), 0, 0
        ps_merge11 t11, t10, t11
        ps_sub t4, t1, t8
        ps_mul t7, t7, t6
        ps_add t10, t13, t11
        ps_sub t9, t13, t11
        ps_merge10 t10, t10, t10
        psq_stu t12, 8(work), 0, 0
        ps_merge10 t4, t4, t4
        psq_stu t9, 8(work), 0, 0
        psq_stu t10, 8(work), 0, 0
        or high, high, low
        psq_stu t4, 8(work), 0, 0
        bdnz loaded
    done:
    }
    plane = gThpPlane;
    work = gThpWork;
    width = gThpWidth;
    asm {
        psq_l t7, 0(work), 0, 0
        slwi upper, width, 3
        psq_l t6, 0x80(work), 0, 0
        slwi x, x, 2
        psq_l t5, 0x40(work), 0, 0
        slwi lower, width, 2
        ps_add t9, t7, t6
        add upper, upper, x
        psq_l t4, 0xc0(work), 0, 0
        ps_sub t3, t7, t6
        add lower, upper, lower
        ps_add t9, t9, bias
        li low, 3
        ps_add t8, t5, t4
        add top, plane, upper
        ps_sub t2, t5, t4
        ps_add t4, t9, t8
        add bottom, plane, lower
        ps_add t3, t3, bias
        mtctr low
    next:
        psq_l t11, 0x20(work), 0, 0
        ps_msub t2, t2, sqrt2, t8
        psq_l t10, 0x60(work), 0, 0
        ps_sub t12, t9, t8
        ps_add t1, t3, t2
        psq_l t9, 0xa0(work), 0, 0
        ps_sub t13, t3, t2
        psq_l t8, 0xe0(work), 0, 0
        ps_add t3, t9, t10
        ps_sub t9, t9, t10
        addi work, work, 8
        ps_add t2, t11, t8
        ps_sub t11, t11, t8
        psq_l t7, 0(work), 0, 0
        ps_add t8, t2, t3
        ps_sub t10, t2, t3
        ps_add t3, t9, t11
        psq_l t6, 0x80(work), 0, 0
        ps_add t2, t4, t8
        ps_mul t3, t3, c2
        psq_l t5, 0x40(work), 0, 0
        ps_sub t0, t4, t8
        ps_madd t9, t9, c4, t3
        psq_l t4, 0xc0(work), 0, 0
        ps_sub t9, t9, t8
        addi upper, upper, 2
        psq_st t2, 0(top), 0, 6
        ps_msub t11, t11, c3, t3
        ps_add t2, t1, t9
        ps_msub t10, t10, sqrt2, t9
        ps_sub t1, t1, t9
        psq_st t2, 8(top), 0, 6
        ps_add t3, t13, t10
        ps_add t11, t11, t10
        psq_st t3, 0x10(top), 0, 6
        addi lower, lower, 2
        ps_sub t2, t12, t11
        ps_add t3, t12, t11
        psq_st t2, 0x18(top), 0, 6
        ps_sub t2, t13, t10
        ps_add t9, t7, t6
        psq_st t3, 0(bottom), 0, 6
        ps_sub t3, t7, t6
        ps_add t9, t9, bias
        psq_st t2, 8(bottom), 0, 6
        ps_add t8, t5, t4
        ps_sub t2, t5, t4
        psq_st t1, 0x10(bottom), 0, 6
        add top, plane, upper
        ps_add t4, t9, t8
        psq_st t0, 0x18(bottom), 0, 6
        ps_add t3, t3, bias
        add bottom, plane, lower
        bdnz next
        psq_l t11, 0x20(work), 0, 0
        ps_msub t2, t2, sqrt2, t8
        psq_l t10, 0x60(work), 0, 0
        ps_sub t12, t9, t8
        ps_add t1, t3, t2
        psq_l t9, 0xa0(work), 0, 0
        ps_sub t13, t3, t2
        psq_l t8, 0xe0(work), 0, 0
        ps_add t3, t9, t10
        ps_sub t9, t9, t10
        ps_add t2, t11, t8
        ps_sub t11, t11, t8
        ps_add t8, t2, t3
        ps_sub t10, t2, t3
        ps_add t3, t9, t11
        ps_add t2, t4, t8
        ps_mul t3, t3, c2
        ps_sub t0, t4, t8
        ps_madd t9, t9, c4, t3
        psq_st t2, 0(top), 0, 6
        ps_sub t9, t9, t8
        ps_msub t11, t11, c3, t3
        psq_st t0, 0x18(bottom), 0, 6
        ps_add t2, t1, t9
        ps_msub t10, t10, sqrt2, t9
        ps_sub t1, t1, t9
        psq_st t2, 8(top), 0, 6
        ps_add t3, t13, t10
        ps_add t11, t11, t10
        psq_st t3, 0x10(top), 0, 6
        ps_sub t2, t12, t11
        psq_st t1, 0x10(bottom), 0, 6
        ps_add t3, t12, t11
        psq_st t2, 0x18(top), 0, 6
        ps_sub t2, t13, t10
        psq_st t3, 0(bottom), 0, 6
        psq_st t2, 8(bottom), 0, 6
    }
}

#else

extern f32 gThpWork[64];

static const f32 kSqrt2 = 1.41421356f;
static const f32 kC2 = 1.847759f;             // 2 * cos(pi / 8)
static const f32 kC3 = 1.08239220f;
static const f32 kC4 = -2.61312593f;
static const f32 kBias = 1024.0f;               // 128 before the division by 8

// Every product is rounded together with the sum it goes into, as in the game.

// The odd half of a transform of eight numbers: what is added to the even half for 0 to 3 and taken off it for 7 to 4
struct Odd {
    f32 m0, m1, m2, m3;
};

static inline void SumAndDifference(f32* out, f32 e0, f32 e1, f32 e2, f32 e3, const Odd& odd) {
    out[0] = e0 + odd.m0;
    out[1] = e1 + odd.m1;
    out[2] = e2 + odd.m2;
    out[3] = e3 + odd.m3;
    out[4] = e3 - odd.m3;
    out[5] = e2 - odd.m2;
    out[6] = e1 - odd.m1;
    out[7] = e0 - odd.m0;
}

// The first pass, along the rows: most have only zeros at the end.
static inline void TransformRows(const s16* in) {
    const f32* q = gThpQuantizer;
    f32* out = gThpWork;
    for (int row = 0; row < 8; row++, in += 8, q += 8, out += 8) {
        const f32 a0 = in[0] * q[0];
        const f32 a1 = in[1] * q[1];
        Odd odd;
        if (in[4] | in[5] | in[6] | in[7]) {
            const f32 a2 = in[2] * q[2];
            const f32 a3 = in[3] * q[3];
            const f32 sum04 = in[4] * q[4] + a0;
            const f32 dif04 = a0 - in[4] * q[4];
            const f32 sum26 = in[6] * q[6] + a2;
            const f32 dif26 = a2 - in[6] * q[6];
            const f32 sum35 = in[5] * q[5] + a3;
            const f32 dif35 = a3 - in[5] * q[5];
            const f32 sum17 = in[7] * q[7] + a1;
            const f32 dif17 = a1 - in[7] * q[7];
            const f32 even = dif26 * kSqrt2 - sum26;
            const f32 z = (dif17 - dif35) * kC2;
            const f32 last = sum35 - sum17;
            const f32 part = dif17 * kC3 - z;
            odd.m0 = sum35 + sum17;
            odd.m1 = z - dif35 * kC4;
            odd.m1 -= odd.m0;
            odd.m2 = last * kSqrt2 + odd.m1;
            odd.m3 = part - odd.m2;
            // these two have the other sign here
            out[0] = sum04 + sum26 + odd.m0;
            out[1] = dif04 + even + odd.m1;
            out[2] = dif04 - even - odd.m2;
            out[3] = sum04 - sum26 - odd.m3;
            out[4] = sum04 - sum26 + odd.m3;
            out[5] = dif04 - even + odd.m2;
            out[6] = dif04 + even - odd.m1;
            out[7] = sum04 + sum26 - odd.m0;
        } else if (in[2] | in[3]) {
            const f32 a2 = in[2] * q[2];
            const f32 a3 = in[3] * q[3];
            const f32 sum02 = a0 + a2;
            const f32 dif02 = a0 - a2;
            const f32 dif13 = a1 - a3;
            const f32 z = dif13 * kC2;
            const f32 part = z - a1 * kC3;
            odd.m0 = a1 + a3;
            odd.m1 = z - a3 * kC4;
            odd.m1 -= odd.m0;
            odd.m2 = dif13 * kSqrt2 - odd.m1;
            odd.m3 = part - odd.m2;
            SumAndDifference(out, sum02, a2 * kSqrt2 + dif02, sum02 - a2 * kSqrt2, dif02, odd);
        } else if (in[1]) {
            odd.m0 = a1;
            odd.m1 = a1 * kC2 - a1;
            odd.m2 = a1 * kSqrt2 - odd.m1;
            odd.m3 = odd.m2 - a1 * (kC2 - kC3);
            SumAndDifference(out, a0, a0, a0, a0, odd);
        } else {
            for (int i = 0; i < 8; i++) out[i] = a0;
        }
    }
}

// What the picture's quantization register does to a number that is stored
static inline u8 ToByte(f32 value) {
    const f32 eighth = value * 0.125f;
    return eighth >= 255.0f ? 255 : eighth > 0.0f ? u8(eighth) : 0;
}

// The second pass, down the columns, into two tiles of 8 by 4 pixels. `first` is where their row of tiles starts.
static inline void TransformColumns(u32 x, u32 first) {
    u8* const top = gThpPlane + first + x * 4;
    u8* const bottom = top + gThpWidth * 4;
    for (int i = 0; i < 8; i++) {
        const f32* in = gThpWork + i;
        const f32 even0 = in[0] + in[32] + kBias;
        const f32 even1 = in[0] - in[32] + kBias;
        const f32 sum26 = in[16] + in[48];
        const f32 dif26 = in[16] - in[48];
        const f32 part = dif26 * kSqrt2 - sum26;
        const f32 sum53 = in[40] + in[24];
        const f32 dif53 = in[40] - in[24];
        const f32 sum17 = in[8] + in[56];
        const f32 dif17 = in[8] - in[56];
        const f32 z = (dif53 + dif17) * kC2;
        const f32 last = sum17 - sum53;
        const f32 end = dif17 * kC3 - z;
        Odd odd;
        odd.m0 = sum17 + sum53;
        odd.m1 = dif53 * kC4 + z;
        odd.m1 -= odd.m0;
        odd.m2 = last * kSqrt2 - odd.m1;
        odd.m3 = end + odd.m2;
        f32 out[8];
        const f32 middle = even0 - sum26;
        out[0] = even0 + sum26 + odd.m0;
        out[1] = even1 + part + odd.m1;
        out[2] = even1 - part + odd.m2;
        out[3] = middle - odd.m3;
        out[4] = middle + odd.m3;
        out[5] = even1 - part - odd.m2;
        out[6] = even1 + part - odd.m1;
        out[7] = even0 + sum26 - odd.m0;
        for (int row = 0; row < 4; row++) {
            top[row * 8 + i] = ToByte(out[row]);
            bottom[row * 8 + i] = ToByte(out[row + 4]);
        }
    }
}

static inline void Transform(const s16* in, u32 x) {
    TransformRows(in);
    TransformColumns(x, 0);
}
static inline void TransformLow(const s16* in, u32 x) {
    TransformRows(in);
    TransformColumns(x, gThpWidth * 8);
}

#endif
