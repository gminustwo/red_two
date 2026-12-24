#include "Engine/Camera.hpp"
#include "Engine/Math.hpp"
#include "Engine/ModelPackage.hpp"
#include "Engine/Placement.hpp"
#include "Engine/Vec.hpp"
#include "Engine/Video.hpp"
#include "Game/CameraView.hpp"
#include "Game/Craft.hpp"
#include "Game/CraftBase.hpp"
#include "Game/CraftCamera.hpp"
#include "Game/CraftForce.hpp"
#include "Game/CraftMove.hpp"
#include "Game/CraftParts.hpp"
#include "Game/Debris.hpp"
#include "Game/Effects.hpp"
#include "Game/Explosion.hpp"
#include "Game/Game.hpp"
#include "Game/GameModes.hpp"
#include "Game/GroundMarks.hpp"
#include "Game/Hud.hpp"
#include "Game/MissionTables.hpp"
#include "Game/ObjectRegistry.hpp"
#include "Game/Smoke.hpp"
#include "Game/Sounds.hpp"
#include "Game/Stats.hpp"
#include "Game/Voice.hpp"
#include "Game/Vox.hpp"
#include "Game/WingOrders.hpp"
#include "System/Random.hpp"

// How the player's craft goes down: the fall, the explosion, and what happens after it. Also how its shield fills up again.


enum {                      // how a craft that is destroyed goes: mDeath of the craft (x73c_)
    kDeathNone,
    kDeathFalling,
    kDeathExploded
};

enum { kPressAB = 0x300 };

static inline void SetRotate(CraftForce* force, const Vec3* axis, f32 speed, bool own) {
    force->mAxis = *axis;
    force->mRotateSpeed = speed;
    force->mOwnAxis = own;
    force->mFlags |= CraftForce::kRotate;
}
static inline f32 GetRotate(const CraftForce* force) {
    if (!(force->mFlags & CraftForce::kRotate)) return 0.0f;
    return force->mRotateSpeed;
}

static inline const Vec3* WorldUp() { return &gGame.x1d4_.mAxis.y; }

static inline bool IsZero(const Vec3* v) {
    if (FAbs(v->x) <= 1e-6f && FAbs(v->y) <= 1e-6f && FAbs(v->z) <= 1e-6f) return true;
    return false;
}

// The state is read again on purpose: the game does so too.
static inline void SetState(Craft* craft, s32 state) {
    if (craft->GetState() != state) craft->mLastState = *(volatile CraftState*)&craft->mState;
    craft->mState = CraftState(state);
}

static inline s32 DeathKind(const Craft* craft) {
    if (craft->GetState() != kCraftDead && craft->GetState() != kCraftExploding) return kDeathNone;
    return craft->x73c_;
}

static inline WObject* Object(Craft* craft) { return reinterpret_cast<WObject*>(craft); }
static inline bool IsIn(const Craft* craft, s32 kind) { return WObjectIs(reinterpret_cast<const WObject*>(craft), kind); }
static inline void LeaveLists(Craft* craft) {
    if (IsIn(craft, 1)) WObjectRemoveNode(Object(craft), craft->mPlayerNode);
    if (craft->mData->GetSide() == kSideRebels) {
        if (IsIn(craft, 0x19)) WObjectRemoveNode(Object(craft), craft->mSideNode);
    } else {
        if (IsIn(craft, 0x1C)) WObjectRemoveNode(Object(craft), craft->mSideNode);
    }
    if (IsIn(craft, 9)) WObjectRemoveNode(Object(craft), craft->mNode9);
}

static inline f32 RandomSign() { return RandomFloat() <= 0.5f ? -1.0f : 1.0f; }

