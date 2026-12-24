#include "Game/ObjMaw.hpp"

#include "Engine/Math.hpp"
#include "Engine/ModelPackage.hpp"
#include "Engine/Placement.hpp"
#include "Engine/Renderer.hpp"
#include "Game/Ai.hpp"
#include "Game/AiMover.hpp"
#include "Game/AiMoving.hpp"
#include "Game/AiObjects.hpp"
#include "Game/Bolts.hpp"
#include "Game/CameraView.hpp"
#include "Game/CraftWeapons.hpp"
#include "Game/Debris.hpp"
#include "Game/Effects.hpp"
#include "Game/Explosion.hpp"
#include "Game/Game.hpp"
#include "Game/HeightRay.hpp"
#include "Game/HitSparks.hpp"
#include "Game/IonSparks.hpp"
#include "Game/Level.hpp"
#include "Game/LevelKinds.hpp"
#include "Game/LevelPlace.hpp"
#include "Game/NewObject.hpp"
#include "Game/ObjectRegistry.hpp"
#include "Game/RayTests.hpp"
#include "Game/Stats.hpp"
#include "System/Heap.hpp"
#include "System/Random.hpp"
#include "System/Runtime.hpp"
#include "System/Str.hpp"

extern const u32 lbl_7FDD1F44[];    // OBJmawBase
extern const u32 lbl_7FDD1E9C[];    // OBJmawTrainEngine, with its lights' behind it
extern const u32 lbl_7FDD1DEC[];    // OBJmawGunTower
extern const u32 lbl_7FDD1D24[];    // OBJmawShieldGen, with its lights' behind it
extern const u32 lbl_7FDD1CD0[];    // OBJmawShieldCore
extern const u32 lbl_7FDD1C30[];    // OBJmawGunSphere
extern const u32 lbl_7FDC3AAC[];    // lights in general, and those of the bases:
extern const u32 lbl_7FDD21A4[];    // the landing place
extern const u32 lbl_7FDD2168[], lbl_7FDD2158[], lbl_7FDD211C[], lbl_7FDD20BC[], lbl_7FDD20AC[];  // the rails and their hub
extern const u32 lbl_7FDD2048[];    // the dishes
extern const u32 lbl_7FDD200C[];    // the refinery
extern TypeInfo lbl_8009470C;       // OBJmawShieldGen
extern TypeInfo lbl_800946F0;       // WObject

extern MawShieldCore* gMawShieldCores;      // the first of the list
extern bool gMawShieldGensLinked;           // MawShieldGensLink has run

enum { kDrawMirrored = kDrawMode3 | kDrawLowDetail | kDrawNoShadow | 2 };     // a guess

// The game's compiler reaches all of these from the first one.
#ifdef __MWERKS__
#define TABLE_OF(what) what = {0}
#else
#define TABLE_OF(what) extern what
#endif
TABLE_OF(GlowGroup kLanding[11]);
TABLE_OF(u32 kLandingRowBones[9][3]);
TABLE_OF(u32 kLandingFirstBones[6]);
TABLE_OF(u32 kLandingLastBones[9]);
TABLE_OF(GlowGroup kRailGroups[1]);
TABLE_OF(GlowGroup kRail4Groups[1]);
TABLE_OF(u32 kRail4Bones[1][4]);
TABLE_OF(u32 kRailHubBones[1][4]);
TABLE_OF(GlowGroup kDishArrayGroups[2]);
TABLE_OF(u32 kDishArrayBones[12]);
TABLE_OF(GlowGroup kRefineryGroups[2]);
TABLE_OF(u32 kRefineryBones[2][8]);
extern u32 kRail1Bones[1][2], kRail2Bones[1][2], kRail3Bones[1][2];
extern u32 kDishArrayFirstBones[1];
extern const GlowGroup kTrainGroups[1];
extern u32 kTrainBones[1][1];
extern const GlowGroup kGeneratorGroups[1];
extern const u32 kGeneratorBones[1][6];
extern const s32 kBeamBones[MawShieldGen::kMostOthers];
extern const s32 kGunTowerBarrels[MawGun::kNumBarrels];
extern const s32 kGunSphereBarrels[MawGun::kNumBarrels];

// The level object of an OBJmawBase
struct LevelMawBase : LevelObject {
    u8 x80_[4];
    u32 mLinked[5];                 // +0x84: what is destroyed with it
};
CHECK_OFFSETOF(LevelMawBase, mLinked, 0x84);
struct LevelMawShieldGen : LevelObject {
    u8 x80_[4];
    u32 mLinks[MawShieldGen::kMostOthers];      // +0x84: the generators its beams go to, worked out by the game
};
CHECK_OFFSETOF(LevelMawShieldGen, mLinks, 0x84);

enum { kMostRing = 8 };

#define GunFace(object) reinterpret_cast<TurretFace*>(object)

// ---- Lights

const GlowGroup* MawLandingGroups(GlowLights*, u32* count) {
    *count = 11;
    return kLanding;
}

const u32* MawLandingBones(GlowLights*, u32 group) {
    switch (s32(group)) {
    case 0: return kLandingFirstBones;
    case 10: return kLandingLastBones;
    default: return kLandingRowBones[group - 1];
    }
}

const GlowGroup* MawRailGroups(GlowLights*, u32* count) {
    *count = 1;
    return kRailGroups;
}

const u32* MawRail1Bones(GlowLights*, u32 group) { return kRail1Bones[group]; }
const u32* MawRail2Bones(GlowLights*, u32 group) { return kRail2Bones[group]; }
const u32* MawRail3Bones(GlowLights*, u32 group) { return kRail3Bones[group]; }

const GlowGroup* MawRail4Groups(GlowLights*, u32* count) {
    *count = 1;
    return kRail4Groups;
}

const u32* MawRail4Bones(GlowLights*, u32 group) { return kRail4Bones[group]; }
const u32* MawRailHubBones(GlowLights*, u32 group) { return kRailHubBones[group]; }

const GlowGroup* MawDishArrayGroups(GlowLights*, u32* count) {
    *count = 2;
    return kDishArrayGroups;
}

const u32* MawDishArrayBones(GlowLights*, u32 group) {
    if (group == 0) return kDishArrayFirstBones;
    return kDishArrayBones;
}

const GlowGroup* MawRefineryGroups(GlowLights*, u32* count) {
    *count = 2;
    return kRefineryGroups;
}

