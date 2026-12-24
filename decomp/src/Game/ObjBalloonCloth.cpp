#include "Game/ObjBalloonCloth.hpp"

#include "Engine/Cloth.hpp"
#include "Engine/Math.hpp"
#include "Engine/ModelPackage.hpp"
#include "Engine/Placement.hpp"
#include "Engine/Vec.hpp"
#include "Game/CameraView.hpp"
#include "Game/CraftEdge.hpp"
#include "Game/CraftParts.hpp"
#include "Game/Debris.hpp"
#include "Game/Effects.hpp"
#include "Game/Explosion.hpp"
#include "Game/Game.hpp"
#include "Game/NewObject.hpp"
#include "Game/ObjectRegistry.hpp"
#include "System/Heap.hpp"
#include "System/Random.hpp"

#ifndef __MWERKS__              // operator new is MemNew, which may return null; and the game's destructor
void* operator new(unsigned long size) { return MemNew(size); }
LargeVector::~LargeVector() { fn_7FC2BC10(this, -1); }
#endif

extern const u32 lbl_7FDD4B04[];    // OBJballoonCloth's table of virtual functions

enum {
    kColumns = 5,
    kRows = 3
};

extern const u32 kClothBones[2][16] = {
    {3, 7, 11, 15, 19, 4, 8, 12, 16, 20, 5, 9, 13, 17, 21, 1},
    {2, 6, 10, 14, 18, 3, 7, 11, 15, 19, 4, 8, 12, 16, 20, 0xFFFFFFFF},
};
extern const u32 kClothFireBones[8] = {1, 3, 11, 19, 5, 13, 21, 0xFFFFFFFF};
extern u32 gNumClothBones;
extern const char* gBalloonClothModel;

struct NewBalloonCloth : NewObject {
    TABLE(NewBalloonCloth)
    u8 xe0_[0x50];

    NewBalloonCloth() { SET_TABLE(lbl_7FDD4B04); }
};
CHECK_SIZEOF(NewBalloonCloth, sizeof(ObjBalloonCloth));

static inline Vec3& PosOf(ParticleSystem* system, u32 i) { return system->mPos.mData[i]; }
static inline Vec3& SpeedOf(ParticleSystem* system, u32 i) { return system->mSpeed.mData[i]; }
static inline Vec3& InvMassOf(ParticleSystem* system, u32 i) { return system->mInvMasses.mData[i]; }

static inline void SetStrength(SphereForce* force, f32 strength) { force->mStrength = strength; }
static inline ObjectId IdOf(const WObject* object) { return object->mId; }
static inline f32 Distance(const Vec3* a, const Vec3* b) {
    Vec3 way;
    VecSub(&way, a, b);
    if (IsZero(&way, 1e-6f)) return 0.0f;
    return fn_7FC90A9C(&way);
}

static inline f32 Lerp(f32 a, f32 b, f32 t) { return a + t * (b - a); }

static inline void VecSet(Vec3* v, f32 x, f32 y, f32 z) {
    v->x = x;
    v->y = y;
    v->z = z;
}

static inline void MtxGetPos(Vec3* pos, const Mtx34* m) { VecSet(pos, m->m[0][3], m->m[1][3], m->m[2][3]); }
static inline void MtxGetX(Vec3* x, const Mtx34* m) { VecSet(x, m->m[0][0], m->m[1][0], m->m[2][0]); }

ObjBalloonCloth* ObjBalloonClothDelete(ObjBalloonCloth* cloth, s16 how) {
    if (cloth) {
        reinterpret_cast<ObjectFront*>(cloth)->mTable = lbl_7FDD4B04;
        reinterpret_cast<ObjBalloonClothFace*>(cloth)->Close();
        WObjectDelete(cloth, 0);
        if (how > 0) WObjectFree(cloth);
    }
    return cloth;
}

ObjBalloonCloth* ObjBalloonClothNew() {
    ObjBalloonCloth* const cloth = reinterpret_cast<ObjBalloonCloth*>(new NewBalloonCloth);
    ClothFace(cloth)->Init();
    return cloth;
}

void ObjBalloonClothDestroy(ObjBalloonCloth* cloth) {
    if (cloth) cloth->mTable->Delete(cloth, 1);
}

