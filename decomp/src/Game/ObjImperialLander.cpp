#ifndef __MWERKS__
#define OWN_CALL [[clang::noinline]]    // the game's compiler expands three levels of constructors and calls the fourth
#define AI_CALLED OWN_CALL
#else
#define OWN_CALL
#endif

#include "Game/ObjImperialLander.hpp"

#include "Engine/Math.hpp"
#include "Engine/ModelPackage.hpp"
#include "Engine/Placement.hpp"
#include "Engine/Vec.hpp"
#include "Game/Ai.hpp"
#include "Game/AiMover.hpp"
#include "Game/AiObjects.hpp"
#include "Game/CameraView.hpp"
#include "Game/Debris.hpp"
#include "Game/Explosion.hpp"
#include "Game/Game.hpp"
#include "Game/HitSparks.hpp"
#include "Game/Level.hpp"
#include "Game/NewObject.hpp"
#include "Game/ObjSkyhopper.hpp"
#include "Game/ObjectRegistry.hpp"
#include "Game/Effects.hpp"
#include "Game/RayTests.hpp"
#include "Game/ShotFlash.hpp"
#include "Game/Weapons.hpp"
#include "System/Heap.hpp"
#include "System/Random.hpp"
#include "System/Runtime.hpp"

#ifndef __MWERKS__              // operator new is MemNew, which may return null
void* operator new(unsigned long size) { return MemNew(size); }
#endif

extern const u32 lbl_7FDC3AAC[];        // lights in general
extern const u32 lbl_7FDD81B8[];        // the lights of a lander, and of the one with a box
extern const u32 lbl_7FDD8174[];
extern const u32 lbl_7FDBF40C[];        // the glow: its base classes
extern const u32 lbl_7FDBF3FC[];
extern const u32 lbl_7FDD81D8[];        // OBJimperialLander
extern const u32 lbl_7FDD800C[];        // OBJimperialATSTLander
extern const u32 lbl_7FDD7E98[];        // OBJimperialLanderBox
extern const u32 lbl_7FDD811C[];        // FXCraftGlowImperialLander
extern const TypeInfo lbl_8009524C;     // WObject
extern const TypeInfo lbl_80095260;     // OBJimperialLanderBox

#define Face(lander) reinterpret_cast<LanderFace*>(lander)


enum { kDrawMirrored = kDrawMode3 | kDrawLowDetail | kDrawNoShadow | 2 };     // a guess

static const GlowGroup kLanderLights[1] = {
    {2, kGlowWhite, kGlowBlinkOff, 0.8f, 0.0f, 0.08f, 0.12f, -0.98f, 1.0f, 1.75f, 1.5f, 0.0f},
};
static const u32 kLanderLightBones[1][2] = {{3, 5}};
static const u32 kAtstLanderLightBones[1][6] = {{2, 3, 11, 12, 14, 15}};
static const GlowGroup kAtstLanderLights[1] = {
    {6, kGlowWhite, kGlowBlinkOff, 0.8f, 0.0f, 0.08f, 0.12f, -0.98f, 1.0f, 1.75f, 1.5f, 0.0f},
};
static const GlowParams kGlow = {6, 0.3f, 3.3f, 0.0125f, 220, 160, 10.0f, 0.8f, 0, 0.0f};
extern const u32 lbl_8005DBD8[2][6];    // the bones with a glow, by its kind
static const Vec3 kBoxAt = {0.0f, -30.0f, 0.0f};

static inline void ShowFold(ObjImperialLander* lander) {
    fn_7FC99AC0(lander->mPose, lander->mFoldAnim, lander->mFold);
    fn_7FC99AE8(lander->mPose);
    ModelPoseFor(lander, lander->mModel);
}

static inline void Unfold(ObjImperialLander* lander) {
    if (lander->mFold > 0.0f) {
        if ((lander->mFold -= 0.5f * gObjectDelta) < 0.0f) lander->mFold = 0.0f;
        ShowFold(lander);
    }
}

static inline AiMover* MoverOf(const AiMove* move) { return move->mState->mMover; }
static inline f32 SpeedOf(const AiMove* move) { return MoverOf(move)->mSpeed; }
static inline f32 LengthOf(const AiMove* move) { return MoverOf(move)->mLength; }