const u32* MawRefineryBones(GlowLights*, u32 group) { return kRefineryBones[group]; }

// ---- Buildings and rails

void MawBaseUpdateFire(MawBase* base, f32 dt) {
    if (!base->mHasFire) return;
    if (base->mFire == kNoObject) {
        if ((base->mFireWait -= dt) <= 0.0f) {
            bool seen = false;
            if (base->mDistance < 4000.0f) {
                const f32 ahead = VecDot(&gObjectCamera->mPlace.mAxis.z, &base->mToCamera);
                if ((ahead < 0.0f && base->xdc_) || (ahead >= 0.0f && base->mDistance < 400.0f)) seen = true;
            }
            if (seen) {
                base->mFireWait = 20.0f + 0.5f * RandomUpTo(20);
                FireParams fire;
                FireParamsReset(&fire);
                fire.mLife = 3.0f;
                fire.mSpeed = 10.0f;
                fire.mRingTo = 2.0f;
                Placement place;
                ModelBonePlace(&place, base->mModel, &base->mPlace, base->mFireBone);
                VecAddScaled(&place.mPos, &place.mPos, &base->mPlace.mAxis.y, -1.5f);
                base->mFire = FireStart(&fire, &place, base->mId, base->mFireBone, true);
                fn_7FD4DFC8(&base->mFireSound, 0x19E, 0x7F, true, true);
            } else {
                base->mFireWait = RandomFloatRange(1.0f, 3.0f);
            }
        }
    } else {
        if ((base->mFireWait -= dt) <= 0.0f) {
            base->mFireWait = 4.0f + 0.5f * RandomUpTo(10);
            FireStop(base->mFire, 1.0f);
            base->mFire = kNoObject;
            fn_7FD4E02C(&base->mFireSound);
        } else {
            Placement place;
            ModelBonePlace(&place, base->mModel, &base->mPlace, base->mFireBone);
            fn_7FD4E088(&base->mFireSound, &place, 0x7F);
        }
    }
}

// The compiler's form of destructors: how > 0 frees the memory as well.

MawBase* MawBaseDelete(MawBase* base, s16 how) {
    if (base) {
        SetTable(base, 0x80, lbl_7FDD1F44);
        CloseSimpleAi(reinterpret_cast<ObjectFront*>(base));
        if (how > 0) WObjectFree(base);
    }
    return base;
}

struct NewMawLights : NewGlowLights {
    NewMawLights(const u32* own) {
        mTable = lbl_7FDC3AAC;
        mReady = false;
        mTable = own;
    }
    NewMawLights(const u32* base, const u32* own) {     // for those made from another one's
        mTable = lbl_7FDC3AAC;
        mReady = false;
        mTable = base;
        mTable = own;
    }
#ifndef __MWERKS__
    static void* operator new(unsigned long size) noexcept { return MemNew(size); }    // what new is in the game
#endif
};

void MawBaseMakeLights(MawBase* base, const char* model) {
    base->mLights = nullptr;
    if (!model) return;
    if (StrCompareNoCase(model, "gfxbase02biglanding") == 0)
        base->mLights = reinterpret_cast<GlowLights*>(new NewMawLights(lbl_7FDD21A4));
    else if (StrCompareNoCase(model, "gfxmawrail01") == 0)
        base->mLights = reinterpret_cast<GlowLights*>(new NewMawLights(lbl_7FDD2168));
    else if (StrCompareNoCase(model, "gfxmawrail02") == 0)
        base->mLights = reinterpret_cast<GlowLights*>(new NewMawLights(lbl_7FDD2168, lbl_7FDD2158));
    else if (StrCompareNoCase(model, "gfxmawrail03") == 0)
        base->mLights = reinterpret_cast<GlowLights*>(new NewMawLights(lbl_7FDD2168, lbl_7FDD211C));
    else if (StrCompareNoCase(model, "gfxmawrail04") == 0)
        base->mLights = reinterpret_cast<GlowLights*>(new NewMawLights(lbl_7FDD20BC));
    else if (StrCompareNoCase(model, "gfxMawDisharraytop") == 0)
        base->mLights = reinterpret_cast<GlowLights*>(new NewMawLights(lbl_7FDD2048));
    else if (StrCompareNoCase(model, "gfxRefinerytop") == 0)
        base->mLights = reinterpret_cast<GlowLights*>(new NewMawLights(lbl_7FDD200C));
    else if (StrCompareNoCase(model, "gfxMawRailHub") == 0)
        base->mLights = reinterpret_cast<GlowLights*>(new NewMawLights(lbl_7FDD20BC, lbl_7FDD20AC));
    if (base->mLights) GlowLightsOpen(base->mLights);
}

bool MawBaseInit(MawBase* base, const LevelObject* record) {
    base->mLights = nullptr;
    if (!fn_7FD8B4C4(base, record, 0, false, nullptr)) return false;
    base->mFlags |= 0x10000;
    if (!(base->mRecord->mFlags & 0x80000)) {
        MawBaseMakeLights(base, record->mModel);
        const char* const model = record->mModel;
        base->mHasFire = false;
        if (model && StrCompareNoCase(model, "gfxRefinerytop") == 0) {
            base->mHasFire = true;
            base->mFire = kNoObject;
            base->mFireWait = RandomFloatRange(2.0f, 5.0f);
            base->mFireBone = 1;
        }
    } else {
        base->mHasFire = false;
    }
    return true;
}

void MawBaseUpdate(MawBase* base) {
    if (base->mLights) GlowLightsUpdate(base->mLights, base);
    ObjSimpleAiUpdate(base);
    MawBaseUpdateFire(base, gObjectDelta);
}

void MawBasePlace(MawBase* base) {
    if (base->mLights) GlowLightsUpdate(base->mLights, base);
    ObjSimpleAiPlace(base);
    MawBaseUpdateFire(base, gObjectDelta);
}

void MawBaseDraw(MawBase* base, s32 pass) {
    Mtx34 matrix;
    const f32 y = base->mPlace.mPos.y;
    base->mPlace.mPos.y += HeightSink(base->mPlace.mPos.x, base->mPlace.mPos.z);
    PlacementMatrix(&base->mPlace, &matrix);
    base->mPlace.mPos.y = y;
    switch (pass) {
    case 0: ModelShadow(base->mModel, &matrix, base->xdc_, 1.0f); break;
    case 1: base->xdc_ = ModelDraw(base->mModel, 0, &matrix, 0, 0.0f); break;
    case 5: ModelDraw(base->mModel, 0, &matrix, kDrawMirrored, 0.0f); break;
    }
}

