#include "Engine/Math.hpp"

// The first part of the math library: angles, rotations and small helpers for vectors. Most of the original is paired-single
// assembly; what is written here does the same steps one number at a time.

const f32 kPi = 3.1415927f;
const f32 kHalfPi = 1.5707964f;
const f32 kTwoOverPi = 0.63661975f;
const f32 kHalfDegree = 0.0087266462f;      // half a degree in radians
const f32 kTiny = 1e-6f;
const f32 kAlmostOne = 0.999999f;
const f32 kRootHalf = 0.70710677f;

// The chip's first guess, good to about 5 bits, and its rough 1 / x
#ifdef __MWERKS__
#define ROOT_GUESS(x) __frsqrte(x)
#else
#define ROOT_GUESS(x) __builtin_ppc_frsqrte(x)
#endif

// c - a * b, rounded once at the end
static inline f32 MulSubFrom(f32 a, f32 b, f32 c) {
#ifndef __MWERKS__
#pragma clang fp contract(on)
#endif
    return -(a * b - c);
}

static inline f64 MulSubFrom64(f64 a, f64 b, f64 c) {
#ifndef __MWERKS__
#pragma clang fp contract(on)
#endif
    return -(a * b - c);
}

static inline f64 MulAdd64(f64 a, f64 b, f64 c) {
#ifndef __MWERKS__
#pragma clang fp contract(on)
#endif
    return a * b + c;
}

// A step of Newton's method towards 1 / sqrt(x)
static inline f32 BetterRoot(f32 x, f32 guess) {
    const f32 rest = MulSubFrom(x, guess * guess, 3.0f);
    return guess * 0.5f * rest;
}

// The arc sine by its series, up to sqrt(1/2)
static inline f32 ArcSineSeries(f32 x) {
    const f32 sq = x * x;
    const f32 x3 = x * sq;
    const f32 x5 = x3 * sq;
    const f32 x7 = x5 * sq;
    const f32 x9 = x7 * sq;
    f32 sum = MulAdd(x3, 0.16666667f, x);
    sum = MulAdd(x5, 0.075f, sum);
    sum = MulAdd(x7, 0.044642858f, sum);
    return MulAdd(x9, 0.047446f, sum);
}

f32 fn_7FC8DCF4(f32 x) {
    if (x > kAlmostOne) return kHalfPi;
    if (x < -kAlmostOne) return -kHalfPi;
    const bool isSmall = x < kRootHalf && !(x < -kRootHalf);
    const bool isNegative = x < 0.0f;
    if (!isSmall) {                         // the angle of the other side
        x = MulSubFrom(x, x, 1.0f);
        f32 guess = ROOT_GUESS(x);
        guess = BetterRoot(x, guess);
        guess = BetterRoot(x, guess);
        guess = BetterRoot(x, guess);
        x = isNegative ? -(x * guess) : x * guess;
    }
    if (!(x < 0.001f) || x < -0.001f) x = ArcSineSeries(x);
    if (isSmall) return x;
    return (isNegative ? -kHalfPi : kHalfPi) - x;
}

#pragma peephole off            // what the compiler does by itself after an assembly function

f32 fn_7FC8DE10(f32 x) { return kHalfPi - fn_7FC8DCF4(x); }

static inline f32 Clamped(f32 x) { return x > 1.0f ? 1.0f : x < -1.0f ? -1.0f : x; }

f32 CameraHFovAtan(f32 x) { return fn_8005348C(Clamped(x)); }

// The angle between -pi/2 and pi/2 with the same sine as x, which is in quarter turns and not negative
static inline f32 FirstQuarter(f32 x) {
    const s32 quarter = s32(x);
    x = (x - f32(quarter)) * kHalfPi;
    if (quarter & 1) x -= kHalfPi;
    if ((quarter >> 1 ^ quarter) & 1) x = -x;
    return x;
}

// Two approximations of the sine from there
static inline f32 QuickSine(f32 x) {
    const f32 sq = x * x;
    const f32 a = -0.16605f * x * sq;
    const f32 b = 0.0076f * x * sq * sq;
    return x + a + b;
}

static inline f32 FineSine(f32 x) {
    const f32 sq = x * x;
    const f32 x4 = sq * sq;
    const f32 c = -0.000198409f * x * x4 * sq;
    const f32 d = 2.7526e-6f * x * x4 * sq;
    const f32 e = 2.39e-8f * x * x4 * x4;
    f32 sum = MulAdd(-0.16666667f * x, sq, x);
    sum = MulAdd(x4, 0.008333332f * x, sum);
    sum = sum + c;
    sum = MulAdd(sq, d, sum);
    return MulAdd(e, sq, sum);
}

static inline f32 QuickSineOf(f32 x) {
    const f32 y = QuickSine(FirstQuarter(FAbs(x) * kTwoOverPi));
    return x < 0.0f ? -y : y;
}

static inline f32 FineSineOf(f32 x) {
    const f32 y = FineSine(FirstQuarter(FAbs(x) * kTwoOverPi));
    return x < 0.0f ? -y : y;
}

void fn_7FC8DE84(Vec3* v) {
    const f32 x = QuickSineOf(v->x), y = QuickSineOf(v->y), z = QuickSineOf(v->z);
    v->x = x;
    v->y = y;
    v->z = z;
}

void fn_7FC8E070(Vec3* sines, Vec3* cosines, f32 x, f32 y, f32 z) {
    sines->x = QuickSineOf(x);
    sines->y = QuickSineOf(y);
    sines->z = QuickSineOf(z);
    cosines->x = QuickSineOf(x + kHalfPi);
    cosines->y = QuickSineOf(y + kHalfPi);
    cosines->z = QuickSineOf(z + kHalfPi);
}

f32 fn_7FC8E3E8(f32 x, f32* cosine) {
    *cosine = QuickSineOf(x + kHalfPi);
    return QuickSineOf(x);
}

f32 fn_7FC8E518(f32* cosine, f32 x) {
    *cosine = FineSineOf(x + kHalfPi);
    return FineSineOf(x);
}

f32 fn_7FC8E6BC(f32 x) { return FineSineOf(x); }

f32 fn_7FC8E78C(f32 x) { return FineSineOf(x + kHalfPi); }

