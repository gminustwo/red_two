#include "Engine/Physics.hpp"
#include "Game/CraftParts.hpp"
#include "System/Heap.hpp"

extern const u32 lbl_7FDBE248[];    // the table of virtual functions

static inline void Set(Vec3* v, f32 all) {
    v->x = all;
    v->y = all;
    v->z = all;
}

ParticleSystem::ParticleSystem(u32 count)
    : mPos(count), mSpeed(count), mMasses(count), mInvMasses(count), mForce(count), mImplicitForce(count), mNewPos(count),
      mChange(count), mStiffness(1), mFilter(1) {
#ifndef __MWERKS__          // that one does it by itself
    SetTable(this, 0, lbl_7FDBE248);
#endif
    mCount = count;
    mMethod = kImplicit;
    mMaxPasses = 10;
    mForces.mCount = 0;
    mColliders.mCount = 0;
    mMass = 1.0f;
    for (u32 i = 0; i < count; i++) {
        Set(&At(&mMasses, i), 1.0f);
        Set(&At(&mInvMasses, i), 1.0f);
    }
    LargeVectorClear(&mForce);
    LargeVectorClear(&mImplicitForce);
    mConstrainHow = 0;
    mCollideFirst = false;
    mCollide = true;
    mContacts = static_cast<PhysicsContact*>(MemNewArray(count * sizeof(PhysicsContact)));
    mStep = 1.0f;
}

template <class T>
static inline void FreeList(PhysicsList<T>* list) {
    if (list) {
        if (list->mData) {
            MemDeleteArray(list->mData);
            list->mData = nullptr;
        }
        list->mCount = 0;
        list->mCapacity = 0;
    }
}

// The compiler's form of a destructor: kind says whether to free the memory as well.
ParticleSystem* fn_7FC2C348(ParticleSystem* system, s16 kind) {
    if (system) {
        SetTable(system, 0, lbl_7FDBE248);
        ParticleSystemDropForces(system, true);
        ParticleSystemDropColliders(system, true);
        system->xb8_.mCount = 0;
        if (system->mContacts) MemDeleteArray(system->mContacts);
        fn_7FC2D2BC(&system->mFilter, -1);
        fn_7FC2D2BC(&system->mStiffness, -1);
        fn_7FC2BC10(&system->mChange, -1);
        fn_7FC2BC10(&system->mNewPos, -1);
        FreeList(&system->xb8_);
        FreeList(&system->mColliders);
        fn_7FC2BC10(&system->mImplicitForce, -1);
        fn_7FC2BC10(&system->mForce, -1);
        FreeList(&system->mForces);
        fn_7FC2BC10(&system->mInvMasses, -1);
        fn_7FC2BC10(&system->mMasses, -1);
        fn_7FC2BC10(&system->mSpeed, -1);
        fn_7FC2BC10(&system->mPos, -1);
        if (kind > 0) MemDelete(system);
    }
    return system;
}

static inline f32 GetMass(const ParticleSystem* system) { return system->mMass; }

static inline u32 Rows(const SymmetricMatrix* m) { return m->mSize; }
static inline u32 Index(const SymmetricMatrix* m, u32 row, u32 column) {
    return column + (row * Rows(m) - row * (row - 1) / 2) - row;
}
static inline f32& At(SymmetricMatrix* m, u32 row, u32 column) { return m->mData[Index(m, row, column)]; }
static inline f32& Diagonal(SymmetricMatrix* m, u32 row) { return At(m, row, row); }

static inline const u32& Particles(const ParticleSystem* system) { return system->mCount; }

void ParticleSystemPrepare(ParticleSystem* system) {
    if (system->mMethod != ParticleSystem::kExplicit) {
        if (Size(&system->mStiffness) != Particles(system)) SymmetricMatrixResize(&system->mStiffness, Particles(system));
        if (Size(&system->mFilter) != Particles(system)) SymmetricMatrixResize(&system->mFilter, Particles(system));
        SymmetricMatrixClear(&system->mStiffness);
        for (u32 i = 0; i < system->mForces.Count(); i++) system->mForces.Get(i)->AddStiffness(&system->mStiffness);
        if (system->mMethod == ParticleSystem::kImplicit) {
            SymmetricMatrixIdentity(&system->mFilter);
            SymmetricMatrixScale(&system->mStiffness, 1.0f / GetMass(system));
            for (u32 i = 0; i < Size(&system->mStiffness); i++) {
                if (At(system->GetInvMasses(), i).x == 0.0f) Diagonal(&system->mStiffness, i) = 0.0f;
            }
            SymmetricMatrixSub(&system->mFilter, &system->mStiffness);
            SymmetricMatrixInvert(&system->mFilter);
        }
    } else {
        if (Size(&system->mStiffness) > 1) SymmetricMatrixResize(&system->mStiffness, 1);
        if (Size(&system->mFilter) > 1) SymmetricMatrixResize(&system->mFilter, 1);
    }
    ParticleSystemSetStep(system, 1.0f / 60);
}

