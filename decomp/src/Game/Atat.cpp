#include "Game/Atat.hpp"

#include "Engine/HeightSurface.hpp"
#include "Engine/Math.hpp"
#include "Engine/ModelPackage.hpp"
#include "Engine/Renderer.hpp"
#include "Game/AiObjects.hpp"
#include "Game/BlastWave.hpp"
#include "Game/Bolts.hpp"
#include "Game/CameraView.hpp"
#include "Game/CraftWeapons.hpp"
#include "Game/Debris.hpp"
#include "Game/Effects.hpp"
#include "Game/Explosion.hpp"
#include "Game/Game.hpp"
#include "Game/GroundMarks.hpp"
#include "Game/HeightRay.hpp"
#include "Game/HitSparks.hpp"
#include "Game/Level.hpp"
#include "Game/NewObject.hpp"
#include "Game/ObjectRegistry.hpp"
#include "Game/RayTests.hpp"
#include "Game/Script.hpp"
#include "Game/Smoke.hpp"
#include "Game/SoundPool.hpp"
#include "Game/Sounds.hpp"
#include "Game/WalkerParts.hpp"
#include "Game/WaterEffects.hpp"
#include "System/Heap.hpp"
#include "System/Memory.hpp"
#include "System/Random.hpp"

#ifndef __MWERKS__              // operator new is MemNew, which may return null
void* operator new(unsigned long size) { return MemNew(size); }
#endif

extern const u32 lbl_7FDD5824[];    // the tables of virtual functions
extern const u32 lbl_7FDC3AAC[];    // lights in general

// One of several sounds, by how far away the camera is; there is one distance less than sounds.

extern const u32 lbl_80094E78[2];                   // the bones of the lights
extern const GlowGroup lbl_7FDD5768;
extern const Color lbl_80094E80[2];                 // of splashes

// Parts that hit the ground when it falls. mFrom and mTo are numbers of others: the edges between them raise dust.
struct AtatSpot {
    s16 mBone;                      // the last one has -1
    s8 mFrom;                       // -1 for none
    s8 mTo;
    Vec3 mPos;
};
// The game's compiler reaches all of the file's constant data from the first of these.
#ifdef __MWERKS__
#define TABLE_OF(what) extern const what = {0}
#else
#define TABLE_OF(what) extern const what
#endif
TABLE_OF(char* const kAtatAnimNames[kNumAtatAnims]);
TABLE_OF(s32 kAtatAimBones[5]);                     // what guns aim at
TABLE_OF(s32 kAtatCableBones[8]);
TABLE_OF(Vec3 kAtatBox12[2]);                       // corners of the wreck, by the way it fell
TABLE_OF(Vec3 kAtatBox0[2]);
TABLE_OF(s32 kAtatFootBones[AtatFeet::kCount]);
TABLE_OF(AtatSpot kAtatSpots2[13]);                 // where a falling walker touches the ground
TABLE_OF(AtatSpot kAtatSpots1[13]);
TABLE_OF(AtatSpot kAtatSpots0[13]);
#undef TABLE_OF

typedef WalkerState<ObjAtat> AtatState;
extern const AtatState lbl_7FDD5798;                // AtatStateWalk, where it begins
extern const AtatState lbl_7FDD57A4;                // AtatStateFall
extern const AtatState lbl_7FDD57B0;                // AtatStateStop
extern const AtatState lbl_7FDD57BC;                // AtatStateStart
extern const AtatState lbl_7FDD57C8;                // AtatStateWalk, both
extern const AtatState lbl_7FDD57D4;
extern const AtatState lbl_800619E0;                // none

enum { kDrawMirrored = kDrawMode3 | kDrawLowDetail | kDrawNoShadow | 2 };     // a guess
enum { kHeadBone = 0x9E, kBarrelBone0 = 0x8F, kBarrelBone1 = 0x92 };
const f32 kFar = 1e37f;

#define AtatFace(object) reinterpret_cast<ObjAtatFace*>(object)

// Whether it is only there for a cutscene, a guess: asleep, or not one of the level's.
static inline bool IsAsleep(const AiObject* object) { return (object->mFlags & kObjectAsleep) != 0; }

static inline bool IsApart(const AiObject* object) {
    bool apart = IsAsleep(object);
    if (object->mRecord->mNumber == 0xFFFF) apart = true;
    return apart;
}

s32 gAtatAnimSet;

bool AtatLoad(LevelObject*) {
    gAtatAnimSet = AnimSetNew("ATAT", kNumAtatAnims);
    for (s32 i = 0; i < kNumAtatAnims; i++) {
        u32 size;
        const void* file = LevelFindAnimation(kAtatAnimNames[i], &size);
        gAtatAnims[i] = AnimSetAdd(gAtatAnimSet, static_cast<const AnimFile*>(file), size);
    }
    return true;
}

void AtatUnload() {
    AnimSetClear(gAtatAnimSet);
    AnimSetDelete(gAtatAnimSet);
}

// An AT-AT as its constructor sees it. What it has from the moving objects is a member, for the reason that Shuttle.cpp gives.
struct NewAtat {
    NewAi mObject;
    AiMove mMoving;
    TurnSound mHeadSound;           // +0x128
    NewGlowLights mLights;          // +0x1A0
    u8 x230_[0x1F0];
    WalkerHits mHits;               // +0x420
    u8 x430_[0xC];

    NewAtat() {
        mLights.mTable = lbl_7FDC3AAC;
        mLights.mReady = false;
        SetTable(this, 0x80, lbl_7FDD5824);
        mLights.mTable = lbl_7FDD5824 + 0x68 / 4;
        AtatHitsInit(&mHits);
    }

    static void* operator new(unsigned long size)              // only declared, as in Craft
#ifdef __MWERKS__
        ;
#else
        noexcept { return WObjectNew(size); }
#endif
};
CHECK_SIZEOF(NewAtat, sizeof(ObjAtat));

WObject* AtatNew() {
    NewAtat* const atat = new NewAtat;
    return reinterpret_cast<WObject*>(atat);
}

static inline AnimHandler* NewAnims(ObjAtat* atat) { return new AnimHandler(atat, 3, 1, atat->mModel); }

static inline f32 ShotSpeedOf(s32 weapon) {
    const WeaponData* const data = fn_7FC69078(weapon);
    return data->mSpeed;
}

