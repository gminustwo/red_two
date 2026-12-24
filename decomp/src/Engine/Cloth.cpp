#include "Engine/Cloth.hpp"

#include "Engine/Math.hpp"
#include "Engine/Placement.hpp"
#include "Game/CraftParts.hpp"
#include "System/Heap.hpp"
#include "System/Memory.hpp"
#include "System/Runtime.hpp"

#ifndef __MWERKS__              // operator new is MemNew, which may return null
void* operator new(unsigned long size) { return MemNew(size); }
#endif

extern const u32 lbl_7FDBDE38[];    // the table of virtual functions

Cloth::Cloth(u32 count) : mSystem(count), mStart(count) {
#ifndef __MWERKS__          // that one does it by itself
    SetTable(this, 0, lbl_7FDBDE38);
#endif
    x195_ = false;
    mGravity = nullptr;
    mDrag = nullptr;
    x144_ = 0;
    mBones = nullptr;
    x194_ = false;
}

// The compiler's form of a destructor: kind says whether to free the memory as well.
Cloth* fn_7FC266C4(Cloth* cloth, s16 kind) {
    if (cloth) {
        SetTable(cloth, 0, lbl_7FDBDE38);
        if (cloth->mBones) {
            MemDeleteArray(cloth->mBones);
            cloth->mBones = nullptr;
        }
        fn_7FC2BC10(&cloth->mStart, -1);
        fn_7FC2C348(&cloth->mSystem, -1);
        if (kind > 0) MemDelete(cloth);
    }
    return cloth;
}

void ClothSetSize(Cloth* cloth, const Vec3* size) { cloth->mSize = *size; }

void ClothDefaults(Cloth* cloth) {
    cloth->mSystem.mMethod = ParticleSystem::kImplicit;
    cloth->mSystem.mMaxPasses = 10;
    cloth->mStretch = 10000.0f;
    cloth->mStretchDamping = 0.001f;
    cloth->mShear = 10000.0f;
    cloth->mShearDamping = 0.01f;
    cloth->mBend = 10000.0f;
    cloth->mBendDamping = 0.01f;
    cloth->mMaxStretch = 1.01f;
}

static inline const u32& Particles(const ParticleSystem* system) { return system->mCount; }

static inline void CopyData(LargeVector* to, const LargeVector* from) {
    if (to != from) MemCopy(to->mData, from->mData, Count(to) * sizeof(Vec3));
}

void ClothSetStart(Cloth* cloth, const LargeVector* pos) {
    CopyData(cloth->GetSystem()->GetPos(), pos);
    CopyData(&cloth->mStart, pos);
}

static inline u32 Smaller(u32 a, u32 b) { return a < b ? a : b; }

// Without keep the old array is not freed.
void PhysicsListResize(PhysicsList<PhysicsForce*>* list, u32 capacity, bool keep) {
    if (capacity == list->mCapacity) return;
    if (!list->mData) {
        list->mData = static_cast<PhysicsForce**>(MemNewArray(capacity * sizeof(PhysicsForce*)));
        list->mCapacity = capacity;
        list->mCount = 0;
        return;
    }
    PhysicsForce** data = static_cast<PhysicsForce**>(MemNewArray(capacity * sizeof(PhysicsForce*)));
    u32 count = 0;
    if (keep) {
        count = Smaller(list->mCount, capacity);
        for (u32 i = 0; i < count; i++) data[i] = list->mData[i];
        MemDeleteArray(list->mData);
    }
    list->mData = data;
    list->mCount = count;
    list->mCapacity = capacity;
}

