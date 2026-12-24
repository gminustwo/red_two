#pragma once

#include "types.h"

// The original wrote its vector operations in paired-single assembly, as inline functions; config/matching.md tells how
// they look in the game. The game's compiler gets that assembly, clang the same thing in plain float math.
//
// The game's compiler never fused a multiply and an add of its own accord, but these operations do. So the units using
// them are built with -ffp-contract=off, and the pragma turns fusing on where the game has it.
//
// The result comes first and may be one of the arguments. Take the address of whole vectors: x and y go as a pair.

#ifdef __MWERKS__
#define VEC_REG register    // what the assembly names must be one
#else
#define VEC_REG
#endif

struct Vec3 {
    f32 x, y, z;
};
CHECK_SIZEOF(Vec3, 0xC);

struct Vec4 {
    f32 x, y, z, w;
};

// Rows of a matrix; the last column is the translation.
struct Mtx34 {
    f32 m[3][4];
};

struct Mtx44 {
    f32 m[4][4];
};

// out = 0
inline void VecZero(VEC_REG Vec3* out) {
#ifdef __MWERKS__
    asm {
        subf r0, r0, r0
        stw r0, 0(out)
        stw r0, 4(out)
        stw r0, 8(out)
    }
#else
    out->x = out->y = out->z = 0.0f;
#endif
}

// out = a + b
inline void VecAdd(VEC_REG Vec3* out, VEC_REG const Vec3* a, VEC_REG const Vec3* b) {
#ifdef __MWERKS__
    asm {
        psq_l f0, 0(a), 0, 0
        psq_l f2, 0(b), 0, 0
        lfs f1, 8(a)
        lfs f3, 8(b)
        ps_add f0, f0, f2
        fadds f1, f1, f3
        psq_st f0, 0(out), 0, 0
        stfs f1, 8(out)
    }
#else
    const f32 x = a->x + b->x, y = a->y + b->y, z = a->z + b->z;
    out->x = x;
    out->y = y;
    out->z = z;
#endif
}

// out = a - b
inline void VecSub(VEC_REG Vec3* out, VEC_REG const Vec3* a, VEC_REG const Vec3* b) {
#ifdef __MWERKS__
    asm {
        psq_l f0, 0(a), 0, 0
        psq_l f2, 0(b), 0, 0
        lfs f1, 8(a)
        lfs f3, 8(b)
        ps_sub f0, f0, f2
        fsubs f1, f1, f3
        psq_st f0, 0(out), 0, 0
        stfs f1, 8(out)
    }
#else
    const f32 x = a->x - b->x, y = a->y - b->y, z = a->z - b->z;
    out->x = x;
    out->y = y;
    out->z = z;
#endif
}

// out = a * b, each part for itself
inline void VecMul(VEC_REG Vec3* out, VEC_REG const Vec3* a, VEC_REG const Vec3* b) {
#ifdef __MWERKS__
    asm {
        psq_l f0, 0(a), 0, 0
        psq_l f2, 0(b), 0, 0
        lfs f1, 8(a)
        lfs f3, 8(b)
        ps_mul f0, f0, f2
        fmuls f1, f1, f3
        psq_st f0, 0(out), 0, 0
        stfs f1, 8(out)
    }
#else
    const f32 x = a->x * b->x, y = a->y * b->y, z = a->z * b->z;
    out->x = x;
    out->y = y;
    out->z = z;
#endif
}

// out = v + a * b, each part for itself
inline void VecAddMul(VEC_REG Vec3* out, VEC_REG const Vec3* v, VEC_REG const Vec3* a, VEC_REG const Vec3* b) {
#ifdef __MWERKS__
    asm {
        psq_l f0, 0(v), 0, 0
        psq_l f2, 0(a), 0, 0
        psq_l f4, 0(b), 0, 0
        lfs f1, 8(v)
        lfs f3, 8(a)
        lfs f5, 8(b)
        ps_madd f0, f2, f4, f0
        fmadds f1, f3, f5, f1
        psq_st f0, 0(out), 0, 0
        stfs f1, 8(out)
    }
#else
#pragma clang fp contract(on)
    const f32 x = a->x * b->x + v->x, y = a->y * b->y + v->y, z = a->z * b->z + v->z;
    out->x = x;
    out->y = y;
    out->z = z;
#endif
}