static inline void PlayWalk(ObjAtat* atat) {
    const AnimId anim = atat->mAnim;
    atat->mWalk = AnimPlay(atat->mAnims, 0, anim, anim, AtatOnAnimEvent, RandomFloatUpTo(0.99f));
}

static inline void ResetFeet(AtatFeet* feet) {
    feet->mDown[0] = feet->mDown[1] = feet->mDown[2] = feet->mDown[3] = 0;
    feet->mGround[0] = feet->mGround[1] = feet->mGround[2] = feet->mGround[3] = -1;
    feet->x08_ = -1;
}

void AtatDestroy(ObjAtat* atat) {
    if (atat->mFalling && !IsApart(atat)) LevelObjectSleep(const_cast<LevelObject*>(atat->mRecord), atat, &atat->mPlace);
    AnimHandlerStop(atat->mAnims, 0);
    AnimHandlerDelete(atat->mAnims, 1);
    GlowLightsClose(&atat->mLights);
    fn_7FD4E02C(&atat->mHeadSound);
    RaysRemoveObject(atat->mRays);
    AiMoveDestroy(&atat->mMoving);
    AiObjectDestroy(atat);
    ModelDelete(atat->mModel);
    DeleteObject(atat);
}

// LevelWalker::mFall at 4 and mRuined at 8, without its struct: the game's compiler keeps the address of one that is read twice.
#define RECORD_AT(offset) *reinterpret_cast<const s32*>(record->x40_ + (offset))

// A level can have it as a wreck from the start; its record says how it fell then.
bool AtatInit(ObjAtat* atat, const LevelObject* level) {
    const LevelObject* const record = level;
    const bool wreck = (record->mFlags & 0x80000) != 0;
    if (!wreck) WObjectAddKind(atat, 0x21);
    AiObjectAddKinds(atat, record, 1, 0, 2, 0);
    WObjectAddKind(atat, 8);
    WObjectAddKind(atat, 9);
    WObjectAddKind(atat, 0x29);
    WObjectAddKind(atat, 0x22);
    WObjectAddKind(atat, 0x34);
    WObjectAddKind(atat, RangeKind(record->mFlags));
    PlacementReset(&atat->mPlace);
    atat->mModel = ModelNew(record->mModel, 3);
    atat->mAnims = NewAnims(atat);
    atat->mAnims->mCrowded = 1.0f;
    atat->mAnims->mWanted = 3;
    AiObjectInit(atat, atat, record);
    if (!wreck) {
        AiMoveInit(&atat->mMoving, atat, record);
        AiGunInit(&atat->mGun, atat, kBarrelBone0, record, 0);
        atat->mGun.mFire = reinterpret_cast<AiGunFire>(AtatFire);
        AiObjectAddGun(atat, &atat->mGun);
        atat->mBarrel = 0;
        GlideStart(&atat->mRecoil, 0.0f, 0.0f, 0.0f, 0, nullptr);
        GlideStart(&atat->mPitch, 0.0f, 0.0f, 1.0f, 0, nullptr);
        GlideStart(&atat->mYaw, 0.0f, 0.0f, 1.0f, 0, nullptr);
        TurnStartAtSpeed(&atat->mAim, &lbl_7FDCA04C, &lbl_7FDCA04C, 50.0f);
    } else {
        AiMoveInit(&atat->mMoving, atat, nullptr);
    }
    atat->mFall = -1;
    if (!wreck) {
        atat->mAnim = gAtatAnims[kAtatWalk];
        PlayWalk(atat);
        atat->mDeath = nullptr;
        atat->mAnims->mOnCue = AtatOnAnimCue;
        atat->mFalling = 0;
        atat->mFallen = 0;
        atat->mState = lbl_7FDD5798;
        atat->mLanded = 0;
    } else {
        atat->mAnim = gAtatAnims[RECORD_AT(4)];
        atat->mWalk = nullptr;
        atat->mDeath = AnimPlay(atat->mAnims, 0, atat->mAnim, atat->mAnim, nullptr, 1.0f);
        AnimHandlerUpdate(atat->mAnims, 0.0f);
        atat->mFalling = 1;
        atat->mFallen = 1;
        atat->mState = lbl_800619E0;
        atat->mLanded = 1;
        atat->mHealth = 200;
        switch (RECORD_AT(4)) {
        case kAtatFall0: atat->mFall = 0; break;
        case kAtatFall1: atat->mFall = 1; break;
        case kAtatFall2: atat->mFall = 2; break;
        }
    }
    atat->mRuined = RECORD_AT(8) != 0;
    atat->mStop = nullptr;
    atat->mHeld = 0;
    atat->mWaits = 0;
    atat->mStep = ObjAtat::kGoing;
    atat->mFlags |= 0x10000;
    atat->mOwed = atat->mAhead = RandomFloatRange(0.0f, 0.15f);
    atat->mHidden = 0;
    ResetFeet(&atat->mFeet);
    atat->mInWater = 0;
    MemClear(atat->mSpots, sizeof(atat->mSpots));
    ModelPoseFor(atat, atat->mModel);
    ModelSetShadow(atat->mModel, 0, kShadowShared | 0x20);
    ModelSetReflects(atat->mModel);
    atat->mGun.mShotSpeed = ShotSpeedOf(0xD);
    atat->mRays = RaysAddObject(atat);
    GlowLightsOpen(&atat->mLights);
    return true;
}

ObjAtat* AtatDelete(ObjAtat* atat, s16 how) {
    if (atat) {
        SetTable(atat, 0x80, lbl_7FDD5824);
        SetTable(&atat->mLights, 0x8C, lbl_7FDD5824 + 0x68 / 4);
        CloseAi(reinterpret_cast<ObjectFront*>(atat));
        if (how > 0) WObjectFree(atat);
    }
    return atat;
}

const u32* AtatGlowBones(ObjAtat*, u32) { return lbl_80094E78; }

const GlowGroup* AtatGlowGroups(ObjAtat*, u32* count) {
    *count = 1;
    return &lbl_7FDD5768;
}

s32 AtatOnAnimEvent(AnimTrack* track, AnimEvent* event) {
    ObjAtat* const atat = static_cast<ObjAtat*>(event->mObject);
    return AtatAnimEvent(atat, track, event);
}

