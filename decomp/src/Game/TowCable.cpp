#include "Game/TowCable.hpp"

#include "Engine/MaterialEdit.hpp"
#include "Engine/Camera.hpp"
#include "Engine/Cloth.hpp"
#include "Engine/Material.hpp"
#include "Engine/Math.hpp"
#include "Engine/ModelPackage.hpp"
#include "Engine/Placement.hpp"
#include "Engine/PointLights.hpp"
#include "Engine/Vec.hpp"
#include "Engine/Video.hpp"
#include "Game/AiObjects.hpp"
#include "Game/Atat.hpp"
#include "Game/CameraView.hpp"
#include "Game/CraftBase.hpp"
#include "Game/CraftCamera.hpp"
#include "Game/CraftEdge.hpp"
#include "Game/CraftParts.hpp"
#include "Game/NewObject.hpp"
#include "Game/ObjectRegistry.hpp"
#include "Game/Packages.hpp"
#include "Game/Picture.hpp"
#include "Game/Progress.hpp"
#include "Game/Sounds.hpp"
#include "Sdk/GX.hpp"
#include "System/Heap.hpp"
#include "System/Memory.hpp"
#include "System/Random.hpp"
#include "System/Runtime.hpp"

#ifndef __MWERKS__              // operator new is MemNew, which may return null; and the game's destructor
void* operator new(unsigned long size) { return MemNew(size); }
LargeVector::~LargeVector() { fn_7FC2BC10(this, -1); }
#endif

extern const u32 lbl_7FDD5BA4[];    // OBJminiTowCable
extern const u32 lbl_7FDD5C74[];    // OBJtowCable
extern const TypeInfo gTypeWObjectOfTowCable;
extern const TypeInfo gTypeAtatOfTowCable;


PictureFile* gTowCableTexture;
u32 gNumTowCables;                  // the texture is forgotten with the last one
GXTexObj gTowCableTexObj;
Material gTowCableMaterial;

const f32 kStep = 1.0f / 60.0f;
enum { kBodyBone = 0x8F };

struct NewTowCable : NewObject {
    TABLE(NewTowCable)
    u8 xe0_[0xB4];

    NewTowCable() { SET_TABLE(lbl_7FDD5C74); }
};
CHECK_SIZEOF(NewTowCable, sizeof(TowCable));
struct NewMiniTowCable : NewTowCable {
    TABLE(NewMiniTowCable)
    u8 x194_[0xC];

    NewMiniTowCable() { SET_TABLE(lbl_7FDD5BA4); }
};
CHECK_SIZEOF(NewMiniTowCable, sizeof(MiniTowCable));

static inline WObject* Object(TowCable* cable) { return reinterpret_cast<WObject*>(cable); }
#define AS_ATAT(object) (static_cast<ObjAtat*>(fn_8004DDF8(object, 0x80, &gTypeAtatOfTowCable, &gTypeWObjectOfTowCable, 0)))

static inline u32 GetState(const TowCable* cable) { return cable->mState; }
static inline bool IsOut(const TowCable* cable) { return GetState(cable) & TowCable::kOut; }
static inline ObjectId TargetOf(const TowCable* cable) { return cable->mTarget; }
static inline const u32& Particles(const ParticleSystem* system) { return system->mCount; }
static inline Vec3& PosOf(ParticleSystem* system, u32 i) { return system->mPos.mData[i]; }
static inline Vec3& SpeedOf(ParticleSystem* system, u32 i) { return system->mSpeed.mData[i]; }

static inline void VecSet(Vec3* v, f32 x, f32 y, f32 z) {
    v->x = x;
    v->y = y;
    v->z = z;
}

static inline f32 Lerp(f32 a, f32 b, f32 t) { return a + t * (b - a); }

static inline f32 Distance(const Vec3* a, const Vec3* b) {
    Vec3 way;
    VecSub(&way, a, b);
    if (IsZero(&way, 1e-6f)) return 0.0f;
    return fn_7FC90A9C(&way);
}

static inline Vec3* HeldMassOf(ParticleSystem* system, u32 i) { return fn_7FC27C20(&system->mMasses, i); }
static inline Vec3* HeldInverseOf(ParticleSystem* system, u32 i) { return fn_7FC27C20(&system->mInvMasses, i); }

static inline void Hold(ParticleSystem* system, u32 i) {
    Vec3* mass = HeldMassOf(system, i);
    VecSet(mass, 0.0f, 0.0f, 0.0f);
    Vec3* inverse = HeldInverseOf(system, i);
    VecSet(inverse, 0.0f, 0.0f, 0.0f);
}

static inline void HoldDirect(ParticleSystem* system, u32 i) {
    Vec3* mass = fn_7FC27C20(&system->mMasses, i);
    VecSet(mass, 0.0f, 0.0f, 0.0f);
    Vec3* inverse = fn_7FC27C20(&system->mInvMasses, i);
    VecSet(inverse, 0.0f, 0.0f, 0.0f);
}

static inline void SetMass(ParticleSystem* system, u32 i, f32 mass) {
    VecSet(HeldMassOf(system, i), mass, mass, mass);
    if (mass > 0.0f) {
        system->mMass = mass;
        VecSet(HeldInverseOf(system, i), 1.0f / mass, 1.0f / mass, 1.0f / mass);
    } else {
        VecSet(HeldInverseOf(system, i), 0.0f, 0.0f, 0.0f);
    }
}

static inline void ListAdd(PhysicsList<PhysicsCollider*>* list, PhysicsCollider* one) {
    if (list->Count() == list->Capacity()) PhysicsColliderListResize(list, list->mGrow + list->Capacity(), true);
    list->mData[list->Count()] = one;
    list->mCount++;
}
static inline void AddCollider(ParticleSystem* system, PhysicsCollider* collider) { ListAdd(&system->mColliders, collider); }
static inline void AddCollider(Cloth* cloth, PhysicsCollider* collider) { AddCollider(cloth->GetSystem(), collider); }

