#pragma once

#include "Engine/Physics.hpp"
#include "Engine/Vec.hpp"
#include "Game/Craft.hpp"           // Placement
#include "types.h"

// Two particles with a spring between them.
struct ClothPair {
    u32 mA, mB;
};

// A net of particles: a cape, a flag, the parts of a creature. The name in the game's type information: PHYSICScloth.
struct Cloth;
struct ClothTable {
    u8 x00_[8];
    void* (*Delete)(Cloth*, s16 how);
};
struct Cloth {
    ClothTable* mTable;
    ParticleSystem mSystem;             // +0x004
    LargeVector mStart;                 // +0x10C: where ClothReset puts the particles
    Vec3 mSize;                         // +0x118: x is how many particles a row has, y how many rows there are
    f32 mStretch, mStretchDamping;      // +0x124: the stiffness of the springs; the damping is a part of it
    f32 mShear, mShearDamping;          // +0x12C
    f32 mBend, mBendDamping;            // +0x134
    f32 mMaxStretch;                    // +0x13C: how many times its length a spring may reach
    GravityForce* mGravity;             // +0x140
    u32 x144_;
    DragForce* mDrag;                   // +0x148
    u32* mBones;                        // +0x14C: one number for each particle, -1 for none; made by the first ClothSetBone
    Placement mPlace;                   // +0x150: what the particles' places are relative to
    bool x194_;
    bool x195_;

    Cloth(u32 count);                   // 7FC2664C

    GravityForce* GetGravity() { return mGravity; }
    DragForce* GetDrag() { return mDrag; }
    ParticleSystem* GetSystem() { return &mSystem; }
    void AddForce(PhysicsForce* force) { GetSystem()->AddForce(force); }
};
CHECK_OFFSETOF(Cloth, mStart, 0x10C);
CHECK_OFFSETOF(Cloth, mGravity, 0x140);
CHECK_OFFSETOF(Cloth, mPlace, 0x150);
CHECK_SIZEOF(Cloth, 0x198);

Cloth* fn_7FC266C4(Cloth* cloth, s16 kind);             // the destructor
void ClothSetSize(Cloth* cloth, const Vec3* size);
void ClothDefaults(Cloth* cloth);
void ClothSetStart(Cloth* cloth, const LargeVector* pos);
// The springs of a net of rows, each row closed to a ring. Their lengths are those of rest, or of the particles as they are.
void ClothMakeSprings(Cloth* cloth, bool stretch, bool shear, bool bend, const LargeVector* rest);
// The same with lists of pairs
void ClothAddSprings(Cloth* cloth, u32 numStretch, const ClothPair* stretch, u32 numShear, const ClothPair* shear, u32 numBend,
                     const ClothPair* bend, const LargeVector* rest);
void ClothSetGravity(Cloth* cloth, const Vec3* pull);
void ClothSetDrag(Cloth* cloth, f32 rate);
void ClothSetMass(Cloth* cloth, f32 mass);              // of each particle; 0 holds them all
void ClothHold(Cloth* cloth, u32 count, const u32* which);      // these particles don't move any more
void ClothPrepare(Cloth* cloth);                        // once it has all its springs
void ClothStep(Cloth* cloth, f32 time);
void ClothReset(Cloth* cloth);
void ClothSetBone(Cloth* cloth, u32 particle, u32 bone);
s32 ClothFindBone(Cloth* cloth, u32 bone);        // -1 for none
void ClothMove(Cloth* cloth, const Vec3* by);
void ClothTransform(Cloth* cloth, const Mtx34* to);     // from its place to this one
Vec3* fn_7FC27B84(LargeVector* v, u32 i);               // both the same
Vec3* fn_7FC27C20(LargeVector* v, u32 i);