s32 AtatAnimEvent(ObjAtat* atat, AnimTrack* track, const AnimEvent*) {
    if (track == atat->mWalk) {
        atat->mWalk = nullptr;
    } else if (track == atat->mDeath) {
        atat->mDeath = nullptr;
        atat->mFallen = 1;
        atat->mState = lbl_800619E0;
        atat->mLanded = 1;
    } else if (track == atat->mStop) {
        atat->mStop = nullptr;
        if (atat->mStep == ObjAtat::kStopping) {
            atat->mWaits = 1;
            AtatHitsForget(&atat->mHits);
        } else if (atat->mStep == ObjAtat::kStarting) {
            atat->mWaits = 0;
            if (atat->mStop) AnimTrackSetEnds(atat->mStop, true);
            const AnimId walk = gAtatAnims[kAtatWalk];
            atat->mWalk = AnimBlend(atat->mAnims, 0, atat->mAnim, walk, walk, true, AtatOnAnimEvent, 0.0f, 1.0f, 2.0f, 2.0f, 0.0f);
            AnimTrackSetTime(atat->mWalk, 108.0f);
            atat->mAnim = walk;
        }
        atat->mStep = ObjAtat::kGoing;
    }
    return 1;
}

void AtatDraw(ObjAtat* atat, s32 pass) {
    Mtx34 m;
    PlacementMatrix(&atat->mPlace, &m);
    switch (pass) {
    case 0:
        if (atat->mDistance < 800.0f) {
            f32 old;
            old = ModelSetX154(atat->mModel, 740.0f);
            ModelShadow(atat->mModel, &m, atat->xdc_, 1.0f);
            ModelSetX154(atat->mModel, old);
        } else {
            f32 old;
            old = ModelSetX154(atat->mModel, 12000.0f);
            ModelShadow(atat->mModel, &m, atat->xdc_, 1.0f);
            ModelSetX154(atat->mModel, old);
        }
        ModelReflect(atat->mModel, &m);
        break;
    case 1: atat->xdc_ = ModelDraw(atat->mModel, 0, &m, 0, 0.0f); break;
    case 5: ModelDraw(atat->mModel, 0, &m, kDrawMirrored, 0.0f); break;
    }
}

void AtatFire(ObjAtat* atat, AiGun* gun) {
    Placement place;
    const s32 bone = atat->mBarrel ? kBarrelBone1 : kBarrelBone0;
    ModelBonePlace(&place, atat->mModel, &atat->mPlace, bone);
    atat->mBarrel ^= 1;
    const WeaponData* const data = fn_7FC69078(0xD);
    WeaponFlash(GetId(atat), bone, 1, data);
    WeaponFire(&place, 1, data, atat->mId, gun->mOrdered == 0, atat->mPlace.x3c_);
    fn_7FD512F8(0x16E, &place, 0);
    if (gun->mOrdered < 1) {
        AiGunOrder(gun, 0.1f);
        GlideStart(&atat->mRecoil, 0.0f, 1.0f, 0.5f, kGlideLinear, nullptr);
    }
}

void AtatHitSound(ObjAtat*, const HitInfo* hit) { fn_7FD50AFC(hit); }

void AtatDeathSound(ObjAtat* atat, const HitInfo*) { fn_7FD50CF8(&atat->mPlace, 0x16F, 0xFFFF); }

void AtatX88(ObjAtat*, const HitInfo*) {}

void AtatX8c(ObjAtat*, const HitInfo*) {}

s32 AtatFindPoint(ObjAtat* atat, const Vec3* from, const Vec3* dir) {
    s32 i;
    s32 best = -1;
    f32 nearest = kFar;
    if (dir) {
        for (i = 0; i < 5; i++) {
            Vec3 at;
            ModelBonePos(&at, atat->mModel, &atat->mPlace, kAtatAimBones[i]);
            const f32 distance = LineDistance(&at, from, dir);
            if (distance < nearest) {
                nearest = distance;
                best = i;
            }
        }
    } else {
        for (i = 0; i < 5; i++) {
            Vec3 at;
            ModelBonePos(&at, atat->mModel, &atat->mPlace, kAtatAimBones[i]);
            VecSub(&at, &at, from);
            const f32 distance = fn_7FC90A9C(&at);
            if (distance < nearest) {
                nearest = distance;
                best = i;
            }
        }
    }
    return best;
}

bool AtatGetPoint(ObjAtat* atat, s32 which, Vec3* out) {
    if (which >= 0 && which < 5) {
        ModelBonePos(out, atat->mModel, &atat->mPlace, kAtatAimBones[which]);
        return true;
    }
    return false;
}

bool AtatFindCablePoint(ObjAtat* atat, const Placement* from, s32* which, bool anyWay, f32 range) {
    Vec3 way;
    if (atat->mStep != ObjAtat::kGoing || atat->mWaits) return false;
    const ObjectSphere* const sphere = atat->GetSphere();
    if (!sphere)
        VecSub(&way, &from->mPos, &atat->mPlace.mPos);
    else
        VecSub(&way, &from->mPos, &sphere->mCenter);
    if (VecLengthSq(&way) > range * range) return false;
    f32 nearest = kFar;
    *which = -1;
    for (s32 i = 0; i < 8; i++) {
        Vec3 at;
        ModelBonePos(&at, atat->mModel, &atat->mPlace, kAtatCableBones[i]);
        VecSub(&way, &at, &from->mPos);
        const f32 distance = fn_7FC90A9C(&way);
        if (0.0f == distance) continue;
        if (distance > nearest) continue;
        if (!anyWay && VecDot(&from->mAxis.z, &way) / distance > -0.17364818f) continue;
        nearest = distance;
        *which = i;
    }
    return *which != -1;
}

bool AtatGetCablePoint(ObjAtat* atat, s32 which, Vec3* out) {
    if (which >= 0 && which < 8) {
        ModelBonePos(out, atat->mModel, &atat->mPlace, kAtatCableBones[which]);
        return true;
    }
    return false;
}

// While there is one of these the object's x7c_ is one higher.

void AtatTrip(ObjAtat* atat) {
    ObjectHold hold(atat);
    WObjectRemoveKind(atat, 0x21);
    AiObjectRemoveKinds(atat);
    s32 which;
    if (!IsApart(atat))
        which = Random() % 3;
    else
        which = 0;
    if (atat->mInWater) which = (gGame.mFrame & 1) + 1;
    switch (which) {
    case 0: AtatFall(atat, 0); break;
    case 1: AtatFall(atat, 1); break;
    case 2: AtatFall(atat, 2); break;
    }
    AtatWreck(atat);
}