static inline void SetRadius(CylinderCollider* collider, f32 radius) { collider->mRadius = radius; }
static inline void TurnOn(PhysicsCollider* collider, bool on) { collider->mOn = on; }

static inline void SetColliders(TowCable* cable, bool on) {
    if (cable->mBody) TurnOn(cable->mBody, on);
    for (u32 i = 0; i < TowCable::kNumLegs; i++) {
        if (cable->mLegs[i]) TurnOn(cable->mLegs[i], on);
    }
}

Placement* TowCableGetPlace(TowCable*) {
    static Placement place;
    ModelBonePlace(&place, gCraftManager.GetCraft()->mModel, &gCraftManager.GetCraft()->mPlace, 4);
    return &place;
}

TowCable* TowCableDelete(TowCable* cable, s16 how) {
    if (cable) {
        reinterpret_cast<ObjectFront*>(cable)->mTable = lbl_7FDD5C74;
        cable->Close();
        WObjectDelete(Object(cable), 0);
        if (how > 0) WObjectFree(cable);
    }
    return cable;
}

bool TowCableInit(TowCable* cable) {
    cable->mState = 0;
    cable->mCloth = nullptr;
    cable->mTied = nullptr;
    cable->mSprings = nullptr;
    cable->mNumSprings = 0;
    cable->mGround = nullptr;
    cable->mBody = nullptr;
    for (u32 i = 0; i < TowCable::kNumLegs; i++) cable->mLegs[i] = nullptr;
    cable->x12c_ = nullptr;
    cable->mMost = 200;
    cable->mLength = 0.7f;
    PlacementReset(&cable->mPlace);
    gTowCableTexture = nullptr;
    cable->LoadTexture();
    cable->Make();
    cable->Reset();
    WObjectAddKind(Object(cable), 0x2F);
    WObjectAddKind(Object(cable), 0x37);
    return true;
}

void TowCableClose(TowCable* cable) {
    if (cable->mCloth) {
        if (cable->mCloth) cable->mCloth->mTable->Delete(cable->mCloth, 1);
    }
    if (cable->mTied) MemDeleteArray(cable->mTied);
    if (cable->mSprings) MemDeleteArray(cable->mSprings);
    gNumTowCables--;
    if (gNumTowCables == 0 && gTowCableTexture) gTowCableTexture = nullptr;
    WObjectRemoveKind(Object(cable), 0x2F);
    WObjectRemoveKind(Object(cable), 0x37);
}

void TowCableReset(TowCable* cable) {
    cable->mCount = 0;
    cable->mTime = 0.0f;
    cable->mHidden = false;
    cable->mTarget = kNoObject;
    cable->mState &= ~TowCable::kOut;
    cable->mState &= ~TowCable::kFlag2;
    if (cable->mTied) {
        for (u32 i = 0; i < cable->GetMost(); i++) cable->mTied[i] = -1;
    }
    if (cable->mCloth) {
        for (u32 i = 0; i < Particles(cable->mCloth->GetSystem()); i++) HoldDirect(cable->mCloth->GetSystem(), i);
        for (u32 i = 0; i < cable->GetNumSprings(); i++) cable->mSprings[i]->mOn = false;
    }
    if (cable->x12c_) cable->x12c_->mTarget = kNoObject;
    VecZero(&cable->mLast);
    cable->mRounds = 0;
    cable->mDirection = 0;
    cable->mFirstPoint = -1;
    cable->mPoint = -1;
    cable->mRange = 0.0f;
    cable->mLetGoTime = 0.0f;
}

u32 TowCableGetNumSprings(TowCable* cable) { return cable->mNumSprings; }

u32 TowCableGetMost(TowCable* cable) { return cable->mMost; }

static inline void SetFlag(bool* to, bool flag) { *to = flag; }
static inline void SetNumber(f32* to, f32 number) { *to = number; }