static inline u32 PlayerId() { return gCraftManager.mCraft->GetId(); }

s32 MawBaseDamage(MawBase* base, HitInfo* hit) {
    if (hit->mKind != 4 && hit->mKind != 2) {
        if (hit->mShooter == PlayerId()) gStats.mHits++;
        AiFace(base)->HitEffect(hit);
        AiFace(base)->HitSound(hit);
        return -1;
    }
    return ObjSimpleAiDamage(base, hit);
}

static inline LevelObject* ObjectOfRef(u32 number) {
    if ((number & 0xFFFF) == 0 || (number & 0xFFFF) == 0xFFFF || (number >> 16 & 0xFF) != 0) return nullptr;
    LevelObject* const object = gLevel.mData->mObjects[(number & 0xFFFF) - 1];
    if (object->mClass == 0) return object;
    return nullptr;
}

#define WRECK_LINKED(which)                                                                                              \
    do {                                                                                                                  \
        const LevelObject* const linked = ObjectOfRef(static_cast<const LevelMawBase*>(base->mRecord)->mLinked[which]);  \
        if (linked) PassHit(LevelObjectFirst(linked, nullptr), 10000, hit);                                               \
    } while (0)

bool MawBaseWreck(MawBase* base, const HitInfo* hit) {
    AiFace(base)->DeathSound(hit);
    ObjectBlowUp(base);
    if (base->mLights) {
        GlowLightsClose(base->mLights);
        MemDelete(base->mLights);
    }
    if (base->mHasFire) {
        FireStop(base->mFire, 0.0f);
        base->mFire = kNoObject;
        base->mHasFire = false;
        fn_7FD4E02C(&base->mFireSound);
    }
    base->mLights = nullptr;
    WRECK_LINKED(0);
    WRECK_LINKED(1);
    WRECK_LINKED(2);
    WRECK_LINKED(3);
    WRECK_LINKED(4);
    if (!ObjSimpleAiRuin(base, nullptr)) {
        SetRecordFlag(base, 0x200000);
        return false;
    }
    return true;
}

void MawBaseDeathSound(MawBase* base, const HitInfo*) { fn_7FD50CF8(&base->mPlace, 0x196, 0xFFFF); }

// ---- The train

const GlowGroup* MawTrainGroups(MawTrain*, u32* count) {
    *count = 1;
    return kTrainGroups;
}

const u32* MawTrainBones(MawTrain*, u32 group) { return kTrainBones[group]; }

MawTrain* MawTrainDelete(MawTrain* train, s16 how) {
    if (train) {
        SetTable(train, 0x80, lbl_7FDD1E9C);
        SetTable(train, 0x1B4, lbl_7FDD1E9C + 0x68 / 4);
        CloseAi(reinterpret_cast<ObjectFront*>(train));
        if (how > 0) WObjectFree(train);
    }
    return train;
}

void MawTrainUpdate(MawTrain* train) {
    const Vec3 before = train->mPlace.mPos;
    AiObjectUpdate(train);
    AiMoveUpdate(&train->mMoving, gObjectDelta);
    if (train->mLightsOn) GlowLightsUpdate(&train->mLights, train);
    if (fn_7FC90B08(&train->mPlace.mPos, &before) > 0.0f) RaysMoveObject(train, train->mRays);
}

void MawTrainDraw(MawTrain* train, s32 pass) {
    Mtx34 matrix;
    PlacementMatrix(&train->mPlace, &matrix);
    switch (pass) {
    case 0: ModelShadow(train->mModel, &matrix, train->xdc_, 1.0f); break;
    case 1: train->xdc_ = ModelDraw(train->mModel, 0, &matrix, 0, 0.0f); break;
    case 5: ModelDraw(train->mModel, 0, &matrix, kDrawMirrored, 0.0f); break;
    }
}

s32 MawTrainDamage(MawTrain* train, HitInfo* hit) {
    s32 left;
    if (train->mHealth > 0)
        left = ObjectDamage(train, hit);
    else
        left = -1;
    MawTrainHitEffect(train, hit);
    MawTrainHitSound(train, hit);
    if (left == 0) {
        MawTrainDeathSound(train, hit);
        if (!MawTrainWreck(train, hit)) {
            ObjectDelete(train);
            return 0;
        }
    }
    return left;
}

bool MawTrainWreck(MawTrain* train, const HitInfo*) {
    const f32 size = train->GetSphere()->mRadius;
    fn_7FC7C910(kNoObject, &train->mPlace.mPos, 20, 40, true, false, 0.5f * size, 1.5f * size, 1.5f * size, 4.0f * size, 0.8f);
    return false;
}

void MawTrainHitEffect(MawTrain* train, const HitInfo* hit) {
    if (hit && hit->mWhere && hit->mWhere) {        // it does ask twice
        Placement place;
        Vec3 way;
        const Placement* shooter = ObjectPlace(hit->x00_);
        if (shooter)
            VecNeg(&way, &shooter->mAxis.z);
        else if (hit->mWhere)
            way = hit->mWhere->mNormal;
        else
            way = gGame.x1d4_.mAxis.y;
        PlacementAlong(&place, &way, &train->mPlace);
        PlacementRotateAxis(&place, kAxisX, RandomFloatRange(-5.0f, 5.0f));
        PlacementRotateAxis(&place, kAxisZ, RandomFloatRange(-5.0f, 5.0f));
        place.mPos = hit->mWhere->mSpot;
        HitSparksStart(&place, kNoObject, 0.1f, 10.0f, 25.0f, 0.3f, 40.0f);
        ExplosionAdd(&hit->mWhere->mSpot, true, true, 1.0f, 0.0f, 8.0f);
        fn_7FD50AFC(hit);
        if (RandomUpTo(100) < 40) {
            VecSub(&way, &gObjectCamera->mPlace.mPos, &place.mPos);
            fn_7FC90D50(&way);
            PlacementAlong(&place, &way, &train->mPlace);
            place.mPos = hit->mWhere->mSpot;
            DebrisThrow(&place, RandomRange(1, 2), 10000.0f, 0.5f, 1.0f, 20.0f, 100.0f, 50.0f, 1.0f, 0.5f);
        }
    }
}

