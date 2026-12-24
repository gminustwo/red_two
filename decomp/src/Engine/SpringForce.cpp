#include "Engine/Math.hpp"
#include "Engine/Physics.hpp"
#include "Game/CraftParts.hpp"
#include "System/Heap.hpp"
#include "System/Log.hpp"

extern const u32 lbl_7FDBE1F4[];        // the table of virtual functions

SpringForce::SpringForce() {
#ifndef __MWERKS__          // that one does it by itself
    SetTable(this, 0, lbl_7FDBE1F4);
#endif
    mStiffness = 100.0f;
    mDamping = 10.0f;
    mLength = 1.0f;
    mMaxLength = 1.05f;
    mLimited = false;
    mA = 0;
    mB = 0;
    x08_ = 0;
    x0c_ = 1;
}

// The compiler's form of a destructor: kind says whether to free the memory as well.
SpringForce* fn_7FC2B144(SpringForce* spring, s16 kind) {
    if (spring) {
        SetTable(spring, 0, lbl_7FDBE1F4);
        fn_7FC2AACC(spring, 0);
        if (kind > 0) MemDelete(spring);
    }
    return spring;
}

f32* SymmetricMatrixAt(SymmetricMatrix* m, u32 row, u32 column);

static inline f32& At(SymmetricMatrix* m, u32 row, u32 column) { return *SymmetricMatrixAt(m, row, column); }
static inline void Add(SymmetricMatrix* m, u32 row, u32 column, f32 value) { At(m, row, column) += value; }
static inline void Sub(SymmetricMatrix* m, u32 row, u32 column, f32 value) { At(m, row, column) -= value; }

void SpringForceAddStiffness(SpringForce* spring, SymmetricMatrix* m) {
    Add(m, spring->GetA(), spring->GetB(), spring->GetStiffness());
    Sub(m, spring->GetA(), spring->GetA(), spring->GetStiffness());
    Sub(m, spring->GetB(), spring->GetB(), spring->GetStiffness());
}

f32* SymmetricMatrixAt(SymmetricMatrix* m, u32 row, u32 column) {
    if (row > column) {
        const u32 other = row;
        row = column;
        column = other;
    }
    return &m->mData[column + (row * m->mSize - row * (row - 1) / 2) - row];
}

// The force: against the stretch, and against the speed that the ends move apart with
static inline void Pull(const SpringForce* spring, Vec3* out, const Vec3* dir, f32 stretch, f32 rate) {
    out->x = stretch * (dir->x * -spring->GetStiffness()) - rate * (dir->x * spring->GetDamping());
    out->y = stretch * (dir->y * -spring->GetStiffness()) - rate * (dir->y * spring->GetDamping());
    out->z = stretch * (dir->z * -spring->GetStiffness()) - rate * (dir->z * spring->GetDamping());
}

void SpringForceApply(SpringForce* spring, f32 dt, const LargeVector* mass, const LargeVector* pos, const LargeVector* speed,
                      LargeVector* force, LargeVector* implicit) {
    if ((0.0f != At(mass, spring->GetA()).x || 0.0f != At(mass, spring->GetB()).x) && spring->mOn) {
        Vec3 a = At(pos, spring->GetA());
        Vec3 b = At(pos, spring->GetB());
        Vec3 way;
        VecSub(&way, &b, &a);
        if (spring->x0c_ == 1) {
            const f32 length = fn_7FC90A9C(&way);
            const f32 stretch = length - spring->GetLength();
            if (FAbs(length) < 1e-5f) {
                LogPrintf("PHYSICSforceSpring::apply() : len ~= 0 !! (%d, %d)\n", spring->GetA(), spring->GetB());
                return;
            }
            Vec3 dirs[2];
            const f32 inverse = 1.0f / length;
            VecScale(&dirs[0], &way, -inverse);
            VecScale(&dirs[1], &way, inverse);
            const Vec3* speeds[2];
            speeds[0] = &At(speed, spring->GetA());
            speeds[1] = &At(speed, spring->GetB());
            const f32 rate = VecDot(&dirs[0], speeds[0]) + VecDot(&dirs[1], speeds[1]);
            Vec3 pull;
            Pull(spring, &pull, &dirs[0], stretch, rate);
            VecAdd(&At(force, spring->GetA()), &At(force, spring->GetA()), &pull);
            Pull(spring, &pull, &dirs[1], stretch, rate);
            VecAdd(&At(force, spring->GetB()), &At(force, spring->GetB()), &pull);
        } else {
            const f32 length = fn_7FC90D50(&way);
            if (FAbs(length) < 1e-5f) {
                LogPrintf("PHYSICSforceSpring::apply() : len ~= 0 !! (%d, %d)\n", spring->GetA(), spring->GetB());
                return;
            }
            Vec3 pull;
            VecScale(&pull, &way, spring->GetStiffness() * (length - spring->GetLength()));
            VecAdd(&At(force, spring->GetA()), &At(force, spring->GetA()), &pull);
            VecSub(&At(force, spring->GetB()), &At(force, spring->GetB()), &pull);
            const Vec3* speeds[2];
            speeds[0] = &At(speed, spring->GetA());
            speeds[1] = &At(speed, spring->GetB());
            VecSub(&pull, speeds[1], speeds[0]);
            VecScale(&pull, &pull, dt * spring->GetDamping());
            VecAdd(&At(force, spring->GetA()), &At(force, spring->GetA()), &pull);
            VecSub(&At(force, spring->GetB()), &At(force, spring->GetB()), &pull);
        }
    }
}