// ---- What makes them and takes them away

// A lander without a box: its constructor is one level higher, so more of it is expanded.
struct NewLanderSound : EngineSound {
    NewLanderSound() { Init(); }
};
// The player's craft's glow is the base of this one.
struct NewLanderGlow {
    u8 x000_[0x24C];
    const u32* mTable;
    bool x250_;
    u8 x251_[3];
    u8 mKind;                           // +0x254

    NewLanderGlow() {
        mTable = lbl_7FDBF40C;
        mTable = lbl_7FDBF3FC;
        x250_ = true;
        mTable = lbl_7FDD811C;
        mKind = 0;
    }
};
CHECK_SIZEOF(NewLanderGlow, sizeof(ShipGlow));
struct NewLander : NewMoving, NewLanderSound {
    TABLE(NewLander)
    u8 x1fc_[0x30];
    NewLanderGlow mGlow;
    GlowLights* mLights;

    NewLander() { SET_TABLE(lbl_7FDD81D8); }
};
CHECK_SIZEOF(NewLander, sizeof(ObjImperialLander));

WObject* ObjImperialLanderNew() {
    NewLander* const lander = new NewLander;
    return reinterpret_cast<WObject*>(lander);
}

void ObjImperialLanderDestroy(ObjImperialLander* lander) {
    fn_7FD4F068(&lander->mEngine);
    fn_7FC3DAAC(&lander->mGlow);
    if (lander->mLights) {
        GlowLightsClose(lander->mLights);
        MemDelete(lander->mLights);
    }
    RaysRemoveObject(lander->mRays);
    AiMovingDestroy(lander);
}

struct NewLanderLights : NewGlowLights {
    NewLanderLights() {
        mTable = lbl_7FDC3AAC;
        mReady = false;
        mTable = lbl_7FDD81B8;
    }
};
struct NewAtstLanderLights : NewGlowLights {
    NewAtstLanderLights() {
        mTable = lbl_7FDC3AAC;
        mReady = false;
        mTable = lbl_7FDD8174;
    }
};

static inline LevelObject* ObjectOfRef(StateRef ref) {
    if ((ref & 0xFFFF) == 0 || (ref & 0xFFFF) == 0xFFFF || (ref >> 16 & 0xFF) != 0) return nullptr;
    return gLevel.mData->mObjects[(ref & 0xFFFF) - 1];
}

static inline s32 FlagNumber(StateRef ref) {
    if ((ref & 0xFFFF) == 0 || (ref & 0xFFFF) == 0xFFFF) return 0;
    if ((ref >> 16 & 0xFF) == 3) return ref & 0xFFFF;
    if ((ref >> 16 & 0xFF) == 1) return (ref & 0xFFFF) + 0x80;
    return 0;
}

