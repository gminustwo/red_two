#include "Game/Atst.hpp"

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
#include "Game/Flock.hpp"
#include "Game/Game.hpp"
#include "Game/GroundMarks.hpp"
#include "Game/HitSparks.hpp"
#include "Game/Level.hpp"
#include "Game/NewObject.hpp"
#include "Game/ObjectRegistry.hpp"
#include "Game/RayTests.hpp"
#include "Game/Script.hpp"
#include "Game/Smoke.hpp"
#include "Game/Sounds.hpp"
#include "Game/WalkerParts.hpp"
#include "System/Heap.hpp"
#include "System/Random.hpp"

#ifndef __MWERKS__              // operator new is MemNew, which may return null
void* operator new(unsigned long size) { return MemNew(size); }
#endif

extern const u32 lbl_7FDD59EC[];                    // the table of virtual functions

typedef WalkerState<ObjAtst> AtstState;
extern const AtstState lbl_7FDD593C;                // AtstStateWalk, where it begins
extern const AtstState lbl_7FDD5948;                // AtstStateWalk
extern const AtstState lbl_7FDD5954;                // AtstStateGo
extern const AtstState lbl_7FDD5960;                // AtstStateStand
extern const AtstState lbl_800619E0;                // none

extern const char* const kAtstAnimNames[kNumAtstAnims];
extern const s32 kAtstFootBones[2];
extern const Color kAtstBurnColor;                  // black, 200 of 255

enum { kDrawMirrored = kDrawMode3 | kDrawLowDetail | kDrawNoShadow | 2 };     // a guess
enum { kHeadPart = 0x12, kMiddleBone = 0x23, kBarrelBone0 = 0x27, kBarrelBone1 = 0x26, kHeadBone = 0x28 };
const f32 kFar = 1e37f;

AnimId gAtstAnims[kNumAtstAnims];

#define AtstFace(object) reinterpret_cast<ObjAtstFace*>(object)

static inline void Silence(AnimTrack* track) { track->mOnEvent = nullptr; }

s32 gAtstAnimSet;

bool AtstLoad(LevelObject*) {
    gAtstAnimSet = AnimSetNew("ATST", kNumAtstAnims);
    for (s32 i = 0; i < kNumAtstAnims; i++) {
        u32 size;
        const void* file = LevelFindAnimation(kAtstAnimNames[i], &size);
        gAtstAnims[i] = AnimSetAdd(gAtstAnimSet, static_cast<const AnimFile*>(file), size);
    }
    return true;
}

void AtstUnload() {
    AnimSetClear(gAtstAnimSet);
    AnimSetDelete(gAtstAnimSet);
}

struct AtstMade : WalkerHits {
    AtstMade() { AtstHitsInit(this); }
};

// An AT-ST as its constructor sees it.
struct NewAtst : NewMoving, TurnSound {     // the sound is a base class: it comes before the table
    TABLE(NewAtst)
    u8 x1a0_[0x1B0];
    AtstMade mHits;                 // +0x350
    u8 x360_[0xC];

    NewAtst() { SET_TABLE(lbl_7FDD59EC); }
};
CHECK_SIZEOF(NewAtst, sizeof(ObjAtst));

WObject* AtstNew() {
    NewAtst* const atst = new NewAtst;
    return reinterpret_cast<WObject*>(atst);
}

void AtstDestroy(ObjAtst* atst) {
    if (atst->mFalling) LevelObjectSleep(const_cast<LevelObject*>(atst->mRecord), atst, &atst->mPlace);
    AnimHandlerStop(atst->mAnims, 0);
    AnimHandlerDelete(atst->mAnims, 1);
    fn_7FD4E02C(&atst->mHeadSound);
    RaysRemoveObject(atst->mRays);
    AiMoveDestroy(&atst->mMoving);
    AiObjectDestroy(atst);
    ModelDelete(atst->mModel);
    DeleteObject(atst);
}

static inline AnimHandler* NewAnims(ObjAtst* atst) { return new AnimHandler(atst, 3, 1, atst->mModel); }

static inline f32 ShotSpeedOf(s32 weapon) {
    const WeaponData* const data = fn_7FC69078(weapon);
    return data->mSpeed;
}

static inline void PlayWalk(ObjAtst* atst) {
    const AnimId anim = atst->mAnim;
    atst->mWalk = AnimPlay(atst->mAnims, 0, anim, anim, AtstOnAnimEvent, 0.0476f * RandomUpTo(20));
}