void TowCableMake(TowCable* cable) {
    cable->mCloth = new Cloth(cable->GetMost());
    LargeVector start(cable->GetMost());
    Vec3 from, size;
    VecSet(&from, 0.0f, 0.0f, 0.0f);
    VecSet(&size, f32(cable->GetMost()), 1.0f, 1.0f);
    ClothSetSize(cable->mCloth, &size);
    for (u32 i = 0; i < cable->GetMost(); i++) {
        At(&start, i).x = from.x;
        At(&start, i).y = from.y;
        At(&start, i).z = from.z + f32(i) * cable->GetLength();
    }
    ClothSetStart(cable->mCloth, &start);
    ClothSetMass(cable->mCloth, 100.0f);
    for (u32 i = 0; i < cable->GetMost(); i++) Hold(cable->mCloth->GetSystem(), i);
    PhysicsListResize(&cable->mCloth->mSystem.mForces, cable->GetMost() + 1, false);
    ClothDefaults(cable->mCloth);
    cable->mCloth->mSystem.mMethod = ParticleSystem::kExplicit;
    SetNumber(&cable->mCloth->mStretch, 500.0f);
    SetNumber(&cable->mCloth->mStretchDamping, 0.1f);
    SetNumber(&cable->mCloth->mShear, 1000.0f);
    SetNumber(&cable->mCloth->mShearDamping, 0.1f);
    SetNumber(&cable->mCloth->mBend, 1000.0f);
    SetNumber(&cable->mCloth->mBendDamping, 0.1f);
    SetNumber(&cable->mCloth->mMaxStretch, 1.1f);
    cable->mCloth->mSystem.mMaxPasses = 1;

    const f32 damping = cable->mCloth->mStretch * cable->mCloth->mStretchDamping;
    cable->mNumSprings = 0;
    cable->mSprings = static_cast<SpringForce**>(MemNewArray(cable->GetMost() * sizeof(SpringForce*)));
    MemClear(cable->mSprings, cable->GetMost());        // a quarter of it
    for (u32 i = 0; i < cable->GetMost() - 1; i++) {
        SpringForce* const spring = new SpringForce;
        spring->x08_ = 0;
        spring->SetEnds(i, i + 1);
        Vec3 way;
        VecSub(&way, &PosOf(cable->mCloth->GetSystem(), spring->mB), &PosOf(cable->mCloth->GetSystem(), spring->mA));
        const f32 length = fn_7FC90A9C(&way);
        spring->mLength = length;
        spring->mMaxLength = length * cable->mCloth->mMaxStretch;
        spring->mLimited = true;
        spring->mStiffness = cable->mCloth->mStretch;
        spring->mDamping = damping;
        spring->x05_ = false;
        spring->mOn = false;
        cable->mSprings[cable->mNumSprings++] = spring;
        cable->mCloth->AddForce(spring);
    }
    ClothPrepare(cable->mCloth);
    cable->mCloth->x195_ = false;
    SetFlag(&cable->mCloth->x194_, true);
    cable->mCloth->mPlace = cable->mPlace;
    cable->mTied = static_cast<s32*>(MemNewArray(cable->GetMost() * sizeof(s32)));
    for (u32 i = 0; i < cable->GetMost(); i++) cable->mTied[i] = -1;

    SetFlag(&cable->mCloth->mSystem.mCollideFirst, false);
    SetFlag(&cable->mCloth->mSystem.mCollide, true);
    PhysicsColliderListResize(&cable->mCloth->mSystem.mColliders, 1 + TowCable::kNumLegs, false);
    cable->mGround = new GameCollider;
    SetNumber(&cable->mGround->mSlide, 0.5f);
    SetNumber(&cable->mGround->mBounce, 0.0f);
    SetFlag(&cable->mGround->x42_, false);
    SetFlag(&cable->mGround->x41_, true);
    SetNumber(&cable->mGround->mRadius, 0.0f);
    SetFlag(&cable->mGround->mGroundOnly, true);
    AddCollider(cable->mCloth, cable->mGround);
    for (u32 i = 0; i < TowCable::kNumLegs; i++) {
        cable->mLegs[i] = new CylinderCollider;
        SetNumber(&cable->mLegs[i]->mSlide, 1.0f);
        SetNumber(&cable->mLegs[i]->mBounce, 0.0f);
        SetFlag(&cable->mLegs[i]->x42_, true);
        SetFlag(&cable->mLegs[i]->x41_, true);
        AddCollider(cable->mCloth, cable->mLegs[i]);
    }
}

f32 TowCableGetLength(TowCable* cable) { return cable->mLength; }

void TowCableLoadTexture(TowCable* cable) {
    cable->mModel = 0;
    cable->xe0_ = 0;
    gNumTowCables++;
    if (!gTowCableTexture) {
        gTowCableTexture = static_cast<PictureFile*>(fn_7FD5A8A4("weapons/towCable", nullptr));
        fn_7FCC9840(&gTowCableTexObj, nullptr, gTowCableTexture, gTowCableTexture->mColors, false);
        MemClear(&gTowCableMaterial, sizeof(Material));
        MemCopy(fn_7FD412CC(&gTowCableMaterial, 0), &gTowCableTexObj, sizeof(GXTexObj));
        gTowCableMaterial.mRoles[0].mTexture = 0;
        gTowCableMaterial.mNumTextures = 1;
        gTowCableMaterial.mKind = 2;
        gTowCableMaterial.mFlags = kMaterialBlend;
        gTowCableMaterial.mColor.r = 255;
        gTowCableMaterial.mColor.g = 255;
        gTowCableMaterial.mColor.b = 255;
        gTowCableMaterial.mColor.a = 255;
    }
}

TowCable* TowCableNew() {
    TowCable* const cable = reinterpret_cast<TowCable*>(new NewTowCable);
    cable->Init();
    return cable;
}

void TowCableDestroy(TowCable* cable) {
    if (cable) cable->mTable->Delete(cable, 1);
}

void TowCableMoveColliders(TowCable* cable) {
    if (cable->mTarget == kNoObject) return;
    ObjAtat* const atat = AS_ATAT(ObjectById(cable->mTarget));
    if (cable->mBody) {
        cable->mBody->SetPos(&atat->GetSphere()->mCenter);
        Vec3 speed;
        VecZero(&speed);
        cable->mBody->SetSpeed(&speed);
    }
    for (s32 i = 0; i < TowCable::kNumLegs; i++) {
        if (!cable->mLegs[i]) continue;
        Vec3 foot, top;
        AtatGetCablePoint(atat, i, &foot);
        AtatGetCablePoint(atat, i + 4, &top);
        Vec3 middle;
        middle.x = Lerp(foot.x, top.x, 0.5f);
        middle.y = Lerp(foot.y, top.y, 0.5f);
        middle.z = Lerp(foot.z, top.z, 0.5f);
        const Vec3 last = *cable->mLegs[i]->GetPos();
        cable->mLegs[i]->SetPos(&middle);
        Vec3 speed;
        VecSub(&speed, &middle, &last);
        VecScale(&speed, &speed, 60.0f);
        cable->mLegs[i]->SetSpeed(&speed);
    }
}

ObjectId TowCableFindTarget(TowCable* cable) {
    ObjectId found[10];
    const s32 kinds[] = {0x21, kNumObjectKinds};
    if (ObjectsByDistance(found, 10, cable->GetPlace(), kinds) > 0) return found[0];
    return kNoObject;
}

void TowCableTow(TowCable* cable, ObjectId target, s32 point) {
    cable->Start(target, point);
    cable->AddParticle();
    cable->Tie(0, point);
    const Vec3* const first = &PosOf(cable->mCloth->GetSystem(), cable->GetCount() - 1);
    const f32 distance = Distance(first, &cable->GetPlace()->mPos);
    if (distance <= 1.5f * cable->GetLength()) return;
    const u32 count = fn_7FC8F974(distance / (1.5f * cable->GetLength()));
    for (u32 i = 0; i < count; i++) {
        if (!cable->WantsMore()) break;
        Vec3 pos;
        VecSub(&pos, &cable->GetPlace()->mPos, &PosOf(cable->mCloth->GetSystem(), cable->GetCount() - 1));
        fn_7FC90D50(&pos);
        const f32 step = 1.5f * cable->GetLength();
        VecAddScaled(&pos, &PosOf(cable->mCloth->GetSystem(), cable->GetCount() - 1), &pos, step);
        cable->AddParticle();
        PosOf(cable->mCloth->GetSystem(), cable->GetCount() - 1) = pos;
        cable->mLast = pos;
    }
}

