#include "Engine/Math.hpp"
#include "Engine/Placement.hpp"

const f32 kTiny = 1e-6f;
const f32 kZero = 1e-7f;
const f32 kDegrees = 57.29578f;

void PlacementReset(Placement* place) {
    place->mPos.x = place->mPos.y = place->mPos.z = 0.0f;
    place->mAxes[2][0] = place->mAxes[2][1] = 0.0f;
    place->mAxes[2][2] = 1.0f;
    place->mAxes[1][0] = place->mAxes[1][2] = 0.0f;
    place->mAxes[1][1] = 1.0f;
    place->mAxes[0][0] = 1.0f;
    place->mAxes[0][1] = place->mAxes[0][2] = 0.0f;
    place->x30_.x = place->x30_.y = place->x30_.z = place->x3c_ = 0.0f;
    place->mScale = 1.0f;
}

static inline void SetAxes(Placement* place, const Mtx34* m) {
    place->mAxes[0][0] = m->m[0][0];
    place->mAxes[0][1] = m->m[1][0];
    place->mAxes[0][2] = m->m[2][0];
    place->mAxes[1][0] = m->m[0][1];
    place->mAxes[1][1] = m->m[1][1];
    place->mAxes[1][2] = m->m[2][1];
    place->mAxes[2][0] = m->m[0][2];
    place->mAxes[2][1] = m->m[1][2];
    place->mAxes[2][2] = m->m[2][2];
}

void PlacementSet(Placement* place, const Vec3* pos, f32 degreesX, f32 degreesY, f32 degreesZ) {
    Mtx34 m;
    fn_7FC8FF80(&m, degreesX);
    fn_7FC908C0(&m, degreesY);
    fn_7FC90960(&m, degreesZ);
    SetAxes(place, &m);
    if (pos) place->mPos = *pos;
}

static inline f32 Atan2(f32 y, f32 x) { return fn_80053680(y, x); }

void PlacementAngles(const Placement* place, Vec3* radians) {
    const f32 flat = fn_7FC8E954(place->mAxes[0][0] * place->mAxes[0][0] + place->mAxes[0][1] * place->mAxes[0][1]);
    if (flat > kTiny) {
        radians->x = Atan2(place->mAxes[1][2], place->mAxes[2][2]);
        radians->y = Atan2(-place->mAxes[0][2], flat);
        radians->z = Atan2(place->mAxes[0][1], place->mAxes[0][0]);
    } else {            // straight up or down
        radians->x = Atan2(-place->mAxes[2][1], place->mAxes[1][1]);
        radians->y = Atan2(-place->mAxes[0][2], flat);
        radians->z = 0.0f;
    }
}

void PlacementTransform(Placement* place, const Mtx34* m, bool keepSpeed) {
    fn_7FC8F9F0(&place->mPos, m, &place->mPos);
    fn_7FC8FBEC(&place->mAxis.x, m, &place->mAxis.x);
    fn_7FC8FBEC(&place->mAxis.y, m, &place->mAxis.y);
    fn_7FC8FBEC(&place->mAxis.z, m, &place->mAxis.z);
    if (!keepSpeed) fn_7FC8FBEC(&place->x30_, m, &place->x30_);
}

// Paired-single code in the original.
Mtx34* PlacementMatrix(const Placement* place, Mtx34* m) {
    const f32 scale = place->mScale;
    const f32 xx = place->mAxes[0][0] * scale, xy = place->mAxes[0][1] * scale, xz = place->mAxes[0][2] * scale;
    const f32 yx = place->mAxes[1][0] * scale, yy = place->mAxes[1][1] * scale, yz = place->mAxes[1][2] * scale;
    const f32 zx = place->mAxes[2][0] * scale, zy = place->mAxes[2][1] * scale, zz = place->mAxes[2][2] * scale;
    const Vec3 pos = place->mPos;
    m->m[0][0] = xx;
    m->m[0][1] = yx;
    m->m[0][2] = zx;
    m->m[0][3] = pos.x;
    m->m[1][0] = xy;
    m->m[1][1] = yy;
    m->m[1][2] = zy;
    m->m[1][3] = pos.y;
    m->m[2][0] = xz;
    m->m[2][1] = yz;
    m->m[2][2] = zz;
    m->m[2][3] = pos.z;
    return m;
}

