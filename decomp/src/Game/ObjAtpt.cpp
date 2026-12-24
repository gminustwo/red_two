#include "Game/ObjAtpt.hpp"

#include "Engine/HeightSurface.hpp"
#include "Engine/Math.hpp"
#include "Engine/ModelPackage.hpp"
#include "Engine/Renderer.hpp"
#include "Game/AiObjects.hpp"
#include "Game/Bolts.hpp"
#include "Game/CameraView.hpp"
#include "Game/CraftWeapons.hpp"
#include "Game/Debris.hpp"
#include "Game/Effects.hpp"
#include "Game/Explosion.hpp"
#include "Game/Flock.hpp"
#include "Game/Game.hpp"
#include "Game/GroundMarks.hpp"
#include "Game/HeightRay.hpp"
#include "Game/HitSparks.hpp"
#include "Game/Level.hpp"
#include "Game/NewObject.hpp"
#include "Game/ObjectRegistry.hpp"
#include "Game/RayTests.hpp"
#include "Game/Script.hpp"
#include "Game/Sounds.hpp"
#include "Game/WalkerParts.hpp"
#include "System/Random.hpp"

extern const u32 lbl_7FDD2294[], lbl_7FDD2330[];    // the tables of virtual functions
extern const u32 lbl_7FDC3AAC[];                    // lights in general

extern u32 kGlowBones[2];
extern const GlowGroup kGlowGroups[1];
extern const s32 kFootBones[2];
extern const Color kBurnColor;                      // black, 200 of 255
extern const u32 kLampColor;                        // white

typedef WalkerState<ObjAtpt> AtptState;
extern const AtptState kStateStart;                 // walks, like the next one
extern const AtptState kStateWalk;
extern const AtptState kStateStandInFlock;          // both are AtptStateStand
extern const AtptState kStateStand;
extern const AtptState lbl_800619E0;                // none

enum { kDrawMirrored = kDrawMode3 | kDrawLowDetail | kDrawNoShadow | 2 };     // a guess
enum { kBarrelBone0 = 8, kBarrelBone1 = 9, kHeadBone = 10, kAimBone = 14 };
const f32 kFar = 1e37f;

#define AtptFace(object) reinterpret_cast<ObjAtptFace*>(object)

static const char* const kAnimNames[kNumAtptAnims] = {"atptAIrun", "atptAIsht"};

bool AtptLoad(LevelObject*) {
    gAtptAnimSet = AnimSetNew("ATPT", kNumAtptAnims);
    for (s32 i = 0; i < kNumAtptAnims; i++) {
        u32 size;
        const void* file = LevelFindAnimation(kAnimNames[i], &size);
        gAtptAnims[i] = AnimSetAdd(gAtptAnimSet, static_cast<const AnimFile*>(file), size);
    }
    return true;
}

void AtptUnload() {
    AnimSetClear(gAtptAnimSet);
    AnimSetDelete(gAtptAnimSet);
}

// An AT-PT as its constructor sees it. What it has from the moving objects is a member, for the reason that Shuttle.cpp gives.
struct NewAtpt {
    NewMoving mObject;
    NewGlowLights mLights;
    u8 x1b8_[0x1A8];
    WalkerHits mHits;
    u8 x370_[0xC];

    NewAtpt() {
        mLights.mTable = lbl_7FDC3AAC;
        mLights.mReady = false;
        SetTable(this, 0x80, lbl_7FDD2294);
        mLights.mTable = lbl_7FDD2294 + 0x9C / 4;
        AtptHitsInit(&mHits);
    }

    static void* operator new(unsigned long size)              // only declared, as in Craft
#ifdef __MWERKS__
        ;
#else
        noexcept { return WObjectNew(size); }
#endif
};
CHECK_SIZEOF(NewAtpt, sizeof(ObjAtpt));

WObject* AtptNew() {
    NewAtpt* const atpt = new NewAtpt;
    return reinterpret_cast<WObject*>(atpt);
}

void AtptDestroy(ObjAtpt* atpt) {
    AnimHandlerStop(atpt->mAnims, 0);
    AnimHandlerDelete(atpt->mAnims, 1);
    RaysRemoveObject(atpt->mRays);
    AiMoveDestroy(&atpt->mMoving);
    AiObjectDestroy(atpt);
    GlowLightsClose(&atpt->mLights);
    ModelDelete(atpt->mModel);
    DeleteObject(atpt);
}