// A level can have it as a wreck from the start; its record has the animation it fell with then.
bool AtstInit(ObjAtst* atst, const LevelObject* record) {
    const bool wreck = (record->mFlags & 0x80000) != 0;
    AiObjectAddKinds(atst, record, 1, 0, 2, wreck);
    WObjectAddKind(atst, 8);
    WObjectAddKind(atst, 9);
    WObjectAddKind(atst, 0x29);
    WObjectAddKind(atst, 0x22);
    WObjectAddKind(atst, 0x34);
    WObjectAddKind(atst, RangeKind(record->mFlags));
    PlacementReset(&atst->mPlace);
    atst->mModel = ModelNew(record->mModel, 3);
    atst->mAnims = NewAnims(atst);
    atst->mAnims->mCrowded = 1.0f;
    atst->mAnims->mWanted = 3;
    AiObjectInit(atst, atst, record);
    if (!wreck) {
        AiMoveInit(&atst->mMoving, atst, record);
        AiGunInit(&atst->mGun, atst, -1, record, 0);
        atst->mGun.mFire = reinterpret_cast<AiGunFire>(AtstFire);
        AiObjectAddGun(atst, &atst->mGun);
        atst->mBarrel = 0;
        GlideStart(&atst->mPitch, 0.0f, 0.0f, 1.0f, 0, nullptr);
        GlideStart(&atst->mYaw, 0.0f, 0.0f, 1.0f, 0, nullptr);
        TurnStartAtSpeed(&atst->mAim, &lbl_7FDCA04C, &lbl_7FDCA04C, 120.0f);
    } else {
        AiMoveInit(&atst->mMoving, atst, nullptr);
    }
    if (!wreck) {
        atst->mAnim = gAtstAnims[kAtstWalk];
        PlayWalk(atst);
        atst->mStop = nullptr;
        atst->mDeath = nullptr;
        atst->mFalling = 0;
        atst->mFallen = 0;
        atst->mLies = 0;
        atst->mAnims->mOnCue = AtstOnAnimCue;
        atst->mState = lbl_7FDD593C;
    } else {
        atst->mAnim = reinterpret_cast<const LevelWalker*>(record)->mFall;
        atst->mStop = nullptr;
        atst->mWalk = nullptr;
        atst->mDeath = AnimPlay(atst->mAnims, 0, atst->mAnim, atst->mAnim, nullptr, 1.0f);
        AnimHandlerUpdate(atst->mAnims, 0.0f);
        atst->mFalling = 1;
        atst->mFallen = 1;
        atst->mLies = 1;
        atst->mState = lbl_800619E0;
        ModelSetCallback(atst->mModel, 1, 0, reinterpret_cast<ModelCallback>(AtstOnModelPart));
    }
    atst->mFlags |= 0x10000;
    atst->mOwed = 0.0f;
    atst->mHidden = 0;
    atst->mFeet.mDown[0] = atst->mFeet.mDown[1] = 0;
    atst->mFeet.mGround[0] = atst->mFeet.mGround[1] = -1;
    atst->mInWater = 0;
    atst->mWaits = 0;
    atst->mWaitLeft = 0.0f;
    ModelPoseFor(atst, atst->mModel);
    atst->mGun.mShotSpeed = ShotSpeedOf(0xE);
    atst->mRays = RaysAddObject(atst);
    ModelSetShadow(atst->mModel, 0, kShadowDetailed | kShadowShared);
    ModelSetReflects(atst->mModel);
    return true;
}

ObjAtst* AtstDelete(ObjAtst* atst, s16 how) {
    if (atst) {
        SetTable(atst, 0x80, lbl_7FDD59EC);
        CloseMoving(reinterpret_cast<AiMovingObject*>(atst));
        if (how > 0) WObjectFree(atst);
    }
    return atst;
}

s32 AtstOnModelPart(void* user, ModelDrawPart* part) { return AtstModelPart(user, part); }

s32 AtstModelPart(void*, ModelDrawPart* part) {
    if (part->x10_ == kHeadPart) {
        fn_7FC907F8(reinterpret_cast<Mtx34*>(part->x0c_), 0.0f, -10000.0f, 0.0f);
        return 1;
    }
    return 0;
}

s32 AtstOnAnimEvent(AnimTrack* track, AnimEvent* event) {
    ObjAtst* const atst = static_cast<ObjAtst*>(event->mObject);
    return AtstAnimEvent(atst, track, event);
}

s32 AtstAnimEvent(ObjAtst* atst, AnimTrack* track, const AnimEvent*) {
    if (track == atst->mWalk) {
        atst->mWalk = nullptr;
    } else if (track == atst->mDeath) {
        atst->mDeath = nullptr;
        atst->mLies = 1;
    }
    return 1;
}

