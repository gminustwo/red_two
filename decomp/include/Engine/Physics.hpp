#pragma once

#include "Engine/Vec.hpp"
#include "types.h"

// Particles held together by springs, for cloth and cables. Type names after the game's type information:
// PHYSICSlargeVector, PHYSICSsymmetricMatrix, PHYSICSparticleSystem, PHYSICSforce, PHYSICSforceSpring,
// PHYSICScollisionObject.

// One vector for every particle.
struct LargeVector;
struct LargeVectorTable {
    u8 x00_[8];
    void* (*Delete)(LargeVector*, s16 how);
};
struct LargeVector {
    LargeVectorTable* mTable;
    Vec3* mData;
    u32 mCount;

    LargeVector(u32 count);         // 7FC2BBBC
    ~LargeVector();
};
CHECK_SIZEOF(LargeVector, 0xC);

// Which part of a vector scales the others in LargeVectorSumScaled.
enum VecPart {
    kPartX,
    kPartY,
    kPartZ
};

inline const u32& Count(const LargeVector* v) { return v->mCount; }
inline Vec3& At(LargeVector* v, u32 i) { return v->mData[i]; }
inline const Vec3& At(const LargeVector* v, u32 i) { return v->mData[i]; }

LargeVector* fn_7FC2BC10(LargeVector* v, s16 kind);                 // the destructor
void LargeVectorClear(LargeVector* v);
LargeVector* LargeVectorCopy(LargeVector* to, const LargeVector* from);
// out = (a + b) * a part of scale; false if the sizes differ
bool LargeVectorSumScaled(LargeVector* out, const LargeVector* a, const LargeVector* b, const LargeVector* scale, s32 part);
// out = (a - b) * scale; false if the sizes differ
bool LargeVectorDiffScaled(LargeVector* out, const LargeVector* a, const LargeVector* b, f32 scale);
// out = a + b * scale
void LargeVectorAddScaled(LargeVector* out, const LargeVector* a, const LargeVector* b, f32 scale);

// A square matrix that is the same mirrored at its diagonal: only the upper half is kept, row by row.
struct SymmetricMatrix;
struct SymmetricMatrixTable {
    u8 x00_[8];
    void* (*Delete)(SymmetricMatrix*, s16 how);
};
struct SymmetricMatrix {
    SymmetricMatrixTable* mTable;
    u32 mSize;              // rows
    u32 mCount;             // numbers kept
    f32* mData;

    SymmetricMatrix(u32 size);      // 7FC2D25C
    ~SymmetricMatrix();
};
CHECK_SIZEOF(SymmetricMatrix, 0x10);

inline const u32& Size(const SymmetricMatrix* m) { return m->mSize; }

SymmetricMatrix* fn_7FC2D2BC(SymmetricMatrix* m, s16 kind);         // the destructor
void SymmetricMatrixResize(SymmetricMatrix* m, u32 size);
void SymmetricMatrixClear(SymmetricMatrix* m);
void SymmetricMatrixIdentity(SymmetricMatrix* m);
bool SymmetricMatrixSub(SymmetricMatrix* m, const SymmetricMatrix* other);
void SymmetricMatrixScale(SymmetricMatrix* m, f32 scale);
bool SymmetricMatrixInvert(SymmetricMatrix* m);                     // false if there is a 0 in its way
bool SymmetricMatrixApply(SymmetricMatrix* m, const LargeVector* in, LargeVector* out);     // out = m * in

// Something that acts on the particles.
struct PhysicsForce;
struct PhysicsForceTable {
    u8 x00_[8];
    void* (*Delete)(PhysicsForce*, s16 how);
    void (*AddStiffness)(PhysicsForce*, SymmetricMatrix* m);        // +0x0C
    // +0x10; match.py wants each on a line of its own
    void (*Apply)(PhysicsForce*, f32 dt, const LargeVector* mass, const LargeVector* pos, const LargeVector* speed, LargeVector* force, LargeVector* implicit);
    bool (*Constrain)(PhysicsForce*, u32 how, const LargeVector* invMass, LargeVector* pos, LargeVector* speed);    // +0x14
    // nothing calls this one; its last parameter is a guess, SpringForceX18 has room for one that it does not read
    void (*x18_)(PhysicsForce*, const LargeVector* pos, const LargeVector* speed);
};
struct PhysicsForce {
    PhysicsForceTable* mTable;
    bool mLimited;          // +0x04: only springs: Constrain keeps them from getting longer than mMaxLength
    bool x05_;
    bool mOn;               // +0x06