static inline void FeetInit(AtptFeet* feet) {
    feet->mDown[0] = feet->mDown[1] = 0;
    feet->mGround[0] = feet->mGround[1] = -1;
}

static inline void SetBeam(GlowLights* lights, f32 length, f32 spread) {
    lights->mBeamLength = length;
    lights->mBeamSpread = spread;
}

static inline void PlayWalk(ObjAtpt* atpt) {
    const AnimId anim = atpt->mAnim;
    atpt->mWalk = AnimPlay(atpt->mAnims, 0, anim, anim, AtptOnWalkEvent, RandomFloatUpTo(0.99f));
}

bool AtptInit(ObjAtpt* atpt, const LevelObject* record) {
    const bool still = (record->mFlags & 0x80000) != 0;
    AiObjectAddKinds(atpt, record, 1, 0, 2, still);
    WObjectAddKind(atpt, 8);
    WObjectAddKind(atpt, 9);
    WObjectAddKind(atpt, 0x29);
    WObjectAddKind(atpt, 0x22);
    WObjectAddKind(atpt, 0x34);
    WObjectAddKind(atpt, RangeKind(record->mFlags));
    PlacementReset(&atpt->mPlace);
    atpt->mModel = ModelNew(record->mModel, 3);
    atpt->mAnims = new AnimHandler(atpt, 3, 1, atpt->mModel);
    atpt->mAnims->mCrowded = 1.0f;
    atpt->mAnims->mWanted = 3;
    AiObjectInit(atpt, atpt, record);
    if (!still) {
        AiMoveInit(&atpt->mMoving, atpt, record);
        AiGunInit(&atpt->mGun, atpt, -1, record, 0);
        atpt->mGun.mFire = reinterpret_cast<AiGunFire>(AtptFire);
        AiObjectAddGun(atpt, &atpt->mGun);
        atpt->mBarrel = 0;
        GlideStart(&atpt->x284_[0], 0.0f, 0.0f, 1.0f, 0, nullptr);
        GlideStart(&atpt->x284_[1], 0.0f, 0.0f, 1.0f, 0, nullptr);
        TurnStartAtSpeed(&atpt->mAim, &lbl_7FDCA04C, &lbl_7FDCA04C, 120.0f);
    } else {
        AiMoveInit(&atpt->mMoving, atpt, nullptr);
    }
    if (!still) {
        atpt->mAnim = gAtptAnims[kAtptWalk];
        PlayWalk(atpt);
        atpt->mStop = nullptr;
        atpt->mDead = 0;
        atpt->x346_ = 0;
        atpt->mNoAnims = 0;
        atpt->mAnims->mOnCue = AtptOnAnimCue;
        const AtptState walk = kStateStart;
        atpt->mState = walk;
    }
    atpt->mFlags |= 0x10000;
    atpt->mOwed = 0.0f;
    atpt->mHidden = 1;
    AtptAnimateFar(atpt);
    atpt->mWaits = 0;
    atpt->mWaitLeft = 0.0f;
    FeetInit(&atpt->mFeet);
    atpt->mInWater = atpt->mDeep = 0;
    ModelPoseFor(atpt, atpt->mModel);
    atpt->mGun.mShotSpeed = fn_7FC69078(0xF)->mSpeed;
    atpt->mRays = RaysAddObject(atpt);
    ModelSetShadow(atpt->mModel, 0, kShadowDetailed | kShadowShared);
    ModelSetReflects(atpt->mModel);
    GlowLightsOpen(&atpt->mLights);
    SetBeam(&atpt->mLights, 8.0f, 0.4f);
    return true;
}

ObjAtpt* AtptDelete(ObjAtpt* atpt, s16 how) {
    if (atpt) {
        SetTable(atpt, 0x80, lbl_7FDD2294);
        SetTable(atpt, 0x1B4, lbl_7FDD2294 + 0x9C / 4);
        CloseMoving(reinterpret_cast<AiMovingObject*>(atpt));
        if (how > 0) WObjectFree(atpt);
    }
    return atpt;
}

const u32* AtptGlowBones(ObjAtpt*, u32) { return kGlowBones; }

const GlowGroup* AtptGlowGroups(ObjAtpt*, u32* count) {
    *count = 1;
    return kGlowGroups;
}