f32 fn_7FC8E860(f32 x) { return QuickSineOf(x); }

f32 fn_7FC8E90C(f32 x, f32 y) {
    const f32 times = x / y;
    return (times - f32(s32(times))) * y;
}

// In double precision, and the original's result is not even rounded to single.
f32 fn_7FC8E954(f32 x) {
    if (x == 0.0f) return x;
    f64 guess = ROOT_GUESS(x);
    guess = guess * 0.5 * MulSubFrom64(x, guess * guess, 3.0);
    guess = guess * 0.5 * MulSubFrom64(x, guess * guess, 3.0);
    guess = guess * 0.5 * MulSubFrom64(x, guess * guess, 3.0);
    return x * guess;
}

f32 fn_7FC8E9A8(f32 x) { return x - s32(x); }

void fn_7FC8E9E0(Vec3* out, const Vec3* v, const Vec4* rotation) {
    const f32 w = -(rotation->x * v->x + rotation->y * v->y + rotation->z * v->z);
    const f32 x = rotation->w * v->x + rotation->y * v->z - rotation->z * v->y;
    const f32 y = rotation->w * v->y + rotation->z * v->x - rotation->x * v->z;
    const f32 z = rotation->w * v->z + rotation->x * v->y - rotation->y * v->x;
    out->x = rotation->w * x - w * rotation->x + z * rotation->y - y * rotation->z;
    out->y = rotation->w * y - w * rotation->y + x * rotation->z - z * rotation->x;
    out->z = rotation->w * z - w * rotation->z + y * rotation->x - x * rotation->y;
}

static inline f32 LengthSq(const Vec3* v) { return v->x * v->x + v->y * v->y + v->z * v->z; }

static inline Vec4* TurnAround(Vec4* out, const Vec3* axis, f32 radians) {
    f32 scale = LengthSq(axis);              // of the axis first, then of the result
    if (0.0f != radians && scale > 0.0f) {
        const f32 length = fn_7FC8E954(scale);
        scale = fn_7FC8E518(&out->w, 0.5f * radians) / length;
        out->x = axis->x * scale;
        out->y = axis->y * scale;
        out->z = axis->z * scale;
    } else {
        out->x = out->y = out->z = 0.0f;
        out->w = 1.0f;
    }
    return out;
}

static inline Vec4* TurnAroundDegrees(Vec4* out, const Vec3* axis, f32 degrees) {
    const f32 lengthSq = LengthSq(axis);
    if (0.0f != degrees && lengthSq > 0.0f) {
        const f32 length = fn_7FC8E954(lengthSq);
        const f32 sine = fn_7FC8E518(&out->w, kHalfDegree * degrees) / length;
        out->x = axis->x * sine;
        out->y = axis->y * sine;
        out->z = axis->z * sine;
    } else {
        out->x = out->y = out->z = 0.0f;
        out->w = 1.0f;
    }
    return out;
}

Vec4* fn_7FC8EAD4(Vec4* out, const Vec3* axis, f32 degrees) { return TurnAroundDegrees(out, axis, degrees); }

Vec4* fn_7FC8EBB0(Vec4* out, const Vec3* axis, f32 radians) { return TurnAround(out, axis, radians); }

Vec4* fn_7FC8EC8C(Vec4* out, const Vec3* axis, f32 degrees) {
    const f32 lengthSq = LengthSq(axis);
    if (0.0f != degrees && lengthSq > 0.0f) {
        const f32 sine = fn_7FC8E518(&out->w, kHalfDegree * degrees);
        out->x = axis->x * sine;
        out->y = axis->y * sine;
        out->z = axis->z * sine;
    } else {
        out->x = out->y = out->z = 0.0f;
        out->w = 1.0f;
    }
    return out;
}

Vec4* fn_7FC8ED48(Vec4* out, const Vec3* axis, f32 radians) {
    const f32 lengthSq = LengthSq(axis);
    if (0.0f != radians && lengthSq > 0.0f) {
        const f32 sine = fn_7FC8E518(&out->w, 0.5f * radians);
        out->x = axis->x * sine;
        out->y = axis->y * sine;
        out->z = axis->z * sine;
    } else {
        out->x = out->y = out->z = 0.0f;
        out->w = 1.0f;
    }
    return out;
}

void fn_7FC8EE04(Vec4* out, const Vec4* a, const Vec4* b) {
    const f32 x = MulAdd(a->x, b->w, b->x * a->w) + (a->y * b->z - a->z * b->y);
    const f32 y = MulAdd(a->y, b->w, b->y * a->w) + (a->z * b->x - a->x * b->z);
    const f32 z = MulAdd(a->z, b->w, b->z * a->w) + (a->x * b->y - b->x * a->y);
    const f32 w = a->w * b->w - (a->z * b->z + (a->x * b->x + a->y * b->y));
    out->w = w;
    out->x = x;
    out->y = y;
    out->z = z;
}

static inline f32 LengthSq4(const Vec4* q) { return q->x * q->x + q->y * q->y + q->z * q->z + q->w * q->w; }

Vec4* fn_7FC8EE7C(Vec4* out, const Vec4* a, const Vec4* b) {
    fn_7FC8EE04(out, a, b);
    const f32 scale = 1.0f / fn_7FC8E954(LengthSq4(out));
    out->w *= scale;
    out->x *= scale;
    out->y *= scale;
    out->z *= scale;
    return out;
}