bool ObjBalloonClothInit(ObjBalloonCloth* cloth) {
    cloth->xe4_ = 0;
    PlacementReset(&cloth->mPlace);
    cloth->mModel = 0;
    cloth->xe0_ = 0;
    ObjBalloonClothLoad(cloth);
    cloth->mCloth = nullptr;
    cloth->mGround = nullptr;
    cloth->mPole = nullptr;
    cloth->mBlast = nullptr;
    cloth->mBlastTime = 2.0f;
    cloth->mPose = nullptr;
    WObjectAddKind(cloth, 0);
    WObjectAddKind(cloth, 0x33);
    WObjectAddKind(cloth, 0x35);
    if (gGame.mMissionPart == 0)
        cloth->mLife = 6.0f;
    else
        cloth->mLife = 12.0f;
    VecSet(&cloth->mBottom, 0.0f, 0.7f * -cloth->GetSphere()->mRadius, 0.0f);
    VecSet(&cloth->mTop, 0.0f, 0.8f * cloth->GetSphere()->mRadius, 0.0f);
    cloth->mHit = false;
    cloth->mBones = nullptr;
    cloth->mParents = nullptr;
    cloth->mFires = nullptr;
    cloth->mNumFires = 0;
    return true;
}

void ObjBalloonClothLoad(ObjBalloonCloth* cloth) {
    if (gBalloonClothModel) {
        cloth->mModel = ModelNew(gBalloonClothModel, 1);
        ModelPoseFor(cloth, cloth->mModel);
    }
}

static inline void Stop(Placement* place) {
    VecZero(&place->x30_);
    place->x3c_ = 0.0f;
}

void ObjBalloonClothStart(ObjBalloonCloth* cloth, const Placement* place) {
    cloth->mPlace = *place;
    Stop(&cloth->mPlace);
    ObjBalloonClothMake(cloth);
}

void ObjBalloonClothClose(ObjBalloonCloth* cloth) {
    if (cloth->mModel) {
        ModelDelete(cloth->mModel);
        cloth->mModel = 0;
    }
    if (cloth->mPose) {
        fn_7FC99A08(cloth->mPose, 1);
        cloth->mPose = nullptr;
    }
    if (cloth->mCloth) {
        if (cloth->mCloth) cloth->mCloth->mTable->Delete(cloth->mCloth, 1);
        cloth->mCloth = nullptr;
    }
    if (cloth->mBones) {
        MemDeleteArray(cloth->mBones);
        cloth->mBones = nullptr;
    }
    if (cloth->mParents) {
        MemDeleteArray(cloth->mParents);
        cloth->mParents = nullptr;
    }
    if (cloth->mFires) ObjBalloonClothStopFires(cloth);
    WObjectRemoveKind(cloth, 0);
    WObjectRemoveKind(cloth, 0x33);
}

void ObjBalloonClothToCraft(ObjBalloonCloth* cloth) {
    cloth->mPlace = gCraftManager.GetCraft()->mPlace;
    Stop(&cloth->mPlace);
    ClothReset(cloth->mCloth);
    ClothMove(cloth->mCloth, &cloth->mPlace.mPos);
}

static inline void RemoveForce(ParticleSystem* system, PhysicsForce* force) {
    for (u32 i = 0; i < system->mForces.mCount; i++) {
        if (system->mForces.At(i) == force) {
            for (; i < system->mForces.mCount - 1; i++) system->mForces.mData[i] = system->mForces.mData[i + 1];
            system->mForces.mCount = system->mForces.Count() - 1;
            if (force) force->Delete(1);
            return;
        }
    }
}