s32 AtptOnWalkEvent(AnimTrack* track, AnimEvent* event) {
    ObjAtpt* const atpt = static_cast<ObjAtpt*>(event->mObject);
    return AtptWalkEvent(atpt, track, event);
}

s32 AtptWalkEvent(ObjAtpt* atpt, AnimTrack* track, const AnimEvent*) {
    if (track == atpt->mWalk) atpt->mWalk = nullptr;
    return 1;
}

void AtptOnAnimCue(AnimCue* cue) { AtptAnimCue(reinterpret_cast<ObjAtpt*>(cue->mObject), cue); }

void AtptAnimCue(ObjAtpt* atpt, AnimCue* cue) {
    if (atpt->mFlags & kObjectNew) return;
    switch (cue->mKind) {
    case 0:
    case 1: AtptFoot(atpt, cue); break;
    }
}

void AtptDraw(ObjAtpt* atpt, s32 pass) {
    Mtx34 m;
    PlacementMatrix(&atpt->mPlace, &m);
    switch (pass) {
    case 0:
        ModelShadow(atpt->mModel, &m, atpt->xdc_, 1.0f);
        ModelReflect(atpt->mModel, &m);
        break;
    case 1: atpt->xdc_ = ModelDraw(atpt->mModel, 0, &m, 0, 0.0f); break;
    case 5: ModelDraw(atpt->mModel, 0, &m, kDrawMirrored, 0.0f); break;
    }
}

void AtptFire(ObjAtpt* atpt, AiGun* gun) {
    if (!atpt->mDead && !atpt->mDeep) {
        Placement place;
        const s32 bone = atpt->mBarrel ? kBarrelBone1 : kBarrelBone0;
        ModelBonePlace(&place, atpt->mModel, &atpt->mPlace, bone);
        atpt->mBarrel ^= 1;
        const WeaponData* const data = fn_7FC69078(0xF);
        WeaponFlash(GetId(atpt), bone, 1, data);
        WeaponFire(&place, 1, data, atpt->mId, gun->mOrdered == 0, atpt->mPlace.x3c_);
        fn_7FD512F8(0x168, &place, 0);
        if (gun->mOrdered < 1) AiGunOrder(gun, 0.1f);
    }
}

void AtptHitSound(ObjAtpt*, const HitInfo* hit) { fn_7FD50AFC(hit); }

void AtptDeathSound(ObjAtpt* atpt, const HitInfo*) { fn_7FD50CF8(&atpt->mPlace, 0x169, 0xFFFF); }

void AtptFoot(ObjAtpt* atpt, AnimCue* cue) {
    Placement place;
    f32 height, water;
    const s32 foot = fn_8004F5DC(static_cast<const f32*>(cue->mData)[0]) ^ 1;
    ModelBonePlace(&place, atpt->mModel, &atpt->mPlace, kFootBones[foot]);
    bool wet = HeightGroundAndWater(place.mPos.x, place.mPos.z, &height, &water, nullptr, nullptr);
    if (wet && height >= water) wet = false;
    switch (cue->mKind) {
    case 0:
        atpt->mFeet.mDown[foot] = 1;
        atpt->mFeet.mGround[foot] = wet ? 2 : 1;
        fn_7FD512F8(atpt->mFeet.mGround[foot] == 2 ? 0x167 : 0x166, &place, 0);
        if (atpt->xdc_ && (Random() & 1)) {
            f32 y;
            Color color;
            Placement mark = place;
            PlacementAim(&mark, &gGame.x1d4_.mAxis.y, kAxisY);
            VecAdd(&mark.mPos, &mark.mPos, &mark.mAxis.z);
            if (HeightGround(&y, nullptr, mark.mPos.x, mark.mPos.z)) mark.mPos.y = y - 0.01f;
            color.r = color.g = color.b = 255;
            color.a = 255 - (Random() & 63);
            MarkAdd(kMarkAtst, kMarkFades, &mark, &color, nullptr, 0, 3.15f + 0.3f * RandomFloat(), 1.15f + 0.1f * RandomFloat(),
                    10.0f - 2.5f * RandomFloat());
        }
        break;
    case 1:
        atpt->mFeet.mDown[foot] = 0;
        atpt->mFeet.mGround[foot] = 0;
        break;
    }
}