u32 TowCableGetCount(TowCable* cable) { return cable->mCount; }

void TowCableTie(TowCable* cable, u32 particle, s32 point) {
    cable->mTied[particle] = point;
    Hold(cable->mCloth->GetSystem(), particle);
    if (cable->mTarget == kNoObject) return;
    ObjAtat* const atat = AS_ATAT(ObjectById(cable->mTarget));
    if (!atat) return;
    Vec3 pos;
    AtatGetCablePoint(atat, point, &pos);
    At(cable->mCloth->mSystem.GetPos(), particle) = pos;
    if (particle == 0) cable->mLast = pos;
}

void TowCableMoveTied(TowCable* cable) {
    if (cable->mTarget == kNoObject) return;
    ObjAtat* const atat = AS_ATAT(ObjectById(cable->mTarget));
    if (!atat) return;
    for (u32 i = 0; i < cable->GetCount(); i++) {
        const s32 point = cable->mTied[i];
        if (point < 0) continue;
        Vec3 pos;
        AtatGetCablePoint(atat, point, &pos);
        Vec3 speed;
        VecSub(&speed, &pos, &At(&cable->mCloth->mSystem.mPos, i));
        VecScale(&speed, &speed, 60.0f);
        SpeedOf(cable->mCloth->GetSystem(), i) = speed;
    }
}

void TowCableStart(TowCable* cable, ObjectId target, s32 point) {
    if (IsOut(cable)) return;
    cable->Reset();
    cable->mState |= TowCable::kOut;
    cable->mState |= TowCable::kFlag2;
    cable->mTarget = target;
    cable->mLastPlace = *cable->GetPlace();
    gCraftManager.GetCraft()->mHealth.x48_(true);
    for (u32 i = 0; i < cable->GetMost(); i++) At(cable->mCloth->GetSystem()->GetPos(), i) = cable->GetPlace()->mPos;
    if (cable->x12c_) cable->x12c_->mTarget = target;
    WObject* const object = ObjectById(target);
    if (object) {
        SetColliders(cable, true);
        if (cable->mBody) {
            cable->mBody->mAxis = object->mPlace.mAxis.y;
            cable->mBody->mRadius = 0.2f * object->GetSphere()->mRadius;
        }
        for (u32 i = 0; i < TowCable::kNumLegs; i++) {
            if (cable->mLegs[i]) {
                cable->mLegs[i]->mAxis = object->mPlace.mAxis.y;
                SetRadius(cable->mLegs[i], 3.1499999f);
            }
        }
    }
    Vec3 pull;
    VecSet(&pull, 0.0f, 0.0f, 0.0f);
    ClothSetGravity(cable->mCloth, &pull);
    ClothSetDrag(cable->mCloth, 1.0f);
    ObjAtat* const atat = AS_ATAT(object);
    AtatHold(atat);
    cable->mRange = 1.6f * atat->GetSphere()->mRadius;
    cable->mRounds = 0;
    cable->mDirection = 0;
    cable->mFirstPoint = point % 4;
    cable->mPoint = cable->mFirstPoint;
    cable->MoveColliders();
    cable->StartView();
}

void TowCableEnd(TowCable* cable, bool tripped) {
    if (!IsOut(cable)) return;
    gCraftManager.GetCraft()->mHealth.x44_();
    u32 sound;
    if (InCockpit())
        sound = 0x30;
    else
        sound = 0x2F;
    fn_7FD512F8(sound, cable->GetPlace(), 0);
    if (!tripped) {
        WObject* const object = ObjectById(cable->mTarget);
        if (object) AtatRelease(AS_ATAT(object));
        cable->EndView(false);
        cable->Reset();
    } else {
        WObject* const object = ObjectById(cable->mTarget);
        if (object) {
            AtatTrip(AS_ATAT(object));
            cable->Trip();
        }
    }
}

bool TowCableIsLow(TowCable* cable) {
    WObject* const object = ObjectById(cable->mTarget);
    if (object) {
        ObjAtat* const atat = AS_ATAT(object);
        Vec3 body;
        ModelBonePos(&body, atat->mModel, &atat->mPlace, kBodyBone);
        if (cable->GetPlace()->mPos.y >= body.y) return false;
    } else {
        return false;
    }
    return true;
}

bool TowCableIsGoingRound(TowCable* cable) {
    WObject* const object = ObjectById(cable->mTarget);
    if (object) {
        s32 point;
        if (AtatFindCablePoint(AS_ATAT(object), &gCraftManager.mCraft->mPlace, &point, true, cable->mRange) && cable->IsLow()) {
            point %= 4;
            if (point == cable->mPoint) return true;
            if (cable->mDirection == 0) {
                const s32 next = cable->mFirstPoint == 3 ? 0 : cable->mFirstPoint + 1;
                const s32 before = cable->mFirstPoint == 0 ? 3 : *reinterpret_cast<const int*>(&cable->mFirstPoint) - 1;     // read again
                if (point == next) {
                    cable->mDirection = 1;
                    return true;
                }
                if (point == before) {
                    cable->mDirection = -1;
                    return true;
                }
                return false;
            }
            s32 next = cable->mPoint + cable->mDirection;
            if (next < 0)
                next = 3;
            else if (next > 3)
                next = 0;
            if (point != next) return false;
            cable->mPoint = point;
            if (point == cable->mFirstPoint) cable->mRounds++;
            return true;
        }
    }
    return false;
}