// It falls and, more often than not, rolls while it does.
void CraftStartFall(Craft* craft) {
    LocalForce force;
    ForceReset(&force);
    force.mKind = 2;
    force.SetForever();
    Vec3 down;
    VecScale(&down, WorldUp(), -1.0f);
    if (FAbs(craft->mPlace.x3c_) > 1.0f) {
        force.SetSpeedUp(-0.1f);
        force.SetPush(&down, 19.6f);
        if (craft->x2a8_() && RandomFloat() > 0.2f) {
            const f32 side = RandomSign();
            f32 speed = RandomFloatRange(145.0f, 200.0f);
            speed *= side;
            if (VecDot(&craft->mPlace.mAxis.y, WorldUp()) >= 0.5f && RandomFloat() >= 0.5f) {
                const f32 otherSide = RandomSign();
                speed = RandomFloatRange(45.0f, 90.0f);
                speed *= otherSide;
            }
            SetRotate(&force, &lbl_7FDCA04C, speed, true);
        }
        force.mFlags |= CraftForce::kFaceVelocity;
    } else {
        force.mFlags |= CraftForce::kStop;
    }
    force.mFlags |= CraftForce::kMark20 | CraftForce::kMark40;
    craft->AddForce(&force);
}

// A random spot on the craft's hull: a ray from outside to its middle. own: as seen from the craft, out: in the world.
void CraftRandomSpot(Craft* craft, Vec3* own, Vec3* out) {
    Vec3 from;
    RandomDirection(&from);
    const f32 length = 1.5f * craft->GetSphere()->mRadius;
    VecScale(&from, &from, length);
    Mtx34 m;
    PlacementMatrix(&craft->mPlace, &m);
    fn_7FC8F9F0(&from, &m, &from);
    Vec3 way;
    VecSub(&way, &craft->mPlace.mPos, &from);
    fn_7FC90D50(&way);
    VecZero(own);
    *out = craft->mPlace.mPos;
    RayHit hit;
    if (fn_7FCACFC4(craft->mId, &from, &way, 0xE, 0, &hit, length, 0.0f)) {
        fn_7FC9025C(&m, &m);
        fn_7FC8F9F0(own, &m, &hit.mSpot);
        *out = hit.mSpot;
    }
}

void CraftExplode(Craft* craft, const RayHit* hit) {
    if (DeathKind(craft) == kDeathFalling) craft->x724_ = 2.0f;
    ObjectSphere sphere;
    craft->FindSphere(&sphere);
    fn_7FC7C718(-1, &craft->mPlace.mPos, true, true, 2.0f * sphere.mRadius, 0.1f * sphere.mRadius, 2.0f + RandomFloatUpTo(0.5f));
    fn_7FC7C910(-1, &craft->mPlace.mPos, 5, 10, true, true, 0.5f * sphere.mRadius, sphere.mRadius, 4.0f * sphere.mRadius,
                2.0f * sphere.mRadius, 1.5f);
    VecZero(&craft->mPlace.x30_);
    craft->mPlace.x3c_ = 0.0f;

    Vec3 way;
    if (hit) {
        way = hit->mNormal;
    } else {
        VecSub(&way, &gObjectCamera->mPlace.mPos, &craft->mPlace.mPos);
        fn_7FC90D50(&way);
    }
    Placement place;
    PlacementAlong(&place, &way, &craft->mPlace);
    DebrisThrow(&place, RandomRange(20, 30), 10000.0f, 1.0f, 2.0f, 50.0f, 30.0f, 40.0f, 1.0f, 0.5f);

    if (hit && hit->mWhat == 3) {           // a burn on the ground
        ModelCorners box;
        craft->GetBox(&box);
        Color color;
        Mtx34 m;                            // not used further
        PlacementMatrix(&craft->mPlace, &m);
        Vec3 half;
        VecScaledDiff(&half, &box.mMax, &box.mMin, 0.5f);
        color.r = Random() & 15;
        color.g = Random() & 15;
        color.b = Random() & 15;
        color.a = (Random() & 31) + 150;
        Placement burn = craft->mPlace;
        PlacementRotateAxis(&burn, kAxisY, RandomFloatUpTo(90.0f));
        const f32 width = half.x * (1.0f + RandomFloatUpTo(0.4f));
        const f32 length = half.z * (1.0f + RandomFloatUpTo(0.4f));
        MarkAdd(4, 0, &burn, &color, 0, 0, length, width, 300.0f);
    }
    craft->x6fc_ = false;
    craft->x73c_ = kDeathExploded;
    CraftRumble(craft, 10);
    LeaveLists(craft);
}

