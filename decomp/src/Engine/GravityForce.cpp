#include "Engine/Physics.hpp"
#include "Game/CraftParts.hpp"
#include "System/Heap.hpp"

extern const u32 lbl_7FDBE120[];    // the table of virtual functions

GravityForce::GravityForce(const Vec3* pull) {
#ifndef __MWERKS__          // that one does it by itself
    SetTable(this, 0, lbl_7FDBE120);
#endif
    mPull = *pull;
    mLimited = false;
}

// The compiler's form of a destructor: kind says whether to free the memory as well.
GravityForce* fn_7FC2ACF0(GravityForce* gravity, s16 kind) {
    if (gravity) {
        SetTable(gravity, 0, lbl_7FDBE120);
        fn_7FC2AACC(gravity, 0);
        if (kind > 0) MemDelete(gravity);
    }
    return gravity;
}

void GravityForceApply(GravityForce* gravity, f32 dt, const LargeVector* mass, const LargeVector* pos, const LargeVector* speed,
                       LargeVector* force, LargeVector* implicit) {
    for (u32 i = 0; i < Count(implicit); i++) {
        if (0.0f != At(mass, i).x) VecAddScaled(&At(implicit, i), &At(implicit, i), gravity->GetPull(), At(mass, i).x);
    }
}