bool TowCableWantsMore(TowCable* cable) {
    if (cable->GetCount() == 0) return true;
    if (cable->GetCount() >= cable->GetMost() - 1) return false;
    if (Distance(&cable->mLast, &cable->GetPlace()->mPos) >= 1.5f * cable->GetLength()) return true;
    return false;
}

void TowCableAddParticle(TowCable* cable) {
    const u32 i = cable->GetCount();
    if (i >= cable->GetMost()) return;
    SetMass(cable->mCloth->GetSystem(), i, cable->mCloth->mSystem.mMass);
    VecAddScaled(&PosOf(cable->mCloth->GetSystem(), i), &cable->GetPlace()->mPos, &cable->GetPlace()->mAxis.z, cable->GetLength());
    cable->mLast = cable->GetPlace()->mPos;
    if (i < cable->GetMost() - 1) {
        SpringForce* const spring = cable->mSprings[i];
        spring->mOn = true;
    }
    cable->mCount++;
}

void TowCableTrip(TowCable* cable) {
    WObject* const object = ObjectById(cable->mTarget);
    if (!object) return;
    cable->mLetGoTime = 5.0f;
    if (gCraftManager.GetCraft()->x708_) gCraftManager.GetCraft()->x184_(true, true);
    VideoSetWide(true);
    gCraftManager.GetCraft()->Reset(0x80);

    // A spot beside the walker that it won't fall on
    s32 last = 4;
    ObjAtat* const atat = AS_ATAT(object);
    f32 distance = 2.0f * object->GetSphere()->mRadius;
    if (atat && atat->mFall == 0) {
        last = 1;
        distance *= 1.3f;
    }
    Vec3 pos;
    VecScale(&pos, &object->mPlace.mAxis.z, distance);
    fn_7FC90F94(&pos, &pos, &lbl_7FDCA040, 90.0f * f32(RandomUpTo(last)) - 45.0f);
    VecAdd(&pos, &pos, &object->mPlace.mPos);
    pos.y = fn_7FC33714(&pos, nullptr) + 10.0f;
    Mtx34 place, back;
    Vec3 own;
    PlacementMatrix(&atat->mPlace, &place);
    fn_7FC9025C(&back, &place);
    fn_7FC8F9F0(&own, &back, &pos);
    switch (atat->mFall) {
    case 1:
        if (own.x > 0.0f) own.x *= -1.0f;
        break;
    case 2:
        if (own.x < 0.0f) own.x *= -1.0f;
        break;
    }
    fn_7FC8F9F0(&pos, &place, &own);

    CameraView view;
    fn_7FC150B0(&view);
    Vec3 offset;
    VecSet(&offset, 0.0f, 0.5f * object->GetSphere()->mRadius, 0.0f);
    fn_7FC15468(&view, cable->mTarget, &offset, -1);
    if (lbl_80095DC8->GetMode() != CameraView::kMode12) {
        fn_7FC154D0(&view, cable->mTarget, 5.0f, nullptr, -1);
        view.mFlags |= CameraView::kFlag400;
        view.mFlags |= CameraView::kFlag20 | CameraView::kFlag40;
        view.mFovY = 40.0f;
        view.mPlace = lbl_80095DC8->GetView(0)->mPlace;
        view.mMode = CameraView::kMode12;
        view.mSpeed = 180.0f;
        view.mFullSpeed = view.GetSpeed();
        view.mPlace.x3c_ = view.GetSpeed();
        fn_7FC18E08(&view);
        CameraSetView(lbl_80095DC8, &view, 0.0f, false, kPosBetween, kTurnBetween);
        cable->UpdateView();
        fn_7FC18E08(lbl_80095DC8->GetView(0));
    }
    view = *lbl_80095DC8->GetView(0);
    view.mPlace.mPos = pos;
    view.mFlags &= ~CameraView::kFlag40;
    view.mFlags &= ~CameraView::kFollow;
    fn_7FC18E08(&view);
    view.mAspect = 2.1f;
    CameraSetView(lbl_80095DC8, &view, 0.0f, false, kPosBetween, kTurnBetween);
    gCraftManager.GetCraft()->x340_();
    cable->AddParticle();
    for (u32 i = 1; i < cable->GetCount(); i++) SetMass(cable->mCloth->GetSystem(), i, cable->mCloth->mSystem.mMass);
    SetColliders(cable, false);
    Vec3 pull;
    VecSet(&pull, 0.0f, -39.2f, 0.0f);
    ClothSetGravity(cable->mCloth, &pull);
    ClothSetDrag(cable->mCloth, 0.1f);
}

void TowCableLettingGo(TowCable* cable) {
    cable->mLetGoTime -= gObjectDelta;
    if (cable->mLetGoTime <= 0.0f)
        cable->LetGoEnd();
    else
        cable->Step();
}

void TowCableLetGoEnd(TowCable* cable) {
    WObject* const object = ObjectById(cable->mTarget);
    if (object) {
        RayHit hit;
        const f32 height = fn_7FC33714(&gCraftManager.GetCraft()->mPlace.mPos, &hit) + 2.0f * object->GetSphere()->mRadius;
        if (gCraftManager.GetCraft()->mPlace.mPos.y < height) {
            Vec3 pos = gCraftManager.GetCraft()->mPlace.mPos;
            pos.y = height;
            Placement place = gCraftManager.GetCraft()->mPlace;
            place.mPos = pos;
            CraftMoveTo(&gCraftManager, &place, true);
        }
    }
    VideoSetWide(false);
    gCraftManager.GetCraft()->x344_();
    cable->EndView(true);
    cable->Reset();
}

void TowCableStep(TowCable* cable) {
    for (u32 i = cable->GetCount() - 1; i < cable->GetMost(); i++) {
        if (0.0f == At(&cable->mCloth->mSystem.mInvMasses, i).x) {
            Vec3 pos = cable->GetPlace()->mPos;
            Vec3 speed;
            VecSub(&speed, &pos, &At(&cable->mCloth->mSystem.mPos, i));
            VecScale(&speed, &speed, 60.0f);
            SpeedOf(cable->mCloth->GetSystem(), i) = speed;
        }
    }
    cable->MoveTied();
    if (cable->WantsMore()) cable->AddParticle();
    if (cable->GetCount()) ClothStep(cable->mCloth, kStep);
}