void AtstOnAnimCue(AnimCue* cue) { AtstAnimCue(static_cast<ObjAtst*>(cue->mObject), cue); }

void AtstAnimCue(ObjAtst* atst, AnimCue* cue) {
    if (atst->mFlags & 0x10) return;
    switch (cue->mKind) {
    case 0:
    case 1: AtstFoot(atst, cue); break;
    }
}

void AtstDraw(ObjAtst* atst, s32 pass) {
    Mtx34 m;
    PlacementMatrix(&atst->mPlace, &m);
    switch (pass) {
    case 0:
        ModelShadow(atst->mModel, &m, atst->xdc_, 0.575f);
        ModelReflect(atst->mModel, &m);
        break;
    case 1: atst->xdc_ = ModelDraw(atst->mModel, 0, &m, 0, 0.0f); break;
    case 5: ModelDraw(atst->mModel, 0, &m, kDrawMirrored, 0.0f); break;
    }
}

void AtstFire(ObjAtst* atst, AiGun* gun) {
    if (atst->mFalling) return;
    Placement place;
    const s32 bone = atst->mBarrel ? kBarrelBone1 : kBarrelBone0;
    ModelBonePlace(&place, atst->mModel, &atst->mPlace, bone);
    atst->mBarrel ^= 1;
    const WeaponData* const data = fn_7FC69078(0xE);
    WeaponFlash(GetId(atst), bone, 1, data);
    WeaponFire(&place, 1, data, atst->mId, gun->mOrdered == 0, atst->mPlace.x3c_);
    fn_7FD512F8(0x161, &place, 0);
    if (gun->mOrdered < 1) AiGunOrder(gun, 0.1f);
}

void AtstHitSound(ObjAtst*, const HitInfo* hit) { fn_7FD50AFC(hit); }

void AtstDeathSound(ObjAtst* atst, const HitInfo*) { fn_7FD50CF8(&atst->mPlace, 0x162, 0xFFFF); }

void AtstFoot(ObjAtst* atst, AnimCue* cue) {
    Placement place;
    f32 height, water;
    const s32 foot = fn_8004F5DC(static_cast<const f32*>(cue->mData)[0]);
    ModelBonePlace(&place, atst->mModel, &atst->mPlace, kAtstFootBones[foot]);
    bool wet = HeightGroundAndWater(place.mPos.x, place.mPos.z, &height, &water, nullptr, nullptr);
    if (wet && height >= water) wet = false;
    switch (cue->mKind) {
    case 0:
        atst->mFeet.mDown[foot] = 1;
        atst->mFeet.mGround[foot] = wet ? 2 : 1;
        fn_7FD512F8(atst->mFeet.mGround[foot] == 2 ? 0x160 : 0x15F, &place, 0);
        if (atst->xdc_ && (Random() & 1)) {
            f32 y;
            Color color;
            Placement mark = place;
            PlacementAim(&mark, &gGame.x1d4_.mAxis.y, kAxisY);
            VecAdd(&mark.mPos, &mark.mPos, &mark.mAxis.z);
            if (HeightGround(&y, nullptr, mark.mPos.x, mark.mPos.z)) mark.mPos.y = y - 0.01f;
            color.r = color.g = color.b = 255;
            color.a = 255 - (Random() & 63);
            const f32 halfLength = 1.15f + 0.1f * RandomFloat();
            MarkAdd(kMarkAtst, kMarkFades, &mark, &color, nullptr, 0, 3.15f + 0.3f * RandomFloat(), halfLength, 12.5f);
        }
        break;
    case 1:
        atst->mFeet.mDown[foot] = 0;
        atst->mFeet.mGround[foot] = 0;
        break;
    }
}

void AtstXa4(ObjAtst*, const HitInfo*) {}
void AtstXa8(ObjAtst*, const HitInfo*) {}

s32 AtstFindPoint(ObjAtst* atst, const Vec3*, const Vec3*) {
    if (atst->mFalling) return -1;
    return 0;
}

bool AtstGetPoint(ObjAtst* atst, s32 which, Vec3* out) {
    if (which != -1) {
        Mtx34 m;
        const Mtx34* const bone = ModelBoneInModel(atst->mModel, kMiddleBone, nullptr);
        PlacementMatrix(&atst->mPlace, &m);
        fn_7FC90610(&m, &m, bone);
        VecSet(out, m.m[0][3], m.m[1][3], m.m[2][3]);
        return true;
    }
    return false;
}