void MawTrainHitSound(MawTrain*, const HitInfo* hit) { fn_7FD50AFC(hit); }

void MawTrainDeathSound(MawTrain* train, const HitInfo*) { fn_7FD512F8(0x19D, &train->mPlace, 0); }

// ---- The gun on a tower

MawGun* MawGunTowerDelete(MawGun* gun, s16 how) {
    if (gun) {
        SetTable(gun, 0x80, lbl_7FDD1DEC);
        CloseTurret(reinterpret_cast<ObjectFront*>(gun));
        if (how > 0) WObjectFree(gun);
    }
    return gun;
}

void MawGunTowerUpdate(MawGun* gun) {
    TurretUpdate(gun);
    if (gun->mPoseChanged) {
        fn_7FC99AE8(gun->mPose);
        ModelPoseFor(gun, gun->mModel);
        TurretPlaceMuzzle(gun);
        gun->mPoseChanged = false;
    }
}

s32 MawGunTowerDamage(MawGun* gun, HitInfo* hit) {
    if (hit->mKind != 4 && hit->mKind != 2) {
        if (hit->mShooter == PlayerId()) gStats.mHits++;
        GunFace(gun)->HitEffect(hit);
        GunFace(gun)->HitSound(hit);
        return -1;
    }
    return TurretDamage(gun, hit);
}

// Both guns fire their four barrels in turn, more than once for each order.
void MawGunTowerFire(WObject* object, AiGun* which) {
    MawGun* const gun = static_cast<MawGun*>(object);
    Placement muzzle;
    const s32 bone = kGunTowerBarrels[gun->mBarrel & 3];
    gun->mBarrel = (gun->mBarrel + 1) & 3;
    ModelBonePlace(&muzzle, gun->mModel, &gun->mPlace, bone);
    AiGunAim(&gun->mGun, &muzzle, nullptr);
    const WeaponData* const data = fn_7FC69078(24);
    WeaponFlash(GetId(gun), bone, 0, data);
    fn_7FC6EF8C(&muzzle, data->mWidth, data->mLength, which->mShotSpeed, 0, data->mDamage, GetId(gun), true, gun->mPlace.x3c_,
                0.0f);
    fn_7FD512F8(0x197, &muzzle, 0);
    if (which->mOrdered < MawGun::kBurst) AiGunOrder(which, 0.15f);
}

void MawGunTowerDeathSound(MawGun* gun, const HitInfo*) { fn_7FD50CF8(&gun->mPlace, 0x199, 0xFFFF); }

void MawGunTowerTurning(MawGun* gun, const Placement* place, f32 heading, f32 pitch) {
    fn_7FD4E278(&gun->mTurnSound, 0x198, place, heading, pitch, 0.002f, 0.002f);
}

// ---- The generators of the force field

const GlowGroup* MawShieldGenGroups(MawShieldGen*, u32* count) {
    *count = 1;
    return kGeneratorGroups;
}

const u32* MawShieldGenBones(MawShieldGen*, u32 group) { return kGeneratorBones[group]; }

MawShieldGen* MawShieldGenDelete(MawShieldGen* generator, s16 how) {
    if (generator) {
        SetTable(generator, 0x80, lbl_7FDD1D24);
        SetTable(generator, 0x1CC, lbl_7FDD1D24 + 0x7C / 4);
        CloseSimpleAi(reinterpret_cast<ObjectFront*>(generator));
        if (how > 0) WObjectFree(generator);
    }
    return generator;
}

void MawShieldGenUpdate(MawShieldGen* generator) { GlowLightsUpdate(&generator->mLights, generator); }

void MawShieldGenDraw(MawShieldGen* generator, s32 pass) {
    switch (pass) {
    case 0: ModelShadow(generator->mModel, &generator->mMatrix, generator->xdc_, 1.0f); break;
    case 3: ModelDraw(generator->mModel, 0, &generator->mMatrix, 0x98, 0.0f); break;
    case 1:
        generator->xdc_ = ModelDraw(generator->mModel, 0, &generator->mMatrix, 0, 0.0f);
        MawShieldGenDrawBeams(generator);
        break;
    case 5: ModelDraw(generator->mModel, 0, &generator->mMatrix, kDrawMirrored, 0.0f); break;
    }
}

#define AsGenerator(object) static_cast<MawShieldGen*>(fn_8004DDF8(object, 0x80, &lbl_8009470C, &lbl_800946F0, 0))

inline bool MawShieldGen::TakeBeam(const LevelObject* from, Vec3* out) {
    if (mStunTime > 0.0f) return false;
    for (int i = 0; i < kMostOthers; i++) {
        if (mOthers[i] == from) {
            mDrawn[i] = true;
            ModelBonePos(out, mModel, &mPlace, kBeamBones[i]);
            return true;
        }
    }
    return false;
}

void MawShieldGenDrawBeams(MawShieldGen* generator) {
    Vec3 from, to;
    for (int i = 0; i < MawShieldGen::kMostOthers; i++) {
        if (generator->mDrawn[i] || !generator->mOthers[i] || generator->mStunTime > 0.0f) {
            generator->mDrawn[i] = false;
            continue;
        }
        const ObjectId id = LevelObjectFirst(generator->mOthers[i], nullptr);
        if (id == kNoObject) continue;
        WObject* const object = ObjectById(id);
        if (!object) continue;
        MawShieldGen* const other = AsGenerator(object);
        if (!other) continue;
        ModelBonePos(&from, generator->mModel, &generator->mPlace, kBeamBones[i]);
        if (other->TakeBeam(generator->mRecord, &to)) IonBeamAdd(&from, &to, generator->mAlpha);
    }
}

bool MawShieldGenStunned(MawShieldGen* generator, HitInfo*) {
    IonSparksAdd(generator->mId, kIonBlue, true);
    return true;
}

// ---- The force field

MawShieldCore* MawShieldCoreDelete(MawShieldCore* core, s16 how) {
    if (core) {
        SetTable(core, 0x80, lbl_7FDD1CD0);
        WObjectDelete(core, 0);
        if (how > 0) WObjectFree(core);
    }
    return core;
}