bool LanderInit(ObjImperialLander* lander, const LevelObject* record, u32 slows, u32 stops, u32 fast, StateRef flag, bool withBox) {
    AiObjectAddKinds(lander, record, 0, 0, 2, 0);
    WObjectAddKind(lander, 0x29);
    WObjectAddKind(lander, 8);
    WObjectAddKind(lander, 9);
    WObjectAddKind(lander, 0x2B);
    WObjectAddKind(lander, 0x22);
    WObjectAddKind(lander, 0x37);
    WObjectAddKind(lander, RangeKind(record->mFlags));
    AiMovingInit(lander, "", record->mModel, record, 0);
    if (!withBox) {
        ObjImperialLanderGlowStart(&lander->mGlow, lander, 0);
        fn_7FD4EFD4(&lander->mEngine, 0x1A2, 0xFFFF, 0x7F, false, 0.0f, 0.0f);
        lander->mLights = reinterpret_cast<GlowLights*>(new NewLanderLights);
        GlowLightsOpen(lander->mLights);
    } else {
        ObjImperialLanderGlowStart(&lander->mGlow, lander, 1);
        fn_7FD4EFD4(&lander->mEngine, 0x1A4, 0xFFFF, 0x7F, false, 0.0f, 0.0f);
        lander->mLights = reinterpret_cast<GlowLights*>(new NewAtstLanderLights);
        GlowLightsOpen(lander->mLights);
    }
    lander->mRays = RaysAddObject(lander);
    WObjectAddKind(lander, 0x34);
    ModelSetShadow(lander->mModel, 0, kShadowDetailed | kShadowShared);
    lander->mFold = 1.0f;
    BonePoseInit(lander->mPose, lander, lander->mModel,
                 static_cast<const ModelAnim*>(LevelFindAnimation(record->mModel, nullptr)));
    if (!lander->mMoving.mState || lander->mMoving.mState->x0c_ != kMovePath) return true;
    lander->mSlowsAt = AiMoverEventLength(lander->mMoving.mState->mMover, slows);
    lander->mStopsAt = AiMoverEventLength(lander->mMoving.mState->mMover, stops);
    lander->mFastAt = AiMoverEventLength(lander->mMoving.mState->mMover, fast);
    lander->mFlag = FlagNumber(flag);
    if (lander->mSlowsAt < 0.0f || lander->mStopsAt < lander->mSlowsAt) {
        lander->mPhase = ObjImperialLander::kWaiting;
        lander->mFold = 0.0f;
        lander->mSpeed = SpeedOf(&lander->mMoving);
        AiMoverSetSpeed(lander->mMoving.mState->mMover, 0, 0.0f, 0.0f);
    } else {
        lander->mPhase = ObjImperialLander::kComing;
    }
    if (withBox) {
        lander->mNeverStops = true;
        lander->mFoldAnim = 0;
    } else {
        lander->mNeverStops = false;
        lander->mFoldAnim = 0;
    }
    ShowFold(lander);
    return true;
}

bool ObjImperialLanderInit(ObjImperialLander* lander, const LevelObject* record) {
    const LevelLander* const level = static_cast<const LevelLander*>(record);
    LanderInit(lander, record, level->mSlowsAt, level->mStopsAt, level->mFastAt, level->mFlag, false);
    return true;
}

bool ObjAtstLanderLoad(LevelObject* record) {
    const StateRef* const walkers = static_cast<LevelLander*>(record)->mWalkers;
    for (s32 i = 0; i < ObjLanderBox::kMostWalkers; i++) {
        const LevelObject* walker;
        if ((walker = ObjectOfRef(walkers[i])) != nullptr) {
            LevelHealth* const health = LevelObjectHealthPart(walker);
            if (health) health->x00_ = 1;
        }
    }
    return false;
}

void ObjAtstLanderDestroy(ObjAtstLander* lander) {
    fn_7FD4F068(&lander->mEngine);
    fn_7FC3DAAC(&lander->mGlow);
    if (lander->mLights) {
        GlowLightsClose(lander->mLights);
        MemDelete(lander->mLights);
    }
    RaysRemoveObject(lander->mRays);
    AiMovingDestroy(lander);
}

static inline ObjectId MakeBox(ObjAtstLander* lander, StateRef* walkers) {
    ObjLanderBox* const box = static_cast<ObjLanderBox*>(ObjLanderBoxNew());
    ObjLanderBoxInit(box, lander, walkers);
    return box->mId;
}

bool ObjAtstLanderInit(ObjAtstLander* lander, LevelObject* record) {
    LevelLander* const level = static_cast<LevelLander*>(record);
    level->mFlag = 0;
    if (!LanderInit(lander, record, level->mSlowsAt, level->mStopsAt, level->mFastAt, level->mFlag, true)) return false;
    gObjectPriority = 10;
    lander->mBox = MakeBox(lander, level->mWalkers);
    return true;
}

struct NewLanderBox : NewAi {
    TABLE(NewLanderBox)
    u8 x10c_[0x20];

    NewLanderBox() { SET_TABLE(lbl_7FDD7E98); }
};
CHECK_SIZEOF(NewLanderBox, sizeof(ObjLanderBox));

WObject* ObjLanderBoxNew() { return reinterpret_cast<WObject*>(new NewLanderBox); }

void ObjLanderBoxDestroy(ObjLanderBox* box) {
    RaysRemoveObject(box->mRays);
    AiObjectDestroy(box);
    if (box->mModel) {
        ModelDelete(box->mModel);
        box->mModel = 0;
    }
    DeleteObject(box);
}