bool AtstDestroyed(ObjAtst* atst, const HitInfo*) {
    const f32 radius = atst->mTable->GetSphere(atst)->mRadius;
    fn_7FC7C910(kNoObject, &atst->mPlace.mPos, 20, 40, true, false, 0.5f * radius, 1.5f * radius, 1.5f * radius, 4.0f * radius,
                0.8f);
    return false;
}

void AtstHitEffect(ObjAtst* atst, const HitInfo* hit) {
    if (hit && hit->mWhere) {
        if (!hit->mWhere) return;
        Placement place;
        Vec3 way;
        HIT_WAY(way, hit);
        PlacementAlong(&place, &way, &atst->mPlace);
        PlacementRotateAxis(&place, kAxisX, RandomFloatRange(-5.0f, 5.0f));
        PlacementRotateAxis(&place, kAxisZ, RandomFloatRange(-5.0f, 5.0f));
        place.mPos = hit->mWhere->mSpot;
        HitSparksStart(&place, kNoObject, 0.1f, 10.0f, 25.0f, 0.2f, 20.0f);
        ExplosionAdd(&hit->mWhere->mSpot, true, true, 1.0f, 0.0f, 8.0f);
        fn_7FD50AFC(hit);
        if (RandomUpTo(100) < 20) {
            VecSub(&way, &gObjectCamera->mPlace.mPos, &place.mPos);
            fn_7FC90D50(&way);
            PlacementAlong(&place, &way, &atst->mPlace);
            place.mPos = hit->mWhere->mSpot;
            DebrisThrow(&place, RandomRange(1, 2), 10000.0f, 0.5f, 1.0f, 20.0f, 100.0f, 50.0f, 1.0f, 0.5f);
        }
    }
}

static inline void SetGray(Color* color, u8 gray) { color->r = color->g = color->b = gray; }

static inline void MarkLost(LevelWalker* record) {
    if (!(record->mFlags & 0x10000)) record->mFlags |= 0x80000;
}