void TowCableUpdate(TowCable* cable) {
    u32 sound;
    s32 point;
    if (cable->mHidden) return;
    if (cable->IsLettingGo()) {
        cable->LettingGo();
        return;
    }
    if (gCraftManager.GetCraft()->mState != 0) {
        cable->End(false);
        return;
    }
    cable->mPlace = gCraftManager.GetCraft()->mPlace;
    if (!IsOut(cable)) {
        gCraftManager.GetCraft()->mInput->mRepeat |= gCraftManager.GetCraft()->mInput->mMasks[kButtonMissiles];
        if (gCraftManager.GetCraft()->GetInput()->Button(gCraftManager.GetCraft()->GetInput()->mMasks[kButtonMissiles])) {
            bool caught = false;
            const ObjectId target = cable->FindTarget();
            if (target != kNoObject) {
                ObjAtat* const atat = AS_ATAT(ObjectById(target));
                if (atat) {
                    if (AtatFindCablePoint(atat, &gCraftManager.mCraft->mPlace, &point, false,
                                           2.0f * atat->GetSphere()->mRadius)) {
                        cable->Tow(target, point);
                        if (InCockpit())
                            sound = 0x2D;
                        else
                            sound = 0x2C;
                        fn_7FD512F8(sound, cable->GetPlace(), 0);
                        caught = true;
                    }
                }
            }
            if (!caught) fn_7FD5123C(0x31, 0x40);
        }
    } else {
        if (TargetOf(cable) != kNoObject && !ObjectById(cable->mTarget)) {
            cable->End(false);
            return;
        }
        if (gCraftManager.GetCraft()->GetInput()->Button(gCraftManager.GetCraft()->GetInput()->mMasks[kButtonMissiles]) && cable->mTime > 1.0f) {
            cable->End(false);
            return;
        }
        if (!cable->IsGoingRound()) {
            cable->End(false);
            return;
        }
        if (cable->mRounds >= 3) {
            cable->End(true);
            return;
        }
        cable->MoveColliders();
        cable->Step();
        cable->UpdateView();
        cable->mTime += gObjectDelta;
    }
    cable->mLastPlace = *cable->GetPlace();
}

bool TowCableIsLettingGo(TowCable* cable) { return cable->mLetGoTime > 0.0f; }

void TowCableGetAngles(TowCable* cable, Vec3* degrees) {
    Placement place = *cable->GetPlace();
    VecZero(degrees);
    const ObjectId target = cable->FindTarget();
    if (target == kNoObject) return;
    ObjAtat* const atat = AS_ATAT(ObjectById(target));
    s32 point;
    Vec3 at;
    if (!IsOut(cable) || cable->GetCount() == 0) {
        if (!atat) return;
        if (AtatFindCablePoint(atat, &gCraftManager.mCraft->mPlace, &point, false, 2.0f * atat->GetSphere()->mRadius)) {
            if (point != -1) {
                // one is in reach
            } else {
                return;
            }
        } else {
            return;
        }
        AtatGetCablePoint(atat, point, &at);
    } else {
        at = PosOf(cable->mCloth->GetSystem(), cable->GetCount() - 1);
    }
    Vec3 way;                       // nothing uses it
    VecSub(&way, &at, &place.mPos);
    fn_7FC90D50(&way);
    Mtx34 to, back;
    PlacementMatrix(&place, &to);
    fn_7FC9025C(&back, &to);
    Vec3 own;
    fn_7FC8F9F0(&own, &back, &at);
    if (IsZero(&own, 1e-6f)) return;
    fn_7FC90D50(&own);
    Vec3 flat = own;
    flat.y = 0.0f;
    if (IsZero(&flat, 1e-6f)) {
        degrees->x = -90.0f;
        if (own.y < 0.0f) degrees->x *= -1.0f;
        return;
    }
    fn_7FC90D50(&flat);
    if (own.y < 0.0f) own = flat;
    const f32 ahead = VecDot(&lbl_7FDCA04C, &flat);
    degrees->y = 57.29578f * fn_7FC8DE10(ahead);
    const f32 aside = VecDot(&lbl_7FDCA034, &flat);
    if (aside < 0.0f) degrees->y = -degrees->y;
    degrees->x = 57.29578f * fn_7FC8DE10(VecDot(&own, &flat));
    if (own.y < 0.0f) degrees->x = -degrees->x;
}

void TowCableDraw(TowCable* cable, s32 pass) {
    if (!(cable->mState & TowCable::kOut) || cable->GetCount() == 0 || cable->mHidden) return;
    if (pass == 2) {
        TowCableDrawStart(cable);
        TowCableDrawLines(cable);
        TowCableDrawEnd(cable);
    }
}

void TowCableStartView(TowCable* cable) {
    if (!(gProgress.mOptions & 1) && GetCraftCamera()->InCockpit()) return;
    CameraView view;
    fn_7FC150B0(&view);
    if (gCraftManager.GetCraft()->x708_) gCraftManager.GetCraft()->x184_(true, true);
    WObject* const object = ObjectById(cable->mTarget);
    if (!object) return;
    Vec3 offset;
    VecSet(&offset, 0.0f, 0.5f * object->GetSphere()->mRadius, 0.0f);
    fn_7FC15468(&view, cable->mTarget, &offset, -1);
    fn_7FC154D0(&view, cable->mTarget, 5.0f, nullptr, -1);
    view.mFlags |= CameraView::kFlag400;
    view.mFlags |= CameraView::kFlag20 | CameraView::kFlag40;
    view.mFlags |= 0x4000;
    view.x35c_ = true;
    view.mFovY = 40.0f;
    view.mPlace = GetCraftCamera()->GetNow()->mPlace;
    view.mMode = CameraView::kMode12;
    view.mSpeed = 180.0f;
    view.mFullSpeed = view.GetSpeed();
    view.mPlace.x3c_ = view.GetSpeed();
    view.mFlags |= 0x4000;
    view.mTurnRate = 180.0f;
    CameraSetView(lbl_80095DC8, &view, 0.0f, false, kPosBetween, kTurnBetween);
    cable->UpdateView();
}