#ifdef __MWERKS__
#pragma peephole off            // what the compiler does by itself after an assembly function
#endif

Mtx34* PlacementMatrixScaled(const Placement* place, Mtx34* m, f32 scale) {
    m->m[0][0] = place->mAxes[0][0] * scale;
    m->m[1][0] = place->mAxes[0][1] * scale;
    m->m[2][0] = place->mAxes[0][2] * scale;
    m->m[0][1] = place->mAxes[1][0] * scale;
    m->m[1][1] = place->mAxes[1][1] * scale;
    m->m[2][1] = place->mAxes[1][2] * scale;
    m->m[0][2] = place->mAxes[2][0] * scale;
    m->m[1][2] = place->mAxes[2][1] * scale;
    m->m[2][2] = place->mAxes[2][2] * scale;
    m->m[0][3] = place->mPos.x;
    m->m[1][3] = place->mPos.y;
    m->m[2][3] = place->mPos.z;
    return m;
}

Mtx34* PlacementMatrixStretched(const Placement* place, Mtx34* m, const Vec3* scale) {
    m->m[0][0] = place->mAxes[0][0] * scale->x;
    m->m[1][0] = place->mAxes[0][1] * scale->x;
    m->m[2][0] = place->mAxes[0][2] * scale->x;
    m->m[0][1] = place->mAxes[1][0] * scale->y;
    m->m[1][1] = place->mAxes[1][1] * scale->y;
    m->m[2][1] = place->mAxes[1][2] * scale->y;
    m->m[0][2] = place->mAxes[2][0] * scale->z;
    m->m[1][2] = place->mAxes[2][1] * scale->z;
    m->m[2][2] = place->mAxes[2][2] * scale->z;
    m->m[0][3] = place->mPos.x;
    m->m[1][3] = place->mPos.y;
    m->m[2][3] = place->mPos.z;
    return m;
}

void PlacementFromMatrix(Placement* place, const Mtx34* m) {
    place->mAxes[0][0] = m->m[0][0];
    place->mAxes[0][1] = m->m[1][0];
    place->mAxes[0][2] = m->m[2][0];
    fn_7FC90D50(&place->mAxis.x);
    place->mAxes[1][0] = m->m[0][1];
    place->mAxes[1][1] = m->m[1][1];
    place->mAxes[1][2] = m->m[2][1];
    fn_7FC90D50(&place->mAxis.y);
    Vec3 ahead;
    ahead.x = m->m[0][2];
    ahead.y = m->m[1][2];
    ahead.z = m->m[2][2];
    place->x3c_ = fn_7FC90DE4(&place->mAxis.z, &ahead);
    VecScale(&place->x30_, &place->mAxis.z, place->x3c_);
    place->mPos.x = m->m[0][3];
    place->mPos.y = m->m[1][3];
    place->mPos.z = m->m[2][3];
    place->mScale = 1.0f;
}

#ifdef __MWERKS__
#define RootEstimate(x) __frsqrte(x)
#else
#define RootEstimate(x) __builtin_ppc_frsqrte(x)
#endif

static inline f32 LengthSq(f32 x, f32 y, f32 z) {
#ifndef __MWERKS__
#pragma clang fp contract(on)
#endif
    f32 sq = x * x;
    sq = y * y + sq;
    return z * z + sq;
}

// The square root by the chip's estimate of 1 / sqrt(sq) and three steps to make that better, as the original's paired-
// single code has it.
static inline f32 Root(f32 sq, f64 estimate) {
#ifndef __MWERKS__
#pragma clang fp contract(on)
#endif
    f32 square = f32(estimate * estimate);
    f32 root = f32(estimate * 0.5) * (3.0f - sq * square);
    square = root * root;
    root = root * 0.5f * (3.0f - sq * square);
    square = root * root;
    root = root * 0.5f * (3.0f - sq * square);
    return sq * root;
}