// Without making the result 1 long; part is not looked at.
void fn_7FC8EF18(Vec4* out, const Vec4* a, const Vec4* b, f32 part) {
    f32 cosine = (a->x * b->x + a->y * b->y) + (a->z * b->z + a->w * b->w);
    Vec4 from = *a;
    if (cosine < 0.0f) {                    // the shorter way
        cosine = -cosine;
        from.x = -from.x;
        from.y = -from.y;
        from.z = -from.z;
        from.w = -from.w;
    }
    if (cosine > 1.0f) cosine = 1.0f;
    f32 a1, b1;
    if (1.0f - cosine > kTiny) {
        const bool isWide = cosine < kRootHalf;
        f32 angle = cosine;
        if (!isWide) {
            const f32 sq = MulSubFrom(cosine, cosine, 1.0f);
            f32 guess = ROOT_GUESS(sq);
            guess = BetterRoot(sq, guess);
            guess = BetterRoot(sq, guess);
            angle = sq * guess;
        }
        if (!(angle < 0.001f)) angle = ArcSineSeries(angle);
        if (isWide) angle = kHalfPi - angle;
        const f32 scale = ROUGH_INVERSE(QuickSine(angle));
        a1 = QuickSine(MulSubFrom(angle, part, angle)) * scale;
        b1 = QuickSine(angle * part) * scale;
    } else {
        a1 = 1.0f - part;
        b1 = part;
    }
    const f32 x = MulAdd(b->x, b1, from.x * a1), y = MulAdd(b->y, b1, from.y * a1);
    const f32 z = MulAdd(b->z, b1, from.z * a1), w = MulAdd(b->w, b1, from.w * a1);
    out->x = x;
    out->y = y;
    out->z = z;
    out->w = w;
}

Vec4* fn_7FC8F0C4(Vec4* out, const Vec4* a, const Vec4* b, f32 part) {
    if (part < 0.0f)
        part = 0.0f;
    else if (part > 1.0f)
        part = 1.0f;
    fn_7FC8EF18(out, a, b, part);
    const f32 scale = 1.0f / fn_7FC8E954(LengthSq4(out));
    out->x *= scale;
    out->y *= scale;
    out->z *= scale;
    out->w *= scale;
    return out;
}

static const s32 kNextAxis[3] = {1, 2, 0};

Vec4* fn_7FC8F184(Vec4* rotation, const Mtx34* m) {
    const f32 trace = m->m[0][0] + m->m[1][1] + m->m[2][2];
    if (trace > 0.0f) {
        const f32 root = fn_7FC8E954(1.0f + trace);
        const f32 scale = 0.5f / root;
        rotation->w = 0.5f * root;
        rotation->x = scale * (m->m[2][1] - m->m[1][2]);
        rotation->y = scale * (m->m[0][2] - m->m[2][0]);
        rotation->z = scale * (m->m[1][0] - m->m[0][1]);
    } else {
        s32 i = 0;
        if (m->m[1][1] > m->m[0][0]) i = 1;
        if (m->m[2][2] > m->m[i][i]) i = 2;
        const s32 j = kNextAxis[i];
        const s32 k = kNextAxis[j];
        const f32 root = fn_7FC8E954(1.0f + (m->m[i][i] - m->m[j][j] - m->m[k][k]));
        const f32 scale = 0.5f / root;
        (&rotation->x)[i] = 0.5f * root;
        (&rotation->x)[3] = scale * (m->m[k][j] - m->m[j][k]);
        (&rotation->x)[j] = scale * (m->m[j][i] + m->m[i][j]);
        (&rotation->x)[k] = scale * (m->m[k][i] + m->m[i][k]);
    }
    return rotation;
}

// The rotation need not be 1 long.
void fn_7FC8F304(Mtx34* m, const Vec4* rotation) {
    const f32 x = rotation->x, y = rotation->y, z = rotation->z, w = rotation->w;
    f32 scale = ROUGH_INVERSE((x * x + y * y) + (z * z + w * w));
    scale += scale;
    const f32 xs = x * scale, ys = y * scale, zs = z * scale;
    const f32 wx = xs * w, wy = ys * w, wz = zs * w;
    const f32 xx = xs * x, xy = ys * x, xz = zs * x;
    const f32 yy = y * ys, yz = y * zs, zz = z * zs;
    m->m[0][0] = 1.0f - (yy + zz);
    m->m[0][1] = 0.0f - (wz - xy);
    m->m[1][0] = 0.0f - -(xy + wz);         // never -0
    m->m[1][1] = 1.0f - (xx + zz);
    m->m[2][0] = xz - wy;
    m->m[2][1] = yz + wx;
    m->m[0][2] = xz + wy;
    m->m[0][3] = 0.0f;
    m->m[1][2] = yz - wx;
    m->m[1][3] = 0.0f;
    m->m[2][2] = 1.0f - (xx + yy);
    m->m[2][3] = 0.0f;
}

Vec4* fn_7FC8F428(Vec4* out, const Vec3* from, const Vec3* to) {
    Vec3 a, b, axis;
    fn_7FC90DE4(&a, from);
    fn_7FC90DE4(&b, to);
    fn_7FC8FC40(&axis, &a, &b);
    const f32 cosine = VecDot(&a, &b);
    if (cosine > -kAlmostOne) {
        const f32 root = fn_7FC8E954(2.0f * (1.0f + cosine));
        const f32 scale = 1.0f / root;
        out->x = axis.x * scale;
        out->y = axis.y * scale;
        out->z = axis.z * scale;
        out->w = 0.5f * root;
    } else {                                // the opposite way: half a turn around any axis
        TurnAround(out, fn_7FC90E7C(&axis, to), kPi);
    }
    return out;
}

f32 fn_7FC8F59C(Vec3* axis, const Vec4* rotation) {
    const Vec3* part = reinterpret_cast<const Vec3*>(rotation);
    const f32 lengthSq = VecLengthSq(part);
    f32 radians;
    if (lengthSq > 0.0f) {
        radians = 2.0f * fn_7FC8DE10(rotation->w);
        VecScale(axis, part, 1.0f / fn_7FC8E954(lengthSq));
    } else {
        radians = 0.0f;
        axis->x = 1.0f;
        axis->y = 0.0f;
        axis->z = 0.0f;
    }
    return radians;
}

void fn_7FC8F658(Vec3* out, const Vec3* normal, const Vec3* v) {
    const f32 twice = 2.0f * VecDot(v, normal);
    out->x = v->x - twice * normal->x;
    out->y = v->y - twice * normal->y;
    out->z = v->z - twice * normal->z;
}

static inline void ClearTiny(Vec3* v) {
    if (FAbs(v->x) < kTiny) v->x = 0.0f;
    if (FAbs(v->y) < kTiny) v->y = 0.0f;
    if (FAbs(v->z) < kTiny) v->z = 0.0f;
}