bool ObjLanderBoxInit(ObjLanderBox* box, const ObjAtstLander* lander, StateRef* walkers) {
    box->mSide = 2;
    WObjectAddKind(box, 0x1D);
    WObjectAddKind(box, 8);
    WObjectAddKind(box, 9);
    if (gGame.mMission == 17)
        WObjectAddKind(box, 0x33);
    else
        WObjectAddKind(box, 0x32);
    AiObjectInit(box, box, nullptr);
    box->mPlace = lander->mPlace;
    box->mLander = lander->mId;
    box->mWalkers = walkers;
    box->mLanded = false;
    box->mOpen = 0.0f;
    box->mFallTime = 0.0f;
    box->mLost = false;
    box->mModel = ModelNew("gfxImperialLoaderBox", 0);
    ModelPoseFor(box, box->mModel);
    BonePoseInit(box->mPose, box, box->mModel, static_cast<const ModelAnim*>(LevelFindAnimation("gfxImperialLoaderBox", nullptr)));
    WObjectAddKind(box, 0x34);
    ModelSetShadow(box->mModel, 0, kShadowDetailed | kShadowShared);
    box->mRays = RaysAddObject(box);
    fn_7FC99AC0(box->mPose, 0, box->mOpen);
    fn_7FC99AE8(box->mPose);
    ModelPoseFor(box, box->mModel);
    return true;
}

// ---- What they do

void ObjImperialLanderUpdate(ObjImperialLander* lander) {
    AiMovingUpdate(lander);
    if (lander->mMoving.mState && lander->mMoving.mState->x0c_ == 0) {
        switch (lander->mPhase) {
        case ObjImperialLander::kComing:
            if (LengthOf(&lander->mMoving) > lander->mSlowsAt) {
                lander->mPhase = ObjImperialLander::kSlowing;
                lander->mSpeed = SpeedOf(&lander->mMoving);
                if (lander->mNeverStops && (lander->mFlag <= 0 || TestFlag(lander->mFlag)))
                    AiMoverSetSpeed(MoverOf(&lander->mMoving), 1, 0.3f * lander->mSpeed, lander->mStopsAt);
                else
                    AiMoverSetSpeed(MoverOf(&lander->mMoving), 1, 0.0f, lander->mStopsAt);
            }
            break;
        case ObjImperialLander::kSlowing:
            Unfold(lander);
            if (LengthOf(&lander->mMoving) >= lander->mStopsAt || SpeedOf(&lander->mMoving) < 0.01f) {
                if (lander->mFlag > 0 && !TestFlag(lander->mFlag)) AiMoverSetSpeed(MoverOf(&lander->mMoving), 0, 0.0f, 0.0f);
                lander->mPhase = ObjImperialLander::kWaiting;
                Face(lander)->Stopped();
            }
            break;
        case ObjImperialLander::kWaiting:
            Unfold(lander);
            if (lander->mFlag <= 0 || TestFlag(lander->mFlag)) {
                lander->mPhase = ObjImperialLander::kLeaving;
                AiMoverSetSpeed(MoverOf(&lander->mMoving), 1, lander->mSpeed, lander->mFastAt);
            }
            break;
        case ObjImperialLander::kLeaving:
            if (lander->mFold < 1.0f) {
                const f32 most = lander->mSpeed > 0.0f ? lander->mSpeed : 1.0f;
                lander->mFold = SpeedOf(&lander->mMoving) / most;
                if (lander->mFold > 1.0f) lander->mFold = 1.0f;
                ShowFold(lander);
            }
            break;
        }
    }
    fn_7FD4F0B8(&lander->mEngine, &lander->mPlace, 0x7F);
    if (lander->mLights) GlowLightsUpdate(lander->mLights, lander);
    RaysMoveObject(lander, lander->mRays);
}

void ObjImperialLanderStopped(ObjImperialLander*) {}

void ObjImperialLanderUpdateAsleep(ObjImperialLander* lander) {
    ModelPoseFor(lander, lander->mModel);
    RaysMoveObject(lander, lander->mRays);
    fn_7FD4F0B8(&lander->mEngine, &lander->mPlace, 0x7F);
    if (lander->mLights) GlowLightsUpdate(lander->mLights, lander);
}

bool ObjImperialLanderX44(ObjImperialLander*, bool, s32, s32, s32) { return true; }