void MawShieldCoreUpdate(MawShieldCore* core) {
    const f32 distance = fn_7FC90B08(fn_7FD33C50(lbl_80096200), &core->mPlace.mPos);
    const f32 part = 1.0f - (FClamp(distance, 8000.0f, 8500.0f) - 8000.0f) / 500.0f;
    core->mAlpha = 255.0f * part;
    s32 i, working;
    for (i = working = 0; i < core->mCount; i++) {
        core->mOff[i] = false;
        const ObjectId id = LevelObjectFirst(core->mGenerators[i], nullptr);
        if (id == kNoObject) continue;
        WObject* const object = ObjectById(id);
        if (!object) continue;
        MawShieldGen* const generator = AsGenerator(object);
        if (!generator) continue;
        if (generator->mStunTime > 0.0f)
            core->mOff[i] = true;
        else
            working++;
        generator->mAlpha = core->mAlpha;
    }
    core->mDown = working < core->mCount - MawShieldCore::kSpare;
}

void MawShieldCoreDraw(MawShieldCore* core, s32 pass) {
    switch (pass) {
    case 1: {
        Color color;
        color.r = 0;
        color.g = 0;
        color.b = 4;
        color.a = 0;
        for (int i = 0; i < core->mCount; i++) {
            if (core->mOff[i] || core->mOff[(i + 1) % core->mCount]) continue;
            fn_7FD324C4(core->mPanels[i], core->mAlpha, reinterpret_cast<const RgbColor*>(&color), nullptr);
            IonBeamAdd(&core->mPlace.mPos, &core->mGenerators[i]->mPos, core->mAlpha);
        }
        break;
    }
    }
}

bool MawShieldPanelHit(const Vec3* from, const Vec3* way, const Vec3* center, const Vec3* a, const Vec3* b, f32* distance,
                       f32* partB, f32* partA, Vec3* normal) {
    Vec3 toB, toA, offset, p, q;
    VecSub(&toB, b, center);
    VecSub(&toA, a, center);
    fn_7FC8FC40(&p, way, &toA);
    const f32 along = VecDot(&toB, &p);
    if (FAbs(along) < 0.000001f) return false;
    const f32 inverse = 1.0f / along;
    VecSub(&offset, from, center);
    const f32 u = inverse * VecDot(&offset, &p);
    if (u < 0.0f || u > 1.0f) return false;
    fn_7FC8FC40(&q, &offset, &toB);
    const f32 v = inverse * VecDot(way, &q);
    if (v < 0.0f || u + v > 1.0f) return false;
    const f32 t = inverse * VecDot(&toA, &q);
    fn_7FC8F8B4(normal, &toB, &toA);
    *distance = t;
    *partB = u;
    *partA = v;
    return t >= 0.0f;
}

bool MawShieldCollide(const Vec3* from, const Vec3* way, u32 what, RayHit* hit, f32 length) {
    if (!(what & kRayGround)) return false;
    f32 distance, partB, partA;
    Vec3 normal;
    for (MawShieldCore* core = gMawShieldCores; core; core = core->mNext) {
        if (core->mDown) continue;
        for (int i = 0; i < core->mCount; i++) {
            if (!MawShieldPanelHit(from, way, &core->mPlace.mPos, &core->mGenerators[i]->mPos,
                                   &core->mGenerators[(i + 1) % core->mCount]->mPos, &distance, &partB, &partA, &normal))
                continue;
            if (distance > length) continue;
            VecAddScaled(&hit->mSpot, from, way, distance);
            hit->mPos = hit->mSpot;
            hit->x18_ = hit->mSpot;
            const bool behind = VecDot(way, &normal) > 0.0f;
            if (behind == true)
                VecNeg(&hit->mNormal, &normal);
            else
                hit->mNormal = normal;
            hit->x30_ = hit->mNormal;
            hit->mPart = distance / length;
            hit->mDistance = distance;
            hit->x44_ = 0.0f;
            hit->x48_ = 0.0f;
            hit->mWhat = kHitObject;
            hit->mShape = 1;
            hit->x54_ = 0;
            hit->mObject = core->mId;
            hit->x5c_ = 0;
            if (what & kRayKeepShape) {
                hit->mShape = kHitAroundKept;
                gLastHitShape.mPolygon.mCount = 3;
                gLastHitShape.mKind = HitShape::kPolygon;
                Vec3* const points = gLastHitShape.mPolygon.mPoints;
                points[0] = core->mPlace.mPos;
                if (!behind) {
                    points[1] = core->mGenerators[i]->mPos;
                    points[2] = core->mGenerators[(i + 1) % core->mCount]->mPos;
                } else {
                    points[2] = core->mGenerators[i]->mPos;
                    points[1] = core->mGenerators[(i + 1) % core->mCount]->mPos;
                }
            }
            return true;
        }
    }
    return false;
}

bool MawShieldCollideBall(const Vec3* from, const Vec3* way, u32 what, RayHit* hit, f32 length, f32) {
    return MawShieldCollide(from, way, what, hit, length);
}

// ---- The gun on a sphere

struct NewGunSphere : NewTurret {
    TABLE(NewGunSphere)
    s32 mBarrel;

    NewGunSphere() { SET_TABLE(lbl_7FDD1C30); }
};
CHECK_SIZEOF(NewGunSphere, sizeof(MawGun));

WObject* MawGunSphereNew() { return reinterpret_cast<WObject*>(new NewGunSphere); }

MawGun* MawGunSphereDelete(MawGun* gun, s16 how) {
    if (gun) {
        SetTable(gun, 0x80, lbl_7FDD1C30);
        CloseTurret(reinterpret_cast<ObjectFront*>(gun));
        if (how > 0) WObjectFree(gun);
    }
    return gun;
}

void MawGunSphereDeathSound(MawGun* gun, const HitInfo*) { fn_7FD50CF8(&gun->mPlace, 0x19C, 0xFFFF); }

void MawGunSphereTurning(MawGun* gun, const Placement* place, f32 heading, f32 pitch) {
    fn_7FD4E278(&gun->mTurnSound, 0x19B, place, heading, pitch, 0.002f, 0.002f);
}

void MawGunSphereUpdate(MawGun* gun) {
    TurretUpdate(gun);
    if (gun->mPoseChanged) {
        fn_7FC99AE8(gun->mPose);
        ModelPoseFor(gun, gun->mModel);
        TurretPlaceMuzzle(gun);
        gun->mPoseChanged = false;
    }
}

