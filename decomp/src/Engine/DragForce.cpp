#include "Engine/Physics.hpp"
#include "Game/CraftParts.hpp"
#include "System/Heap.hpp"

extern const u32 lbl_7FDBE0D0[];    // the table of virtual functions

DragForce::DragForce(f32 rate) {
#ifndef __MWERKS__          // that one does it by itself
    SetTable(this, 0, lbl_7FDBE0D0);
#endif
    mRate = rate;
    mLimited = false;
}

// The compiler's form of a destructor: kind says whether to free the memory as well.
DragForce* fn_7FC2AB80(DragForce* drag, s16 kind) {
    if (drag) {
        SetTable(drag, 0, lbl_7FDBE0D0);
        fn_7FC2AACC(drag, 0);
        if (kind > 0) MemDelete(drag);
    }
    return drag;
}

void DragForceApply(DragForce* drag, f32 dt, const LargeVector* mass, const LargeVector* pos, const LargeVector* speed, LargeVector* force,
                    LargeVector* implicit) {
    for (u32 i = 0; i < Count(implicit); i++) {
        if (0.0f != At(mass, i).x) {
            Vec3 pull;
            VecScale(&pull, &At(speed, i), -drag->GetRate() * At(mass, i).x);
            VecAdd(&At(implicit, i), &At(implicit, i), &pull);
        }
    }
}