void AtatHold(ObjAtat* atat) {
    if (!IsApart(atat)) atat->mHeld = 1;
}

void AtatRelease(ObjAtat* atat) {
    if (!IsApart(atat)) atat->mHeld = 0;
}

bool AtatWreck(ObjAtat* atat) {
    if (!IsApart(atat)) {
        if (atat->mRecord) {
            const LevelHealth* const health = LevelObjectHealthPart(atat->mRecord);
            if (health && health->mDeathScript)
                ScriptRun(reinterpret_cast<void*>(health->mDeathScript + u32(atat->mRecord)), true,
                          const_cast<LevelObject*>(atat->mRecord), const_cast<LevelObject*>(atat->mRecord));
        }
        AiObjectSetBehavior(atat, 4);
        atat->mHealth = 200;
        if (WObjectIs(atat, 0x31))
            ChangeKind(atat, 0x31, 0x32);
        else if (WObjectIs(atat, 0x32))
            ChangeKind(atat, 0x32, 0x33);
        SetSpeed(&atat->mMoving, 0.0f, 0.0f);
        atat->mFalling = 1;
        MarkWrecked(&RecordOf(atat)->mFlags);
        return LevelObjectAwake(const_cast<LevelObject*>(atat->mRecord), atat, 0.0f);
    }
    atat->mFlags |= 0x400000;
    atat->mFalling = 1;
    return false;
}

static inline void PlacePoint(Vec3* out, const Placement* place, const Vec3* v) {
    out->x = place->mPos.x + v->x * place->mAxis.x.x + v->y * place->mAxis.y.x + v->z * place->mAxis.z.x;
    out->y = place->mPos.y + v->x * place->mAxis.x.y + v->y * place->mAxis.y.y + v->z * place->mAxis.z.y;
    out->z = place->mPos.z + v->x * place->mAxis.x.z + v->y * place->mAxis.y.z + v->z * place->mAxis.z.z;
}

void AtatExplode(ObjAtat*, const Placement* box) {
    Color burn, light;
    Placement place;
    Vec3 from, to, half;
    Placement mark;
    VecScale(&half, &box->x30_, 2.0f);
    place = *box;
    VecScale(&to, &half, 1.2f);
    VecScale(&from, &half, 0.3f);
    BlastWaveAddFire(&place, kNoObject, kBlastSphere, &from, &to, nullptr, 0, true, 0.2f, 0.0f, 0.02f, 0.0f);

    const f32 volume = 8.0f * (half.z * (half.x * half.y)) / 1000.0f;
    const f32 size = FClamp(volume / 20.0f, 20.0f, 40.0f);
    const f32 sizeRandom = FClamp(volume / 20.0f, 20.0f, 30.0f);
    ExplosionAddBox(kNoObject, &place, &half, 20, 30, false, true, 0.0f, 0.7f, size, sizeRandom, 1.2f);

    light.r = 255;
    light.g = 100;
    light.b = 0;
    VecAddScaled(&from, &place.mPos, &place.mAxis.y, 0.5f * (half.x > half.z ? half.x : half.z));
    EffectsAddLight(lbl_8009611C, 0, &light, &from, 2.5f * (half.x > half.z ? half.x : half.z), 2.0f, 0.8f);

    burn.r = Random() & 15;
    burn.g = Random() & 15;
    burn.b = Random() & 15;
    burn.a = (Random() & 31) + 150;
    mark = place;
    PlacementRotateAxis(&mark, kAxisY, RandomFloatUpTo(90.0f));
    const f32 halfLength = half.x * (0.4f + RandomFloatUpTo(0.2f));
    MarkAdd(kMarkExplosion, 0, &mark, &burn, nullptr, 0, half.z * (0.4f + RandomFloatUpTo(0.2f)), halfLength, 300.0f);

    s32 count = 300;
    for (s32 i = 0; i < count; i++) {
        Vec3 inside, at, speed, pull;
        inside.x = half.x * RandomFloatUpTo(0.5f);
        if (Random() & 1) inside.x = -inside.x;
        inside.y = half.y * RandomFloat() - 0.5f * half.y;
        inside.z = half.z * RandomFloatUpTo(0.5f);
        if (Random() & 1) inside.z = -inside.z;
        PlacePoint(&at, &place, &inside);
        VecSet(&speed, 0.0f, RandomFloatRange(20.0f, 100.0f), 0.0f);
        RandomDirectionNear(&speed, &speed, 50.0f);
        VecSet(&pull, 0.0f, -RandomFloatRange(200.0f, 250.0f), 0.0f);
        RandomDirectionNear(&pull, &pull, 18.0f);
        DebrisAdd(&at, &speed, &pull, RandomUpTo(6), 6.0f, 2.0f);
    }
    for (s32 i = 0; i < 40; i++) {
        Vec3 inside, at, speed;
        inside.x = half.x * RandomFloat();
        if (Random() & 1) inside.x = -inside.x;
        inside.y = half.y * RandomFloat() - 0.4f * half.y;
        inside.z = half.z * RandomFloat();
        if (Random() & 1) inside.z = -inside.z;
        PlacePoint(&at, &place, &inside);
        VecSet(&speed, 0.0f, RandomFloatRange(20.0f, 40.0f), 0.0f);
        RandomDirectionNear(&speed, &speed, 70.0f);
        ChunkAdd(&at, &speed, RandomFloatRange(1.2f, 2.0f), Random() & 1, 2.0f);
    }
}

bool AtatDestroyed(ObjAtat* atat, const HitInfo*) {
    const Vec3* corners;
    Mtx34 world, toWorld, back;
    Vec3 low, high, size;
    Placement box;
    switch (atat->mFall) {
    case 0: corners = kAtatBox0; break;
    case 1:
    case 2: corners = kAtatBox12; break;
    default: return false;
    }
    PlacementMatrix(&atat->mPlace, &world);
    fn_7FC904DC(&back, &world);
    fn_7FC90610(&toWorld, &world, ModelBoneInModel(atat->mModel, 0, nullptr));
    fn_7FC8F9F0(&low, &toWorld, &corners[0]);
    fn_7FC8F9F0(&high, &toWorld, &corners[1]);
    VecSub(&size, &high, &low);
    VecAddScaled(&box.mPos, &low, &size, 0.5f);
    box.mAxis.x = atat->mPlace.mAxis.x;
    box.mAxis.y = atat->mPlace.mAxis.y;
    box.mAxis.z = atat->mPlace.mAxis.z;
    VecScale(&size, &size, 0.5f);
    fn_7FC8FBEC(&size, &back, &size);
    size.x = FAbs(size.x);
    size.y = FAbs(size.y);
    size.z = FAbs(size.z);
    box.x30_ = size;
    const Placement copy = box;
    AtatExplode(atat, &copy);
    return false;
}