void MawGunSphereFire(WObject* object, AiGun* which) {
    MawGun* const gun = static_cast<MawGun*>(object);
    Placement muzzle;
    const s32 bone = kGunSphereBarrels[gun->mBarrel & 3];
    gun->mBarrel = (gun->mBarrel + 1) & 3;
    ModelBonePlace(&muzzle, gun->mModel, &gun->mPlace, bone);
    AiGunAim(&gun->mGun, &muzzle, nullptr);
    const WeaponData* const data = fn_7FC69078(25);
    WeaponFlash(GetId(gun), bone, 0, data);
    fn_7FC6EF8C(&muzzle, data->mWidth, data->mLength, which->mShotSpeed, 0, data->mDamage, GetId(gun), true, gun->mPlace.x3c_,
                0.0f);
    fn_7FD512F8(0x19A, &muzzle, 0);
    if (which->mOrdered < MawGun::kBurst) AiGunOrder(which, 0.15f);
}

// ---- What makes them and takes them away

// A loop's constructor, called: the game keeps one copy with the engines' (config/names/ObjCapitalShips.txt).
struct NewFireSound : LoopSound {
#ifdef __MWERKS__
    NewFireSound();
#else
    [[clang::noinline]] NewFireSound() { Init(); }
#endif
};
struct NewMawBase : NewSimpleAi {
    TABLE(NewMawBase)
    GlowLights* mLights;
    NewFireSound mFireSound;
    u8 x1ac_[0x10];

    NewMawBase() { SET_TABLE(lbl_7FDD1F44); }
};
CHECK_SIZEOF(NewMawBase, sizeof(MawBase));
WObject* MawBaseNew() {
    NewMawBase* const base = new NewMawBase;
    return reinterpret_cast<WObject*>(base);
}

void MawBaseDestroy(MawBase* base) {
    fn_7FD4E02C(&base->mFireSound);
    if (!(base->mRecord->mFlags & 0x80000) && base->mLights) {
        if (base->mLights) {        // the game asks twice
            GlowLightsClose(base->mLights);
            MemDelete(base->mLights);
        }
    }
    fn_7FD8B464(base);
    DeleteObject(base);
}

// The object is a member in these two, for the reason that Shuttle.cpp gives.
struct NewMawLit {
    static void* operator new(unsigned long size)              // only declared, as in Craft
#ifdef __MWERKS__
        ;
#else
        noexcept { return WObjectNew(size); }
#endif
};
struct NewMawTrain : NewMawLit {
    NewAi mBase;
    AiMove mMoving;
    NewGlowLights mLights;
    u8 x1b8_[4];

    NewMawTrain() {
        mLights.mTable = lbl_7FDC3AAC;
        mLights.mReady = false;
        SetTable(this, 0x80, lbl_7FDD1E9C);
        mLights.mTable = lbl_7FDD1E9C + 0x68 / 4;
    }
};
CHECK_SIZEOF(NewMawTrain, sizeof(MawTrain));
WObject* MawTrainNew() { return reinterpret_cast<WObject*>(new NewMawTrain); }

void MawTrainDestroy(MawTrain* train) {
    if (train->mLightsOn) GlowLightsClose(&train->mLights);
    RaysRemoveObject(train->mRays);
    AiMoveDestroy(&train->mMoving);
    AiObjectDestroy(train);
    ModelDelete(train->mModel);
    DeleteObject(train);
}

bool MawTrainInit(MawTrain* train, LevelObject* record) {
    AiObjectAddKinds(train, record, 1, 0, 2, false);
    WObjectAddKind(train, 8);
    WObjectAddKind(train, 9);
    WObjectAddKind(train, 0x29);
    WObjectAddKind(train, 0x22);
    WObjectAddKind(train, 0x34);
    WObjectAddKind(train, RangeKind(record->mFlags));
    PlacementReset(&train->mPlace);
    train->mModel = ModelNew(record->mModel, 0);
    train->mLightsOn = StrCompareNoCase(record->mModel, "gfxMawTrainengine") == 0;
    AiObjectInit(train, train, record);
    AiMoveInit(&train->mMoving, train, record);
    ModelPoseFor(train, train->mModel);
    ModelSetShadow(train->mModel, 0, kShadowDetailed | kShadowShared);
    if (train->mLightsOn) {
        GlowLightsOpen(&train->mLights);
        train->mLights.mBeamLength = 10.0f;
        train->mLights.mBeamSpread = 0.3f;
    }
    train->mRays = RaysAddObject(train);
    train->mFlags |= 0x10000;
    return true;
}

bool gMawGunTowerPivotKnown;        // worked out once for all of them
Vec3 gMawGunTowerPivot;

bool MawGunTowerLoad() {
    gMawGunTowerPivotKnown = false;
    return false;
}

struct NewGunTower : NewTurret {
    TABLE(NewGunTower)
    s32 mBarrel;

    NewGunTower() { SET_TABLE(lbl_7FDD1DEC); }
};
CHECK_SIZEOF(NewGunTower, sizeof(MawGun));
WObject* MawGunTowerNew() {
    NewGunTower* const gun = new NewGunTower;
    return reinterpret_cast<WObject*>(gun);
}

void MawGunTowerDestroy(MawGun* gun) {
    fn_7FD8E184(gun);
    DeleteObject(gun);
}

bool MawGunTowerInit(MawGun* gun, LevelObject* record) {
    gun->mSide = 2;
    static_cast<LevelTurret*>(record)->mSight.mAngle = 180.0f;
    if (!fn_7FD8E1F0(gun, record, record->mModel, nullptr, false, true)) {
        ObjectDelete(gun);
        return false;
    }
    gun->mHeadingAnim = 0;
    gun->mPitchAnim = 4;
    gun->mMuzzleBone = 4;
    if (!gMawGunTowerPivotKnown) {
        gMawGunTowerPivotKnown = true;
        TurretFindPivot(gun, &gMawGunTowerPivot, gun->mMuzzleBone, gun->mHeadingAnim, gun->mPitchAnim);
    }
    gun->mPivot = gMawGunTowerPivot;
    gun->mGun.mFire = MawGunTowerFire;
    gun->mGun.mShotSpeed = 400.0f;
    gun->mTurnRate = 3.1415927f;
    gun->mLeastPitch = 0.0f;
    gun->mMostPitch = 1.5707964f;
    gun->mPitchFactor = -1.0f;
    gun->mDestroyed = 0;
    return true;
}

struct NewShieldGen : NewMawLit {
    NewSimpleAi mBase;
    NewGlowLights mLights;
    u8 x1d0_[0x10];