s32 ObjImperialLanderSceneCue(ObjImperialLander*, u32, u32, u32, f32) { return 0; }

void ObjImperialLanderDraw(ObjImperialLander* lander, s32 pass) {
    Mtx34 matrix;
    PlacementMatrix(&lander->mPlace, &matrix);
    switch (pass) {
    case 0: ModelShadow(lander->mModel, &matrix, lander->xdc_, 1.0f); break;
    case 1: lander->xdc_ = ModelDraw(lander->mModel, 0, &matrix, 0, 0.0f); break;
    case 2:
        if (lander->xdc_) fn_7FC3DACC(&lander->mGlow, &lander->mPlace, pass);
        break;
    case 3: ModelDraw(lander->mModel, 0, &matrix, 0x98, 0.0f); break;
    case 5: ModelDraw(lander->mModel, 0, &matrix, kDrawMirrored, 0.0f); break;
    }
}

s32 ObjImperialLanderDamage(ObjImperialLander* lander, HitInfo* hit) {
    s32 left;
    if (lander->mHealth > 0)
        left = ObjectDamage(lander, hit);
    else
        left = -1;
    Face(lander)->HitEffect(hit);
    if (left == 0) {
        Face(lander)->DeathSound(hit);
        if (!Face(lander)->Wreck(hit)) {
            ObjectDelete(lander);
            return 0;
        }
    } else {
        Face(lander)->HitSound(hit);
    }
    return left;
}

bool ObjImperialLanderWreck(ObjImperialLander* lander, const HitInfo* hit) {
    Face(lander)->DeathEffect(hit);
    return false;
}

void ObjImperialLanderHitSound(ObjImperialLander*, const HitInfo* hit) { fn_7FD50AFC(hit); }

void ObjImperialLanderDeathSound(ObjImperialLander* lander, const HitInfo*) { fn_7FD512F8(0x1A3, &lander->mPlace, 0); }

void ObjImperialLanderHitEffect(ObjImperialLander* lander, const HitInfo* hit) {
    Placement place;
    Vec3 way;
    HIT_WAY(way, hit);
    PlacementAlong(&place, &way, &lander->mPlace);
    PlacementRotateAxis(&place, kAxisX, RandomFloatRange(-5.0f, 5.0f));
    PlacementRotateAxis(&place, kAxisZ, RandomFloatRange(-5.0f, 5.0f));
    HIT_POS(at, lander, hit);
    place.mPos = at;
    HitSparksStart(&place, kNoObject, 0.1f, 10.0f, 25.0f, 0.3f, 40.0f);
    ExplosionAdd(&place.mPos, false, true, 1.0f, 0.0f, 8.0f);
    if (RandomUpTo(100) < 40) {
        VecSub(&way, &gObjectCamera->mPlace.mPos, &place.mPos);
        fn_7FC90D50(&way);
        PlacementAlong(&place, &way, &lander->mPlace);
        HIT_POS(from, lander, hit);
        place.mPos = from;
        DebrisThrow(&place, RandomRange(1, 2), 10000.0f, 0.5f, 1.0f, 20.0f, 100.0f, 50.0f, 1.0f, 0.5f);
    }
}

void ObjImperialLanderDeathEffect(ObjImperialLander* lander, const HitInfo* hit) {
    Placement place;
    Vec3 way;
    ObjectSphere sphere;
    lander->mTable->FindSphere(lander, &sphere);
    fn_7FC7C718(GetId(lander), &lander->mPlace.mPos, true, true, 2.0f * sphere.mRadius, 0.1f * sphere.mRadius,
                2.0f + RandomFloatUpTo(0.5f));
    fn_7FC7C910(lander->mId, &lander->mPlace.mPos, 5, 10, true, true, 0.5f * sphere.mRadius, sphere.mRadius,
                1.5f * sphere.mRadius, 0.4f * sphere.mRadius, 1.5f);
    const Vec3* const at = HitSpot(hit->mWhere, lander);
    VecSub(&way, &gObjectCamera->mPlace.mPos, at);
    fn_7FC90D50(&way);
    PlacementAlong(&place, &way, &lander->mPlace);
    DebrisThrow(&place, RandomRange(20, 30), 10000.0f, 1.0f, 2.0f, 20.0f, 100.0f, 50.0f, 1.0f, 0.5f);
}