void AtptHitEffect(ObjAtpt* atpt, const HitInfo* hit) {
    if (hit && hit->mWhere && hit->mWhere) {        // it does ask twice
        Placement place;
        Vec3 way;
        HIT_WAY(way, hit);
        PlacementAlong(&place, &way, &atpt->mPlace);
        PlacementRotateAxis(&place, kAxisX, RandomFloatRange(-5.0f, 5.0f));
        PlacementRotateAxis(&place, kAxisZ, RandomFloatRange(-5.0f, 5.0f));
        place.mPos = hit->mWhere->mSpot;
        HitSparksStart(&place, kNoObject, 0.1f, 10.0f, 25.0f, 0.3f, 40.0f);
        ExplosionAdd(&hit->mWhere->mSpot, true, true, 1.0f, 0.0f, 8.0f);
        fn_7FD50AFC(hit);
        if (RandomUpTo(100) < 40) {
            VecSub(&way, &gObjectCamera->mPlace.mPos, &place.mPos);
            fn_7FC90D50(&way);
            PlacementAlong(&place, &way, &atpt->mPlace);
            place.mPos = hit->mWhere->mSpot;
            DebrisThrow(&place, RandomRange(1, 2), 10000.0f, 0.5f, 1.0f, 20.0f, 100.0f, 50.0f, 1.0f, 0.5f);
        }
    }
}

void AtptXc0(ObjAtpt*, const HitInfo*) {}

s32 AtptFindPoint(ObjAtpt* atpt, const Vec3*, const Vec3*) {
    if (atpt->mDead) return -1;
    return 0;
}

bool AtptGetPoint(ObjAtpt* atpt, s32 which, Vec3* out) {
    if (which != -1) {
        ModelBonePos(out, atpt->mModel, &atpt->mPlace, kAimBone);
        return true;
    }
    return false;
}

bool AtptDestroyed(ObjAtpt* atpt, const HitInfo* hit) {
    const ObjectSphere* const sphere = atpt->GetSphere();
    const f32 size = sphere->mRadius;
    fn_7FC7C910(kNoObject, &sphere->mCenter, 3, 6, true, false, 0.5f * size, 0.8f * size, 0.8f * size, 1.5f * size, 1.4f);
    Placement place;
    PlacementOnHit(&place, hit, true);
    place.mPos = atpt->mPlace.mPos;
    const f32 halfWidth = 3.0f + 0.1f * RandomUpTo(15);
    MarkAdd(kMarkExplosion, kMarkFades, &place, &kBurnColor, nullptr, 0, halfWidth, 4.0f + 0.1f * RandomUpTo(15), 30.0f);
    return false;
}

static inline void LeaveFlock(ObjAtpt* atpt) {
    if (atpt->mMoving.mState->x0c_ == 1) {
        FlockRemove(atpt->mMoving.mState->mFlock, atpt);
        atpt->mMoving.mState->mFlock = nullptr;
    }
}

s32 AtptDamage(ObjAtpt* atpt, HitInfo* hit) {
    s32 left;
    if (atpt->mHealth > 0)
        left = ObjectDamage(atpt, hit);
    else
        left = -1;
    AtptFace(atpt)->HitEffect(hit);
    AtptFace(atpt)->HitSound(hit);
    if (hit->mShooter == gCraftManager.mCraft->GetId()) HitsAdd(&atpt->mHits);
    if (!atpt->mDead && left == 0) {
        LeaveFlock(atpt);
        AiObjectSetBehavior(atpt, 4);
        atpt->mFlags |= 0x100000;
        atpt->mState = lbl_800619E0;
        atpt->mDead = 1;
        AtptFace(atpt)->DeathSound(hit);
        AtptFace(atpt)->Destroyed(hit);             // twice: two explosions
        if (!AtptFace(atpt)->Destroyed(hit)) {
            ObjectDelete(atpt);
            return 0;
        }
    }
    return left;
}