s32 AtstDamage(ObjAtst* atst, HitInfo* hit) {
    s32 left;
    if (atst->mHealth > 0)
        left = ObjectDamage(atst, hit);
    else
        left = -1;
    AtstHitEffect(atst, hit);
    if (hit->mShooter == gCraftManager.GetCraft()->GetId()) HitsAdd(&atst->mHits);
    if (!atst->mFalling && left == 0) {
        if (atst->mMoving.mState->x0c_ == 1) {
            FlockRemove(atst->mMoving.mState->mFlock, atst);
            atst->mMoving.mState->mFlock = nullptr;
        }
        AiObjectRemoveKinds(atst);
        fn_7FD4E02C(&atst->mHeadSound);
        if (WObjectIs(atst, 0x31))
            ChangeKind(atst, 0x31, 0x32);
        else if (WObjectIs(atst, 0x32))
            ChangeKind(atst, 0x32, 0x33);
        atst->mFlags |= 0x100000;
        atst->mState = lbl_800619E0;
        Placement head;
        ModelBonePlace(&head, atst->mModel, &atst->mPlace, kHeadBone);
        atst->mFalling = 1;
        const s32 chance = RandomUpTo(100);
        if (chance < 35) {          // nothing is left of it
            ObjectSphere sphere;
            atst->mTable->FindSphere(atst, &sphere);
            Placement place = atst->mPlace;
            place.mPos = head.mPos;
            Vec3 from, to;
            VecSet(&from, 0.1f * sphere.mRadius, 0.1f * sphere.mRadius, 0.1f * sphere.mRadius);
            VecSet(&to, 0.6f * sphere.mRadius, 0.6f * sphere.mRadius, 0.6f * sphere.mRadius);
            BlastWaveAddFire(&place, kNoObject, kBlastSphere, &from, &to, nullptr, 0, true, 0.15f, 0.0f, 0.0f, 0.0f);
            fn_7FC7C910(kNoObject, &sphere.mCenter, 7, 10, true, true, 1.0f, 0.5f * sphere.mRadius, 20.0f, 10.0f, 1.2f);
            Vec3 at, speed, way, pull;
            VecSet(&pull, 0.0f, -150.0f, 0.0f);
            for (s32 i = RandomRange(120, 140); i >= 0; i--) {
                RandomDirection(&way);
                VecAddScaled(&at, &place.mPos, &way, RandomFloatRange(0.5f, 1.5f));
                RandomDirection(&speed);
                VecScale(&speed, &speed, RandomFloatRange(80.0f, 110.0f));
                left = RandomUpTo(6);           // used for the model here
                DebrisAdd(&at, &speed, &pull, left, RandomFloatRange(1.0f, 3.0f), RandomFloatRange(0.6f, 1.2f));
            }
            f32 height, water;
            if (hit && hit->mWhere &&
                HeightGroundAndWater(atst->mPlace.mPos.x, atst->mPlace.mPos.z, &height, &water, nullptr, nullptr)) {
                PlacementAlong(&place, &hit->mWhere->mNormal, nullptr);
                place.mPos = atst->mPlace.mPos;
                height = 7.0f + 0.2f * RandomUpTo(10);
                water = 7.0f + 0.2f * RandomUpTo(10);
                MarkAdd(kMarkExplosion, kMarkFades, &place, &kAtstBurnColor, nullptr, 0, height, water, 30.0f);
            }
            AtstFace(atst)->DeathSound(hit);
            RecordOf(atst)->mFlags |= 0x200000;
            MarkLost(RecordOf(atst));
            LevelObjectAwake(const_cast<LevelObject*>(atst->mRecord), atst, 0.0f);
            ObjectDelete(atst);
            return 0;
        }
        ModelSetCallback(atst->mModel, 1, 0, reinterpret_cast<ModelCallback>(AtstOnModelPart));
        ExplosionAdd(&head.mPos, true, true, 18.0f, 0.0f, 1.0f);
        fn_7FC7C910(kNoObject, &head.mPos, 7, 10, true, true, 2.0f, 3.0f, 12.0f, 4.0f, 1.2f);
        fn_7FD512F8(0x162, &atst->mPlace, 0);
        fn_7FD512F8(atst->mInWater ? 0x165 : 0x164, &atst->mPlace, 0);
        if (chance > 80) {
            SmokeParams smoke;
            smoke.mPriority = 0;
            smoke.mRate = 10.0f;
            smoke.mRateRandom = 0.1f;
            smoke.mRateLoss = 0.8f;
            smoke.mRateLossRandom = 0.2f;
            smoke.mCount = 40;
            smoke.mLife = 0.1f;
            smoke.mLifeRandom = 0.1f;
            smoke.mSpeed = 10.0f;
            smoke.mSpeedRandom = 0.2f;
            smoke.mSize = 5.0f;
            smoke.mSizeRandom = 0.2f;
            smoke.mSize2 = 6.0f;
            smoke.mSize2Random = 0.2f;
            smoke.mAngleFrom = 0.0f;
            smoke.mAngleTo = 10.0f;
            smoke.mRingFrom = 0.0f;
            smoke.mRingTo = 0.3f;
            SetGray(&smoke.mColors[0], 0);
            smoke.mColors[0].a = 180;
            SetGray(&smoke.mColors[1], 64);
            smoke.mColors[0].a = 140;               // the second color's a stays unset
            *reinterpret_cast<u32*>(&smoke.mExtra) = 0;
            smoke.mExtra2 = smoke.mExtra3 = 0;
            smoke.mRunFor = 0.5f;
            smoke.mAlongZ = false;
            smoke.mIsLocal = false;
            smoke.mWindy = false;
            smoke.mLimited = false;
            Placement place;
            PlacementReset(&place);
            place.mPos.y = -1.0f;
            SmokeStart(&smoke, &place, atst->mId, kHeadBone);
        }
        AtstFall(atst, kAtstFallHead);
        MarkLost(RecordOf(atst));
        LevelObjectAwake(const_cast<LevelObject*>(atst->mRecord), atst, 0.0f);
        return left;
    }
    AtstFace(atst)->xa4_(hit);
    AtstFace(atst)->HitSound(hit);
    return -1;
}

void AtstFall(ObjAtst* atst, s32 anim) {
    const AnimId id = gAtstAnims[anim];
    if (atst->mWalk) {
        Silence(atst->mWalk);
        AnimTrackSetEnds(atst->mWalk, true);
    }
    if (atst->mStop) {
        Silence(atst->mStop);
        AnimTrackSetEnds(atst->mStop, true);
    }
    atst->mDeath = AnimBlend(atst->mAnims, 0, atst->mAnim, id, id, true, AtstOnAnimEvent, 0.0f, 1.0f, 0.5f, 0.5f, 0.0f);
    atst->mAnim = id;
    RecordOf(atst)->mFall = id;
}