void ParticleSystemStep(ParticleSystem* system, f32 time) {
    switch (static_cast<ParticleSystem::Method>(system->mMethod)) {
    case ParticleSystem::kExplicit:
        ParticleSystemStepExplicit(system, time);
        break;
    case ParticleSystem::kImplicit:
        ParticleSystemStepImplicit(system, time);
        break;
    }
}

static inline u32 How(const ParticleSystem* system) { return system->mConstrainHow; }
static inline PhysicsForce* Force(ParticleSystem* system, u32 i) { return system->mForces.Get(i); }
static inline u32 MaxPasses(const ParticleSystem* system) { return system->mMaxPasses; }
static inline bool ConstrainOne(ParticleSystem* system, u32 i, u32 how, LargeVector* pos, LargeVector* speed) {
    return Force(system, i)->Constrain(how, system->GetInvMasses(), pos, speed);
}

// Every other pass takes the forces from last to first. True if anything had to be changed.
bool ParticleSystemConstrain(ParticleSystem* system, LargeVector* pos, LargeVector* speed) {
    bool changed;
    u32 changes = 0;
    bool back = false;
    for (u32 pass = 0; pass < MaxPasses(system); pass++) {
        changed = false;
        for (u32 i = 0; i < system->mForces.Count(); i++) {
            if (ConstrainOne(system, back ? system->mForces.Count() - 1 - i : i, How(system), pos, speed))
                changed = true;
        }
        if (!changed) break;
        back = !back;
        changes++;
    }
    return changes != 0;
}

static inline void Constrain(ParticleSystem* system, f32 dt) {
    bool changed;
    if (system->mConstrainHow == 0)
        changed = ParticleSystemConstrain(system, &system->mNewPos, system->GetSpeed());
    else
        changed = ParticleSystemConstrain(system, system->GetPos(), system->GetSpeed());
    if (system->mConstrainHow == 0 && changed) LargeVectorDiffScaled(system->GetSpeed(), &system->mNewPos, system->GetPos(), 1.0f / dt);
}

// The loop runs once: a step is always the whole time.
void ParticleSystemStepExplicit(ParticleSystem* system, f32 time) {
    f32 done = 0.0f;
    f32 step = time;
    for (; done < time; done += FAbs(step)) {
        ParticleSystemUpdateBounds(system);
        LargeVectorClear(system->GetForce());
        LargeVectorClear(system->GetImplicitForce());
        for (u32 i = 0; i < system->mForces.Count(); i++)
            system->mForces.Get(i)->Apply(step, system->GetMasses(), system->GetPos(), system->GetSpeed(), system->GetForce(), system->GetImplicitForce());
        LargeVectorSumScaled(&system->mChange, system->GetForce(), system->GetImplicitForce(), system->GetInvMasses(), kPartX);
        LargeVectorAddScaled(system->GetSpeed(), system->GetSpeed(), &system->mChange, step);
        ParticleSystemMove(system, &system->mNewPos, system->GetPos(), system->GetSpeed(), false, step);
        bool changed;
        if (How(system) == 0)
            changed = ParticleSystemConstrain(system, &system->mNewPos, system->GetSpeed());
        else
            changed = ParticleSystemConstrain(system, system->GetPos(), system->GetSpeed());
        if (How(system) == 0 && changed) LargeVectorDiffScaled(system->GetSpeed(), &system->mNewPos, system->GetPos(), 1.0f / step);
        ParticleSystemMove(system, system->GetPos(), system->GetPos(), system->GetSpeed(), true, step);
    }
}

static inline void SetStep(ParticleSystem* system, f32 step) {
    SymmetricMatrixIdentity(&system->mFilter);
    SymmetricMatrixScale(&system->mStiffness, step * step / system->mStep / system->mStep);
    SymmetricMatrixSub(&system->mFilter, &system->mStiffness);
    SymmetricMatrixInvert(&system->mFilter);
    system->mStep = step;
}

void ParticleSystemSetStep(ParticleSystem* system, f32 step) { SetStep(system, step); }