// Which way pieces fly: back to the shooter, away from what was hit, or up.
void AtatHitEffect(ObjAtat* atat, const HitInfo* hit) {
    if (hit && hit->mWhere) {
        if (!hit->mWhere) return;
        Placement place;
        Vec3 way;
        HIT_WAY(way, hit);
        PlacementAlong(&place, &way, &atat->mPlace);
        PlacementRotateAxis(&place, kAxisX, RandomFloatRange(-5.0f, 5.0f));
        PlacementRotateAxis(&place, kAxisZ, RandomFloatRange(-5.0f, 5.0f));
        place.mPos = hit->mWhere->mSpot;
        HitSparksStart(&place, kNoObject, 0.1f, 10.0f, 25.0f, 0.3f, 40.0f);
        ExplosionAdd(&hit->mWhere->mSpot, true, true, 1.0f, 0.0f, 8.0f);
        AtatFace(atat)->HitSound(hit);
    }
}

s32 AtatDamage(ObjAtat* atat, HitInfo* hit) {
    s32 left;
    AtatHitEffect(atat, hit);
    if (hit->mShooter == gCraftManager.GetCraft()->GetId()) HitsAdd(&atat->mHits);
    if (atat->mFallen && !atat->mRuined) {
        fn_7FD4E02C(&atat->mHeadSound);
        switch (hit->mWhere->x5c_ - 1) {
        case 0x87:                  // the neck
        case 0x88:
        case 0x89: {
            u32 script;
            LevelHealth* health = nullptr;
            if (atat->mRecord) {
                health = LevelObjectHealthPart(atat->mRecord);
                if (health) {       // that one has run already
                    script = health->mDeathScript;
                    health->mDeathScript = 0;
                }
            }
            left = ObjectDamage(atat, hit);
            if (health) health->mDeathScript = script;
            break;
        }
        }
    } else {
        left = -1;
        if (hit->mShooter == gCraftManager.GetCraft()->mId) gStats.mHits++;
    }
    if (!atat->mRuined && left == 0) {
        atat->mRuined = 1;
        RecordOf(atat)->mRuined = 1;
        AtatFace(atat)->DeathSound(hit);
        RecordOf(atat)->mFlags |= 0x200000;
        if (!AtatFace(atat)->Destroyed(hit)) {
            ObjectDelete(atat);
            return 0;
        }
    }
    AtatFace(atat)->x88_(hit);
    AtatFace(atat)->HitSound(hit);
    return -1;
}

void AtatFall(ObjAtat* atat, s32 which) {
    s32 anim;
    switch (which) {
    case 0: anim = kAtatFall0; break;
    case 1: anim = kAtatFall1; break;
    case 2: anim = kAtatFall2; break;
    }
    atat->mFall = which;
    if (atat->mWalk) AnimTrackSetEnds(atat->mWalk, true);
    atat->mDeath = AnimBlend(atat->mAnims, 0, atat->mAnim, gAtatAnims[anim], gAtatAnims[anim], true, AtatOnAnimEvent, 0.0f, 1.0f,
                             1.0f, 1.0f, 0.0f);
    atat->mAnim = gAtatAnims[anim];
    if (!IsApart(atat)) RecordOf(atat)->mFall = anim;
    atat->mState = lbl_7FDD57A4;
    if (!atat->mInWater) {
        switch (which) {
        case 0: fn_7FD4EA9C(0x173, &atat->mPlace, false, 0, 1); break;
        case 1: fn_7FD4EA9C(0x171, &atat->mPlace, false, 0, 1); break;
        case 2: fn_7FD4EA9C(0x172, &atat->mPlace, false, 0, 1); break;
        }
    } else {
        switch (which) {
        case 0: fn_7FD4EA9C(0x176, &atat->mPlace, false, 0, 1); break;
        case 1: fn_7FD4EA9C(0x174, &atat->mPlace, false, 0, 1); break;
        case 2: fn_7FD4EA9C(0x175, &atat->mPlace, false, 0, 1); break;
        }
    }
}

void AtatGo(ObjAtat* atat, bool go) {
    if (!go) {
        if (atat->mWalk) AnimTrackSetEnds(atat->mWalk, true);
        const AnimId stop = gAtatAnims[kAtatStop];
        atat->mStop = AnimBlend(atat->mAnims, 0, atat->mAnim, stop, stop, true, AtatOnAnimEvent, 0.0f, 1.0f, 2.0f, 2.0f, 0.0f);
        atat->mAnim = stop;
        atat->mStep = ObjAtat::kStopping;
        atat->mState = lbl_7FDD57B0;
    } else {
        if (atat->mStop) AnimTrackSetEnds(atat->mStop, true);
        const AnimId start = gAtatAnims[kAtatStart];
        atat->mStop = AnimBlend(atat->mAnims, 0, atat->mAnim, start, start, true, AtatOnAnimEvent, 0.0f, 1.0f, 1.0f, 1.0f, 0.0f);
        atat->mAnim = start;
        atat->mStep = ObjAtat::kStarting;
        atat->mState = lbl_7FDD57BC;
        SetSpeed(&atat->mMoving, atat->mWaitSpeed, 1.0f);
    }
    AtatHitsForget(&atat->mHits);
}