// Holds the length to the limit: how 0 moves the ends together, else it takes away the speed that drives them apart.
bool SpringForceConstrain(SpringForce* spring, u32 how, const LargeVector* invMass, LargeVector* pos, LargeVector* speed) {
    bool changed;
    if (!spring->mOn) return false;
    if (!spring->mLimited) return false;
    if (At(invMass, spring->GetA()).x == 0.0f && At(invMass, spring->GetB()).x == 0.0f) return false;

    Vec3* a = &At(pos, spring->GetA());
    Vec3* b = &At(pos, spring->GetB());
    Vec3 way;
    VecSub(&way, a, b);
    const f32 length = fn_7FC90A9C(&way);
    changed = false;
    if (length > spring->mMaxLength) {
        if (how == 0) {
            f32 half = length - spring->mMaxLength;
            half *= 0.5f;
            Vec3 move = way;
            fn_7FC90D50(&move);
            VecScale(&move, &move, half);
            if (At(invMass, spring->GetA()).x != 0.0f) {
                if (At(invMass, spring->GetB()).x != 0.0f) {
                    VecSub(a, a, &move);
                    VecAdd(b, b, &move);
                } else {
                    VecSubScaled(a, a, &move, 2.0f);
                }
                changed = true;
            } else if (At(invMass, spring->GetB()).x != 0.0f) {
                VecAddScaled(b, b, &move, 2.0f);
                changed = true;
            }
        } else {
            Vec3 back;
            VecScale(&back, &way, -1.0f);
            Vec3 dir = back;
            fn_7FC90D50(&dir);
            Vec3 part;
            Vec3& speedA = At(speed, spring->GetA());
            Vec3& speedB = At(speed, spring->GetB());
            if (At(invMass, spring->GetA()).x != 0.0f) {
                const f32 along = VecDot(&dir, &speedA);
                if (along < 0.0f) {
                    VecScale(&part, &dir, along);
                    VecSub(&speedA, &speedA, &part);
                    changed = true;
                }
            }
            if (At(invMass, spring->GetB()).x != 0.0f) {
                const f32 along = VecDot(&dir, &speedB);
                if (along > 0.0f) {
                    VecScale(&part, &dir, along);
                    VecSub(&speedB, &speedB, &part);
                    changed = true;
                }
            }
        }
    }
    return changed;
}

// Guesses: what is left of a line for testing, with the empty function that drew it.
static inline void DrawLine(const Vec3* a, const Vec3* b, u32 color) {}

void SpringForceX18(SpringForce* spring, const LargeVector* pos, const LargeVector*) {
    if (spring->mOn && spring->x05_) {
        Vec3 way;
        VecSub(&way, &At(pos, spring->GetB()), &At(pos, spring->GetA()));
        u32 color = 0;
        switch (spring->x08_) {
        case 0:
            break;
        case 1:
            color = 1;
            break;
        case 2:
            color = 2;
            break;
        }
        DrawLine(&At(pos, spring->GetA()), &At(pos, spring->GetB()), color);
    }
}