void ParticleSystemStepImplicit(ParticleSystem* system, f32 time) {
    f32 done = 0.0f;
    f32 step = time;
    for (; done < time; done += FAbs(step)) {
        ParticleSystemUpdateBounds(system);
        Vec3 center = system->mCenter;
        if (step != system->mStep) SetStep(system, step);
        LargeVectorClear(system->GetForce());
        LargeVectorClear(system->GetImplicitForce());
        for (u32 i = 0; i < system->mForces.Count(); i++)
            system->mForces.At(i)->Apply(step, system->GetMasses(), system->GetPos(), system->GetSpeed(), system->GetForce(), system->GetImplicitForce());
        SymmetricMatrixApply(&system->mFilter, system->GetForce(), &system->mChange);
        Vec3 sum;
        VecZero(&sum);
        LargeVectorSumScaled(&system->mChange, &system->mChange, system->GetImplicitForce(), system->GetInvMasses(), kPartX);
        LargeVectorAddScaled(system->GetSpeed(), system->GetSpeed(), &system->mChange, step);
        ParticleSystemMove(system, &system->mNewPos, system->GetPos(), system->GetSpeed(), system->mCollideFirst, step);
        bool changed;
        if (How(system) == 0)
            changed = ParticleSystemConstrain(system, &system->mNewPos, system->GetSpeed());
        else
            changed = ParticleSystemConstrain(system, system->GetPos(), system->GetSpeed());
        if (How(system) == 0 && changed) LargeVectorDiffScaled(system->GetSpeed(), &system->mNewPos, system->GetPos(), 1.0f / step);
        ParticleSystemMove(system, system->GetPos(), system->GetPos(), system->GetSpeed(), system->mCollide, step);
    }
}

void ParticleSystemDropForces(ParticleSystem* system, bool free) {
    if (free) {
        for (u32 i = 0; i < system->mForces.mCount; i++) {
            if (system->mForces.Get(i)) {
                if (system->mForces.Get(i)) system->mForces.Get(i)->Delete(1);
                system->mForces.At(i) = nullptr;
            }
        }
    }
    system->mForces.mCount = 0;
}

static inline f32 Smaller(f32 a, f32 b) { return a <= b ? a : b; }
static inline f32 Larger(f32 a, f32 b) { return a >= b ? a : b; }

void ParticleSystemUpdateBounds(ParticleSystem* system) {
    VecZero(&system->mCenter);
    system->mMin.x = 1e37f;
    system->mMin.y = 1e37f;
    system->mMin.z = 1e37f;
    system->mMax.x = -1e37f;
    system->mMax.y = -1e37f;
    system->mMax.z = -1e37f;
    for (u32 i = 0; i < Count(&system->mPos); i++) {
        VecAdd(&system->mCenter, &At(&system->mPos, i), &system->mCenter);
        system->mMin.x = Smaller(At(&system->mPos, i).x, system->mMin.x);
        system->mMax.x = Larger(At(&system->mPos, i).x, system->mMax.x);
        system->mMin.y = Smaller(At(&system->mPos, i).y, system->mMin.y);
        system->mMax.y = Larger(At(&system->mPos, i).y, system->mMax.y);
        system->mMin.z = Smaller(At(&system->mPos, i).z, system->mMin.z);
        system->mMax.z = Larger(At(&system->mPos, i).z, system->mMax.z);
    }
    VecScale(&system->mCenter, &system->mCenter, 1.0f / Count(&system->mPos));
    for (u32 i = 0; i < system->mColliders.Count(); i++) {
        if (system->mColliders.At(i)) system->mColliders.At(i)->x1c_(0.0f);
    }
}

void ParticleSystemDropColliders(ParticleSystem* system, bool free) {
    if (free) {
        for (u32 i = 0; i < system->mColliders.mCount; i++) {
            if (system->mColliders.Get(i)) {
                if (system->mColliders.Get(i)) system->mColliders.Get(i)->Delete(1);
                system->mColliders.At(i) = nullptr;
            }
        }
    }
    system->mColliders.mCount = 0;
}

// out = pos + speed * dt. With collide, a particle that hits something goes there, then on with its new speed.
void ParticleSystemMove(ParticleSystem* system, LargeVector* out, LargeVector* pos, LargeVector* speed, bool collide, f32 dt) {
    if (!collide) {
        LargeVectorAddScaled(out, pos, speed, dt);
        return;
    }
    for (u32 i = 0; i < Count(out); i++) {
        system->mContacts[i].Reset();
    }
    bool hit = false;
    for (u32 i = 0; i < system->mColliders.Count(); i++) {
        if (system->mColliders.At(i)->Touches(&system->mMin, &system->mMax) &&
            system->mColliders.At(i)->Collide(dt, system->GetInvMasses(), pos, speed, system->mContacts))
            hit = true;
    }
    if (!hit) {
        LargeVectorAddScaled(out, pos, speed, dt);
        return;
    }
    for (u32 i = 0; i < Count(out); i++) {
        if (system->mContacts[i].mTime > 0.0f) {
            VecAddScaled(&At(out, i), &At(pos, i), &At(speed, i), dt * system->mContacts[i].mTime);
            if (1.0f == system->mContacts[i].mTime) continue;
        }
        if (!fn_7FC299C8(&system->mContacts[i], system->GetInvMasses(), pos, speed, dt))
            VecAddScaled(&At(out, i), &At(pos, i), &At(speed, i), dt);
        else
            VecAddScaled(&At(out, i), &At(pos, i), &At(speed, i), dt * (1.0f - system->mContacts[i].mTime));
    }
}