static inline void StopView(u32 which) {
    lbl_80095DC8->GetView(which)->mPlace.x3c_ = 0.0f;
    VecZero(&lbl_80095DC8->GetView(which)->mPlace.x30_);
    lbl_80095DC8->GetView(which)->mSpeed = 0.0f;
    lbl_80095DC8->GetView(which)->mFullSpeed = 0.0f;
    lbl_80095DC8->GetView(which)->mFlags &= ~CameraView::kFollow;
    lbl_80095DC8->GetView(which)->mTargetKind = 0;
}

void TowCableUpdateView(TowCable* cable) {
    if (!lbl_80095DC8->IsView(CameraView::kMode12)) {
        if (lbl_80095DC8->IsActive(1) && lbl_80095DC8->GetView(1)->Is(CameraView::kMode12)) StopView(1);
        return;
    }
    Vec3 behind;
    VecSet(&behind, 0.0f, 7.3125f, -21.9375f);
    Mtx34 craft;
    PlacementMatrix(&gCraftManager.GetCraft()->mPlace, &craft);
    Vec3 pos;
    fn_7FC8F9F0(&pos, &craft, &behind);
    const WObject* const object = ObjectById(cable->mTarget);
    if (!object) return;
    Vec3 middle = object->mPlace.mPos;
    Vec3 way;
    VecSub(&way, &pos, &middle);
    Vec3 out = way;
    out.y = 0.0f;
    fn_7FC90D50(&out);
    VecScale(&out, &out, 73.125f);
    VecAdd(&way, &way, &out);
    VecAdd(&pos, &middle, &way);
    pos.y += 7.3125f;
    Mtx34 place, back;
    PlacementMatrix(&object->mPlace, &place);
    fn_7FC9025C(&back, &place);
    fn_7FC8F9F0(&pos, &back, &pos);
    lbl_80095DC8->GetView(0)->mSeatOffset = pos;
    lbl_80095DC8->GetView(0)->mSeatOffsetNow = pos;
    fn_7FC8F9F0(&pos, &back, &gCraftManager.GetCraft()->mPlace.mPos);
    VecScale(&pos, &pos, 0.5f);
    lbl_80095DC8->GetView(0)->mTargetOffset = pos;
    lbl_80095DC8->GetView(0)->mTargetOffsetNow = pos;
}

void TowCableEndView(TowCable*, bool atOnce) {
    if (!lbl_80095DC8->IsView(CameraView::kMode12)) return;
    StopView(0);
    if (atOnce) {
        gCraftManager.GetCraft()->StartView(0, false, 0.0f);
    } else {
        gCraftManager.GetCraft()->StartView(0, false, 1.0f);
        if (!lbl_80095DC8->IsView(CameraView::kCockpit) && 0.0f != lbl_80095DC8->mBlendTime) {
            lbl_80095DC8->GetView(0)->mPlace.mPos = lbl_80095DC8->GetView(1)->mPlace.mPos;
            lbl_80095DC8->GetView(0)->mPlace.mAxis.z = lbl_80095DC8->GetView(1)->mPlace.mAxis.z;
            lbl_80095DC8->GetView(0)->mPlace.mAxis.y = lbl_80095DC8->GetView(1)->mPlace.mAxis.y;
            lbl_80095DC8->GetView(0)->mPlace.mAxis.x = lbl_80095DC8->GetView(1)->mPlace.mAxis.x;
        }
    }
}

void TowCableDrawStart(TowCable*) {
    fn_7FD34A78();
    fn_7FD2F168();
    fn_7FD34F94(&gTowCableMaterial, &gTowCableMaterial.mColor, 0, nullptr, 0, 0, 0.0f);
    fn_8003785C(0);
    fn_8003777C(&gObjectCamera->mWorld, 0);
    fn_800377E8(&gObjectCamera->mWorld, 0);
    fn_800322F4();
    fn_80031E54(9, 1);
    fn_80031E54(10, 1);
    fn_80031E54(13, 1);
    fn_80032340(0, 9, 1, 4, 0);
    fn_80032340(0, 10, 0, 4, 0);
    fn_80032340(0, 13, 1, 0, 0);
    fn_80033340(0, 1, 0);
    fn_80033294(12, 5);
}

void TowCableDrawEnd(TowCable*) {}

static inline void GXNormal3f32(f32 x, f32 y, f32 z) {
    gGxFifo.mF32 = x;
    gGxFifo.mF32 = y;
    gGxFifo.mF32 = z;
}

static inline Vec3 StartOf(TowCable* cable) { return cable->GetPlace()->mPos; }

void TowCableDrawLines(TowCable* cable) {
    Vec3 normal;
    normal.x = -gObjectCamera->mPlace.mAxis.z.x;
    normal.y = 0.2f - gObjectCamera->mPlace.mAxis.z.y;
    normal.z = -gObjectCamera->mPlace.mAxis.z.z;
    fn_7FC90D50(&normal);
    u16 count = cable->GetCount();
    if (!cable->IsLettingGo()) count++;
    fn_80033130(0xB0, 0, count);
    u8 side = 0;
    for (u32 i = 0; i < cable->GetCount(); i++) {
        Vec3 pos = At(&cable->mCloth->mSystem.mPos, i);
        GXPosition3f32(pos.x, pos.y, pos.z);
        GXNormal3f32(normal.x, normal.y, normal.z);
        GXTexCoord2u8(0, side);
        side ^= 1;
    }
    if (!cable->IsLettingGo()) {
        const Vec3& pos = StartOf(cable);
        GXPosition3f32(pos.x, pos.y, pos.z);
        GXNormal3f32(normal.x, normal.y, normal.z);
        GXTexCoord2u8(0, side);
    }
}