void AtptAim(ObjAtpt* atpt) {
    Placement target;
    Vec3 dir;
    Mtx34 toHead;
    Placement place;
    Vec3 middle, way, at;
    f32 pitch, yaw;
    TurnUpdate(&atpt->mAim, gObjectDelta);
    WObject* object;
    if (atpt->mGun.mTarget.mObject != kNoObject && (object = ObjectById(atpt->mGun.mTarget.mObject)) != nullptr) {
        ModelBonePlace(&place, atpt->mModel, &atpt->mPlace, kHeadBone);
        PlacementMatrix(&place, &toHead);
        fn_7FC904DC(&toHead, &toHead);
        ModelBonePlace(&place, atpt->mModel, &atpt->mPlace, kBarrelBone0);
        middle = place.mPos;
        ModelBonePos(&way, atpt->mModel, &atpt->mPlace, kBarrelBone1);
        VecSub(&way, &way, &middle);
        VecAddScaled(&middle, &middle, &way, 0.5f);
        place.mPos = middle;
        target = object->mPlace;
        const s32 point = object->mTable->FindPoint(object, &place.mPos, &place.mAxis.z);
        object->mTable->GetPoint(object, point, &target.mPos);
        PlacementLead(&target, &place, &at, atpt->mGun.mShotSpeed);
        fn_7FC8F9F0(&dir, &toHead, &at);
        AnglesOf(&dir, &pitch, &yaw);
        if (pitch > 0.5235988f)
            pitch = 0.5235988f;
        else if (pitch < -0.5235988f)
            pitch = -0.5235988f;
        if (yaw > 0.61086524f)
            yaw = 0.61086524f;
        else if (yaw < -0.61086524f)
            yaw = -0.61086524f;
        fn_7FC9013C(&toHead, -pitch);
        fn_7FC90A00(&toHead, yaw);
        fn_7FC8FBEC(&way, &toHead, &lbl_7FDCA04C);
        TurnSetTo(&atpt->mAim, &way);
    } else {
        TurnSetTo(&atpt->mAim, &lbl_7FDCA04C);
    }
    dir = atpt->mAim.mValue;
    AnglesOf(&dir, &pitch, &yaw);
    AnimHandlerSetFloat(atpt->mAnims, 4, -pitch);
    AnimHandlerSetFloat(atpt->mAnims, 0, yaw);
}

// As StandOnGround, and whether the water is over its head.
static inline void StandOrSink(ObjAtpt* atpt) {
    f32 water;
    RayHit hit;
    Vec3 from, way;
    PlacementAim(&atpt->mPlace, &gGame.x1d4_.mAxis.y, kAxisY);
    if (!HeightGroundAndWater(atpt->mPlace.mPos.x, atpt->mPlace.mPos.z, &atpt->mPlace.mPos.y, &water, nullptr, nullptr)) {
        VecAddScaled(&from, &atpt->mPlace.mPos, &atpt->mPlace.mAxis.y, 20.0f);
        VecNeg(&way, &atpt->mPlace.mAxis.y);
        if (fn_7FCACF80(&from, &way, 0xC, &hit, nullptr, 0, nullptr, 0, 200.0f)) atpt->mPlace.mPos.y = hit.mSpot.y;
        atpt->mInWater = 0;
    } else {
        atpt->mInWater = atpt->mPlace.mPos.y < water;
    }
    if (atpt->mInWater)
        atpt->mDeep = 7.0f + atpt->mPlace.mPos.y < water;
    else
        atpt->mDeep = 0;
}

void AtptStateWalk(ObjAtpt* atpt) {
    if (!(atpt->mFlags & kObjectAsleep)) AiMoveUpdate(&atpt->mMoving, gObjectDelta);
    StandOrSink(atpt);
    if (!atpt->mDead) {
        Vec3 move;
        if (atpt->mWalk) {
            const Vec3* const from = &atpt->mWalk->mMove;
            move = *from;
        } else {
            VecSet(&move, 0.0f, 0.0f, 0.0f);
        }
        const f32 length = fn_7FC90A9C(&move);
        if (length > 0.0f) SetTrackSpeed(atpt->mWalk, atpt->mPlace.x3c_ / length);
    }
    if (0.0f == atpt->mPlace.x3c_ && atpt->mMoving.mState->mFlock && !atpt->mStop) fn_7FD04FF8(atpt, nullptr);
}

void AtptStateStand(ObjAtpt* atpt) {
    if (!(atpt->mFlags & kObjectAsleep)) AiMoveUpdate(&atpt->mMoving, gObjectDelta);
    StandOrSink(atpt);
    if (!atpt->mDead) {
        const Vec3 move = atpt->mAnims->mMove;
        const f32 length = fn_7FC90A9C(&move);
        if (length > 0.0f && atpt->mWalk) atpt->mWalk->mSpeed = atpt->mPlace.x3c_ / length;
    }
    if (!atpt->mMoving.mState->mFlock || (!atpt->mStop && !atpt->mWalk)) {
        if (AtptWaitIsOver(atpt)) AtptGo(atpt);
    }
}