    PhysicsForce();         // 7FC2AAA8

    void* Delete(s16 how) { return mTable->Delete(this, how); }
    void AddStiffness(SymmetricMatrix* m) { mTable->AddStiffness(this, m); }
    void Apply(f32 dt, const LargeVector* mass, const LargeVector* pos, const LargeVector* speed, LargeVector* force,
               LargeVector* implicit) {
        mTable->Apply(this, dt, mass, pos, speed, force, implicit);
    }
    bool Constrain(u32 how, const LargeVector* invMass, LargeVector* pos, LargeVector* speed) {
        return mTable->Constrain(this, how, invMass, pos, speed);
    }
};

struct SpringForce : PhysicsForce {
    s32 x08_;               // the cloth's: 0 along its threads, 1 across, 2 to the next but one
    u32 x0c_;               // which formula Apply uses
    u32 mA;                 // +0x10: the two particles
    u32 mB;                 // +0x14
    f32 mStiffness;         // +0x18
    f32 mDamping;           // +0x1C
    f32 mLength;            // +0x20
    f32 mMaxLength;         // +0x24

    SpringForce();          // 7FC2B0CC

    u32 GetA() const { return mA; }
    u32 GetB() const { return mB; }
    f32 GetStiffness() const { return mStiffness; }
    f32 GetDamping() const { return mDamping; }
    f32 GetLength() const { return mLength; }
    void SetEnds(u32 a, u32 b) {
        mA = a;
        mB = b;
    }
};
CHECK_SIZEOF(SpringForce, 0x28);

// Slows everything down.
struct DragForce : PhysicsForce {
    f32 mRate;              // +0x08

    DragForce(f32 rate);    // 7FC2AB2C

    const f32& GetRate() const { return mRate; }
};
CHECK_SIZEOF(DragForce, 0xC);

struct GravityForce : PhysicsForce {
    Vec3 mPull;             // +0x08

    GravityForce(const Vec3* pull);     // 7FC2AC88

    const Vec3* GetPull() const { return &mPull; }
};
CHECK_SIZEOF(GravityForce, 0x14);

// Pushes away from a point, the less the farther.
struct SphereForce : PhysicsForce {
    Vec3 mCenter;           // +0x08
    f32 mStrength;          // +0x14
    f32 mRadius;            // +0x18
    f32 x1c_;

    SphereForce();          // 7FC2ADC0
};
CHECK_SIZEOF(SphereForce, 0x20);

PhysicsForce* fn_7FC2AACC(PhysicsForce* force, s16 kind);           // the destructor

struct PhysicsCollider;
struct PhysicsContact;
struct PhysicsEdges;
struct PhysicsColliderTable {
    u8 x00_[8];
    void* (*Delete)(PhysicsCollider*, s16 how);
    bool (*IsNear)(PhysicsCollider*, const Vec3* point, f32 margin);        // +0x0C
    bool (*Touches)(PhysicsCollider*, const Vec3* min, const Vec3* max);    // +0x10: whether it may touch what is in the box
    bool (*HitPoint)(PhysicsCollider*, const Vec3* point, PhysicsContact* contact, bool always);    // +0x14: always fills the contact in
    bool (*HitMove)(PhysicsCollider*, const Vec3* from, const Vec3* way, PhysicsContact* contact);  // +0x18
    void (*x1c_)(PhysicsCollider*, f32);        // works out mMin and mMax
    // +0x20: fills in a contact for each particle
    bool (*Collide)(PhysicsCollider*, f32 dt, const LargeVector* invMass, LargeVector* pos, LargeVector* speed, PhysicsContact* contacts);
    // +0x24: with the lines between two particles
    bool (*CollideEdges)(PhysicsCollider*, f32 dt, const PhysicsEdges* edges, const LargeVector* invMass, LargeVector* pos, LargeVector* speed);
    bool (*x28_)(PhysicsCollider*);
    bool (*PushOut)(PhysicsCollider*, const LargeVector* invMass, LargeVector* pos);    // +0x2C: moves the particles that are inside
    bool (*CrossLine)(PhysicsCollider*, const Vec3* from, const Vec3* way, f32* in, f32* out);      // +0x30: where the line enters and leaves
    void (*Move)(PhysicsCollider*, const Vec3* by);     // +0x34
    void (*x38_)(PhysicsCollider*);
    const Vec3* (*GetCenter)(PhysicsCollider*);         // +0x3C
    Vec3* (*GetPos)(PhysicsCollider*);                  // +0x40: the same
    void (*SetPos)(PhysicsCollider*, const Vec3* pos);  // +0x44
    const Vec3* (*GetSpeed)(PhysicsCollider*);          // +0x48
    void (*SetSpeed)(PhysicsCollider*, const Vec3* speed);  // +0x4C
    void (*x50_)(PhysicsCollider*);
};
struct PhysicsCollider {
    PhysicsColliderTable* mTable;
    Vec3 mMin, mMax;        // +0x04: the box around it
    bool mBounded;          // +0x1C: it has one
    f32 mSlide;             // +0x20: how much of the speed along the surface stays
    f32 mBounce;            // +0x24: how much of the speed against it comes back
    Vec3 mPos;              // +0x28
    Vec3 mSpeed;            // +0x34
    bool mOn;               // +0x40
    bool x41_, x42_, x43_, x44_;

