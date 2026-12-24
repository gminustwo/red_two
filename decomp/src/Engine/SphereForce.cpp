#include "Engine/Math.hpp"
#include "Engine/Physics.hpp"
#include "Game/CraftParts.hpp"
#include "System/Heap.hpp"

extern const u32 lbl_7FDBE170[];    // the table of virtual functions

SphereForce::SphereForce() {
#ifndef __MWERKS__          // that one does it by itself
    SetTable(this, 0, lbl_7FDBE170);
#endif
    mLimited = false;
    VecZero(&mCenter);
    mRadius = 1.0f;
    mStrength = 0.0f;
    x1c_ = 0.0f;
}

// The compiler's form of a destructor: kind says whether to free the memory as well.
SphereForce* fn_7FC2AE2C(SphereForce* sphere, s16 kind) {
    if (sphere) {
        SetTable(sphere, 0, lbl_7FDBE170);
        fn_7FC2AACC(sphere, 0);
        if (kind > 0) MemDelete(sphere);
    }
    return sphere;
}

static inline bool IsSmall(const Vec3* v, f32 tolerance) {
    if (FAbs(v->x) <= tolerance && FAbs(v->y) <= tolerance && FAbs(v->z) <= tolerance) return true;
    return false;
}

void SphereForceApply(SphereForce* sphere, f32 dt, const LargeVector* mass, const LargeVector* pos, const LargeVector* speed,
                      LargeVector* force, LargeVector* implicit) {
    for (u32 i = 0; i < Count(implicit); i++) {
        Vec3 push;
        Vec3 way;
        VecSub(&way, &sphere->mCenter, &At(pos, i));
        f32 distance;
        if (IsSmall(&way, 1e-6f))
            distance = 0.0f;
        else
            distance = fn_7FC90A9C(&way);
        f32 part = distance / sphere->mRadius;
        if (part < 0.0f) part = 0.0f;
        if (part > 1.0f) part = 1.0f;
        part = 1.0f - part;
        if (0.0f != part) {
            const f32 strength = part * sphere->mStrength;
            VecSub(&push, &At(pos, i), &sphere->mCenter);
            fn_7FC90D50(&push);
            VecScale(&push, &push, strength);
            At(implicit, i).x = At(implicit, i).x + push.x * At(mass, i).x;
            At(implicit, i).y = At(implicit, i).y + push.y * At(mass, i).y;
            At(implicit, i).z = At(implicit, i).z + push.z * At(mass, i).z;
        }
    }
}