void ObjBalloonClothUpdate(ObjBalloonCloth* cloth) {
    if (cloth->mCloth) {
        ObjBalloonClothHold(cloth);
        VecAddScaled(&cloth->mPlace.x30_, &cloth->mPlace.x30_, &gGame.x1d4_.mAxis.y, -78.4f * gObjectDelta);
        Vec3 way;
        VecScale(&way, &cloth->mPlace.x30_, gObjectDelta);
        if (!IsZero(&way, 0.0001f)) {
            Vec3 dir = way;
            const f32 length = fn_7FC90D50(&dir);
            RayHit hit;
            Vec3 from;
            VecAdd(&from, &cloth->mPlace.mPos, &cloth->mBottom);
            bool isHit = fn_7FCACFA4(&from, &dir, 0xE, &hit, nullptr, 0, nullptr, 0, length, 1.0f);
            if (!isHit) isHit = fn_7FCACF80(&from, &dir, 0xE, &hit, nullptr, 0, nullptr, 0, length);
            if (isHit) {
                if (hit.mPart < 0.0f) hit.mPart = 0.0f;
                if (hit.mPart > 1.0f) hit.mPart = 1.0f;
                const f32 against = VecDot(&hit.mNormal, &cloth->mPlace.x30_);
                if (against < 0.0f) {
                    Vec3 into = hit.mNormal;
                    VecScale(&into, &into, against);
                    Vec3 along = cloth->mPlace.x30_;
                    VecSub(&along, &along, &into);
                    VecScale(&into, &into, 0.0f);
                    VecScale(&along, &along, 0.8f);
                    VecSub(&cloth->mPlace.x30_, &along, &into);
                    Vec3 gravity;
                    VecSet(&gravity, 0.0f, -2940.0f, 0.0f);
                    ClothSetGravity(cloth->mCloth, &gravity);
                    if (!cloth->mHit) {
                        cloth->mHit = true;
                        Placement place;
                        Vec3 away;
                        ObjectSphere sphere;
                        cloth->mTable->FindSphere(cloth, &sphere);
                        fn_7FC7C718(IdOf(cloth), &sphere.mCenter, true, true, 2.0f * sphere.mRadius, 0.1f * sphere.mRadius,
                                    2.0f + RandomFloatUpTo(0.5f));
                        fn_7FC7C910(cloth->mId, &sphere.mCenter, 5, 10, true, true, 0.5f * sphere.mRadius, sphere.mRadius,
                                    1.5f * sphere.mRadius, 0.4f * sphere.mRadius, 1.5f);
                        VecSub(&away, &gObjectCamera->mPlace.mPos, &hit.mSpot);
                        fn_7FC90D50(&away);
                        PlacementAlong(&place, &away, &cloth->mPlace);
                        DebrisThrow(&place, RandomRange(20, 30), 10000.0f, 1.0f, 2.0f, 20.0f, 100.0f, 50.0f, 1.0f, 0.5f);
                        cloth->mBlast = new SphereForce;
                        cloth->mBlast->mCenter = hit.mSpot;
                        cloth->mBlast->mRadius = 2.0f * sphere.mRadius;
                        SetStrength(cloth->mBlast, 2940.0f);
                        cloth->mCloth->AddForce(cloth->mBlast);
                        ObjBalloonClothFire(cloth);
                    }
                }
            }
        }
        cloth->mPlace.x3c_ = fn_7FC90A9C(&cloth->mPlace.x30_);
        cloth->mTable->Move(cloth);
        if (cloth->mPole) cloth->mPole->mTable->SetPos(cloth->mPole, &cloth->mPlace.mPos);
        if (gNumClothBones == 0) {
            for (u32 i = 0; i < cloth->mCloth->mSystem.mCount; i++) {
                ParticleSystem* const system = cloth->mCloth->GetSystem();
                if (0.0f == InvMassOf(system, i).x) PosOf(system, i) = cloth->mPlace.mPos;
            }
        }
        ClothStep(cloth->mCloth, 1.0f / 60.0f);
        if (cloth->mModel) ModelPoseFor(cloth, cloth->mModel);
        ObjBalloonClothPose(cloth);
        ObjBalloonClothMoveFires(cloth);
        cloth->mCloth->mPlace = cloth->mPlace;
        if (cloth->mBlast) {
            cloth->mBlastTime -= gObjectDelta;
            if (cloth->mBlastTime <= 0.0f) {
                RemoveForce(cloth->mCloth->GetSystem(), cloth->mBlast);
                cloth->mBlast = nullptr;
            } else {
                cloth->mBlast->mStrength += gObjectDelta * cloth->mBlast->mStrength;
            }
        }
    }
    cloth->mLife -= gObjectDelta;
    if (gGame.mMissionPart == 0 && cloth->mLife < 3.0f && !cloth->mFires) ObjBalloonClothFire(cloth);
    if (cloth->mLife <= 0.0f) {
        ObjBalloonClothStopFires(cloth);
        ObjectDelete(cloth);
    }
}