    PhysicsCollider();      // 7FC298CC
    ~PhysicsCollider();

    void* Delete(s16 how) { return mTable->Delete(this, how); }
    bool Touches(const Vec3* min, const Vec3* max) { return mTable->Touches(this, min, max); }
    void x1c_(f32 a) { mTable->x1c_(this, a); }
    bool Collide(f32 dt, const LargeVector* invMass, LargeVector* pos, LargeVector* speed, PhysicsContact* contacts) {
        return mTable->Collide(this, dt, invMass, pos, speed, contacts);
    }
    bool HitPoint(const Vec3* point, PhysicsContact* contact, bool always) { return mTable->HitPoint(this, point, contact, always); }
    bool HitMove(const Vec3* from, const Vec3* way, PhysicsContact* contact) { return mTable->HitMove(this, from, way, contact); }
    const Vec3* GetCenter() { return mTable->GetCenter(this); }
    Vec3* GetPos() { return mTable->GetPos(this); }
    void SetPos(const Vec3* pos) { mTable->SetPos(this, pos); }
    const Vec3* GetSpeed() { return mTable->GetSpeed(this); }
    void SetSpeed(const Vec3* speed) { mTable->SetSpeed(this, speed); }
};
CHECK_SIZEOF(PhysicsCollider, 0x48);

struct SphereCollider : PhysicsCollider {
    f32 mRadius;            // +0x48

    SphereCollider();       // 7FC29CF4
};
CHECK_SIZEOF(SphereCollider, 0x4C);

// It has no ends.
struct CylinderCollider : PhysicsCollider {
    f32 mRadius;            // +0x48
    Vec3 mAxis;             // +0x4C

    CylinderCollider();     // 7FC27EA8

    f32 GetRadius() const { return mRadius; }
    const Vec3* GetAxis() const { return &mAxis; }
};
CHECK_SIZEOF(CylinderCollider, 0x58);

// The level and what is in it.
struct GameCollider : PhysicsCollider {
    f32 mRadius;            // +0x48: of a particle
    bool x4c_;
    bool mGroundOnly;       // +0x4D
    u32* mKinds;            // +0x50: of the objects it hits; its own
    s32 mNumKinds;

    GameCollider();         // 7FC2931C

    f32 GetRadius() const { return mRadius; }
    const u32* GetKinds() const { return mKinds; }
    s32 GetNumKinds() const { return mNumKinds; }
};
CHECK_SIZEOF(GameCollider, 0x58);

// Pairs of particles.
struct PhysicsEdges {
    u8 (*mPairs)[2];
    u32 mCount;

    u32 Count() const { return mCount; }
    const u8* Pair(u32 i) const { return mPairs[i]; }
};

PhysicsCollider* fn_7FC29930(PhysicsCollider* collider, s16 kind);  // the destructor
f32 DistanceToLine(const Vec3* point, const Vec3* on, const Vec3* dir, f32* along);     // along: how many dir from on, may be null

// Where a particle hits something during a step.
struct PhysicsContact {
    u8 mParticle;
    PhysicsCollider* mCollider;
    Vec3 mNormal;           // +0x08
    f32 x14_;               // how deep it is inside
    f32 mTime;              // +0x18: the part of the step until then

    void Reset() {
        mParticle = 0;
        mCollider = nullptr;
        VecZero(&mNormal);
        x14_ = 0.0f;
        mTime = 1.0f;
    }
};
CHECK_SIZEOF(PhysicsContact, 0x1C);

bool fn_7FC299C8(PhysicsContact* contact, const LargeVector* invMass, LargeVector* pos, LargeVector* speed, f32 dt);