void fn_7FC8F6BC(Vec3* out, const Vec3* point, const Vec3* normal, const Vec3* origin) {
    const f32 above = normal->x * (point->x - origin->x) + normal->y * (point->y - origin->y) + normal->z * (point->z - origin->z);
    out->x = point->x - normal->x * above;
    out->y = point->y - normal->y * above;
    out->z = point->z - normal->z * above;
    ClearTiny(out);
}

Vec3* fn_7FC8F7C4(Vec3* out, const Vec3* v, const Vec3* axis) {
    const f32 along = axis->x * v->x + axis->y * v->y + axis->z * v->z;
    out->x = v->x - axis->x * along;
    out->y = v->y - axis->y * along;
    out->z = v->z - axis->z * along;
    ClearTiny(out);
    return out;
}

Vec3* fn_7FC8F8B4(Vec3* out, const Vec3* a, const Vec3* b) {
    Vec3 cross;
    cross.x = a->y * b->z - a->z * b->y;
    cross.y = a->z * b->x - a->x * b->z;
    cross.z = a->x * b->y - a->y * b->x;
    fn_7FC90DE4(out, &cross);
    return out;
}

const s32 kLowest = -0x7FFFFFFF - 1;        // what does not fit becomes this or 0x7FFFFFFF

s32 fn_7FC8F94C(f32 x) {
    s32 n = s32(x);
    if (f32(n) > x && n != kLowest) n--;
    return n;
}

s32 fn_7FC8F974(f32 x) {
    s32 n = s32(x);
    if (f32(n) < x && n != 0x7FFFFFFF) n++;
    return n;
}

bool fn_7FC8F99C(f32 a, f32 b, f32 tolerance) {
    const f32 apart = a - b;
    if (apart > tolerance) return false;
    if (apart < -tolerance) return false;
    return true;
}

bool fn_7FC8F9C0(f32 x) {
    if ((*reinterpret_cast<u32*>(&x) & 0x7F800000) == 0x7F800000) return true;
    return false;
}

static inline f32 RowTimes(const f32* row, const Vec3* v) { return MulAdd(v->z, row[2], v->x * row[0]) + (row[3] + v->y * row[1]); }

void fn_7FC8F9F0(Vec3* out, const Mtx34* m, const Vec3* v) {
    const f32 x = RowTimes(m->m[0], v), y = RowTimes(m->m[1], v), z = RowTimes(m->m[2], v);
    out->x = x;
    out->y = y;
    out->z = z;
}

void fn_7FC8FA44(Vec3* out, const Mtx34* a, const Mtx34* b, const Vec3* v) {
    Vec3 between;
    fn_7FC8F9F0(&between, b, v);
    fn_7FC8F9F0(out, a, &between);
}

// Reads the matrix once and each vector before the last result is written, so out may be v. count is at least 1.
void fn_7FC8FAD4(Vec3* out, const Mtx34* m, const Vec3* v, s32 count) {
    const Mtx34 by = *m;
    Vec3 next = *v;
    for (;;) {
        Vec3 moved;
        fn_7FC8F9F0(&moved, &by, &next);
        if (--count == 0) {
            *out = moved;
            return;
        }
        next = *++v;
        *out++ = moved;
    }
}

static inline f32 RowTurns(const f32* row, const Vec3* v) { return MulAdd(v->z, row[2], v->x * row[0] + v->y * row[1]); }

void fn_7FC8FBEC(Vec3* out, const Mtx34* m, const Vec3* v) {
    const f32 x = RowTurns(m->m[0], v), y = RowTurns(m->m[1], v), z = RowTurns(m->m[2], v);
    out->x = x;
    out->y = y;
    out->z = z;
}

static inline f32 MulSub(f32 a, f32 b, f32 c) {
#ifndef __MWERKS__
#pragma clang fp contract(on)
#endif
    return a * b - c;
}

Vec3* fn_7FC8FC40(Vec3* out, const Vec3* a, const Vec3* b) {
    const f32 x = MulSub(a->y, b->z, a->z * b->y);
    const f32 y = MulSub(a->z, b->x, a->x * b->z);
    const f32 z = a->x * b->y - b->x * a->y;
    out->x = x;
    out->y = y;
    out->z = z;
    return out;
}

void fn_7FC8FC80(Mtx34* m) {
    m->m[0][0] = m->m[1][1] = m->m[2][2] = 1.0f;
    m->m[0][3] = m->m[1][3] = m->m[2][3] = m->m[0][1] = m->m[0][2] = m->m[1][0] = m->m[1][2] = m->m[2][0] = m->m[2][1] = 0.0f;
}

static inline void Set(Vec3* v, f32 x, f32 y, f32 z) {
    v->x = x;
    v->y = y;
    v->z = z;
}

void fn_7FC8FCBC(const Mtx34* m, Vec3* x, Vec3* y, Vec3* z) {
    Set(x, m->m[0][0], m->m[1][0], m->m[2][0]);
    Set(y, m->m[0][1], m->m[1][1], m->m[2][1]);
    Set(z, m->m[0][2], m->m[1][2], m->m[2][2]);
}

void fn_7FC8FD08(Mtx34* m, const Vec3* x, const Vec3* y, const Vec3* z) {
    m->m[0][0] = x->x;
    m->m[0][1] = x->y;
    m->m[0][2] = x->z;
    m->m[1][0] = y->x;
    m->m[1][1] = y->y;
    m->m[1][2] = y->z;
    m->m[2][0] = z->x;
    m->m[2][1] = z->y;
    m->m[2][2] = z->z;
    m->m[0][3] = m->m[1][3] = m->m[2][3] = 0.0f;
}

void fn_7FC8FD64(Mtx34* m, const Vec3* v, s32 column) {
    m->m[0][column] = v->x;
    m->m[1][column] = v->y;
    m->m[2][column] = v->z;
}

void fn_7FC8FD88(Mtx34* m, const Vec3* x, const Vec3* y, const Vec3* z) {
    m->m[0][0] = x->x;
    m->m[1][0] = x->y;
    m->m[2][0] = x->z;
    m->m[0][1] = y->x;
    m->m[1][1] = y->y;
    m->m[2][1] = y->z;
    m->m[0][2] = z->x;
    m->m[1][2] = z->y;
    m->m[2][2] = z->z;
    m->m[0][3] = m->m[1][3] = m->m[2][3] = 0.0f;
}