void ObjBalloonClothDraw(ObjBalloonCloth* cloth, s32 pass) {
    if (cloth->mModel) {
        Mtx34 place;
        PlacementMatrix(&cloth->mPlace, &place);
        switch (pass) {
            case 1:
                cloth->xdc_ = ModelDraw(cloth->mModel, 0, &place, 0, 0.0f);
                break;
            case 2:
                break;
            case 3:
                ModelDraw(cloth->mModel, 0, &place, 0x98, 0.0f);
                break;
        }
    } else {
        cloth->xdc_ = false;
    }
}

s32 ObjBalloonClothDamage(ObjBalloonCloth*, HitInfo*) { return -1; }

static inline const u32& Particles(const ParticleSystem* system) { return system->mCount; }
static inline Vec3* MassOf(ParticleSystem* system, u32 i) { return fn_7FC27B84(&system->mMasses, i); }
static inline Vec3* InverseOf(ParticleSystem* system, u32 i) { return fn_7FC27B84(&system->mInvMasses, i); }
static inline Vec3* HeldMassOf(ParticleSystem* system, u32 i) { return fn_7FC27C20(&system->mMasses, i); }
static inline Vec3* HeldInverseOf(ParticleSystem* system, u32 i) { return fn_7FC27C20(&system->mInvMasses, i); }

static inline void Hold(ParticleSystem* system, u32 i) {
    Vec3* mass = HeldMassOf(system, i);
    VecSet(mass, 0.0f, 0.0f, 0.0f);
    Vec3* inverse = HeldInverseOf(system, i);
    VecSet(inverse, 0.0f, 0.0f, 0.0f);
}

static inline void ListAdd(PhysicsList<PhysicsCollider*>* list, PhysicsCollider* one) {
    if (list->Count() == list->Capacity()) PhysicsColliderListResize(list, list->mGrow + list->Capacity(), true);
    list->mData[list->Count()] = one;
    list->mCount++;
}
static inline void AddCollider(ParticleSystem* system, PhysicsCollider* collider) { ListAdd(&system->mColliders, collider); }
static inline void AddCollider(Cloth* cloth, PhysicsCollider* collider) { AddCollider(cloth->GetSystem(), collider); }
static inline void SetFlag(bool* to, bool flag) { *to = flag; }
static inline void SetMostForces(Cloth* cloth, u32 most) { PhysicsListResize(&cloth->mSystem.mForces, most, false); }
static inline void SetMethod(ParticleSystem* system, u32 method) { system->mMethod = method; }
static inline void SetNumber(f32* to, f32 number) { *to = number; }