    NewShieldGen() {
        mLights.mTable = lbl_7FDC3AAC;
        mLights.mReady = false;
        SetTable(this, 0x80, lbl_7FDD1D24);
        mLights.mTable = lbl_7FDD1D24 + 0x7C / 4;
    }
};
CHECK_SIZEOF(NewShieldGen, sizeof(MawShieldGen));
WObject* MawShieldGenNew() {
    NewShieldGen* const generator = new NewShieldGen;
    return reinterpret_cast<WObject*>(generator);
}

void MawShieldGenDestroy(MawShieldGen* generator) {
    GlowLightsClose(&generator->mLights);
    fn_7FD8B464(generator);
    DeleteObject(generator);
}

bool MawShieldGenLoad() {
    gMawShieldGensLinked = false;
    gMawShieldCores = nullptr;
    return false;
}

// Which corners of this generator a panel has already: 1 between the first and the second link, 2 the first and the third,
// 4 the second and the third.
#define CornersOf(object) (*reinterpret_cast<u32*>((object)->x40_ + 8))

s32 MawShieldGenRing(LevelObject** ring, s32 count, const Vec3* up) {
    while (count < kMostRing) {
        LevelObject* const at = ring[count - 1];
        LevelObject* const before = ring[count - 2];
        LevelObject* links[MawShieldGen::kMostOthers];
        links[0] = ObjectOfRef(static_cast<LevelMawShieldGen*>(at)->mLinks[0]);
        links[1] = ObjectOfRef(static_cast<LevelMawShieldGen*>(at)->mLinks[1]);
        links[2] = ObjectOfRef(static_cast<LevelMawShieldGen*>(at)->mLinks[2]);
        int i;
        for (i = 0; i < MawShieldGen::kMostOthers; i++) {
            if (!links[i] || links[i] == before) continue;
            Vec3 back, ahead;
            VecSub(&back, &before->mPos, &at->mPos);
            VecSub(&ahead, &links[i]->mPos, &at->mPos);
            fn_7FC8FC40(&back, &back, &ahead);
            if (VecDot(&back, up) > 0.0f) break;
        }
        if (i >= MawShieldGen::kMostOthers) return count;
        if ((links[0] == before && i == 1) || (links[1] == before && i == 0)) CornersOf(at) |= 1;
        if ((links[0] == before && i == 2) || (links[2] == before && i == 0)) CornersOf(at) |= 2;
        if ((links[1] == before && i == 2) || (links[2] == before && i == 1)) CornersOf(at) |= 4;
        if (links[i] == ring[1]) return count;
        ring[count] = links[i];
        count++;
    }
    return count;
}

static inline u32 NumberOf(const LevelObject* object) {
    if (!object) return 0;
    return object->mNumber;
}

void MawShieldGensLink(MawShieldGen* generator) {
    u32 number;
    int j;
    LevelObject* links[MawShieldGen::kMostOthers];
    Placement place;
    Placement beams[MawShieldGen::kMostOthers];
    Vec3 way, dir, up, side;
    f32 distances[MawShieldGen::kMostOthers];
    LevelObject* ring[kMostRing];
    for (number = LevelNextOfKind(kObjMawShieldGen, 0);; number = LevelNextOfKind(kObjMawShieldGen, number)) {
        if (!ObjectOfRef(number)) break;
    }

    // Each of a generator's three beams points at the nearest other one that is in its direction.
    for (number = LevelNextOfKind(kObjMawShieldGen, 0);; number = LevelNextOfKind(kObjMawShieldGen, number)) {
        LevelObject* const object = ObjectOfRef(number);
        if (!object) break;
        CornersOf(object) = 0;
        fn_7FC22824(&place, object);
        for (j = 0; j < MawShieldGen::kMostOthers; j++) {
            links[j] = nullptr;
            ModelBonePlace(&beams[j], generator->mModel, &place, kBeamBones[j]);
        }
        for (u32 otherNumber = LevelNextOfKind(kObjMawShieldGen, 0);;
             otherNumber = LevelNextOfKind(kObjMawShieldGen, otherNumber)) {
            LevelObject* const other = ObjectOfRef(otherNumber);
            if (!other) break;
            if (otherNumber == number) continue;
            VecSub(&way, &other->mPos, &place.mPos);
            fn_7FC90DE4(&dir, &way);
            for (j = 0; j < MawShieldGen::kMostOthers; j++) {
                if (VecDot(&beams[j].mAxis.z, &dir) < 0.95f) continue;
                if (links[j] && distances[j] < fn_7FC90A9C(&way)) continue;
                links[j] = other;
                distances[j] = fn_7FC90A9C(&way);
            }
        }
        LevelMawShieldGen* const record = static_cast<LevelMawShieldGen*>(object);
        record->mLinks[0] = NumberOf(links[0]);
        record->mLinks[1] = NumberOf(links[1]);
        record->mLinks[2] = NumberOf(links[2]);
    }

    // And each closed ring of them gets a force field.
    for (number = LevelNextOfKind(kObjMawShieldGen, 0);; number = LevelNextOfKind(kObjMawShieldGen, number)) {
        LevelObject* const object = ObjectOfRef(number);
        if (!object) break;
        links[0] = ObjectOfRef(static_cast<LevelMawShieldGen*>(object)->mLinks[0]);
        links[1] = ObjectOfRef(static_cast<LevelMawShieldGen*>(object)->mLinks[1]);
        links[2] = ObjectOfRef(static_cast<LevelMawShieldGen*>(object)->mLinks[2]);
        int i;
        for (i = 0; i < MawShieldGen::kMostOthers && !links[i]; i++) {}
        if (i >= MawShieldGen::kMostOthers - 1) continue;
        for (int j = i + 1; j < MawShieldGen::kMostOthers; j++) {
            if (!links[j]) continue;
            if (((i == 0 && j == 1) || (i == 1 && j == 0)) && (CornersOf(object) & 1)) continue;
            if (((i == 0 && j == 2) || (i == 2 && j == 0)) && (CornersOf(object) & 2)) continue;
            if (((i == 1 && j == 2) || (i == 2 && j == 1)) && (CornersOf(object) & 4)) continue;
            VecSub(&up, &links[i]->mPos, &object->mPos);
            VecSub(&side, &links[j]->mPos, &object->mPos);
            fn_7FC8FC40(&up, &up, &side);
            ring[0] = links[i];
            ring[1] = object;
            ring[2] = links[j];
            const s32 count = MawShieldGenRing(ring, 3, &up);
            if (ring[0] == ring[count - 1]) {
                gObjectPriority = 15;
                MawShieldCoreInit(static_cast<MawShieldCore*>(MawShieldCoreNew()), ring, count - 1);
            }
        }
    }
}