void fn_7FC8FDE4(Mtx34* m, const Vec3* x, const Vec3* y, const Vec3* z, const Vec3* move) {
    m->m[0][0] = x->x;
    m->m[1][0] = x->y;
    m->m[2][0] = x->z;
    m->m[0][1] = y->x;
    m->m[1][1] = y->y;
    m->m[2][1] = y->z;
    m->m[0][2] = z->x;
    m->m[1][2] = z->y;
    m->m[2][2] = z->z;
    m->m[0][3] = move->x;
    m->m[1][3] = move->y;
    m->m[2][3] = move->z;
}

void fn_7FC8FE48(Mtx34* m, const Vec3* scale) {
    m->m[0][0] = scale->x;
    m->m[1][1] = scale->y;
    m->m[2][2] = scale->z;
    m->m[0][1] = m->m[0][2] = m->m[0][3] = m->m[1][0] = m->m[1][2] = m->m[1][3] = m->m[2][0] = m->m[2][1] = m->m[2][3] = 0.0f;
}

void fn_7FC8FE8C(Mtx34* m, f32 x, f32 y, f32 z) {
    m->m[0][0] = x;
    m->m[1][1] = y;
    m->m[2][2] = z;
    m->m[0][1] = m->m[0][2] = m->m[0][3] = m->m[1][0] = m->m[1][2] = m->m[1][3] = m->m[2][0] = m->m[2][1] = m->m[2][3] = 0.0f;
}

void fn_7FC8FEC4(Mtx34* m, f32 scale) {
    m->m[0][0] = m->m[1][1] = m->m[2][2] = scale;
    m->m[0][1] = m->m[0][2] = m->m[0][3] = m->m[1][0] = m->m[1][2] = m->m[1][3] = m->m[2][0] = m->m[2][1] = m->m[2][3] = 0.0f;
}

void fn_7FC8FEFC(Mtx34* m, const Vec3* move) {
    m->m[0][0] = m->m[1][1] = m->m[2][2] = 1.0f;
    m->m[0][1] = m->m[0][2] = m->m[1][0] = m->m[1][2] = m->m[2][0] = m->m[2][1] = 0.0f;
    m->m[0][3] = move->x;
    m->m[1][3] = move->y;
    m->m[2][3] = move->z;
}

void fn_7FC8FF44(Mtx34* m, f32 x, f32 y, f32 z) {
    m->m[0][0] = m->m[1][1] = m->m[2][2] = 1.0f;
    m->m[0][1] = m->m[0][2] = m->m[1][0] = m->m[1][2] = m->m[2][0] = m->m[2][1] = 0.0f;
    m->m[0][3] = x;
    m->m[1][3] = y;
    m->m[2][3] = z;
}

const f32 kDegree = 0.017453292f;

// The parts of a turn that are not 0
static inline void PutTurnX(Mtx34* m, f32 radians) {
    const f32 sine = fn_80053A18(radians);
    const f32 cosine = fn_80053884(radians);
    m->m[0][0] = 1.0f;
    m->m[1][1] = cosine;
    m->m[1][2] = -sine;
    m->m[2][1] = sine;
    m->m[2][2] = cosine;
}

static inline void PutTurnY(Mtx34* m, f32 radians) {
    const f32 sine = fn_80053A18(radians);
    const f32 cosine = fn_80053884(radians);
    m->m[1][1] = 1.0f;
    m->m[0][0] = cosine;
    m->m[0][2] = sine;
    m->m[2][0] = -sine;
    m->m[2][2] = cosine;
}

static inline void PutTurnZ(Mtx34* m, f32 radians) {
    const f32 sine = fn_80053A18(radians);
    const f32 cosine = fn_80053884(radians);
    m->m[0][0] = cosine;
    m->m[0][1] = -sine;
    m->m[1][0] = sine;
    m->m[1][1] = cosine;
    m->m[2][2] = 1.0f;
}

static inline void SetTurnX(Mtx34* m, f32 radians) {
    PutTurnX(m, radians);
    m->m[1][0] = m->m[2][0] = m->m[0][1] = m->m[0][2] = m->m[0][3] = m->m[1][3] = m->m[2][3] = 0.0f;
}

static inline void SetTurnY(Mtx34* m, f32 radians) {
    PutTurnY(m, radians);
    m->m[1][0] = m->m[0][1] = m->m[2][1] = m->m[1][2] = m->m[0][3] = m->m[1][3] = m->m[2][3] = 0.0f;
}

static inline void SetTurnZ(Mtx34* m, f32 radians) {
    PutTurnZ(m, radians);
    m->m[2][0] = m->m[2][1] = m->m[0][2] = m->m[1][2] = m->m[0][3] = m->m[1][3] = m->m[2][3] = 0.0f;
}

Mtx34* fn_7FC8FF80(Mtx34* m, f32 degrees) {
    SetTurnX(m, kDegree * degrees);
    return m;
}

Mtx34* fn_7FC90014(Mtx34* m, f32 degrees) {
    SetTurnY(m, kDegree * degrees);
    return m;
}

Mtx34* fn_7FC900A8(Mtx34* m, f32 degrees) {
    SetTurnZ(m, kDegree * degrees);
    return m;
}

Mtx34* fn_7FC9013C(Mtx34* m, f32 radians) {
    SetTurnX(m, radians);
    return m;
}

Mtx34* fn_7FC901CC(Mtx34* m, f32 radians) {
    SetTurnY(m, radians);
    return m;
}