const GlowGroup* ObjImperialLanderLightGroups(GlowLights*, u32* count) {
    *count = 1;
    return kLanderLights;
}

const u32* ObjImperialLanderLightBones(GlowLights*, u32 group) { return kLanderLightBones[group]; }

const GlowGroup* ObjAtstLanderLightGroups(GlowLights*, u32* count) {
    *count = 1;
    return kAtstLanderLights;
}

const u32* ObjAtstLanderLightBones(GlowLights*, u32 group) { return kAtstLanderLightBones[group]; }

void ObjImperialLanderGlowStart(ShipGlow* glow, const WObject* object, u8 kind) {
    glow->mKind = kind;
    fn_7FC76410(reinterpret_cast<EngineGlow*>(glow), 16, object->mModel);
}

const u32* ObjImperialLanderGlowBones(ShipGlow* glow) { return lbl_8005DBD8[glow->mKind]; }

struct NewLanderBase : NewMoving, NewEngineSound {
    TABLE(NewLanderBase)
    u8 x1fc_[0x30];
    ShipGlow mGlow;
    GlowLights* mLights;

    NewLanderBase() {
        SET_TABLE(lbl_7FDD81D8);
        ShipGlowNew(&mGlow);
        SetTable(&mGlow, 0x24C, lbl_7FDD811C);
        mGlow.mKind = 0;
    }
};
CHECK_SIZEOF(NewLanderBase, sizeof(ObjImperialLander));
struct NewAtstLander : NewLanderBase {
    TABLE(NewAtstLander)
    ObjectId mBox;

    NewAtstLander() { SET_TABLE(lbl_7FDD800C); }
};
CHECK_SIZEOF(NewAtstLander, sizeof(ObjAtstLander));

WObject* ObjAtstLanderNew() {
    NewAtstLander* const lander = new NewAtstLander;
    return reinterpret_cast<WObject*>(lander);
}

// The compiler's form of destructors: how > 0 frees the memory as well.
static inline void CloseLander(ObjectFront* object) {
    if (object) {
        object->mTable = lbl_7FDD81D8;
        fn_7FC99A08(reinterpret_cast<ObjImperialLander*>(object)->mPose, -1);
        CloseMoving(reinterpret_cast<AiMovingObject*>(object));
    }
}

ObjImperialLander* ObjImperialLanderDelete(ObjImperialLander* lander, s16 how) {
    if (lander) {
        reinterpret_cast<ObjectFront*>(lander)->mTable = lbl_7FDD81D8;
        fn_7FC99A08(lander->mPose, -1);
        CloseMoving(reinterpret_cast<AiMovingObject*>(reinterpret_cast<ObjectFront*>(lander)));
        if (how > 0) WObjectFree(lander);
    }
    return lander;
}

void ObjAtstLanderDeathSound(ObjAtstLander* lander, const HitInfo*) { fn_7FD512F8(0x1A5, &lander->mPlace, 0); }

void ObjAtstLanderUpdate(ObjAtstLander* lander) {
    ObjImperialLanderUpdate(lander);
    RayHit hit;
    Vec3 down;
    Vec3 from;
    VecScale(&down, &gGame.x1d4_.mAxis.y, -1.0f);
    VecAddScaled(&from, &lander->mPlace.mPos, &down, -200.0f);
    if (fn_7FCACF80(&from, &down, 12, &hit, nullptr, 0, nullptr, 0, 400.0f) && hit.mDistance < 232.0f)
        VecAddScaled(&lander->mPlace.mPos, &from, &down, hit.mDistance - 32.0f);
    if (lander->mBox != kNoObject) {
        WObject* const box = ObjectById(lander->mBox);
        if (box) {
            box->mPlace = lander->mPlace;
            VecAddScaled(&box->mPlace.mPos, &box->mPlace.mPos, &lander->mPlace.mAxis.x, kBoxAt.x);
            VecAddScaled(&box->mPlace.mPos, &box->mPlace.mPos, &lander->mPlace.mAxis.y, kBoxAt.y);
            VecAddScaled(&box->mPlace.mPos, &box->mPlace.mPos, &lander->mPlace.mAxis.z, kBoxAt.z);
        }
    }
}