// out = -v
inline void VecNeg(VEC_REG Vec3* out, VEC_REG const Vec3* v) {
#ifdef __MWERKS__
    asm {
        psq_l f0, 0(v), 0, 0
        lfs f1, 8(v)
        ps_neg f0, f0
        fneg f1, f1
        psq_st f0, 0(out), 0, 0
        stfs f1, 8(out)
    }
#else
    const f32 x = -v->x, y = -v->y, z = -v->z;
    out->x = x;
    out->y = y;
    out->z = z;
#endif
}

// out = v * scale
inline void VecScale(VEC_REG Vec3* out, VEC_REG const Vec3* v, VEC_REG f32 scale) {
#ifdef __MWERKS__
    asm {
        psq_l f0, 0(v), 0, 0
        lfs f2, 8(v)
        ps_muls0 f0, f0, scale
        fmuls f2, f2, scale
        psq_st f0, 0(out), 0, 0
        stfs f2, 8(out)
    }
#else
    const f32 x = v->x * scale, y = v->y * scale, z = v->z * scale;
    out->x = x;
    out->y = y;
    out->z = z;
#endif
}

// out = v + dir * scale
inline void VecAddScaled(VEC_REG Vec3* out, VEC_REG const Vec3* v, VEC_REG const Vec3* dir, VEC_REG f32 scale) {
#ifdef __MWERKS__
    asm {
        psq_l f0, 0(v), 0, 0
        psq_l f3, 0(dir), 0, 0
        lfs f2, 8(v)
        lfs f4, 8(dir)
        ps_madds0 f0, f3, scale, f0
        fmadds f2, f4, scale, f2
        psq_st f0, 0(out), 0, 0
        stfs f2, 8(out)
    }
#else
#pragma clang fp contract(on)
    const f32 x = dir->x * scale + v->x, y = dir->y * scale + v->y, z = dir->z * scale + v->z;
    out->x = x;
    out->y = y;
    out->z = z;
#endif
}

// out = v - dir * scale
inline void VecSubScaled(VEC_REG Vec3* out, VEC_REG const Vec3* v, VEC_REG const Vec3* dir, VEC_REG f32 scale) {
#ifdef __MWERKS__
    register f32 minus;
    asm {
        psq_l f0, 0(v), 0, 0
        psq_l f3, 0(dir), 0, 0
        ps_neg minus, scale
        lfs f2, 8(v)
        lfs f4, 8(dir)
        ps_madds0 f0, f3, minus, f0
        fmadds f2, f4, minus, f2
        psq_st f0, 0(out), 0, 0
        stfs f2, 8(out)
    }
#else
    VecAddScaled(out, v, dir, -scale);
#endif
}

// out = (a + b) * scale, worked out as a * scale + b * scale
inline void VecScaledSum(VEC_REG Vec3* out, VEC_REG const Vec3* a, VEC_REG const Vec3* b, VEC_REG f32 scale) {
#ifdef __MWERKS__
    asm {
        psq_l f3, 0(b), 0, 0
        lfs f4, 8(b)
        psq_l f0, 0(a), 0, 0
        ps_muls0 f3, f3, scale
        lfs f2, 8(a)
        fmuls f4, f4, scale
        ps_madds0 f0, f0, scale, f3
        fmadds f2, f2, scale, f4
        psq_st f0, 0(out), 0, 0
        stfs f2, 8(out)
    }
#else
#pragma clang fp contract(on)
    f32 x = b->x * scale, y = b->y * scale, z = b->z * scale;
    x = a->x * scale + x;
    y = a->y * scale + y;
    z = a->z * scale + z;
    out->x = x;
    out->y = y;
    out->z = z;
#endif
}

// out = (a - b) * scale, worked out as a * scale + b * -scale
inline void VecScaledDiff(VEC_REG Vec3* out, VEC_REG const Vec3* a, VEC_REG const Vec3* b, VEC_REG f32 scale) {
#ifdef __MWERKS__
    asm {
        ps_neg f5, scale
        psq_l f3, 0(b), 0, 0
        lfs f4, 8(b)
        psq_l f0, 0(a), 0, 0
        ps_muls0 f3, f3, f5
        lfs f2, 8(a)
        fmuls f4, f4, f5
        ps_madds0 f0, f0, scale, f3
        fmadds f2, f2, scale, f4
        psq_st f0, 0(out), 0, 0
        stfs f2, 8(out)
    }
#else
#pragma clang fp contract(on)
    f32 x = b->x * -scale, y = b->y * -scale, z = b->z * -scale;
    x = a->x * scale + x;
    y = a->y * scale + y;
    z = a->z * scale + z;
    out->x = x;
    out->y = y;
    out->z = z;
#endif
}