// How fast it goes, from its slowest to its usual speed: 0 to 1.
static inline f32 SpeedPart(Craft* craft) {
    f32 part = (craft->mPlace.x3c_ - craft->x23c_()) / (craft->x234_() - craft->x23c_());
    if (part < 0.0f)
        part = 0.0f;
    else if (part > 1.0f)
        part = 1.0f;
    return part;
}

static inline Vec3 Scaled(const Vec3& v, f32 scale) {
    Vec3 r = v;
#ifndef __MWERKS__
    [[clang::noinline]]         // too deep for the game's compiler to expand where it is used: it called it
#endif
    VecScale(&r, &r, scale);
    return r;
}

// The shield is gone, or the craft hit something while it fell.
void CraftDestroy(Craft* craft, const HitInfo* hit) {
    if (craft->GetState() != kCraftDead && craft->GetState() != kCraftInScene) {
        if (DeathKind(craft) == kDeathFalling) {
            if (IsZero(&craft->mPlace.x30_) || IsZero(&craft->mNextVelocity) ||
                fn_7FC90A9C(&craft->mPlace.x30_) < 0.5f * craft->GetData()->GetMinSpeed() ||
                fn_7FC90A9C(&craft->mNextVelocity) < 0.5f * craft->GetData()->GetMinSpeed()) {
                craft->StopSound();
                fn_7FD50CF8(&craft->mPlace, 0x8C, 0x8D);
                craft->Explode(hit->mWhere);
            } else if (craft->x2ac_() && hit && hit->mWhere && (hit->mWhere->mWhat == 3 || hit->mWhere->mWhat == 1) &&
                       craft->mPlace.x3c_ > craft->GetData()->GetMinSpeed()) {
                // It bounces off the ground, or slides on.
                for (u32 i = 0; i < craft->NumForces(); i++) {
                    if (craft->mForces[i].IsUsed() && craft->mForces[i].GetKind() == 2) {
                        const f32 speed = -RandomFloatRange(200.0f, 400.0f) * (1.0f + SpeedPart(craft));
                        Vec3 way = craft->mPlace.x30_;
                        fn_7FC90D50(&way);
                        if (FAbs(VecDot(&way, &hit->mWhere->mNormal)) >= 0.95f) {
                            fn_7FD50CF8(&craft->mPlace, 0x8C, 0x8D);
                            craft->StopSound();
                            craft->Explode(hit->mWhere);
                            return;
                        }
                        if (craft->x2a8_() && FAbs(GetRotate(&craft->mForces[i])) > 100.0f) {
                            craft->mForces[i].mFlags &= ~CraftForce::kFaceVelocity;
                            fn_7FC8FC40(&way, &way, &hit->mWhere->mNormal);
                            fn_7FC90D50(&way);
                            SetRotate(&craft->mForces[i], &way, speed, false);
                        } else {
                            craft->mForces[i].mFlags &= ~CraftForce::kRotate;
                        }
                        break;
                    }
                }
                craft->StopSound();
                fn_7FD50CF8(&craft->mPlace, 0x8C, 0xFFFF);
                craft->x724_ = 3.0f;
            } else if (!craft->x25c_(hit)) {
                craft->StopSound();
                fn_7FD50CF8(&craft->mPlace, 0x8C, 0x8D);
                craft->Explode(hit->mWhere);
            }
        } else {
            if (craft->x708_) craft->x184_(true, true);
            CraftInputHold(craft->mInput);
            craft->x73c_ = kDeathNone;
            SetState(craft, kCraftExploding);
            craft->x724_ = 3.0f;
            craft->x720_ = 0.0f;
            VoiceUnqueueCategory(1);
            VoiceStopCategory(1);

            const Vec3 push = Scaled(*WorldUp(), -19.6f);
            CraftHit ground;
            const f32 time = craft->LookAhead(&push, &ground, -0.1f, 3.0f, 0.3f);
            if (time <= 0.2f || IsZero(&craft->mNextVelocity) ||
                fn_7FC90A9C(&craft->mNextVelocity) <= 0.5f * craft->GetData()->GetMinSpeed()) {
                craft->StopSound();
                fn_7FD50CF8(&craft->mPlace, 0x8E, 0x8F);
                if (hit)
                    craft->Explode(hit->mWhere);
                else
                    craft->Explode(nullptr);
            } else {
                fn_7FD50CF8(&craft->mPlace, 0x8A, 0x8B);
                craft->StartFall();
                craft->x73c_ = kDeathFalling;
                craft->x740_ = 1;
                craft->x728_ = 0.0f;
                craft->StopSound();
                fn_7FD4F1C0(&craft->mEngine, 0x90, 0x90, false, 0.0f, 0.0f);
                craft->x72d_ = RandomFloat() < 0.5f;
                craft->x72e_ = RandomFloat() < 0.5f;
                if (hit && craft->x25c_(hit) && hit->mWhere) {
                    Mtx34 m;
                    PlacementMatrix(&craft->mPlace, &m);
                    fn_7FC9025C(&m, &m);
                    const Vec3 spot = hit->mWhere->mSpot;
                    fn_7FC8F9F0(&craft->x730_, &m, &spot);
                } else {
                    craft->x72c_ = RandomFloat() < 0.4f;
                    VecZero(&craft->x730_);
                }
                if (craft->mVox) VoxRequest(craft->mVox, 4);
            }

            craft->mHealth.x34_();
            CraftRumble(craft, 10);
            VideoSetWide(true);
            fn_7FCCDAAC(&lbl_7FDF6310, false);
            if (time >= 0.3f) {
                Vec3 pos = ground.mPos;
                VecAddScaled(&pos, &pos, WorldUp(), 6.0f * craft->GetSphere()->mRadius);
                CameraDeath(lbl_80095DC8, &pos, hit ? hit->mWhere : nullptr);
            } else {
                CameraDeath(lbl_80095DC8, nullptr, hit ? hit->mWhere : nullptr);
            }
        }
    }
}