// For any matrix that has an inverse.
Mtx34* fn_7FC9025C(Mtx34* out, const Mtx34* m) {
    Mtx34 copy;
    Mtx34* to;
    if (m != out)
        to = out;
    else
        to = &copy;
    const f32 a = m->m[1][1] * m->m[2][2] - m->m[2][1] * m->m[1][2];
    const f32 b = -(m->m[1][0] * m->m[2][2] - m->m[2][0] * m->m[1][2]);
    const f32 c = m->m[1][0] * m->m[2][1] - m->m[2][0] * m->m[1][1];
    const f32 scale = 1.0f / (m->m[0][0] * a + m->m[0][1] * b + m->m[0][2] * c);
    to->m[0][0] = scale * a;
    to->m[1][0] = scale * b;
    to->m[2][0] = scale * c;
    to->m[0][1] = -scale * (m->m[0][1] * m->m[2][2] - m->m[2][1] * m->m[0][2]);
    to->m[1][1] = scale * (m->m[0][0] * m->m[2][2] - m->m[2][0] * m->m[0][2]);
    to->m[2][1] = -scale * (m->m[0][0] * m->m[2][1] - m->m[2][0] * m->m[0][1]);
    to->m[0][2] = scale * (m->m[0][1] * m->m[1][2] - m->m[1][1] * m->m[0][2]);
    to->m[1][2] = -scale * (m->m[0][0] * m->m[1][2] - m->m[1][0] * m->m[0][2]);
    to->m[2][2] = scale * (m->m[0][0] * m->m[1][1] - m->m[1][0] * m->m[0][1]);
    to->m[0][3] = -m->m[0][3] * to->m[0][0] - m->m[1][3] * to->m[0][1] - m->m[2][3] * to->m[0][2];
    to->m[1][3] = -m->m[0][3] * to->m[1][0] - m->m[1][3] * to->m[1][1] - m->m[2][3] * to->m[1][2];
    to->m[2][3] = -m->m[0][3] * to->m[2][0] - m->m[1][3] * to->m[2][1] - m->m[2][3] * to->m[2][2];
    if (m == out) *out = copy;
    return out;
}

static inline void Swap(f32* a, f32* b) {
    const f32 t = *a;
    *a = *b;
    *b = t;
}

// For a matrix that only turns and moves.
void fn_7FC904DC(Mtx34* out, const Mtx34* m) {
    if (m != out) *out = *m;
    Swap(&out->m[0][1], &out->m[1][0]);
    Swap(&out->m[0][2], &out->m[2][0]);
    Swap(&out->m[1][2], &out->m[2][1]);
    Vec3 move;
    Set(&move, out->m[0][3], out->m[1][3], out->m[2][3]);
    out->m[0][3] = -VecDot(reinterpret_cast<const Vec3*>(out->m[0]), &move);
    out->m[1][3] = -VecDot(reinterpret_cast<const Vec3*>(out->m[1]), &move);
    out->m[2][3] = -VecDot(reinterpret_cast<const Vec3*>(out->m[2]), &move);
}

// One number of a product: the row of a, the column of b.
static inline f32 Product(const f32* row, const Mtx34* b, s32 column) {
    f32 sum = MulAdd(b->m[1][column], row[1], b->m[0][column] * row[0]);
    return MulAdd(b->m[2][column], row[2], sum);
}

void fn_7FC90610(Mtx34* out, const Mtx34* a, const Mtx34* b) {
    Mtx34 result;
    for (int i = 0; i < 3; i++) {
        for (int j = 0; j < 4; j++) result.m[i][j] = Product(a->m[i], b, j);
        result.m[i][2] = 0.0f * a->m[i][3] + result.m[i][2];
        result.m[i][3] = a->m[i][3] + result.m[i][3];
    }
    *out = result;
}

static inline void ScaleRow(f32* row, f32 scale) {
    for (int i = 0; i < 4; i++) row[i] *= scale;
}

void fn_7FC906DC(Mtx34* m, const Vec3* scale) {
    const f32 x = scale->x, y = scale->y, z = scale->z;
    ScaleRow(m->m[0], x);
    ScaleRow(m->m[1], y);
    ScaleRow(m->m[2], z);
}

void fn_7FC90730(Mtx34* m, f32 x, f32 y, f32 z) {
    ScaleRow(m->m[0], x);
    ScaleRow(m->m[1], y);
    ScaleRow(m->m[2], z);
}

void fn_7FC9077C(Mtx34* m, f32 scale) {
    ScaleRow(m->m[0], scale);
    ScaleRow(m->m[1], scale);
    ScaleRow(m->m[2], scale);
}

void fn_7FC907C8(Mtx34* m, const Vec3* move) {
    const f32 x = m->m[0][3] + move->x, y = m->m[1][3] + move->y, z = m->m[2][3] + move->z;
    m->m[0][3] = x;
    m->m[1][3] = y;
    m->m[2][3] = z;
}

void fn_7FC907F8(Mtx34* m, f32 x, f32 y, f32 z) {
    m->m[0][3] += x;
    m->m[1][3] += y;
    m->m[2][3] += z;
}

void fn_7FC90820(Mtx34* m, f32 degrees) {
    Mtx34 turn;
    PutTurnX(&turn, kDegree * degrees);
    turn.m[1][0] = turn.m[2][0] = turn.m[0][1] = turn.m[0][2] = 0.0f;
    turn.m[0][3] = turn.m[1][3] = turn.m[2][3] = 0.0f;
    fn_7FC90610(m, &turn, m);
}

void fn_7FC908C0(Mtx34* m, f32 degrees) {
    Mtx34 turn;
    PutTurnY(&turn, kDegree * degrees);
    turn.m[1][0] = turn.m[0][1] = turn.m[2][1] = turn.m[1][2] = 0.0f;
    turn.m[0][3] = turn.m[1][3] = turn.m[2][3] = 0.0f;
    fn_7FC90610(m, &turn, m);
}

void fn_7FC90960(Mtx34* m, f32 degrees) {
    Mtx34 turn;
    PutTurnZ(&turn, kDegree * degrees);
    turn.m[2][0] = turn.m[2][1] = turn.m[0][2] = turn.m[1][2] = 0.0f;
    turn.m[0][3] = turn.m[1][3] = turn.m[2][3] = 0.0f;
    fn_7FC90610(m, &turn, m);
}

void fn_7FC90A00(Mtx34* m, f32 radians) {
    Mtx34 turn;
    PutTurnY(&turn, radians);
    turn.m[1][0] = turn.m[0][1] = turn.m[2][1] = turn.m[1][2] = 0.0f;
    turn.m[0][3] = turn.m[1][3] = turn.m[2][3] = 0.0f;
    fn_7FC90610(m, &turn, m);
}