void PlacementFromScaledMatrix(Placement* place, const Mtx34* m) {
    const f32 xx = LengthSq(m->m[0][0], m->m[1][0], m->m[2][0]);
    const f32 yy = LengthSq(m->m[0][1], m->m[1][1], m->m[2][1]);
    const f32 zz = LengthSq(m->m[0][2], m->m[1][2], m->m[2][2]);
    const f32 x = Root(xx, f32(RootEstimate(xx)));      // x and y are a pair: their estimates are single
    const f32 y = Root(yy, f32(RootEstimate(yy)));
    const f32 z = Root(zz, RootEstimate(zz));
    place->mScale = 1.0f;
    place->mPos.x = m->m[0][3];
    place->mPos.y = m->m[1][3];
    place->mPos.z = m->m[2][3];
    place->mAxes[0][0] = m->m[0][0] / x;
    place->mAxes[0][1] = m->m[1][0] / x;
    place->mAxes[0][2] = m->m[2][0] / x;
    place->mAxes[1][0] = m->m[0][1] / y;
    place->mAxes[1][1] = m->m[1][1] / y;
    place->mAxes[1][2] = m->m[2][1] / y;
    place->mAxes[2][0] = m->m[0][2] / z;
    place->mAxes[2][1] = m->m[1][2] / z;
    place->mAxes[2][2] = m->m[2][2] / z;
}

void PlacementSetAxes(Placement* place, const Mtx34* m) { SetAxes(place, m); }

static inline void Square(Placement* place) {
    Vec3 side;
    fn_7FC90D50(&place->mAxis.z);
    fn_7FC8FC40(&side, &place->mAxis.y, &place->mAxis.z);
    fn_7FC8F8B4(&place->mAxis.y, &place->mAxis.z, &side);
    fn_7FC8FC40(&place->mAxis.x, &place->mAxis.y, &place->mAxis.z);
}

static inline void CleanUp(Placement* place) {
    if (FAbs(place->mAxes[2][0]) < kZero) place->mAxes[2][0] = 0.0f;
    if (FAbs(place->mAxes[2][1]) < kZero) place->mAxes[2][1] = 0.0f;
    if (FAbs(place->mAxes[2][2]) < kZero) place->mAxes[2][2] = 0.0f;
    if (FAbs(place->mAxes[1][0]) < kZero) place->mAxes[1][0] = 0.0f;
    if (FAbs(place->mAxes[1][1]) < kZero) place->mAxes[1][1] = 0.0f;
    if (FAbs(place->mAxes[1][2]) < kZero) place->mAxes[1][2] = 0.0f;
    if (FAbs(place->mAxes[0][0]) < kZero) place->mAxes[0][0] = 0.0f;
    if (FAbs(place->mAxes[0][1]) < kZero) place->mAxes[0][1] = 0.0f;
    if (FAbs(place->mAxes[0][2]) < kZero) place->mAxes[0][2] = 0.0f;
}

void PlacementSquare(Placement* place) { Square(place); }

void PlacementSquareClean(Placement* place) {
    Square(place);
    CleanUp(place);
}

void PlacementSquareAround(Placement* place, s32 axis) {
    Vec3 side;
    switch (axis) {
    case kAxisX:
        fn_7FC90D50(&place->mAxis.x);
        fn_7FC8FC40(&side, &place->mAxis.x, &place->mAxis.y);
        fn_7FC8F8B4(&place->mAxis.y, &side, &place->mAxis.x);
        fn_7FC8FC40(&place->mAxis.z, &place->mAxis.x, &place->mAxis.y);
        break;
    case kAxisY:
        fn_7FC90D50(&place->mAxis.y);
        fn_7FC8FC40(&side, &place->mAxis.y, &place->mAxis.z);
        fn_7FC8F8B4(&place->mAxis.z, &side, &place->mAxis.y);
        fn_7FC8FC40(&place->mAxis.x, &place->mAxis.y, &place->mAxis.z);
        break;
    default:
        fn_7FC90D50(&place->mAxis.z);
        fn_7FC8FC40(&side, &place->mAxis.z, &place->mAxis.x);
        fn_7FC8F8B4(&place->mAxis.x, &side, &place->mAxis.z);
        fn_7FC8FC40(&place->mAxis.y, &place->mAxis.z, &place->mAxis.x);
        break;
    }
}