// Smoke, sparks and flames while it falls; it ends on the ground or when the time is up.
void CraftFallStep(Craft* craft) {
    craft->mStatus |= 0x20;
    if (DeathKind(craft) == kDeathExploded) {
        VecZero(&craft->mPlace.x30_);
        craft->mPlace.x3c_ = 0.0f;
        craft->mStatus |= 0x100;
    } else {
        Mtx34 m;
        PlacementMatrix(&craft->mPlace, &m);
        craft->x728_ -= gObjectDelta;
        if (craft->x740_ == 1 && craft->x728_ <= 0.0f) {
            craft->x728_ = 0.033366702f;                    // a frame of the television's
            ObjectSphere sphere;
            craft->FindSphere(&sphere);
            f32 part = 1.0f - craft->x724_ / 3.0f;
            if (part < 0.0f) part = 0.0f;
            if (part > 1.0f) part = 1.0f;

            Vec3 spot, own;
            if (craft->x72c_) {
                craft->RandomSpot(&own, &spot);
            } else {
                own = craft->x730_;
                if (!IsZero(&own))
                    fn_7FC8F9F0(&spot, &m, &own);
                else
                    spot = craft->mPlace.mPos;
            }
            part = fn_7FC68038(1, part, 0.2f, 1.0f, true);
            fn_7FC7C718(-1, &spot, true, true, 2.0f * sphere.mRadius * part, sphere.mRadius * part, 2.0f + RandomFloatUpTo(0.5f));

            if (RandomFloat() < 0.1f) {
                Vec3 back;
                VecNeg(&back, &craft->mPlace.mAxis.z);
                Placement place;
                PlacementAlong(&place, &back, &craft->mPlace);
                Vec3 ownSpot;
                if (craft->x72d_)
                    craft->RandomSpot(&ownSpot, &place.mPos);
                else
                    fn_7FC8F9F0(&place.mPos, &m, &craft->x730_);
                DebrisThrow(&place, RandomRange(1, 2), 10000.0f, 1.0f, 2.0f, 50.0f, 30.0f, 40.0f, 1.0f, 0.5f);
            }
            if (RandomFloat() < 0.5f) {
                Vec3 back;
                VecNeg(&back, &craft->mPlace.mAxis.z);
                Placement place;
                PlacementAlong(&place, &back, &craft->mPlace);
                Vec3 ownSpot;
                if (craft->x72e_)
                    craft->RandomSpot(&ownSpot, &place.mPos);
                else
                    fn_7FC8F9F0(&place.mPos, &m, &craft->x730_);
                const f32 size = sphere.mRadius * part;
                const f32 thin = sphere.mRadius = 0.5f * sphere.mRadius * part;
                if (size > 0.01f) SmokeAdd(&place.mPos, &place.mAxis.z, size, thin, 2.0f + RandomFloatUpTo(0.5f));
            }
        }
    }

    if (DeathKind(craft) != kDeathExploded) {
        bool stops = false;
        Vec3 way = craft->mPlace.x30_;
        if (IsZero(&way)) {
            stops = true;
        } else {
            const f32 speed = fn_7FC90D50(&way);
            if (speed <= 0.5f * craft->GetData()->GetMinSpeed() || FAbs(way.y) > 0.95f) stops = true;
        }
        if (stops) {
            fn_7FD50CF8(&craft->mPlace, 0x8C, 0x8D);
            craft->Explode(nullptr);
        }
    }

    craft->x724_ -= gObjectDelta;
    craft->x720_ += gObjectDelta;
    if (craft->x720_ >= 2.0f && craft->mInput->mPressed & kPressAB) {
        craft->Die();
    } else if (craft->x724_ <= 0.0f) {
        craft->StopSound();
        if (DeathKind(craft) != kDeathExploded) {
            fn_7FD50CF8(&craft->mPlace, 0x8C, 0x8D);
            craft->Explode(nullptr);
        } else {
            craft->Die();
        }
    }
}