void AtptAnimateFar(ObjAtpt* atpt) {
    f32 far = (atpt->mDistance - 800.0f) / 400.0f;
    if (far > 1.0f || far < 0.0f) far = 1.0f;
    const f32 step = 0.033366702f + 0.4666333f * FClamp(far + (0.0011764706f * s32(Random() & 0xFF) - 0.15f), 0.0f, 1.15f);
    atpt->mOwed += gObjectDelta;
    while (atpt->mOwed >= step) {
        AnimHandlerUpdate(atpt->mAnims, step);
        atpt->mOwed -= step;
        atpt->mHidden = 0;
    }
}

void AtptUpdate(ObjAtpt* atpt) {
    atpt->mHidden = 0;
    if (!atpt->xdc_ || atpt->mDistance > 800.0f) atpt->mHidden = 1;
    AiObjectUpdate(atpt);
    if (!atpt->mDead && fn_8004DD64(&atpt->mState)) atpt->mState.Call(atpt);
    if (!atpt->mNoAnims) {
        if (!atpt->mHidden) {
            AnimHandlerUpdate(atpt->mAnims, gObjectDelta + atpt->mOwed);
            atpt->mOwed = 0.0f;
        } else {
            AtptAnimateFar(atpt);
        }
    }
    if (!(atpt->mFlags & kObjectAsleep) && !atpt->mDead) {
        AtptAim(atpt);
        AtptHitsUpdate(&atpt->mHits, gObjectDelta);
    }
    if (!atpt->mHidden) ModelPoseFor(atpt, atpt->mModel);
    RaysMoveObject(atpt, atpt->mRays);
    AtptFeetClear(&atpt->mFeet);
    if (!atpt->mDead && gGame.mMission == 4 && gGame.mMissionPart == 1) {
        GlowLightsUpdate(&atpt->mLights, atpt);
        if (CameraSeesPoint(100.0f, &atpt->mPlace.mPos, gObjectCamera)) {
            Vec3 lamp;
            VecAddScaled(&lamp, &atpt->mPlace.mPos, &atpt->mPlace.mAxis.z, 6.5f);
            VecAddScaled(&lamp, &lamp, &atpt->mPlace.mAxis.y, 5.5f);
            fn_7FD34238(lbl_80096200, lbl_8009611C, 0, &kLampColor, &lamp, 32.0f);
        }
    }
}

void AtptUpdateAsleep(ObjAtpt* atpt) {
    atpt->mPlace.x30_.y = 0.0f;
    atpt->mPlace.x3c_ = fn_7FC90A9C(&atpt->mPlace.x30_);
    atpt->mTable->Update(atpt);
}

bool AtptX44(ObjAtpt*) { return true; }

s32 AtptSceneCue(ObjAtpt* atpt, u32, s32 cue, u32, f32) {
    switch (cue) {
    case 0xFFFF:                    // fires
        atpt->mGun.mFireAsleep = 1;
        atpt->mGun.mFireWait = 0.0f;
        break;
    }
    return 0;
}

static inline ObjFlock* FlockOf(const AiMove* move) {
    const AiMoveState* const state = move->mState;
    return state->mFlock;
}

void AtptGo(ObjAtpt* atpt) {
    atpt->mWaits = 0;
    if (!FlockOf(&atpt->mMoving)) {
        atpt->x359_ = 0;
        SetSpeed(&atpt->mMoving, atpt->mWaitSpeed, 0.5f);
    }
    if (atpt->mStop) AnimTrackSetEnds(atpt->mStop, true);
    if (atpt->mWalk) {
        AnimTrackSetEnds(atpt->mWalk, true);
        atpt->mWalk->mOnEvent = nullptr;
    }
    atpt->mWalk = AnimBlend(atpt->mAnims, 0, atpt->mAnim, gAtptAnims[kAtptWalk], gAtptAnims[kAtptWalk], true, AtptOnWalkEvent, 0.0f,
                            1.0f, 0.8f, 0.8f, 0.0f);
    atpt->mAnim = gAtptAnims[kAtptWalk];
    atpt->mState = kStateWalk;
}