void PlacementSquareAroundClean(Placement* place, s32 axis) {
    PlacementSquareAround(place, axis);
    CleanUp(place);
}

static inline void Rotate(Placement* place, const Vec4* rotation) {
    fn_7FC8E9E0(&place->mAxis.z, &place->mAxis.z, rotation);
    fn_7FC8E9E0(&place->mAxis.y, &place->mAxis.y, rotation);
    fn_7FC8FC40(&place->mAxis.x, &place->mAxis.y, &place->mAxis.z);
}

static inline void RotateAround(Placement* place, const Vec3* axis, f32 degrees) {
    Vec4 rotation;
    fn_7FC8EAD4(&rotation, axis, degrees);
    Rotate(place, &rotation);
}

void PlacementRotate(Placement* place, const Vec4* rotation) { Rotate(place, rotation); }

void PlacementRotateAround(Placement* place, const Vec3* axis, f32 degrees) { RotateAround(place, axis, degrees); }

void PlacementRotateAxis(Placement* place, s32 axis, f32 degrees) {
    switch (axis) {
    case kAxisX: RotateAround(place, &place->mAxis.x, degrees); break;
    case kAxisY: RotateAround(place, &place->mAxis.y, degrees); break;
    default: RotateAround(place, &place->mAxis.z, degrees); break;
    }
}

void PlacementTurnTo(Placement* place, const Placement* target, f32 most) {
    Vec4 rotation;
    Vec3 way, axis;
    VecSub(&way, &target->mPos, &place->mPos);
    if (fn_7FC90D50(&way) > 0.0f) {
        fn_7FC8FC40(&axis, &place->mAxis.z, &way);
        const f32 angle = fn_7FC8DE10(VecDot(&place->mAxis.z, &way));
        fn_7FC8EBB0(&rotation, &axis, FAbs(angle) < most ? angle : most);
        fn_7FC8E9E0(&place->mAxis.z, &place->mAxis.z, &rotation);
        fn_7FC8E9E0(&place->mAxis.x, &place->mAxis.x, &rotation);
        fn_7FC8E9E0(&place->mAxis.y, &place->mAxis.y, &rotation);
    }
}

static inline f32 Smaller(f32 a, f32 b) {
    if (a < b) return a;
    return b;
}

void PlacementTurnLike(Placement* place, const Placement* other, f32 most) {
    const f32 x = VecDot(&place->mAxis.x, &other->mAxis.x);
    const f32 y = VecDot(&place->mAxis.y, &other->mAxis.y);
    const f32 z = VecDot(&place->mAxis.z, &other->mAxis.z);
    f32 cosine = Smaller(x, y);
    cosine = Smaller(cosine, z);
    if (cosine < 1.0f) {
        Mtx34 m;
        Vec4 to, rotation;
        PlacementMatrix(other, &m);
        fn_7FC8F184(&to, &m);
        PlacementMatrix(place, &m);
        fn_7FC8F184(&rotation, &m);
        fn_7FC8F0C4(&rotation, &rotation, &to, most / fn_7FC8DE10(cosine));
        fn_7FC8F304(&m, &rotation);
        SetAxes(place, &m);
        Square(place);
    }
}