// The place and size of the net, whose middle is held by the row nearest to the balloon's top
void ObjBalloonClothMake(ObjBalloonCloth* cloth) {
    u32 rows = kRows, columns = kColumns;
    f32 width = 100.0f;
    cloth->mCloth = new Cloth(rows * columns + 1);
    LargeVector start(rows * columns + 1);
    Vec3 middle, size;
    VecSet(&middle, 0.0f, 0.0f, 0.0f);
    VecSet(&size, f32(columns), f32(rows), 1.0f);
    ClothSetSize(cloth->mCloth, &size);
    u32 k = 0;
    for (u32 row = 0; row < rows; row++) {
        for (u32 column = 0; column < columns; column++) {
            At(&start, k).x = middle.x + width * (f32(column) / f32(columns - 1) - 0.5f);
            At(&start, k).y = 0.0f;
            At(&start, k).z = middle.z + width * (0.5f - f32(row) / f32(rows - 1));
            k++;
        }
    }
    At(&start, rows * columns).x = 0.5f * width;
    At(&start, rows * columns).y = 0.0f;
    At(&start, rows * columns).z = 0.5f * width;
    ClothSetStart(cloth->mCloth, &start);
    ClothSetMass(cloth->mCloth, 10.0f);
#define SET_MASS(system, i, mass)                                           \
    {                                                                       \
        ParticleSystem* const particles = system;                           \
        VecSet(MassOf(particles, i), mass, mass, mass);                     \
        if (mass > 0.0f) {                                                  \
            particles->mMass = mass;                                        \
            VecSet(InverseOf(particles, i), 1.0f / (mass), 1.0f / (mass), 1.0f / (mass));   \
        } else {                                                            \
            VecSet(InverseOf(particles, i), 0.0f, 0.0f, 0.0f);              \
        }                                                                   \
    }
    for (u32 row = 0; row < rows; row++) {
        for (u32 column = 0; column < columns; column++)
            SET_MASS(cloth->mCloth->GetSystem(), column + row * columns, 10.0f + 10.0f * f32(row));
    }
    Hold(cloth->mCloth->GetSystem(), rows * columns);
    for (u32 column = 0; column < columns; column++) Hold(cloth->mCloth->GetSystem(), column);
    ClothDefaults(cloth->mCloth);
    SetMethod(cloth->mCloth->GetSystem(), ParticleSystem::kExplicit);
    SetMostForces(cloth->mCloth, (rows * columns + 1) * 5 + 2);
    SetNumber(&cloth->mCloth->mStretch, 100.0f);
    SetNumber(&cloth->mCloth->mStretchDamping, 0.1f);
    SetNumber(&cloth->mCloth->mShear, 100.0f);
    SetNumber(&cloth->mCloth->mShearDamping, 0.1f);
    SetNumber(&cloth->mCloth->mBend, 100.0f);
    SetNumber(&cloth->mCloth->mBendDamping, 0.1f);
    SetNumber(&cloth->mCloth->mMaxStretch, 1.1f);
    ObjBalloonClothFindBones(cloth);

    // The springs' lengths: those of a flat net
    Vec3 last = PosOf(cloth->mCloth->GetSystem(), gNumClothBones - 1);
    Vec3 dir;
    LargeVector rest(Particles(cloth->mCloth->GetSystem()));
    At(&rest, gNumClothBones - 1) = last;
    for (u32 column = 0; column < columns; column++) {
        VecSub(&dir, &At(&cloth->mCloth->GetSystem()->mPos, column), &last);
        dir.y = 0.0f;
        fn_7FC90D50(&dir);
        Vec3 before = last;
        f32 length = 0.0f;
        for (u32 row = 0; row < rows; row++) {
            const u32 i = column + row * columns;
            Vec3 pos = PosOf(cloth->mCloth->GetSystem(), i);
            length += Distance(&before, &pos);
            Vec3 flat;
            VecAddScaled(&flat, &last, &dir, length);
            flat.x = Lerp(pos.x, flat.x, 0.8f);
            flat.y = Lerp(pos.y, flat.y, 0.8f);
            flat.z = Lerp(pos.z, flat.z, 0.8f);
            At(&rest, i) = flat;
            before = pos;
        }
    }
    ClothMakeSprings(cloth->mCloth, true, true, true, &rest);
    Vec3 pull;
    VecSet(&pull, 0.0f, -343.0f, 0.0f);
    ClothSetGravity(cloth->mCloth, &pull);
    VecSet(&pull, 0.0f, 1000.0f, 0.0f);     // nothing uses it
    ClothPrepare(cloth->mCloth);
    cloth->mCloth->x195_ = true;
    cloth->mCloth->x194_ = true;
    Placement place;
    PlacementReset(&place);
    cloth->mCloth->mPlace = place;
    Mtx34 to;
    PlacementMatrix(&cloth->mPlace, &to);
    ClothTransform(cloth->mCloth, &to);

    PhysicsColliderListResize(&cloth->mCloth->mSystem.mColliders, 2, false);
    cloth->mGround = new GameCollider;
    SetNumber(&cloth->mGround->mSlide, 0.5f);
    SetNumber(&cloth->mGround->mBounce, 0.2f);
    SetFlag(&cloth->mGround->x42_, false);
    cloth->mGround->x41_ = true;
    SetNumber(&cloth->mGround->mRadius, 1.0f);
    cloth->mGround->x4c_ = true;
    cloth->mCloth->mSystem.mCollideFirst = true;
    AddCollider(cloth->mCloth, cloth->mGround);
    cloth->mPole = new CylinderCollider;
    SetNumber(&cloth->mPole->mSlide, 1.0f);
    SetNumber(&cloth->mPole->mBounce, 0.0f);
    cloth->mPole->x42_ = true;
    cloth->mPole->x41_ = true;
    cloth->mPole->mRadius = Distance(&PosOf(cloth->mCloth->GetSystem(), 0),
                                     &PosOf(cloth->mCloth->GetSystem(), gNumClothBones - 1));
    cloth->mPole->mTable->SetPos(cloth->mPole, &cloth->mPlace.mPos);
    cloth->mPole->mAxis = cloth->mPlace.mAxis.y;
    AddCollider(cloth->mCloth, cloth->mPole);
}