void ObjAtstLanderStopped(ObjAtstLander* lander) {
    if (lander->mBox != kNoObject) {
        WObject* const object = ObjectById(lander->mBox);
        if (object) {
            ObjLanderBox* const box = static_cast<ObjLanderBox*>(fn_8004DDF8(object, 0x80, &lbl_80095260, &lbl_8009524C, 0));
            if (box) ObjLanderBoxDrop(box);
        }
    }
    lander->mBox = kNoObject;
}

ObjLanderBox* ObjLanderBoxDelete(ObjLanderBox* box, s16 how) {
    if (box) {
        SetTable(box, 0x80, lbl_7FDD7E98);
        fn_7FC99A08(box->mPose, -1);
        CloseAi(reinterpret_cast<ObjectFront*>(box));
        if (how > 0) WObjectFree(box);
    }
    return box;
}

void ObjLanderBoxUpdate(ObjLanderBox* box) {
    AiObjectUpdate(box);
    if (box->mLander != kNoObject && !ObjectById(box->mLander)) {
        box->mLost = true;
        ObjLanderBoxDrop(box);
    }
    if (box->mLander == kNoObject) {
        if (!box->mLanded) {
            RayHit hit;
            Vec3 way;
            fn_7FC90DE4(&way, &box->mPlace.x30_);
            if (box->mPlace.x3c_ > 0.0f &&
                fn_7FCACF80(&box->mPlace.mPos, &way, 12, &hit, nullptr, 0, nullptr, 0, box->mPlace.x3c_ * gObjectDelta)) {
                box->mLanded = true;
                box->mPlace.x30_.x = 0.0f;
                box->mPlace.x30_.y = 0.0f;
                box->mPlace.x30_.z = 0.0f;
                box->mPlace.x3c_ = 0.0f;
                box->mPlace.mPos = hit.mSpot;
                if (box->mLost && box->mFallTime > 1.0f) {
                    HurtObject(box->mId, 10000, kNoObject);
                    return;
                }
            } else {
                VecAddScaled(&box->mPlace.x30_, &box->mPlace.x30_, &box->mPlace.x30_, -1.0f * gObjectDelta);
                VecAddScaled(&box->mPlace.x30_, &box->mPlace.x30_, &gGame.x1d4_.mAxis.y, 200.0f * (-1.0f * gObjectDelta));
                box->mPlace.x3c_ = fn_7FC90A9C(&box->mPlace.x30_);
                box->mFallTime += gObjectDelta;
            }
            VecAddScaled(&box->mPlace.mPos, &box->mPlace.mPos, &box->mPlace.x30_, gObjectDelta);
        } else if (box->mOpen < 1.0f) {
            if ((box->mOpen += gObjectDelta) > 1.0f) box->mOpen = 1.0f;
            fn_7FC99AC0(box->mPose, 0, 1.0f - fn_7FC8E78C(1.5707964f * box->mOpen));
            fn_7FC99AE8(box->mPose);
            ModelPoseFor(box, box->mModel);
        } else if (box->mWalkers) {
            for (int i = 0; i < ObjLanderBox::kMostWalkers; i++) {
                const LevelObject* const walker = ObjectOfRef(box->mWalkers[i]);
                if (walker) {
                    LevelHealth* const health = LevelObjectHealthPart(walker);
                    if (health) health->x00_ = 0;
                }
            }
            box->mWalkers = nullptr;
        }
    }
    RaysMoveObject(box, box->mRays);
}

void ObjLanderBoxDraw(ObjLanderBox* box, s32 pass) {
    if (box->mLander != kNoObject) {
        const WObject* const lander = ObjectById(box->mLander);
        if (lander && lander->mPaused != 0) return;
    }
    Mtx34 matrix;
    PlacementMatrix(&box->mPlace, &matrix);
    switch (pass) {
    case 0: ModelShadow(box->mModel, &matrix, box->xdc_, 1.0f); break;
    case 3: ModelDraw(box->mModel, 0, &matrix, 0x98, 0.0f); break;
    case 1: box->xdc_ = ModelDraw(box->mModel, 0, &matrix, 0, 0.0f); break;
    case 5: ModelDraw(box->mModel, 0, &matrix, kDrawMirrored, 0.0f); break;
    }
}