void AtatAim(ObjAtat* atat) {
    Vec3 dir;
    f32 pitch, yaw;
    GlideUpdate(&atat->mPitch, gObjectDelta);
    GlideUpdate(&atat->mYaw, gObjectDelta);
    TurnUpdate(&atat->mAim, gObjectDelta);
    const Placement* target;
    if (atat->mGun.mTarget.mObject != kNoObject && (target = ObjectPlace(atat->mGun.mTarget.mObject)) != nullptr) {
        Mtx34 toHead;
        Placement place;
        Vec3 middle, way, at, start;
        ModelBonePlace(&place, atat->mModel, &atat->mPlace, kHeadBone);
        PlacementMatrix(&place, &toHead);
        fn_7FC904DC(&toHead, &toHead);
        ModelBonePlace(&place, atat->mModel, &atat->mPlace, kBarrelBone0);
        middle = place.mPos;
        ModelBonePos(&way, atat->mModel, &atat->mPlace, kBarrelBone1);
        VecSub(&way, &way, &middle);
        VecAddScaled(&middle, &middle, &way, 0.5f);
        place.mPos = middle;
        PlacementLead(target, &place, &at, atat->mGun.mShotSpeed);
        fn_7FC8F9F0(&start, &toHead, &middle);
        fn_7FC8F9F0(&dir, &toHead, &at);
        VecAdd(&dir, &start, &dir);
        AnglesOf(&dir, &pitch, &yaw);
        pitch += atat->mPitch.GetValue();
        yaw += atat->mYaw.GetValue();
        bool limited = false;
        if (pitch > 0.5235988f) {
            pitch = 0.5235988f;
            limited = true;
        } else if (pitch < -0.43633232f) {
            pitch = -0.43633232f;
            limited = true;
        }
        if (yaw > 0.4537856f) {
            yaw = 0.4537856f;
            limited = true;
        } else if (yaw < -0.4537856f) {
            yaw = -0.4537856f;
            limited = true;
        }
        fn_7FC9013C(&toHead, -pitch);
        fn_7FC90A00(&toHead, yaw);
        fn_7FC8FBEC(&way, &toHead, &lbl_7FDCA04C);
        TurnSetTo(&atat->mAim, &way);
        if (!limited) {
            PlacementMatrix(&place, &toHead);
            fn_7FC904DC(&toHead, &toHead);
            fn_7FC8F9F0(&middle, &toHead, &at);
            if (middle.z > 0.0f) {
                f32 pitch, yaw;
                AnglesOf(&middle, &pitch, &yaw);
                GlideStart(&atat->mPitch, atat->mPitch.GetValue(), pitch + atat->mPitch.GetValue(), 1.0f, kGlideLinear, nullptr);
                GlideStart(&atat->mYaw, atat->mYaw.GetValue(), yaw + atat->mYaw.GetValue(), 1.0f, kGlideLinear, nullptr);
            }
        } else {
            GlideStart(&atat->mPitch, atat->mPitch.GetValue(), 0.0f, 1.0f, kGlideLinear, nullptr);
            GlideStart(&atat->mYaw, atat->mYaw.GetValue(), 0.0f, 1.0f, kGlideLinear, nullptr);
        }
    } else {
        GlideStart(&atat->mPitch, atat->mPitch.GetValue(), 0.0f, 1.0f, kGlideLinear, nullptr);
        GlideStart(&atat->mYaw, atat->mYaw.GetValue(), 0.0f, 1.0f, kGlideLinear, nullptr);
        TurnSetTo(&atat->mAim, &lbl_7FDCA04C);
    }
    dir = atat->mAim.mValue;
    AnglesOf(&dir, &pitch, &yaw);
    AnimHandlerSetFloat(atat->mAnims, 0x1C, pitch);
    AnimHandlerSetFloat(atat->mAnims, 0x18, yaw);
    Placement head;
    ModelBonePlace(&head, atat->mModel, &atat->mPlace, kHeadBone);
    fn_7FD4E278(&atat->mHeadSound, 0x170, &head, pitch, yaw, 0.002f, 0.002f);
}

void AtatOnAnimCue(AnimCue* cue) { AtatAnimCue(reinterpret_cast<ObjAtat*>(cue->mObject), cue); }

void AtatAnimCue(ObjAtat* atat, AnimCue* cue) {
    if (atat->mFlags & kObjectNew) return;
    switch (cue->mKind) {
    case 0:
    case 1: AtatFoot(atat, cue); break;
    }
}

const u32 kFootSounds[2] = {0x16B, 0x16A};
const f32 kFootDistance[1] = {1000.0f};

void AtatFoot(ObjAtat* atat, AnimCue* cue) {
    Placement place;
    f32 height, water;
    const s32 foot = fn_8004F5DC(static_cast<const f32*>(cue->mData)[0]);
    ModelBonePlace(&place, atat->mModel, &atat->mPlace, kAtatFootBones[foot]);
    bool wet = HeightGroundAndWater(place.mPos.x, place.mPos.z, &height, &water, nullptr, nullptr);
    if (wet && height >= water) wet = false;
    switch (cue->mKind) {
    case 0:
        atat->mFeet.mDown[foot] = 1;
        atat->mFeet.mGround[foot] = wet ? 2 : 1;
        if (atat->mFeet.mGround[foot] == 1)
            fn_7FD4ED5C(&place, 2, kFootSounds, kFootDistance);
        else
            fn_7FD512F8(0x16C, &place, 0);
        if (atat->xdc_ && !atat->mHeld && (Random() & 3) == 0) {
            f32 y;
            Color color;
            Placement mark = place;
            PlacementAim(&mark, &gGame.x1d4_.mAxis.y, kAxisY);
            if (HeightGround(&y, nullptr, mark.mPos.x, mark.mPos.z)) mark.mPos.y = y - 0.01f;
            color.r = color.g = color.b = 255;
            color.a = 180 - (Random() & 63);
            const f32 halfLength = 7.0f + 0.5f * RandomFloat();
            MarkAdd(kMarkAtat, kMarkFades, &mark, &color, nullptr, 0, 7.0f + 0.5f * RandomFloat(), halfLength, 15.0f);
        }
        break;
    case 1:
        atat->mFeet.mDown[foot] = 0;
        atat->mFeet.mGround[foot] = 0;
        fn_7FD512F8(0x16D, &place, 0);
        break;
    }
}