// In double precision like fn_7FC8E954, and not rounded at the end either.
f32 fn_7FC90A9C(const Vec3* v) {
    f64 sq = f64(v->x) * v->x;
    sq = MulAdd64(v->y, v->y, sq);
    sq = MulAdd64(v->z, v->z, sq);
    if (sq == 0.0) return sq;
    f64 guess = ROOT_GUESS(sq);
    guess = guess * 0.5 * MulSubFrom64(sq, guess * guess, 3.0);
    guess = guess * 0.5 * MulSubFrom64(sq, guess * guess, 3.0);
    guess = guess * 0.5 * MulSubFrom64(sq, guess * guess, 3.0);
    return sq * guess;
}

f32 fn_7FC90B08(const Vec3* a, const Vec3* b) {
    Vec3 between;
    VecSub(&between, a, b);
    return fn_7FC90A9C(&between);
}

void fn_7FC90B50(Vec3* out, const Vec3* a, const Vec3* b, f32 part) {
    const f32 rest = 1.0f - part;
    out->x = a->x * part + b->x * rest;
    out->y = a->y * part + b->y * rest;
    out->z = a->z * part + b->z * rest;
}

static inline void SetViewRow(f32* row, const Vec3* eye, const Vec3* axis) {
    row[0] = axis->x;
    row[1] = axis->y;
    row[2] = axis->z;
    row[3] = -(eye->x * axis->x + eye->y * axis->y + eye->z * axis->z);
}

void fn_7FC90BA4(Mtx34* m, const Vec3* eye, const Vec3* up, const Vec3* at) {
    Vec3 z, x, y;
    VecSub(&z, eye, at);
    fn_7FC90D50(&z);
    fn_7FC8FC40(&x, up, &z);
    fn_7FC90D50(&x);
    fn_7FC8FC40(&y, &z, &x);
    SetViewRow(m->m[0], eye, &x);
    SetViewRow(m->m[1], eye, &y);
    SetViewRow(m->m[2], eye, &z);
}

static inline void QuickUnit(Vec3* out, const Vec3* v) {
    const f64 zx = MulAdd64(v->z, v->z, v->x * v->x);
    const f64 scale = ROOT_GUESS(f32(zx + v->y * v->y));
    const f32 x = v->x * scale, y = v->y * scale, z = v->z * scale;
    out->x = x;
    out->y = y;
    out->z = z;
}

void fn_7FC90D24(Vec3* v) { QuickUnit(v, v); }

f32 fn_7FC90D50(Vec3* v) {
    const f32 length = fn_7FC90A9C(v);
    if (length > kTiny) {
        const f32 scale = 1.0f / length;
        v->x *= scale;
        v->y *= scale;
        v->z *= scale;
    }
    return length;
}

Vec3* fn_7FC90DB8(Vec3* out, const Vec3* v) {
    QuickUnit(out, v);
    return out;
}

f32 fn_7FC90DE4(Vec3* out, const Vec3* v) {
    const f32 length = fn_7FC90A9C(v);
    if (length > kTiny) {
        const f32 scale = 1.0f / length;
        out->x = v->x * scale;
        out->y = v->y * scale;
        out->z = v->z * scale;
    } else if (v != out) {
        *out = *v;
    }
    return length;
}

// Turns the sign of one part of v that isn't 0 and takes the cross product.
Vec3* fn_7FC90E7C(Vec3* out, const Vec3* v) {
    Vec3 u;
    u.y = v->y;
    u.z = v->z;
    u.x = v->x;
    if (0.0f != u.y) {
        u.y = -u.y;
    } else if (0.0f != u.z) {
        u.z = -u.z;
    } else if (0.0f != u.x) {
        u.x = -u.x;
    } else {
        out->x = 1.0f;
        out->y = 0.0f;
        out->z = 0.0f;
        return out;
    }
    Vec3 cross;
    cross.x = v->y * u.x - v->z * u.z;
    cross.y = v->z * u.y - v->x * u.x;
    cross.z = v->x * u.z - v->y * u.y;
    fn_7FC90DE4(out, &cross);
    return out;
}

void fn_7FC90F54(Vec3* out, s32 column, const Mtx34* m) {
    out->x = m->m[0][column];
    out->y = m->m[1][column];
    out->z = m->m[2][column];
}

void fn_7FC90F78(Vec3* out, const Mtx34* m) {
    out->x = m->m[0][3];
    out->y = m->m[1][3];
    out->z = m->m[2][3];
}

// fn_7FC8E9E0 again: the wrapper that both could share does not come out the same.
static inline void Turn(Vec3* out, const Vec3* v, const Vec4* rotation) {
    const f32 w = -(rotation->x * v->x + rotation->y * v->y + rotation->z * v->z);
    const f32 x = rotation->w * v->x + rotation->y * v->z - rotation->z * v->y;
    const f32 y = rotation->w * v->y + rotation->z * v->x - rotation->x * v->z;
    const f32 z = rotation->w * v->z + rotation->x * v->y - rotation->y * v->x;
    out->x = rotation->w * x - w * rotation->x + z * rotation->y - y * rotation->z;
    out->y = rotation->w * y - w * rotation->y + x * rotation->z - z * rotation->x;
    out->z = rotation->w * z - w * rotation->z + y * rotation->x - x * rotation->y;
}

Vec3* fn_7FC90F94(Vec3* out, const Vec3* v, const Vec3* axis, f32 degrees) {
    Vec4 rotation;
    TurnAroundDegrees(&rotation, axis, degrees);
    Turn(out, v, &rotation);
    return out;
}

#define SWAP_ROWS(a, b) { f32* const swapped = a; a = b; b = swapped; }