bool AtptWaitIsOver(ObjAtpt* atpt) {
    if (atpt->mMoving.mState->mFlock) {
        if (0.0f != atpt->mPlace.x3c_) return true;
        return false;
    }
    if (!atpt->mWaitScript && atpt->mWait->mScript) {
        ScriptRun(reinterpret_cast<void*>(atpt->mWait->mScript + u32(atpt->mWait)), true, const_cast<LevelObject*>(atpt->mRecord),
                  const_cast<LevelObject*>(atpt->mRecord));
        atpt->mWaitScript = 1;
    }
    bool over = false;
    if ((atpt->mWaitLeft -= gObjectDelta) <= 0.0f) {
        atpt->mWaitLeft = 0.0f;
        over = true;
    }
    const LevelEventWalk* const wait = atpt->mWait;
    s32 number = StateNumber(wait->mUntilFlag);
    if (number >= 0 && TestFlag(number)) over = true;
    number = StateNumber(wait->mUntilCounter);
    if (number >= 0 && lbl_7FDE82A4[number & 0x7F] >= wait->mUntilLeast) over = true;
    if (wait->mUntilHits && atpt->mHits.mMany) over = true;
    return over;
}

// Brings it to a stop; the speed it had.

void fn_7FD04FF8(ObjAtpt* walker, const LevelObject* path) {
    if (!walker->mWaits && !walker->mDead) {
        walker->mWaits = 1;
        if (!walker->mMoving.mState->mFlock) {
            const LevelEventWalk* const wait = reinterpret_cast<const LevelEventWalk*>(path);
            walker->mWait = wait;
            if (0.0f == (walker->mWaitLeft = wait->mSeconds)) walker->mWaitLeft = kFar;
            walker->mWaitScript = 0;
            walker->mWaitSpeed = StopMoving(&walker->mMoving, 2.0f);
        } else {
            walker->mState = kStateStandInFlock;
        }
        if (walker->mWalk) AnimTrackSetEnds(walker->mWalk, true);
        f32 seconds;
        if (walker->mMoving.mState->mFlock)
            seconds = 0.5f;
        else
            seconds = 2.0f;
        walker->mStop = AnimBlend(walker->mAnims, 0, walker->mAnim, gAtptAnims[kAtptStop], gAtptAnims[kAtptStop], true,
                                  AtptOnStopEvent, 0.0f, 1.0f, seconds, seconds, 0.0f);
        walker->mAnim = gAtptAnims[kAtptStop];
    }
}

s32 AtptOnStopEvent(AnimTrack* track, AnimEvent* event) {
    return AtptStopEvent(static_cast<ObjAtpt*>(event->mObject), track, event);
}

s32 AtptStopEvent(ObjAtpt* atpt, AnimTrack*, const AnimEvent*) {
    atpt->mStop->mOnEvent = nullptr;
    atpt->mStop = nullptr;
    atpt->mWaits = 1;
    atpt->mState = kStateStand;
    AtptHitsForget(&atpt->mHits);
    return 1;
}

void AtptHitsUpdate(WalkerHits* hits, f32 dt) {
    if (hits->mLeft > 0.0f) {
        if ((hits->mLeft -= dt) <= 0.0f) {
            hits->mLeft = 0.0f;
            hits->mMany = false;
            hits->mCount = 0;
        }
    }
    if (hits->mCount >= WalkerHits::kMany) hits->mMany = true;
}

void AtptHitsForget(WalkerHits* hits) {
    hits->mLeft = 0.0f;
    hits->mCount = 0;
    hits->mMany = false;
}

WalkerHits* AtptHitsInit(WalkerHits* hits) {
    hits->mLast = 0.0f;
    hits->mLeft = 0.0f;
    hits->mCount = 0;
    hits->mMany = false;
    return hits;
}

void AtptFeetClear(AtptFeet* feet) { feet->mDown[0] = feet->mDown[1] = 0; }

// What the lights' own table calls
static inline ObjAtpt* LightsOwner(GlowLights* lights) {
    return reinterpret_cast<ObjAtpt*>(reinterpret_cast<u8*>(lights) - sizeof(AiMovingObject));
}

const u32* AtptLightsBones(GlowLights* lights, u32 group) { return AtptGlowBones(LightsOwner(lights), group); }

const GlowGroup* AtptLightsGroups(GlowLights* lights, u32* count) { return AtptGlowGroups(LightsOwner(lights), count); }