void AtstAim(ObjAtst* atst) {
    Placement targetPlace;
    Vec3 dir;
    f32 pitch, yaw;
    GlideUpdate(&atst->mPitch, gObjectDelta);
    GlideUpdate(&atst->mYaw, gObjectDelta);
    TurnUpdate(&atst->mAim, gObjectDelta);
    WObject* target;
    if (atst->mGun.mTarget.mObject != kNoObject && (target = ObjectById(atst->mGun.mTarget.mObject)) != nullptr) {
        Mtx34 toHead;
        Placement place;
        Vec3 middle, way, at;
        ModelBonePlace(&place, atst->mModel, &atst->mPlace, kHeadBone);
        PlacementMatrix(&place, &toHead);
        fn_7FC904DC(&toHead, &toHead);
        ModelBonePlace(&place, atst->mModel, &atst->mPlace, kBarrelBone0);
        middle = place.mPos;
        ModelBonePos(&way, atst->mModel, &atst->mPlace, kBarrelBone1);
        VecSub(&way, &way, &middle);
        VecAddScaled(&middle, &middle, &way, 0.5f);
        place.mPos = middle;
        targetPlace = target->mPlace;
        const s32 which = target->mTable->FindPoint(target, &place.mPos, &place.mAxis.z);
        target->mTable->GetPoint(target, which, &targetPlace.mPos);
        PlacementLead(&targetPlace, &place, &at, atst->mGun.mShotSpeed);
        fn_7FC8F9F0(&dir, &toHead, &at);
        AnglesOf(&dir, &pitch, &yaw);
        pitch += atst->mPitch.GetValue();
        yaw += atst->mYaw.GetValue();
        bool limited = false;
        if (pitch > 0.6981317f) {
            pitch = 0.6981317f;
            limited = true;
        } else if (pitch < -0.80285144f) {
            pitch = -0.80285144f;
            limited = true;
        }
        if (yaw > 1.3264502f) {
            yaw = 1.3264502f;
            limited = true;
        } else if (yaw < -1.3264502f) {
            yaw = -1.3264502f;
            limited = true;
        }
        fn_7FC9013C(&toHead, -pitch);
        fn_7FC90A00(&toHead, yaw);
        fn_7FC8FBEC(&way, &toHead, &lbl_7FDCA04C);
        TurnSetTo(&atst->mAim, &way);
        if (!limited) {
            PlacementMatrix(&place, &toHead);
            fn_7FC904DC(&toHead, &toHead);
            fn_7FC8F9F0(&middle, &toHead, &at);
            if (middle.z > 0.0f) {
                f32 pitch, yaw;
                AnglesOf(&middle, &pitch, &yaw);
                GlideStart(&atst->mPitch, atst->mPitch.GetValue(), pitch + atst->mPitch.GetValue(), 0.6f, kGlideLinear, nullptr);
                GlideStart(&atst->mYaw, atst->mYaw.GetValue(), yaw + atst->mYaw.GetValue(), 0.6f, kGlideLinear, nullptr);
            }
        } else {
            GlideStart(&atst->mPitch, atst->mPitch.GetValue(), 0.0f, 1.0f, kGlideLinear, nullptr);
            GlideStart(&atst->mYaw, atst->mYaw.GetValue(), 0.0f, 1.0f, kGlideLinear, nullptr);
        }
    } else {
        GlideStart(&atst->mPitch, atst->mPitch.GetValue(), 0.0f, 1.0f, kGlideLinear, nullptr);
        GlideStart(&atst->mYaw, atst->mYaw.GetValue(), 0.0f, 1.0f, kGlideLinear, nullptr);
        TurnSetTo(&atst->mAim, &lbl_7FDCA04C);
    }
    dir = atst->mAim.mValue;
    AnglesOf(&dir, &pitch, &yaw);
    AnimHandlerSetFloat(atst->mAnims, 4, -pitch);
    AnimHandlerSetFloat(atst->mAnims, 0, yaw);
    Placement head;
    ModelBonePlace(&head, atst->mModel, &atst->mPlace, kHeadBone);
    fn_7FD4E278(&atst->mHeadSound, 0x163, &head, pitch, yaw, 0.1f, 0.1f);
}