void ClothMakeSprings(Cloth* cloth, bool stretch, bool shear, bool bend, const LargeVector* rest) {
    if (!rest) rest = cloth->GetSystem()->GetPos();
    const f32 limit = cloth->mMaxStretch;
    const f32 stretchK = cloth->mStretch;
    const f32 stretchD = stretchK * cloth->mStretchDamping;
    const f32 shearK = cloth->mShear;
    const f32 shearD = shearK * cloth->mShearDamping;
    const f32 bendK = cloth->mBend;
    const f32 bendD = bendK * cloth->mBendDamping;
    const u32 rows = fn_8004F5DC(cloth->mSize.y);
    const u32 columns = fn_8004F5DC(cloth->mSize.x);
    SpringForce* spring;
    Vec3 way;

#define SPRING(kind, a, b, k, d)                                    \
    spring = new SpringForce;                                       \
    spring->x08_ = kind;                                            \
    spring->SetEnds(a, b);                                          \
    VecSub(&way, &At(rest, spring->mB), &At(rest, spring->mA));     \
    {                                                               \
        const f32 length = fn_7FC90A9C(&way);                       \
        spring->mLength = length;                                   \
        spring->mMaxLength = length * limit;                        \
    }                                                               \
    spring->mLimited = true;                                        \
    spring->mStiffness = k;                                         \
    spring->mDamping = d;

    for (u32 row = 0; row < rows; row++) {
        for (u32 column = 0; column < columns; column++) {
            if (stretch) {
                if (row != 0) {
                    SPRING(0, (row - 1) * columns + column, row * columns + column, stretchK, stretchD)
                    spring->x05_ = true;
                    cloth->AddForce(spring);
                }
                if (column != 0) {
                    SPRING(0, column + row * columns - 1, row * columns + column, stretchK, stretchD)
                    spring->x05_ = true;
                    cloth->AddForce(spring);
                } else {
                    SPRING(0, columns + row * columns - 1, row * columns + column, stretchK, stretchD)
                    spring->x05_ = true;
                    cloth->AddForce(spring);
                }
            }
            if (shear) {
                if (row != 0) {
                    if (column != 0) {
                        SPRING(1, column + (row - 1) * columns - 1, row * columns + column, shearK, shearD)
                        cloth->AddForce(spring);
                        if (row < rows - 1) {
                            SPRING(1, column + (row + 1) * columns - 1, row * columns + column, shearK, shearD)
                            cloth->AddForce(spring);
                        }
                    } else {
                        SPRING(1, columns + (row - 1) * columns - 1, row * columns + column, shearK, shearD)
                        cloth->AddForce(spring);
                        if (row < rows - 1) {
                            SPRING(1, columns + (row + 1) * columns - 1, row * columns + column, shearK, shearD)
                            cloth->AddForce(spring);
                        }
                    }
                } else if (column != 0) {
                    SPRING(1, column + (row + 1) * columns - 1, row * columns + column, shearK, shearD)
                    cloth->AddForce(spring);
                }
            }
            if (bend) {
                if (row < rows - 2) {
                    SPRING(2, row * columns + column, (row + 2) * columns + column, bendK, bendD)
                    cloth->AddForce(spring);
                }
                // The last column gets none, though it would need one to the second.
                if (column < columns - 2) {
                    SPRING(2, row * columns + column, column + row * columns + 2, bendK, bendD)
                    cloth->AddForce(spring);
                } else if (column < columns - 1) {
                    SPRING(2, row * columns + column, row * columns, bendK, bendD)
                    cloth->AddForce(spring);
                }
            }
        }
    }
}

void ClothAddSprings(Cloth* cloth, u32 numStretch, const ClothPair* stretch, u32 numShear, const ClothPair* shear, u32 numBend,
                     const ClothPair* bend, const LargeVector* rest) {
    if (!rest) rest = cloth->GetSystem()->GetPos();
    const f32 limit = cloth->mMaxStretch;
    const f32 stretchK = cloth->mStretch;
    const f32 stretchD = stretchK * cloth->mStretchDamping;
    const f32 shearK = cloth->mShear;
    const f32 shearD = shearK * cloth->mShearDamping;
    const f32 bendK = cloth->mBend;
    const f32 bendD = bendK * cloth->mBendDamping;
    fn_8004F5DC(cloth->mSize.y);        // the rows and columns, for nothing
    fn_8004F5DC(cloth->mSize.x);
    SpringForce* spring;
    Vec3 way;

    if (stretch && numStretch != 0) {
        for (u32 i = 0; i < numStretch; i++) {
            SPRING(0, stretch[i].mA, stretch[i].mB, stretchK, stretchD)
            if (numShear == 0 && numBend == 0)
                spring->x05_ = true;
            else
                spring->x05_ = false;
            cloth->AddForce(spring);
        }
    }
    if (shear && numShear != 0) {
        for (u32 i = 0; i < numShear; i++) {
            SPRING(1, shear[i].mA, shear[i].mB, shearK, shearD)
            spring->x05_ = false;
            cloth->AddForce(spring);
        }
    }
    if (bend && numBend != 0) {
        for (u32 i = 0; i < numBend; i++) {
            SPRING(2, bend[i].mA, bend[i].mB, bendK, bendD)
            spring->x05_ = false;
            cloth->AddForce(spring);
        }
    }
}