static inline LevelHealth* HealthOf(LevelObject* record) { return reinterpret_cast<LevelHealth*>(record->x58_); }

bool MawShieldGenInit(MawShieldGen* generator, LevelObject* record) {
    HealthOf(record)->mFull = 0x7FFFFFFF;
    if (!fn_7FD8B4C4(generator, record, 0, false, nullptr)) return false;
    if (!gMawShieldGensLinked) {
        MawShieldGensLink(generator);
        gMawShieldGensLinked = true;
    }
    for (int i = 0; i < MawShieldGen::kMostOthers; i++) {
        generator->mOthers[i] = nullptr;
        generator->mDrawn[i] = false;
    }
    generator->mOthers[0] = ObjectOfRef(static_cast<LevelMawShieldGen*>(record)->mLinks[0]);
    generator->mOthers[1] = ObjectOfRef(static_cast<LevelMawShieldGen*>(record)->mLinks[1]);
    generator->mOthers[2] = ObjectOfRef(static_cast<LevelMawShieldGen*>(record)->mLinks[2]);
    WObjectAddKind(generator, 0x34);
    ModelSetShadow(generator->mModel, 0, kShadowShared);
    GlowLightsOpen(&generator->mLights);
    generator->mAlpha = 0xFF;
    return true;
}

struct NewShieldCore : NewObject {
    TABLE(NewShieldCore)
    u8 xe0_[0x120];

    NewShieldCore() { SET_TABLE(lbl_7FDD1CD0); }
};
CHECK_SIZEOF(NewShieldCore, sizeof(MawShieldCore));
WObject* MawShieldCoreNew() { return reinterpret_cast<WObject*>(new NewShieldCore); }

void MawShieldCoreDestroy(MawShieldCore* core) {
    if (!core->mPrev)
        gMawShieldCores = core->mNext;
    else
        core->mPrev->mNext = core->mNext;
    if (core->mNext) core->mNext->mPrev = core->mPrev;
    if (!gMawShieldCores) RaysRemoveGround(MawShieldCollide, MawShieldCollideBall);
    for (int i = 0; i < core->mCount; i++) fn_7FD32484(core->mPanels[i]);
    DeleteObject(core);
}

bool MawShieldCoreInit(MawShieldCore* core, LevelObject** ring, s32 count) {
    core->mSide = 0;
    core->mModel = 0;
    PlacementReset(&core->mPlace);
    Vec3 middle = lbl_7FDCA028;
    Vec3 around[MawShieldCore::kMostPanels];
    for (int i = 0; i < count; i++) {
        core->mGenerators[i] = ring[i];
        VecAdd(&middle, &middle, &core->mGenerators[i]->mPos);
        around[i] = core->mGenerators[i]->mPos;
    }
    core->mCount = count;
    VecScale(&core->mPlace.mPos, &middle, 1.0f / core->mCount);
    core->mDown = false;
    WObjectAddKind(core, 0);
    WObjectAddKind(core, 0x33);
    for (int i = 0; i < core->mCount; i++) {
        core->mCorners[i][0] = core->mPlace.mPos;
        core->mCorners[i][1] = core->mGenerators[i]->mPos;
        core->mCorners[i][2] = core->mGenerators[(i + 1) % core->mCount]->mPos;
        core->mPanels[i] = fn_7FD32384(VertexMesh::kInWorld, 1, core->mCorners[i], 3, around, core->mCount);
    }
    if ((core->mNext = gMawShieldCores)) core->mNext->mPrev = core;
    core->mPrev = nullptr;
    gMawShieldCores = core;
    if (!core->mNext) RaysAddGround(MawShieldCollide, MawShieldCollideBall);
    return true;
}

bool gMawGunSpherePivotKnown;       // worked out once for all of them, too
Vec3 gMawGunSpherePivot;

bool MawGunSphereLoad() {
    gMawGunSpherePivotKnown = false;
    return false;
}

void MawGunSphereDestroy(MawGun* gun) {
    fn_7FD8E184(gun);
    DeleteObject(gun);
}

bool MawGunSphereInit(MawGun* gun, LevelObject* record) {
    gun->mSide = 2;
    static_cast<LevelTurret*>(record)->mSight.mAngle = 180.0f;
    if (!fn_7FD8E1F0(gun, record, record->mModel, nullptr, false, true)) {
        ObjectDelete(gun);
        return false;
    }
    gun->mHeadingAnim = 0;
    gun->mPitchAnim = 4;
    gun->mMuzzleBone = 4;
    if (!gMawGunSpherePivotKnown) {
        gMawGunSpherePivotKnown = true;
        TurretFindPivot(gun, &gMawGunSpherePivot, gun->mMuzzleBone, gun->mHeadingAnim, gun->mPitchAnim);
    }
    gun->mPivot = gMawGunSpherePivot;
    gun->mGun.mFire = MawGunSphereFire;
    gun->mGun.mShotSpeed = 400.0f;
    gun->mBarrel = 0;
    gun->mTurnRate = 3.1415927f;
    gun->mLeastPitch = -1.5707964f;
    gun->mMostPitch = 1.5707964f;
    gun->mPitchFactor = -1.0f;
    gun->mDestroyed = 0;
    return true;
}

// What the lights' own tables call: these get the lights and pass on the object they are a part of.
#define OwnerOf(T, Before, lights) reinterpret_cast<T*>(reinterpret_cast<u8*>(lights) - sizeof(Before))

const u32* MawTrainLightBones(GlowLights* lights, u32 group) {
    return MawTrainBones(OwnerOf(MawTrain, AiMovingObject, lights), group);
}
const GlowGroup* MawTrainLightGroups(GlowLights* lights, u32* count) {
    return MawTrainGroups(OwnerOf(MawTrain, AiMovingObject, lights), count);
}
const u32* MawShieldGenLightBones(GlowLights* lights, u32 group) {
    return MawShieldGenBones(OwnerOf(MawShieldGen, ObjSimpleAi, lights), group);
}
const GlowGroup* MawShieldGenLightGroups(GlowLights* lights, u32* count) {
    return MawShieldGenGroups(OwnerOf(MawShieldGen, ObjSimpleAi, lights), count);
}