static inline u32 Smaller(u32 a, u32 b) { return a < b ? a : b; }

// PhysicsListResize for colliders
void PhysicsColliderListResize(PhysicsList<PhysicsCollider*>* list, u32 capacity, bool keep) {
    if (capacity == list->mCapacity) return;
    if (!list->mData) {
        list->mData = static_cast<PhysicsCollider**>(MemNewArray(capacity * sizeof(PhysicsCollider*)));
        list->mCapacity = capacity;
        list->mCount = 0;
        return;
    }
    PhysicsCollider** data = static_cast<PhysicsCollider**>(MemNewArray(capacity * sizeof(PhysicsCollider*)));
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

void ObjBalloonClothFindBones(ObjBalloonCloth* cloth) {
    for (u32 i = 0; i < cloth->mCloth->mSystem.mCount; i++) ClothSetBone(cloth->mCloth, i, kNoBone);
    if (gNumClothBones == 0 || cloth->mModel == 0) return;
    cloth->mBones = static_cast<Mtx34**>(MemNewArray(gNumClothBones * sizeof(Mtx34*)));
    cloth->mParents = static_cast<Mtx34**>(MemNewArray(gNumClothBones * sizeof(Mtx34*)));
    for (u32 i = 0; i < gNumClothBones; i++) {
        cloth->mBones[i] = const_cast<Mtx34*>(ModelBoneInModel(cloth->mModel, kClothBones[0][i], nullptr));
        if (kClothBones[1][i] != kNoBone)
            cloth->mParents[i] = const_cast<Mtx34*>(ModelBoneInModel(cloth->mModel, kClothBones[1][i], nullptr));
        else
            cloth->mParents[i] = nullptr;
    }
    for (u32 i = 0; i < gNumClothBones; i++) ClothSetBone(cloth->mCloth, i, kClothBones[0][i]);
    for (u32 i = 0; i < gNumClothBones; i++) {
        const u32 particle = ClothFindBone(cloth->mCloth, kClothBones[0][i]);
        if (particle != kNoBone) {
            Vec3 pos;
            MtxGetPos(&pos, cloth->mBones[i]);
            Mtx34 next;
            Placement place = cloth->mPlace;
            VecAddScaled(&place.mPos, &place.mPos, &place.x30_, gObjectDelta);
            PlacementMatrix(&place, &next);
            PosOf(cloth->mCloth->GetSystem(), particle) = pos;
        }
    }
}

void ObjBalloonClothHold(ObjBalloonCloth* cloth) {
    if (gNumClothBones == 0 || cloth->mModel == 0) return;
    for (u32 i = 0; i < gNumClothBones; i++) {
        const u32 particle = ClothFindBone(cloth->mCloth, kClothBones[0][i]);
        if (particle != kNoBone && 0.0f == InvMassOf(cloth->mCloth->GetSystem(), particle).x) {
            Vec3 pos;
            MtxGetPos(&pos, cloth->mBones[i]);
            Mtx34 next;
            Placement place = cloth->mPlace;
            VecAddScaled(&place.mPos, &place.mPos, &place.x30_, gObjectDelta);
            PlacementMatrix(&place, &next);
            fn_7FC8F9F0(&pos, &next, &pos);
            Vec3 speed;
            VecSub(&speed, &pos, &At(&cloth->mCloth->GetSystem()->mPos, particle));
            VecScale(&speed, &speed, 60.0f);
            SpeedOf(cloth->mCloth->GetSystem(), particle) = speed;
        }
    }
}

void ObjBalloonClothPose(ObjBalloonCloth* cloth) {
    if (gNumClothBones == 0 || cloth->mModel == 0) return;
    for (u32 i = 0; i < gNumClothBones; i++) {
        const u32 particle = ClothFindBone(cloth->mCloth, kClothBones[0][i]);
        if (particle == kNoBone || 0.0f == InvMassOf(cloth->mCloth->GetSystem(), particle).x) continue;
        Vec3 pos = PosOf(cloth->mCloth->GetSystem(), particle);
        Mtx34 next;
        Placement moved = cloth->mPlace;
        VecAddScaled(&moved.mPos, &moved.mPos, &moved.x30_, gObjectDelta);
        PlacementMatrix(&moved, &next);
        fn_7FC9025C(&next, &next);
        fn_7FC8F9F0(&pos, &next, &pos);
        cloth->mBones[i]->m[0][3] = pos.x;
        cloth->mBones[i]->m[1][3] = pos.y;
        cloth->mBones[i]->m[2][3] = pos.z;
        if (cloth->mParents[i] && cloth->mParents[i] != cloth->mBones[gNumClothBones - 1]) {
            Mtx34* const parent = cloth->mParents[i];
            Vec3 from;
            MtxGetPos(&from, parent);
            Vec3 dir;
            VecSub(&dir, &pos, &from);
            fn_7FC90D50(&dir);
            Placement place;
            PlacementFromScaledMatrix(&place, parent);
            PlacementAim(&place, &dir, 0);
            PlacementMatrix(&place, parent);
        }
    }
    // The last row's bones have nothing to point at
    for (u32 i = (kRows - 1) * kColumns; i < kRows * kColumns; i++) {
        if (cloth->mParents[i] && cloth->mParents[i] != cloth->mBones[gNumClothBones - 1]) {
            Mtx34* const bone = cloth->mBones[i];
            Vec3 pos;                       // unused
            MtxGetPos(&pos, bone);
            Vec3 dir;
            MtxGetX(&dir, cloth->mParents[i]);
            Placement place;
            PlacementFromScaledMatrix(&place, bone);
            PlacementAim(&place, &dir, 0);
            PlacementMatrix(&place, bone);
        }
    }
}

void ObjBalloonClothFire(ObjBalloonCloth* cloth) {
    u32 count = 0;
    while (kClothFireBones[count] != kNoBone) count++;
    if (count == 0) return;
    cloth->mNumFires = count;
    cloth->mFires = static_cast<ObjectId*>(MemNewArray(count * sizeof(ObjectId)));
    Placement place = cloth->mPlace;
    FireParams fire;
    FireParamsReset(&fire);
    fire.mSpeed = 10.0f;
    fire.mRingTo = 100.0f;
    fire.mSize = 50.0f;
    fire.mRate = 1.2f;
    for (u32 i = 0; i < count; i++) {
        cloth->mFires[i] = kNoObject;
        const s32 particle = ClothFindBone(cloth->mCloth, kClothFireBones[i]);
        place.mPos = At(&cloth->mCloth->GetSystem()->mPos, particle);
        cloth->mFires[i] = FireStart(&fire, &place, kNoObject, -1, false);
    }
}

void ObjBalloonClothMoveFires(ObjBalloonCloth* cloth) {
    if (!cloth->mFires || cloth->mNumFires == 0) return;
    for (u32 i = 0; i < cloth->mNumFires; i++) {
        if (cloth->mFires[i] == kNoObject) continue;
        WObject* const fire = ObjectById(cloth->mFires[i]);
        if (!fire) {
            cloth->mFires[i] = kNoObject;
        } else {
            const s32 particle = ClothFindBone(cloth->mCloth, kClothFireBones[i]);
            fire->mPlace.mPos = At(&cloth->mCloth->GetSystem()->mPos, particle);
        }
    }
}

void ObjBalloonClothStopFires(ObjBalloonCloth* cloth) {
    if (!cloth->mFires || cloth->mNumFires == 0) return;
    for (u32 i = 0; i < cloth->mNumFires; i++) {
        if (cloth->mFires[i] == kNoObject) continue;
        if (!ObjectById(cloth->mFires[i]))
            cloth->mFires[i] = kNoObject;
        else
            FireStop(cloth->mFires[i], 1.0f);
    }
    MemDeleteArray(cloth->mFires);
    cloth->mNumFires = 0;
}