// A list that grows.
template <class T>
struct PhysicsList;
void PhysicsListResize(PhysicsList<PhysicsForce*>* list, u32 capacity, bool keep);
void PhysicsColliderListResize(PhysicsList<PhysicsCollider*>* list, u32 capacity, bool keep);     // in ObjBalloonCloth.cpp
template <class T>
struct PhysicsList {
    T* mData;
    u32 mCount;
    u32 mCapacity;
    u32 mGrow;

    PhysicsList() {
        mCount = 0;
        mCapacity = 0;
        mGrow = 16;
        mData = nullptr;
    }
    u32 Count() const { return mCount; }
    u32 Capacity() const { return mCapacity; }
    T* Data() const { return mData; }
    T Get(u32 i) const { return Data()[i]; }
    T& At(u32 i) { return mData[i]; }
    void Set(u32 i, T one) { mData[i] = one; }
    void Add(T one) {
        if (Count() == Capacity()) PhysicsListResize(this, mGrow + Capacity(), true);
        mData[Count()] = one;
        mCount++;
    }
};

struct ParticleSystem;
struct ParticleSystemTable {
    u8 x00_[8];
    void* (*Delete)(ParticleSystem*, s16 how);
};
struct ParticleSystem {
    enum Method { kExplicit, kImplicit };

    ParticleSystemTable* mTable;
    u32 mMethod;
    u32 mMaxPasses;                     // +0x008: of Constrain
    u32 mCount;
    f32 mMass;                          // +0x010: of each
    LargeVector mPos;                   // +0x014
    LargeVector mSpeed;                 // +0x020
    LargeVector mMasses;                // +0x02C: 0 for the ones that don't move
    LargeVector mInvMasses;             // +0x038
    PhysicsList<PhysicsForce*> mForces; // +0x044
    LargeVector mForce;                 // +0x054
    LargeVector mImplicitForce;         // +0x060
    u32 mConstrainHow;                  // +0x06C: 0 moves the particles, 1 changes their speeds
    Vec3 mCenter;                       // +0x070
    Vec3 mMin, mMax;                    // +0x07C
    u8 x94_[0x10];
    bool mCollideFirst;                 // +0x0A4: in the first and in the second move of a step
    bool mCollide;                      // +0x0A5
    PhysicsList<PhysicsCollider*> mColliders;   // +0x0A8
    PhysicsList<void*> xb8_;
    PhysicsContact* mContacts;          // +0x0C8: one for each particle
    LargeVector mNewPos;                // +0x0CC
    LargeVector mChange;                // +0x0D8: of the speeds, by the forces
    SymmetricMatrix mStiffness;         // +0x0E4: of all forces, times the square of the time step
    SymmetricMatrix mFilter;            // +0x0F4: what an implicit step sends the forces through
    f32 mStep;                          // +0x104: the time step that the matrices are for

    ParticleSystem(u32 count);          // 7FC2BFF4

    LargeVector* GetPos() { return &mPos; }
    LargeVector* GetSpeed() { return &mSpeed; }
    LargeVector* GetMasses() { return &mMasses; }
    LargeVector* GetInvMasses() { return &mInvMasses; }
    LargeVector* GetForce() { return &mForce; }
    LargeVector* GetImplicitForce() { return &mImplicitForce; }
    void AddForce(PhysicsForce* force) { mForces.Add(force); }
};
CHECK_OFFSETOF(ParticleSystem, mCenter, 0x70);
CHECK_OFFSETOF(ParticleSystem, mColliders, 0xA8);
CHECK_OFFSETOF(ParticleSystem, mStiffness, 0xE4);
CHECK_SIZEOF(ParticleSystem, 0x108);

ParticleSystem* fn_7FC2C348(ParticleSystem* system, s16 kind);      // the destructor
void ParticleSystemPrepare(ParticleSystem* system);                 // once all forces are there
void ParticleSystemStep(ParticleSystem* system, f32 time);
bool ParticleSystemConstrain(ParticleSystem* system, LargeVector* pos, LargeVector* speed);
void ParticleSystemStepExplicit(ParticleSystem* system, f32 time);
void ParticleSystemSetStep(ParticleSystem* system, f32 step);
void ParticleSystemStepImplicit(ParticleSystem* system, f32 time);
void ParticleSystemDropForces(ParticleSystem* system, bool free);
void ParticleSystemUpdateBounds(ParticleSystem* system);
void ParticleSystemDropColliders(ParticleSystem* system, bool free);
void ParticleSystemMove(ParticleSystem* system, LargeVector* out, LargeVector* pos, LargeVector* speed, bool collide, f32 dt);