void PlacementAim(Placement* place, const Vec3* dir, s32 axis) {
    const Vec3* now;
    switch (axis) {
    case kAxisX: now = &place->mAxis.x; break;
    case kAxisY: now = &place->mAxis.y; break;
    default: now = &place->mAxis.z; break;
    }
    const f32 cosine = VecDot(now, dir);
    if (cosine > -0.999999f) {
        if (cosine < 0.999999f) {
            Vec4 rotation;
            Vec3 cross;
            fn_7FC8FC40(&cross, now, dir);
            const f32 root = fn_7FC8E954(2.0f * (1.0f + cosine));
            const f32 scale = 1.0f / root;
            rotation.x = cross.x * scale;
            rotation.y = cross.y * scale;
            rotation.z = cross.z * scale;
            rotation.w = 0.5f * root;
            Rotate(place, &rotation);
        }
    } else {            // the opposite way: half a turn
        switch (axis) {
        case kAxisX:
            VecNeg(&place->mAxis.y, &place->mAxis.y);
            VecNeg(&place->mAxis.z, &place->mAxis.z);
            break;
        case kAxisY:
            VecNeg(&place->mAxis.x, &place->mAxis.x);
            VecNeg(&place->mAxis.z, &place->mAxis.z);
            break;
        default:
            VecNeg(&place->mAxis.x, &place->mAxis.x);
            VecNeg(&place->mAxis.y, &place->mAxis.y);
            break;
        }
    }
    switch (axis) {
    case kAxisX: place->mAxis.x = *dir; break;
    case kAxisY: place->mAxis.y = *dir; break;
    default: place->mAxis.z = *dir; break;
    }
    PlacementSquareAroundClean(place, axis);
}

// How far dir is turned from one axis to the next, seen along the third.
bool PlacementAngleTo(const Placement* place, f32* degrees, const Vec3* dir, s32 plane) {
    if (dir->x * dir->x + dir->y * dir->y + dir->z * dir->z > kTiny) {
        Vec3 flat;
        switch (plane) {
        case kPlaneXY: {
            const f32 along = VecDot(dir, &place->mAxis.z);
            if (FAbs(along) < 0.999999f) {
                VecSubScaled(&flat, dir, &place->mAxis.z, along);
                fn_7FC90D50(&flat);
                f32 angle = kDegrees * fn_7FC8DE10(VecDot(&flat, &place->mAxis.x));
                if (VecDot(&flat, &place->mAxis.y) < 0.0f) angle = -angle;
                *degrees = angle;
                return true;
            }
            break;
        }
        case kPlaneYZ: {
            const f32 along = VecDot(dir, &place->mAxis.x);
            if (FAbs(along) < 0.999999f) {
                VecSubScaled(&flat, dir, &place->mAxis.x, along);
                fn_7FC90D50(&flat);
                f32 angle = kDegrees * fn_7FC8DE10(VecDot(&flat, &place->mAxis.y));
                if (VecDot(&flat, &place->mAxis.z) < 0.0f) angle = -angle;
                *degrees = angle;
                return true;
            }
            break;
        }
        case kPlaneZX:
        default: {
            const f32 along = VecDot(dir, &place->mAxis.y);
            if (FAbs(along) < 0.999999f) {
                VecSubScaled(&flat, dir, &place->mAxis.y, along);
                fn_7FC90D50(&flat);
                f32 angle = kDegrees * fn_7FC8DE10(VecDot(&flat, &place->mAxis.z));
                if (VecDot(&flat, &place->mAxis.x) < 0.0f) angle = -angle;
                *degrees = angle;
                return true;
            }
            break;
        }
        }
    }
    *degrees = 0.0f;
    return false;
}

void PlacementLead(const Placement* target, const Placement* from, Vec3* out, f32 speed) {
    f32 ahead = 0.0f;
    if (speed > 0.0f) {
        Vec3 way;
        VecSub(&way, &from->mPos, &target->mPos);
        const f32 distance = fn_7FC90D50(&way);
        if (distance > 0.0f) {
            const f32 cosine = VecDot(&way, &target->mAxis.z);
            ahead = cosine * cosine;
            if (ahead > 1.0f) ahead = 1.0f;
            ahead = distance * target->x3c_ * fn_7FC8E954(1.0f - ahead) / speed;
        }
    }
    VecAddScaled(out, &target->mPos, &target->mAxis.z, ahead);
}