void ClothSetGravity(Cloth* cloth, const Vec3* pull) {
    if (cloth->GetGravity()) {
        cloth->GetGravity()->mPull = *pull;
    } else {
        cloth->mGravity = new GravityForce(pull);
        cloth->AddForce(cloth->GetGravity());
    }
}

void ClothSetDrag(Cloth* cloth, f32 rate) {
    if (cloth->GetDrag()) {
        cloth->GetDrag()->mRate = rate;
    } else {
        cloth->mDrag = new DragForce(rate);
        cloth->AddForce(cloth->GetDrag());
    }
}

static inline void Set(Vec3* v, f32 all) {
    v->x = all;
    v->y = all;
    v->z = all;
}

static inline Vec3* MassOf(ParticleSystem* system, u32 i) { return fn_7FC27B84(&system->mMasses, i); }
static inline Vec3* InverseOf(ParticleSystem* system, u32 i) { return fn_7FC27B84(&system->mInvMasses, i); }

void ClothSetMass(Cloth* cloth, f32 mass) {
    ParticleSystem* const system = cloth->GetSystem();
    const f32 inverse = 1.0f / mass;
    for (u32 i = 0; i < Particles(cloth->GetSystem()); i++) {
        Set(MassOf(system, i), mass);
        if (mass > 0.0f) {
            system->mMass = mass;
            Set(InverseOf(system, i), inverse);
        } else {
            Set(InverseOf(system, i), 0.0f);
        }
    }
}

Vec3* fn_7FC27B84(LargeVector* v, u32 i) { return &v->mData[i]; }

static inline Vec3* HeldMassOf(ParticleSystem* system, u32 i) { return fn_7FC27C20(&system->mMasses, i); }
static inline Vec3* HeldInverseOf(ParticleSystem* system, u32 i) { return fn_7FC27C20(&system->mInvMasses, i); }

static inline void Hold(ParticleSystem* system, u32 i) {
    Vec3* mass = HeldMassOf(system, i);
    Set(mass, 0.0f);
    Vec3* inverse = HeldInverseOf(system, i);
    Set(inverse, 0.0f);
}

void ClothHold(Cloth* cloth, u32 count, const u32* which) {
    if (count != 0) {
        for (u32 i = 0; i < count; i++) Hold(cloth->GetSystem(), which[i]);
    }
}

Vec3* fn_7FC27C20(LargeVector* v, u32 i) { return &v->mData[i]; }

void ClothPrepare(Cloth* cloth) { ParticleSystemPrepare(&cloth->mSystem); }

void ClothStep(Cloth* cloth, f32 time) { ParticleSystemStep(&cloth->mSystem, time); }

void ClothReset(Cloth* cloth) {
    CopyData(cloth->GetSystem()->GetPos(), &cloth->mStart);
    LargeVectorClear(cloth->GetSystem()->GetSpeed());
}

void ClothSetBone(Cloth* cloth, u32 particle, u32 bone) {
    if (!cloth->mBones) {
        cloth->mBones = static_cast<u32*>(MemNewArray(Particles(cloth->GetSystem()) * sizeof(u32)));
        for (u32 i = 0; i < Particles(cloth->GetSystem()); i++) cloth->mBones[i] = 0xFFFFFFFF;
    }
    cloth->mBones[particle] = bone;
}

s32 ClothFindBone(Cloth* cloth, u32 bone) {
    if (!cloth->mBones) return -1;
    const u32* bones = cloth->mBones;
    for (u32 i = 0; i < Particles(cloth->GetSystem()); i++) {
        if (bone == bones[i]) return i;
    }
    return -1;
}

void ClothMove(Cloth* cloth, const Vec3* by) {
    ParticleSystem* const system = cloth->GetSystem();
    for (u32 i = 0; i < Particles(system); i++) VecAdd(&At(&system->mPos, i), &At(&system->mPos, i), by);
}

static inline Vec3* PosOf(ParticleSystem* system, u32 i) { return &At(&system->mPos, i); }

void ClothTransform(Cloth* cloth, const Mtx34* to) {
    Mtx34 back;
    PlacementMatrix(&cloth->mPlace, &back);
    fn_7FC9025C(&back, &back);
    for (u32 i = 0; i < Particles(cloth->GetSystem()); i++) {
        fn_7FC8F9F0(PosOf(cloth->GetSystem(), i), &back, PosOf(cloth->GetSystem(), i));
        fn_7FC8F9F0(PosOf(cloth->GetSystem(), i), to, PosOf(cloth->GetSystem(), i));
    }
    LargeVectorClear(cloth->GetSystem()->GetSpeed());
}