void ObjLanderBoxDrop(ObjLanderBox* box) {
    box->mLander = kNoObject;
    VecScale(&box->mPlace.x30_, &box->mPlace.x30_, 0.5f);
    box->mPlace.x3c_ = fn_7FC90A9C(&box->mPlace.x30_);
}

s32 ObjLanderBoxDamage(ObjLanderBox* box, HitInfo* hit) {
    s32 left;
    if (box->mHealth > 0 && hit->mShooter == gCraftManager.GetCraft()->GetId())
        left = ObjectDamage(box, hit);
    else
        left = -1;
    AiFace(box)->HitEffect(hit);
    if (left == 0) {
        AiFace(box)->DeathSound(hit);
        if (!AiFace(box)->Wreck(hit)) {
            ObjectDelete(box);
            return 0;
        }
    } else {
        AiFace(box)->HitSound(hit);
    }
    return left;
}

bool ObjLanderBoxWreck(ObjLanderBox* box, const HitInfo* hit) {
    AiFace(box)->DeathEffect(hit);
    return false;
}

void ObjLanderBoxHitSound(ObjLanderBox*, const HitInfo* hit) { fn_7FD50AFC(hit); }

void ObjLanderBoxDeathSound(ObjLanderBox* box, const HitInfo*) { fn_7FD50CF8(&box->mPlace, 0x1A6, 0xFFFF); }

void ObjLanderBoxHitEffect(ObjLanderBox* box, const HitInfo* hit) {
    Placement place;
    Vec3 way;
    HIT_WAY(way, hit);
    PlacementAlong(&place, &way, &box->mPlace);
    PlacementRotateAxis(&place, kAxisX, RandomFloatRange(-5.0f, 5.0f));
    PlacementRotateAxis(&place, kAxisZ, RandomFloatRange(-5.0f, 5.0f));
    HIT_POS(at, box, hit);
    place.mPos = at;
    HitSparksStart(&place, kNoObject, 0.1f, 10.0f, 25.0f, 0.3f, 40.0f);
    ExplosionAdd(&place.mPos, false, true, 1.0f, 0.0f, 8.0f);
    if (RandomUpTo(100) < 40) {
        VecSub(&way, &gObjectCamera->mPlace.mPos, &place.mPos);
        fn_7FC90D50(&way);
        PlacementAlong(&place, &way, &box->mPlace);
        HIT_POS(from, box, hit);
        place.mPos = from;
        DebrisThrow(&place, RandomRange(1, 2), 10000.0f, 0.5f, 1.0f, 20.0f, 100.0f, 50.0f, 1.0f, 0.5f);
    }
}

void ObjLanderBoxDeathEffect(ObjLanderBox* box, const HitInfo* hit) {
    Placement place;
    Vec3 way;
    ObjectSphere sphere;
    box->mTable->FindSphere(box, &sphere);
    fn_7FC7C718(GetId(box), &box->mPlace.mPos, true, true, 2.0f * sphere.mRadius, 0.1f * sphere.mRadius,
                2.0f + RandomFloatUpTo(0.5f));
    fn_7FC7C910(box->mId, &box->mPlace.mPos, 5, 10, true, true, 0.5f * sphere.mRadius, sphere.mRadius,
                1.5f * sphere.mRadius, 0.4f * sphere.mRadius, 1.5f);
    const Vec3* const at = HitSpot(hit->mWhere, box);
    VecSub(&way, &gObjectCamera->mPlace.mPos, at);
    fn_7FC90D50(&way);
    PlacementAlong(&place, &way, &box->mPlace);
    DebrisThrow(&place, RandomRange(20, 30), 10000.0f, 1.0f, 2.0f, 20.0f, 100.0f, 50.0f, 1.0f, 0.5f);
}

ObjAtstLander* ObjAtstLanderDelete(ObjAtstLander* lander, s16 how) {
    if (lander) {
        SetTable(lander, 0x80, lbl_7FDD800C);
        CloseLander(reinterpret_cast<ObjectFront*>(lander));
        if (how > 0) WObjectFree(lander);
    }
    return lander;
}

const GlowParams* ObjImperialLanderGlowParams(ShipGlow*) { return &kGlow; }