void AtatLineLands(ObjAtat* atat, const Vec3* from, const Vec3* way, bool water, f32) {
    Vec3 dir;
    Color color;
    const f32 length = fn_7FC90DE4(&dir, way);
    s32 count = static_cast<s32>(FClamp(3.0f * length, 15.0f, 30.0f));
    if (!water) {
        HeightColorAt(&color, from);
        for (; count > 0; count--) {
            Vec3 at, speed, push;
            VecAddScaled(&at, from, way, RandomFloat());
            if (atat->mFall != 0) VecAddScaled(&at, &at, &gGame.x1d4_.mAxis.y, RandomFloatRange(2.0f, 8.0f));
            VecScale(&speed, &gGame.x1d4_.mAxis.y, RandomFloatRange(10.0f, 14.0f));
            fn_7FC90F94(&speed, &speed, &dir, RandomFloatRange(30.0f, 60.0f));
            VecScale(&push, &lbl_7FDCA058, RandomFloatRange(9.0f, 12.0f));
            RandomDirectionNear(&push, &push, 20.0f);
            SmokeAddColored(&at, &speed, &push, 12, &color, 3.0f, 4.0f, RandomFloatUpTo(7.0f), RandomFloatRange(2.0f, 4.0f), 8.0f,
                            0.0f);
        }
    } else {
        Placement place;
        Vec3 first, last;
        place.mAxis.z = dir;
        place.mAxis.y = gGame.x1d4_.mAxis.y;
        fn_7FC8FC40(&place.mAxis.x, &place.mAxis.y, &place.mAxis.z);
        VecAddScaled(&place.mPos, from, way, 0.5f);
        PlacementSquareAround(&place, kAxisY);
        VecSet(&first, 0.1f, RandomFloatRange(30.0f, 50.0f), 1.2f * length);
        VecSet(&last, 2.0f, RandomFloatRange(60.0f, 150.0f), 2.5f * length);
        ColorBlend(&color, &lbl_80094E80[0], &lbl_80094E80[1], RandomFloat());
        const f32 seconds = RandomFloatRange(0.5f, 1.0f);
        WaterSplashAdd(&place, kNoObject, &first, &last, &color, seconds, seconds * RandomFloatUpTo(0.4f), 0.5f * seconds, 0.0f);
        VecSet(&first, 0.2f * length, 0.1f, 0.2f * length);
        VecScale(&last, &first, RandomFloatRange(1.0f, 2.0f));
        WaterRippleAdd(&place, kNoObject, &first, &last, &color, RandomFloatRange(0.6f, 1.0f), 0.0f, 0.4f, RandomFloatUpTo(0.4f));
        for (count = 40; count > 0; count--) {
            Vec3 at, speed, push;
            VecAddScaled(&at, from, way, RandomFloat());
            VecScale(&speed, &gGame.x1d4_.mAxis.y, RandomFloatRange(160.0f, 220.0f));
            fn_7FC90F94(&speed, &speed, &dir, RandomFloatRange(5.0f, 10.0f));
            VecScale(&push, &lbl_7FDCA058, RandomFloatRange(150.0f, 160.0f));
            SmokeAddColored(&at, &speed, &push, 12, &color, 0.3f, 1.0f, RandomFloatUpTo(7.0f), RandomFloatRange(1.0f, 1.8f), 30.0f,
                            RandomFloatUpTo(0.13333334f));
        }
    }
}

void AtatPartsLand(ObjAtat* atat, bool all) {
    Mtx34 world, bone;
    const AtatSpot* spots;
    switch (atat->mFall) {
    case 0: spots = kAtatSpots0; break;
    case 1: spots = kAtatSpots1; break;
    case 2: spots = kAtatSpots2; break;
    default: return;
    }
    PlacementMatrix(&atat->mPlace, &world);
    for (s32 i = 0; spots[i].mBone >= 0; i++) {
        if (atat->mSpots[i]) continue;
        Vec3 at;
        f32 water, height;
        Vec3 way, other;
        fn_7FC90610(&bone, &world, ModelBoneInModel(atat->mModel, spots[i].mBone, nullptr));
        fn_7FC8F9F0(&at, &bone, &spots[i].mPos);
        if (!HeightGroundAndWater(at.x, at.z, &height, &water, nullptr, nullptr)) return;
        const bool wet = water > height;
        const f32 top = water > height ? water : height;
        if (at.y <= top || all) {
            atat->mSpots[i] = 1;
            if (spots[i].mFrom != -1) {
                fn_7FC8F9F0(&other, &bone, &spots[spots[i].mFrom].mPos);
                VecSub(&way, &at, &other);
                AtatLineLands(atat, &other, &way, wet, top);
            }
            if (spots[i].mTo != -1) {
                fn_7FC8F9F0(&way, &bone, &spots[spots[i].mTo].mPos);
                VecSub(&way, &way, &at);
                AtatLineLands(atat, &at, &way, wet, top);
            }
        }
    }
}

void AtatStateWalk(ObjAtat* atat) {
    if (!atat->mHeld && atat->mStep != ObjAtat::kStopping &&
        (!atat->mWaits || (atat->mWaits && atat->mStep == ObjAtat::kStarting))) {
        if (!IsApart(atat)) AiMoveUpdate(&atat->mMoving, gObjectDelta);
        StandOnGround(atat);
    }
    MOVE_OF(move, atat->mWalk);
    const f32 length = fn_7FC90A9C(&move);
    if (length > 0.0f) SetTrackSpeed(atat->mWalk, atat->mPlace.x3c_ / length);
}

void AtatStateStop(ObjAtat* atat) {
    if (!IsApart(atat)) AiMoveUpdate(&atat->mMoving, gObjectDelta);
    StandOnGround(atat);
}

void AtatStateStart(ObjAtat* atat) {
    if (!IsApart(atat)) AiMoveUpdate(&atat->mMoving, gObjectDelta);
    StandOnGround(atat);
    MOVE_OF(move, atat->mStop);
    const f32 length = fn_7FC90A9C(&move);
    if (length > 0.0f) SetTrackSpeed(atat->mStop, atat->mPlace.x3c_ / length);
    if (!atat->mWaits && atat->mStep == ObjAtat::kGoing) atat->mState = lbl_7FDD57C8;
}

void AtatStateFall(ObjAtat* atat) {
    if (!atat->mFallen) {
        const Vec3 move = atat->mAnims->mMove;
        atat->mPlace.x30_ = move;
        atat->mPlace.x3c_ = fn_7FC90A9C(&atat->mPlace.x30_);
        VecAddScaled(&atat->mPlace.mPos, &atat->mPlace.mPos, &atat->mPlace.mAxis.z, atat->mPlace.x3c_ * gObjectDelta);
        StandOnGround(atat);
    } else {
        VecZero(&atat->mPlace.x30_);
        atat->mPlace.x3c_ = 0.0f;
    }
    AtatPartsLand(atat, false);
    if (atat->mDeath && !atat->mLanded) {
        f32 end;
        switch (atat->mFall) {
        case 0: end = 0.83f; break;
        case 1: end = 0.8f; break;
        case 2: end = 0.85f; break;
        default: end = 1.0f; break;
        }
        if (atat->mDeath->mPart >= end) {
            atat->mLanded = 1;
            AtatPartsLand(atat, true);
        }
    }
}