void AtstStateWalk(ObjAtst* atst) {
    if (!(atst->mFlags & kObjectAsleep)) AiMoveUpdate(&atst->mMoving, gObjectDelta);
    StandOnGround(atst);
    if (!atst->mFalling) {
        MOVE_OF(move, atst->mWalk);
        const f32 length = fn_7FC90A9C(&move);
        if (length > 0.0f && atst->mWalk) atst->mWalk->mSpeed = atst->mPlace.x3c_ / length;
    }
    if (atst->mFlags & kObjectAsleep) {         // a cutscene moves it
        if (fn_7FC8F99C(atst->mPlace.x3c_, 0.0f, 0.01f)) {
            if (atst->mAnim != gAtstAnims[kAtstStop]) {
                atst->mAnim = gAtstAnims[kAtstStop];
                atst->mWalk = AnimPlay(atst->mAnims, 0, atst->mAnim, atst->mAnim, nullptr, 1.0f);
            }
        } else if (atst->mAnim != gAtstAnims[kAtstWalk]) {
            atst->mAnim = gAtstAnims[kAtstWalk];
            atst->mWalk = AnimPlay(atst->mAnims, 0, atst->mAnim, atst->mAnim, AtstOnAnimEvent, 0.0f);
        }
    }
}

void AtstStateStand(ObjAtst* atst) {
    if (!(atst->mFlags & kObjectAsleep)) AiMoveUpdate(&atst->mMoving, gObjectDelta);
    StandOnGround(atst);
    if (!atst->mFalling) {
        const Vec3 move = atst->mAnims->mMove;
        const f32 length = fn_7FC90A9C(&move);
        if (length > 0.0f && atst->mWalk) atst->mWalk->mSpeed = atst->mPlace.x3c_ / length;
    }
    if (AtstWaitIsOver(atst)) AtstGo(atst);
}

void AtstStateGo(ObjAtst* atst) {
    if (!(atst->mFlags & kObjectAsleep)) AiMoveUpdate(&atst->mMoving, gObjectDelta);
    StandOnGround(atst);
    if (!atst->mFalling) {
        const Vec3 move = atst->mAnims->mMove;
        const f32 length = fn_7FC90A9C(&move);
        if (length > 0.0f && atst->mStop) atst->mStop->mSpeed = atst->mPlace.x3c_ / length;
    }
}

void AtstUpdate(ObjAtst* atst) {
    atst->mHidden = 0;
    if (!atst->xdc_ || atst->mDistance > 800.0f) atst->mHidden = 1;
    AiObjectUpdate(atst);
    if (!atst->mFalling) {
        if (fn_8004DD64(&atst->mState)) atst->mState.Call(atst);
    } else if (!atst->mFallen) {
        AiSeekerClear(&atst->mGun);
        AiSeekerForget(&atst->mGun);
    }
    if (!atst->mLies) {
        if (!atst->mHidden) {
            AnimHandlerUpdate(atst->mAnims, gObjectDelta + atst->mOwed);
            atst->mOwed = 0.0f;
        } else {                    // the farther away, the longer the steps
            f32 part = (atst->mDistance - 800.0f) / 400.0f;
            if (part > 1.0f || part < 0.0f) part = 1.0f;
            const f32 step = 0.033366703f + 0.4666333f * part;
            atst->mOwed += gObjectDelta;
            while (atst->mOwed >= step) {
                AnimHandlerUpdate(atst->mAnims, step);
                atst->mOwed -= step;
                atst->mHidden = 0;
            }
        }
    }
    if (!(atst->mFlags & kObjectAsleep) && !atst->mFallen) {
        AtstAim(atst);
        AtstHitsUpdate(&atst->mHits, gObjectDelta);
    }
    if (!atst->mHidden) ModelPoseFor(atst, atst->mModel);
    RaysMoveObject(atst, atst->mRays);
    AtstFeetClear(&atst->mFeet);
}

void AtstUpdateAsleep(ObjAtst* atst) {
    atst->mPlace.x30_.y = 0.0f;
    atst->mPlace.x3c_ = fn_7FC90A9C(&atst->mPlace.x30_);
    atst->mTable->Update(atst);
}

bool AtstX44(ObjAtst*) { return true; }

s32 AtstSceneCue(ObjAtst* atst, u32, s32 cue, u32, f32) {
    switch (cue) {
    case 0xFFFF:                    // fires
        atst->mGun.mFireAsleep = 1;
        atst->mGun.mFireWait = 0.0f;
        break;
    }
    return 0;
}

s32 AtstOnGoEvent(AnimTrack* track, AnimEvent* event) {
    return AtstGoEvent(static_cast<ObjAtst*>(event->mObject), track, event);
}

static inline f32 WaitSpeed(const ObjAtst* atst) { return atst->mWaitSpeed; }