Placement* MiniTowCableGetPlace(MiniTowCable* cable) {
    static Placement place;
    const WObject* const owner = ObjectById(cable->mOwner);
    ModelBonePlace(&place, owner->mModel, &owner->mPlace, cable->mBone);
    return &place;
}

static inline void CloseTowCable(ObjectFront* cable) {
    if (cable) {
        cable->mTable = lbl_7FDD5C74;
        reinterpret_cast<TowCable*>(cable)->Close();
        WObjectDelete(reinterpret_cast<WObject*>(cable), 0);
    }
}

MiniTowCable* MiniTowCableDelete(MiniTowCable* cable, s16 how) {
    if (cable) {
        SetTable(cable, 0x80, lbl_7FDD5BA4);
        CloseTowCable(reinterpret_cast<ObjectFront*>(cable));
        if (how > 0) WObjectFree(cable);
    }
    return cable;
}

MiniTowCable* MiniTowCableNew() {
    MiniTowCable* const cable = reinterpret_cast<MiniTowCable*>(new NewMiniTowCable);
    cable->Init();
    return cable;
}

void MiniTowCableDestroy(MiniTowCable* cable) {
    if (cable) cable->mTable->Delete(cable, 1);
}

void MiniTowCableReset(MiniTowCable* cable) {
    TowCableReset(cable);
    cable->mOwner = kNoObject;
    cable->mBone = 0xFFFFFFFF;
    cable->mLettingGo = false;
}

void MiniTowCableStart(MiniTowCable* cable, ObjectId target, s32 point) {
    if (IsOut(cable)) return;
    cable->mState |= TowCable::kOut;
    cable->mState |= TowCable::kFlag2;
    cable->mTarget = target;
    cable->mLastPlace = *cable->GetPlace();
    for (u32 i = 0; i < cable->GetMost(); i++) At(cable->mCloth->GetSystem()->GetPos(), i) = cable->GetPlace()->mPos;
    if (cable->x12c_) cable->x12c_->mTarget = target;
    WObject* const object = ObjectById(target);
    if (object) {
        SetColliders(cable, true);
        if (cable->mBody) {
            cable->mBody->mAxis = object->mPlace.mAxis.y;
            cable->mBody->mRadius = 0.2f * object->GetSphere()->mRadius;
        }
        for (u32 i = 0; i < TowCable::kNumLegs; i++) {
            if (cable->mLegs[i]) {
                cable->mLegs[i]->mAxis = object->mPlace.mAxis.y;
                SetRadius(cable->mLegs[i], 3.1499999f);
            }
        }
    }
    Vec3 pull;
    VecSet(&pull, 0.0f, 0.0f, 0.0f);
    ClothSetGravity(cable->mCloth, &pull);
    ClothSetDrag(cable->mCloth, 1.0f);
    ObjAtat* const atat = AS_ATAT(object);
    AtatHold(atat);
    cable->mRange = 1.6f * atat->GetSphere()->mRadius;
    cable->mRounds = 0;
    cable->mDirection = 0;
    cable->mFirstPoint = point % 4;
    cable->mPoint = cable->mFirstPoint;
    cable->MoveColliders();
}

void MiniTowCableEnd(MiniTowCable* cable, bool) {
    if (!IsOut(cable)) return;
    fn_7FD512F8(0x2F, cable->GetPlace(), 0);
    WObject* const object = ObjectById(cable->mTarget);
    if (object) AtatTrip(AS_ATAT(object));
    cable->AddParticle();
    for (u32 i = 1; i < cable->GetCount(); i++) SetMass(cable->mCloth->GetSystem(), i, cable->mCloth->mSystem.mMass);
    SetColliders(cable, false);
    Vec3 pull;
    VecSet(&pull, 0.0f, -39.2f, 0.0f);
    ClothSetGravity(cable->mCloth, &pull);
    ClothSetDrag(cable->mCloth, 0.1f);
    cable->mLettingGo = true;
}

void MiniTowCableUpdate(MiniTowCable* cable) {
    if (!ObjectById(cable->mOwner) || !ObjectById(cable->mTarget)) {
        ObjectDeleteById(cable->mId);
        return;
    }
    cable->mPlace = ObjectById(cable->mOwner)->mPlace;
    if (cable->mTarget != kNoObject && !ObjectById(cable->mTarget)) {
        cable->End(false);
        return;
    }
    if (cable->mRounds >= 3) {
        cable->End(true);
        return;
    }
    cable->MoveColliders();
    cable->Step();
    cable->mTime += gObjectDelta;
    cable->mLastPlace = *cable->GetPlace();
}

void MiniTowCableTow(MiniTowCable* cable, ObjectId owner, ObjectId target, u32 bone, s32 point) {
    cable->Reset();
    cable->mOwner = owner;
    if (bone == 0xFFFFFFFF)
        cable->mBone = 4;
    else
        cable->mBone = bone;
    if (target == kNoObject) target = cable->FindTarget();
    ObjAtat* const atat = AS_ATAT(ObjectById(target));
    if (point == -1) {
        s32 nearest;
        if (AtatFindCablePoint(atat, cable->GetPlace(), &nearest, true, 2.0f * atat->GetSphere()->mRadius)) {
            cable->Tow(target, nearest);
            fn_7FD512F8(0x2C, cable->GetPlace(), 0);
        }
    } else {
        cable->Tow(target, point);
        fn_7FD512F8(0x2C, cable->GetPlace(), 0);
    }
}

bool MiniTowCableHide(MiniTowCable*, bool) { return true; }

bool MiniTowCableIsLettingGo(MiniTowCable* cable) { return cable->mLettingGo; }

Placement* TowCableGetLastPlace(TowCable* cable) { return &cable->mLastPlace; }

bool TowCableHide(TowCable* cable, bool hide) {
    if (hide) {
        if (IsOut(cable) && cable->IsLettingGo()) cable->mLetGoTime = 1e-5f;
        cable->mHidden = true;
    } else {
        cable->mHidden = false;
    }
    return true;
}
