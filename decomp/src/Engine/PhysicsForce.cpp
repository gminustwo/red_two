#include "Engine/Physics.hpp"
#include "Game/CraftParts.hpp"
#include "System/Heap.hpp"

extern const u32 lbl_7FDBE080[];    // the table of virtual functions

PhysicsForce::PhysicsForce() {
#ifndef __MWERKS__          // that one does it by itself
    SetTable(this, 0, lbl_7FDBE080);
#endif
    x05_ = true;
    mLimited = false;
    mOn = true;
}

// The compiler's form of a destructor: kind says whether to free the memory as well.
PhysicsForce* fn_7FC2AACC(PhysicsForce* force, s16 kind) {
    if (force) {
        SetTable(force, 0, lbl_7FDBE080);
        if (kind > 0) MemDelete(force);
    }
    return force;
}

// What a force does that needs nothing of the kind.
void fn_7FC2AB18(PhysicsForce* force, SymmetricMatrix* m) {}
void fn_7FC2AB1C(PhysicsForce* force, f32 dt, const LargeVector* mass, const LargeVector* pos, const LargeVector* speed, LargeVector* out,
                 LargeVector* implicit) {}
bool fn_7FC2AB20(PhysicsForce* force, u32 how, const LargeVector* invMass, LargeVector* pos, LargeVector* speed) { return false; }
void fn_7FC2AB28(PhysicsForce* force, const LargeVector* pos) {}