void CraftDie(Craft* craft) {
    SetState(craft, kCraftDead);
    craft->x73c_ = kDeathNone;
    LeaveLists(craft);
    if (fn_7FC44FC4(&gCraftManager) > 1) {
        VideoSetWide(false);
        fn_7FCCDAAC(&lbl_7FDF6310, true);
    }
}

// The missions with parts whose shield stays low
static inline bool IsLaterPart() {
    if ((gGame.mMission == kMissionDs1 && gGame.mMissionPart == 2) || (gGame.mMission == kMissionDs2 && gGame.mMissionPart > 0)) return true;
    return false;
}

// The shield fills up again, at the rate of its data, and warns when it is low.
void CraftChargeShield(Craft* craft) {
    if (craft->GetState() == kCraftFlying && craft->x15c_() > 0.0f) {
        f32 left = craft->x15c_() - gObjectDelta;
        if (left < 0.0f) left = 0.0f;
        craft->x160_(left);
    }
    if (craft->GetShield() <= 0.0f || craft->GetShield() >= craft->GetData()->X0f4()) return;
    if (!craft->x150_()) return;

    if (craft->x148_() && !(IsLaterPart() && gGame.mMission == kMissionDs1)) {
        if (craft->GetShield() / craft->GetData()->X0f4() < craft->GetData()->X100()) {
            craft->x14c_(0);
            if (craft->mVoxR2) VoxRequest(craft->mVoxR2, 4);
            if (craft->mVox) VoxRequest(craft->mVox, 3);
            return;
        }
        if (craft->x154_() != 0u) {
            const f32 low = craft->GetData()->X0f4() * craft->GetData()->X100() + craft->GetData()->X0f4() / craft->GetData()->X104();
            if (low >= craft->GetShield())
                fn_7FCD0C30(&lbl_7FDF6310, true);
            else if (2.0f * low < craft->GetShield())
                fn_7FCD0C30(&lbl_7FDF6310, false);
        }
    }
    f32 shield = craft->GetShield() + gObjectDelta * (craft->GetData()->X0f4() / craft->GetData()->X0f8());
    if (shield > craft->GetData()->X0f4()) shield = craft->GetData()->X0f4();
    craft->SetShield(shield);
}