// Gauss and Jordan's way on the matrix with the identity beside it, each time with the row that starts with the largest
// number. False if there is no inverse.
bool fn_7FC9116C(Mtx44* out, const Mtx44* m) {
    f32 rows[4][8];
    f32 m0, m1, m2, m3, s;
    f32 *r0, *r1, *r2, *r3;
    r0 = rows[0];
    r1 = rows[1];
    r2 = rows[2];
    r3 = rows[3];
    r0[0] = m->m[0][0];
    r0[1] = m->m[1][0];
    r0[2] = m->m[2][0];
    r0[3] = m->m[3][0];
    r0[4] = 1.0f;
    r0[5] = r0[6] = r0[7] = 0.0f;
    r1[0] = m->m[0][1];
    r1[1] = m->m[1][1];
    r1[2] = m->m[2][1];
    r1[3] = m->m[3][1];
    r1[5] = 1.0f;
    r1[4] = r1[6] = r1[7] = 0.0f;
    r2[0] = m->m[0][2];
    r2[1] = m->m[1][2];
    r2[2] = m->m[2][2];
    r2[3] = m->m[3][2];
    r2[6] = 1.0f;
    r2[4] = r2[5] = r2[7] = 0.0f;
    r3[0] = m->m[0][3];
    r3[1] = m->m[1][3];
    r3[2] = m->m[2][3];
    r3[3] = m->m[3][3];
    r3[7] = 1.0f;
    r3[4] = r3[5] = r3[6] = 0.0f;

    if (FAbs(r3[0]) > FAbs(r2[0])) SWAP_ROWS(r3, r2);
    if (FAbs(r2[0]) > FAbs(r1[0])) SWAP_ROWS(r2, r1);
    if (FAbs(r1[0]) > FAbs(r0[0])) SWAP_ROWS(r1, r0);
    if (0.0f == r0[0]) return false;
    m1 = r1[0] / r0[0];
    m2 = r2[0] / r0[0];
    m3 = r3[0] / r0[0];
    s = r0[1];
    r1[1] -= m1 * s;
    r2[1] -= m2 * s;
    r3[1] -= m3 * s;
    s = r0[2];
    r1[2] -= m1 * s;
    r2[2] -= m2 * s;
    r3[2] -= m3 * s;
    s = r0[3];
    r1[3] -= m1 * s;
    r2[3] -= m2 * s;
    r3[3] -= m3 * s;
    s = r0[4];
    if (0.0f != s) {
        r1[4] -= m1 * s;
        r2[4] -= m2 * s;
        r3[4] -= m3 * s;
    }
    s = r0[5];
    if (0.0f != s) {
        r1[5] -= m1 * s;
        r2[5] -= m2 * s;
        r3[5] -= m3 * s;
    }
    s = r0[6];
    if (0.0f != s) {
        r1[6] -= m1 * s;
        r2[6] -= m2 * s;
        r3[6] -= m3 * s;
    }
    s = r0[7];
    if (0.0f != s) {
        r1[7] -= m1 * s;
        r2[7] -= m2 * s;
        r3[7] -= m3 * s;
    }

    if (FAbs(r3[1]) > FAbs(r2[1])) SWAP_ROWS(r3, r2);
    if (FAbs(r2[1]) > FAbs(r1[1])) SWAP_ROWS(r2, r1);
    if (0.0f == r1[1]) return false;
    m2 = r2[1] / r1[1];
    m3 = r3[1] / r1[1];
    r2[2] -= m2 * r1[2];
    r3[2] -= m3 * r1[2];
    r2[3] -= m2 * r1[3];
    r3[3] -= m3 * r1[3];
    s = r1[4];
    if (0.0f != s) {
        r2[4] -= m2 * s;
        r3[4] -= m3 * s;
    }
    s = r1[5];
    if (0.0f != s) {
        r2[5] -= m2 * s;
        r3[5] -= m3 * s;
    }
    s = r1[6];
    if (0.0f != s) {
        r2[6] -= m2 * s;
        r3[6] -= m3 * s;
    }
    s = r1[7];
    if (0.0f != s) {
        r2[7] -= m2 * s;
        r3[7] -= m3 * s;
    }

    if (FAbs(r3[2]) > FAbs(r2[2])) SWAP_ROWS(r3, r2);
    if (0.0f == r2[2]) return false;
    m3 = r3[2] / r2[2];
    r3[3] -= m3 * r2[3];
    r3[4] -= m3 * r2[4];
    r3[5] -= m3 * r2[5];
    r3[6] -= m3 * r2[6];
    r3[7] -= m3 * r2[7];

    if (0.0f == r3[3]) return false;
    // and back
    s = 1.0f / r3[3];
    r3[4] *= s;
    r3[5] *= s;
    r3[6] *= s;
    r3[7] *= s;

    m2 = r2[3];
    s = 1.0f / r2[2];
    r2[4] = s * (r2[4] - r3[4] * m2);
    r2[5] = s * (r2[5] - r3[5] * m2);
    r2[6] = s * (r2[6] - r3[6] * m2);
    r2[7] = s * (r2[7] - r3[7] * m2);
    m1 = r1[3];
    r1[4] -= r3[4] * m1;
    r1[5] -= r3[5] * m1;
    r1[6] -= r3[6] * m1;
    r1[7] -= r3[7] * m1;
    m0 = r0[3];
    r0[4] -= r3[4] * m0;
    r0[5] -= r3[5] * m0;
    r0[6] -= r3[6] * m0;
    r0[7] -= r3[7] * m0;

    m1 = r1[2];
    s = 1.0f / r1[1];
    r1[4] = s * (r1[4] - r2[4] * m1);
    r1[5] = s * (r1[5] - r2[5] * m1);
    r1[6] = s * (r1[6] - r2[6] * m1);
    r1[7] = s * (r1[7] - r2[7] * m1);
    m0 = r0[2];
    r0[4] -= r2[4] * m0;
    r0[5] -= r2[5] * m0;
    r0[6] -= r2[6] * m0;
    r0[7] -= r2[7] * m0;

    m0 = r0[1];
    s = 1.0f / r0[0];
    r0[4] = s * (r0[4] - r1[4] * m0);
    r0[5] = s * (r0[5] - r1[5] * m0);
    r0[6] = s * (r0[6] - r1[6] * m0);
    r0[7] = s * (r0[7] - r1[7] * m0);

    out->m[0][0] = r0[4];
    out->m[1][0] = r0[5];
    out->m[2][0] = r0[6];
    out->m[3][0] = r0[7];
    out->m[0][1] = r1[4];
    out->m[1][1] = r1[5];
    out->m[2][1] = r1[6];
    out->m[3][1] = r1[7];
    out->m[0][2] = r2[4];
    out->m[1][2] = r2[5];
    out->m[2][2] = r2[6];
    out->m[3][2] = r2[7];
    out->m[0][3] = r3[4];
    out->m[1][3] = r3[5];
    out->m[2][3] = r3[6];
    out->m[3][3] = r3[7];
    return true;
}

#undef SWAP_ROWS