inline f32 VecLengthSq(VEC_REG const Vec3* v) {
#ifdef __MWERKS__
    register f32 sum;
    asm {
        psq_l f2, 0(v), 0, 0
        lfs f3, 8(v)
        ps_mul f4, f2, f2
        fmadds f5, f3, f3, f4
        ps_sum0 sum, f5, f5, f4
    }
    return sum;
#else
#pragma clang fp contract(on)
    const f32 xx = v->x * v->x, yy = v->y * v->y;
    const f32 zx = v->z * v->z + xx;
    return zx + yy;
#endif
}

inline f32 VecDistanceSq(VEC_REG const Vec3* a, VEC_REG const Vec3* b) {
#ifdef __MWERKS__
    register f32 sum;
    asm {
        psq_l f0, 0(a), 0, 0
        psq_l f2, 0(b), 0, 0
        lfs f1, 8(a)
        lfs f3, 8(b)
        ps_sub f0, f0, f2
        fsubs f1, f1, f3
        ps_mul f4, f0, f0
        fmadds f5, f1, f1, f4
        ps_sum0 sum, f5, f5, f4
    }
    return sum;
#else
    Vec3 between;
    VecSub(&between, a, b);
    return VecLengthSq(&between);
#endif
}

// Unlike in VecLengthSq, only the products of x and y and the final sum are rounded to single precision.
inline f32 VecDot(VEC_REG const Vec3* a, VEC_REG const Vec3* b) {
#ifdef __MWERKS__
    register f32 sum;
    asm {
        psq_l f0, 0(a), 0, 0
        psq_l f3, 0(b), 0, 0
        lfs f2, 8(a)
        lfs f4, 8(b)
        ps_mul f0, f0, f3
        fmadd f2, f2, f4, f0
        ps_sum0 sum, f2, f2, f0
    }
    return sum;
#else
    const f32 xx = a->x * b->x, yy = a->y * b->y;
    const f64 zx = f64(a->z) * b->z + xx;
    return f32(zx + yy);
#endif
}

// The scale and type of the last quantizer of psq_st, for texture coordinates: 16 bits without a sign, 1 is 0x4000.
inline void SetTextureQuantizer() {
#ifdef __MWERKS__
    asm {
        li r3, 0xE05
        mtspr 919, r3
    }
#else
    __builtin_ppc_mtspr(919, 0xE05u);
#endif
}

// The last two quantizers for the bytes of a vertex, and what writes them to the graphics chip's pipe: a normal, 1 is 64, and
// texture coordinates, 1 is 128. What does not fit is held at the ends.
inline void SetByteQuantizers() {
#ifdef __MWERKS__
    asm {
        li r3, 0x606
        li r4, 0x704
        mtspr 918, r3
        mtspr 919, r4
    }
#else
    __builtin_ppc_mtspr(918, 0x606u);
    __builtin_ppc_mtspr(919, 0x704u);
#endif
}
#ifndef __MWERKS__
inline s8 ToNormalByte(f32 x) { return 64.0f * x <= -128.0f ? -128 : 64.0f * x >= 127.0f ? 127 : s8(64.0f * x); }
inline u8 ToTextureByte(f32 x) { return 128.0f * x <= 0.0f ? 0 : 128.0f * x >= 255.0f ? 255 : u8(128.0f * x); }
#endif
inline void PutNormalBytes(VEC_REG volatile void* pipe, VEC_REG f32 x, VEC_REG f32 y, VEC_REG f32 z) {
#ifdef __MWERKS__
    asm {
        psq_st x, 0(pipe), 1, 6
        psq_st y, 0(pipe), 1, 6
        psq_st z, 0(pipe), 1, 6
    }
#else
    *static_cast<volatile s8*>(pipe) = ToNormalByte(x);
    *static_cast<volatile s8*>(pipe) = ToNormalByte(y);
    *static_cast<volatile s8*>(pipe) = ToNormalByte(z);
#endif
}
inline void PutTextureBytes(VEC_REG volatile void* pipe, VEC_REG f32 s, VEC_REG f32 t) {
#ifdef __MWERKS__
    asm {
        psq_st s, 0(pipe), 1, 7
        psq_st t, 0(pipe), 1, 7
    }
#else
    *static_cast<volatile u8*>(pipe) = ToTextureByte(s);
    *static_cast<volatile u8*>(pipe) = ToTextureByte(t);
#endif
}