void AtatUpdate(ObjAtat* atat) {
    bool hidden = true;
    if (atat->xdc_ && !(atat->mDistance > 2400.0f)) hidden = false;
    atat->mHidden = hidden;
    if (fn_8004DD64(&atat->mState)) atat->mState.Call(atat);
    if (!atat->mFalling) {
        AiObjectUpdate(atat);
        GlideUpdate(&atat->mRecoil, gObjectDelta);
        AnimHandlerSetFloat(atat->mAnims, 0x20, atat->mRecoil.GetValue());
        const LevelWalker* const record = reinterpret_cast<const LevelWalker*>(atat->mRecord);
        if (record->mFrameScript)
            ScriptRun(reinterpret_cast<void*>(record->mFrameScript + u32(record)), false, const_cast<LevelObject*>(atat->mRecord),
                      const_cast<LevelObject*>(atat->mRecord));
        if (atat->mWaits && atat->mStep == ObjAtat::kGoing && AtatWaitIsOver(atat)) AtatGo(atat, true);
    }
    if (!atat->mFallen) {
        if (!atat->mHidden) {
            AnimHandlerUpdate(atat->mAnims, gObjectDelta + atat->mOwed - atat->mAhead);
            atat->mOwed = atat->mAhead = RandomFloatRange(0.0f, 0.15f);
        } else {
            atat->mOwed += gObjectDelta;
            while (atat->mOwed >= 0.5f) {
                AnimHandlerUpdate(atat->mAnims, 0.5f);
                atat->mOwed -= 0.5f;
                atat->mHidden = 0;
            }
        }
    }
    if (!IsApart(atat) && !atat->mFalling) {
        AtatHitsUpdate(&atat->mHits, gObjectDelta);
        AtatAim(atat);
    }
    if (!atat->mHidden) ModelPoseFor(atat, atat->mModel);
    RaysMoveObject(atat, atat->mRays);
    AtatFeetClear(&atat->mFeet);
    if (!atat->mFalling && gGame.mMission == 7 && gGame.mMissionPart == 0) GlowLightsUpdate(&atat->mLights, atat);
}

void AtatUpdateAsleep(ObjAtat* atat) {
    atat->mPlace.x30_.y = 0.0f;
    atat->mPlace.x3c_ = fn_7FC90A9C(&atat->mPlace.x30_);
    atat->mTable->Update(atat);
}

bool AtatX44(ObjAtat*) { return true; }

s32 AtatSceneCue(ObjAtat* atat, u32, s32 cue, u32, f32) {
    switch (cue) {
    case 0xFFFF:                    // fires
        atat->mGun.mFireAsleep = 1;
        atat->mGun.mFireWait = 0.0f;
        break;
    }
    return 0;
}

void AtatWait(ObjAtat* atat, const LevelObject* event) {
    if (fn_8004DD94(&atat->mState, &lbl_7FDD57D4)) return;
    const LevelEventWalk* const wait = reinterpret_cast<const LevelEventWalk*>(event);
    atat->mWait = wait;
    if (0.0f == (atat->mWaitLeft = wait->mSeconds)) atat->mWaitLeft = kFar;
    atat->mWaitSpeed = StopMoving(&atat->mMoving, 3.0f);
    atat->mWaitScript = 0;
    AtatGo(atat, false);
}

bool AtatWaitIsOver(ObjAtat* atat) {
    if (!atat->mWaitScript && atat->mWait->mScript) {
        ScriptRun(reinterpret_cast<void*>(atat->mWait->mScript + u32(atat->mWait)), true, const_cast<LevelObject*>(atat->mRecord),
                  const_cast<LevelObject*>(atat->mRecord));
        atat->mWaitScript = 1;
    }
    bool over = false;
    if ((atat->mWaitLeft -= gObjectDelta) <= 0.0f) {
        atat->mWaitLeft = 0.0f;
        over = true;
    }
    const LevelEventWalk* const wait = atat->mWait;
    if (wait->mUntilHits && atat->mHits.mMany) over = true;
    s32 number = StateNumber(wait->mUntilFlag);
    if (number >= 0 && TestFlag(number)) over = true;
    number = StateNumber(wait->mUntilCounter);
    if (number >= 0 && lbl_7FDE82A4[number & 0x7F] >= wait->mUntilLeast) over = true;
    const s32 first = StateNumber(wait->mFirst);
    if (first >= 0) {
        const s32 second = StateNumber(wait->mSecond);
        if (second >= 0) {
            const s32 a = lbl_7FDE82A4[first & 0x7F];
            const s32 b = lbl_7FDE82A4[second & 0x7F];
            switch (wait->mTest) {
            case 0: if (a == b) over = true; break;
            case 1: if (a != b) over = true; break;
            case 2: if (a > b) over = true; break;
            case 3: if (a >= b) over = true; break;
            case 4: if (a < b) over = true; break;
            case 5: if (a <= b) over = true; break;
            }
        }
    }
    return over;
}

void AtatHitsUpdate(WalkerHits* hits, f32 dt) {
    if (hits->mLeft > 0.0f) {
        if ((hits->mLeft -= dt) <= 0.0f) {
            hits->mLeft = 0.0f;
            hits->mMany = false;
            hits->mCount = 0;
        }
    }
    if (hits->mCount >= WalkerHits::kMany) hits->mMany = true;
}

void AtatHitsForget(WalkerHits* hits) {
    hits->mLeft = 0.0f;
    hits->mCount = 0;
    hits->mMany = false;
}

WalkerHits* AtatHitsInit(WalkerHits* hits) {
    hits->mLast = 0.0f;
    hits->mLeft = 0.0f;
    hits->mCount = 0;
    hits->mMany = false;
    return hits;
}

void AtatFeetClear(AtatFeet* feet) { feet->mDown[0] = feet->mDown[1] = feet->mDown[2] = feet->mDown[3] = 0; }

static inline ObjAtat* LightsOwner(GlowLights* lights) {
    return reinterpret_cast<ObjAtat*>(reinterpret_cast<u8*>(lights) - 0x1A0);
}

const u32* AtatLightsBones(GlowLights* lights, u32 group) { return AtatGlowBones(LightsOwner(lights), group); }

const GlowGroup* AtatLightsGroups(GlowLights* lights, u32* count) { return AtatGlowGroups(LightsOwner(lights), count); }