s32 AtstGoEvent(ObjAtst* atst, AnimTrack* track, const AnimEvent*) {
    if (!atst->mGoes) {
        AnimTrackSetEnds(atst->mWalk, true);
        Silence(atst->mWalk);
        atst->mWalk = AnimSwitch(atst->mAnims, 0, atst->mAnim, gAtstAnims[kAtstWalk], gAtstAnims[kAtstWalk], AtstOnAnimEvent);
        atst->mStop = nullptr;
        atst->mWaits = 0;
        atst->mAnim = gAtstAnims[kAtstWalk];
    } else if (track == atst->mStop) {
        Silence(atst->mStop);
        AnimTrackSetEnds(atst->mStop, true);
        atst->mWalk = AnimSwitch(atst->mAnims, 0, atst->mAnim, gAtstAnims[kAtstWalkOn], gAtstAnims[kAtstWalkOn], AtstOnGoEvent);
        atst->mAnim = gAtstAnims[kAtstWalkOn];
        atst->mStop = nullptr;
        atst->mGoes = 0;
        atst->mState = lbl_7FDD5948;
        SetSpeed(&atst->mMoving, WaitSpeed(atst), 0.0f);
    }
    return 1;
}

void AtstGo(ObjAtst* atst) {
    if (atst->mStop) AnimTrackSetEnds(atst->mStop, true);
    if (atst->mWalk) AnimTrackSetEnds(atst->mWalk, true);
    atst->mStop = AnimBlend(atst->mAnims, 0, atst->mAnim, gAtstAnims[kAtstStart], gAtstAnims[kAtstStart], true, AtstOnGoEvent, 0.0f,
                            1.0f, 2.0f, 2.0f, 0.0f);
    atst->mGoes = 1;
    atst->mAnim = gAtstAnims[kAtstStart];
    atst->mState = lbl_7FDD5954;
}

bool AtstWaitIsOver(ObjAtst* atst) {
    if (!atst->mWaitScript && atst->mWait->mScript) {
        ScriptRun(reinterpret_cast<void*>(atst->mWait->mScript + u32(atst->mWait)), true, const_cast<LevelObject*>(atst->mRecord),
                  const_cast<LevelObject*>(atst->mRecord));
        atst->mWaitScript = 1;
    }
    bool over = false;
    if ((atst->mWaitLeft -= gObjectDelta) <= 0.0f) {
        atst->mWaitLeft = 0.0f;
        over = true;
    }
    const LevelEventWalk* const wait = atst->mWait;
    if (wait->mUntilHits && atst->mHits.mMany) over = true;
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

void AtstWait(ObjAtst* atst, const LevelObject* event) {
    if (!atst->mWaits && !atst->mFalling) {
        atst->mWaits = 1;
        const LevelEventWalk* const wait = reinterpret_cast<const LevelEventWalk*>(event);
        atst->mWait = wait;
        if (0.0f == (atst->mWaitLeft = wait->mSeconds)) atst->mWaitLeft = kFar;
        atst->mWaitScript = 0;
        atst->mWaitSpeed = StopMoving(&atst->mMoving, 2.0f);
        if (atst->mWalk) AnimTrackSetEnds(atst->mWalk, true);
        atst->mStop = AnimBlend(atst->mAnims, 0, atst->mAnim, gAtstAnims[kAtstStop], gAtstAnims[kAtstStop], true, AtstOnStopEvent, 0.0f,
                                1.0f, 2.0f, 2.0f, 0.0f);
        atst->mAnim = gAtstAnims[kAtstStop];
    }
}

s32 AtstOnStopEvent(AnimTrack* track, AnimEvent* event) {
    return AtstStopEvent(static_cast<ObjAtst*>(event->mObject), track, event);
}

s32 AtstStopEvent(ObjAtst* atst, AnimTrack*, const AnimEvent*) {
    Silence(atst->mStop);
    atst->mStop = nullptr;
    atst->mState = lbl_7FDD5960;
    AtstHitsForget(&atst->mHits);
    return 1;
}

void AtstHitsUpdate(WalkerHits* hits, f32 dt) {
    if (hits->mLeft > 0.0f) {
        if ((hits->mLeft -= dt) <= 0.0f) {
            hits->mLeft = 0.0f;
            hits->mMany = false;
            hits->mCount = 0;
        }
    }
    if (hits->mCount >= WalkerHits::kMany) hits->mMany = true;
}

void AtstHitsForget(WalkerHits* hits) {
    hits->mLeft = 0.0f;
    hits->mCount = 0;
    hits->mMany = false;
}

WalkerHits* AtstHitsInit(WalkerHits* hits) {
    hits->mLast = 0.0f;
    hits->mLeft = 0.0f;
    hits->mCount = 0;
    hits->mMany = false;
    return hits;
}

void AtstFeetClear(AtstFeet* feet) { feet->mDown[0] = feet->mDown[1] = 0; }