/// Sends 32-byte blocks from the locked cache to main memory, by the Gekko's own way: `to` holds the upper bits of their number
// and the physical address, `from` the lower ones. Waits until there is room for the order.
inline void LockedCacheSend(VEC_REG u32 to, VEC_REG u32 from) {
#ifdef __MWERKS__
    asm {
    wait:
        mfspr r0, 920
        andis. r0, r0, 0x0F00
        bne wait
        mtspr 922, to
        mtspr 923, from
    }
#else
    while (__builtin_ppc_mfspr(920) & 0x0F000000) {}
    __builtin_ppc_mtspr(922, to);
    __builtin_ppc_mtspr(923, from);
#endif
}

// How psq_l and psq_st read and write numbers, for functions that set the quantizers for assembly they call. The first one
// declares variables.
#ifdef __MWERKS__
#define SAVE_QUANTIZERS                                 \
    u32 gqr5, gqr4, gqr3, gqr2, gqr1;                   \
    asm {                                               \
        mfspr r0, 913;                                  \
        stw r0, gqr1;                                   \
        mfspr r0, 914;                                  \
        stw r0, gqr2;                                   \
        mfspr r0, 915;                                  \
        stw r0, gqr3;                                   \
        mfspr r0, 916;                                  \
        stw r0, gqr4;                                   \
        mfspr r0, 917;                                  \
        stw r0, gqr5;                                   \
    }
#define SET_QUANTIZER(n, high, low) asm { lis r0, high; ori r0, r0, low; mtspr 912 + n, r0 }
#define RESTORE_QUANTIZERS                              \
    asm {                                               \
        lwz r0, gqr1;                                   \
        mtspr 913, r0;                                  \
        lwz r0, gqr2;                                   \
        mtspr 914, r0;                                  \
        lwz r0, gqr3;                                   \
        mtspr 915, r0;                                  \
        lwz r0, gqr4;                                   \
        mtspr 916, r0;                                  \
        lwz r0, gqr5;                                   \
        mtspr 917, r0;                                  \
    }
#else
#define SAVE_QUANTIZERS                                                                                     \
    const u32 gqr1 = __builtin_ppc_mfspr(913), gqr2 = __builtin_ppc_mfspr(914), gqr3 = __builtin_ppc_mfspr(915), \
              gqr4 = __builtin_ppc_mfspr(916), gqr5 = __builtin_ppc_mfspr(917);
#define SET_QUANTIZER(n, high, low) __builtin_ppc_mtspr(912 + n, u32(high) << 16 | low);
#define RESTORE_QUANTIZERS             \
    __builtin_ppc_mtspr(913, gqr1);    \
    __builtin_ppc_mtspr(914, gqr2);    \
    __builtin_ppc_mtspr(915, gqr3);    \
    __builtin_ppc_mtspr(916, gqr4);    \
    __builtin_ppc_mtspr(917, gqr5);
#endif

// x without its sign, through memory as the game does it.
inline f32 FAbs(f32 x) {
#ifdef __MWERKS__
    *reinterpret_cast<u32*>(&x) &= 0x7FFFFFFF;
    return x;
#else
    return __builtin_fabsf(x);
#endif
}

// 1 / sqrt(x) as the chip guesses it. The original's code took it for a single, so nothing rounds it before the next
// operation.
#ifdef __MWERKS__
inline f32 FRootEstimate(VEC_REG f32 x) {
    register f32 r;
    asm { frsqrte r, x }
    return r;
}
#else
inline f64 FRootEstimate(f32 x) { return __builtin_ppc_frsqrte(x); }
#endif

// Three steps of Newton's method from there; the result is rounded in memory. x itself if it is 0, negative or no number.
static inline f32 SquareRoot(f32 x) {
    if (x > 0.0f) {
        f64 guess = FRootEstimate(x);
        guess = 0.5 * guess * (3.0 - guess * guess * x);
        guess = 0.5 * guess * (3.0 - guess * guess * x);
        volatile f32 y = f32(x * (0.5 * guess * (3.0 - guess * guess * x)));
        return y;
    }
    return x;
}

// The smaller one; b if either is not a number.
inline f32 FMin(VEC_REG f32 a, VEC_REG f32 b) {
#ifdef __MWERKS__
    asm {
        fsubs f0, b, a
        fsel a, f0, a, b
    }
    return a;
#else
    return b - a >= 0.0f ? a : b;
#endif
}

// The larger one; b if either is not a number.
inline f32 FMax(VEC_REG f32 a, VEC_REG f32 b) {
#ifdef __MWERKS__
    register f32 r;
    asm {
        fsubs f0, a, b
        fsel r, f0, a, b
    }
    return r;
#else
    return a - b >= 0.0f ? a : b;
#endif
}

// x, but not more than high; high if x is not a number. FMin works in a register of its own, this one in x.
inline f32 FAtMost(VEC_REG f32 x, VEC_REG f32 high) {
#ifdef __MWERKS__
    asm {
        fsubs f0, high, x
        fsel x, f0, x, high
    }
    return x;
#else
    return high - x >= 0.0f ? x : high;
#endif
}

// x held between low and high; high if x is not a number.
inline f32 FClamp(VEC_REG f32 x, VEC_REG f32 low, VEC_REG f32 high) {
#ifdef __MWERKS__
    asm {
        fsubs f0, x, low
        fsubs f4, high, x
        fsel x, f0, x, low
        fsel x, f4, x, high
    }
    return x;
#else
    const f32 r = x - low >= 0.0f ? x : low;
    return high - x >= 0.0f ? r : high;
#endif
}

// Between a and b, by part of the way.
inline f32 FMix(VEC_REG f32 a, VEC_REG f32 b, VEC_REG f32 part) {
#ifdef __MWERKS__
    register f32 r;
    asm {
        fmuls f4, b, part
        fnmsubs r, a, part, a
        fadds r, r, f4
    }
    return r;
#else
    return b * part - __builtin_fmaf(a, part, -a);
#endif
}

// The same for a value in memory.
inline void FKeep(f32* value, VEC_REG f32 low, VEC_REG f32 high) {
#ifdef __MWERKS__
    register f32 x = *value;
    asm {
        fsubs f0, x, low
        fsubs f4, high, x
        fsel x, f0, x, low
        fsel x, f4, x, high
    }
    *value = x;
#else
    *value = FClamp(*value, low, high);
#endif
}

// The game also has both of these, where the value is loaded after the limits: x = value held between low and high, in the
// register of a local declared `VEC_REG f32 x;`; and the same for a value that is only stored.
#ifdef __MWERKS__
#define F_SET_CLAMPED(x, value, atLeast, atMost)    \
    {                                               \
        register f32 low, high;                     \
        high = atMost;                              \
        low = atLeast;                              \
        x = value;                                  \
        asm {                                       \
            fsubs f0, x, low;                       \
            fsubs f4, high, x;                      \
            fsel x, f0, x, low;                     \
            fsel x, f4, x, high;                    \
        }                                           \
    }
#define F_STORE_CLAMPED(to, value, atLeast, atMost) \
    {                                               \
        register f32 low, high;                     \
        high = atMost;                              \
        low = atLeast;                              \
        register f32 x = value;                     \
        asm {                                       \
            fsubs f0, x, low;                       \
            fsubs f4, high, x;                      \
            fsel x, f0, x, low;                     \
            fsel x, f4, x, high;                    \
        }                                           \
        to = x;                                     \
    }
#else
#define F_SET_CLAMPED(x, value, atLeast, atMost) x = FClamp(value, atLeast, atMost);
#define F_STORE_CLAMPED(to, value, atLeast, atMost) to = FClamp(value, atLeast, atMost);
#endif

// The chip's guess at 1 / x
#ifdef __MWERKS__
#define ROUGH_INVERSE(x) __fres(x)
#else
#define ROUGH_INVERSE(x) __builtin_ppc_fres(x)
#endif

// a * b + c, rounded once at the end
static inline f32 MulAdd(f32 a, f32 b, f32 c) {
#ifndef __MWERKS__
#pragma clang fp contract(on)
#endif
    return a * b + c;
}
