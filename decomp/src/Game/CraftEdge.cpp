#include "Game/CraftEdge.hpp"

#include "Engine/Math.hpp"
#include "Engine/Video.hpp"
#include "Game/CraftBase.hpp"
#include "Game/CraftCamera.hpp"
#include "Game/GameModes.hpp"
#include "Game/Hud.hpp"
#include "Game/ObjectRegistry.hpp"
#include "Game/Radar.hpp"


const f32 kTurnBackTime = 4.0f;     // seconds
enum { kRollBone = 2 };             // of the model whose animation is the way back
enum { kTurningBack = 4, kTooHigh = 0x10 };         // in mStatus; the second is a guess

f32 CraftCeiling(Craft*) { return gCraftManager.mLimitsMax.y; }

static inline f32 Lerp(f32 a, f32 b, f32 t) { return a + t * (b - a); }

bool CraftOutOfBounds(Craft* craft, const Vec3* min, const Vec3* max, bool turnBack) {
    if (!IsInSpace()) {
        if (craft->mPlace.mPos.x > min->x && craft->mPlace.mPos.x < max->x && craft->mPlace.mPos.z > min->z &&
            craft->mPlace.mPos.z < max->z)
            return false;
    } else {                            // the height counts too
        if (craft->mPlace.mPos.x > min->x && craft->mPlace.mPos.x < max->x && craft->mPlace.mPos.y > min->y &&
            craft->mPlace.mPos.y < max->y && craft->mPlace.mPos.z > min->z && craft->mPlace.mPos.z < max->z)
            return false;
    }
    if (!turnBack) return true;
    if (craft->mStatus & kTurningBack) return true;
    Vec3 middle;
    middle.x = Lerp(min->x, max->x, 0.5f);
    middle.y = Lerp(min->y, max->y, 0.5f);
    middle.z = Lerp(min->z, max->z, 0.5f);
    craft->x490_ = middle;
    if (lbl_7FDF6F20.GetGoalPos()) {
        const Vec3 goal = *lbl_7FDF6F20.GetGoalPos();
        if (!IsInSpace()) {
            if (goal.x > min->x && goal.x < max->x && goal.z > min->z && goal.z < max->z) craft->x490_ = goal;
        } else {
            if (goal.x > min->x && goal.x < max->x && goal.y > min->y && goal.y < max->y && goal.z > min->z && goal.z < max->z)
                craft->x490_ = goal;
        }
    }
    return true;
}

f32 CraftTurnBackHeight(Craft*, const Placement* place) {
    if (IsInSpace()) return 0.0f;
    Placement turned = *place;
    VecNeg(&turned.mAxis.z, &turned.mAxis.z);
    VecNeg(&turned.mAxis.x, &turned.mAxis.x);
    f32 start = 0.0f;
    f32 least = 3.4028235e38f;
    for (f32 time = start; time < kTurnBackTime; time += 0.2f) {
        Mtx34 m;
        Vec3 pos;
        CraftRollMatrix(&gCraftManager, &m, &turned, kRollBone, Clamp(time / kTurnBackTime, 0.0f, 1.0f));
        fn_7FC90F78(&pos, &m);
        const f32 height = pos.y - fn_7FC33714(&pos, nullptr);
        if (height < least) least = height;
    }
    return least;
}

void fn_7FC408C0(Craft* craft) {
    craft->x48c_ = 0.0f;
    craft->mStatus |= kTurningBack;
    SetState(craft, kCraftAtEdge);
    craft->mWasAiming = craft->x708_;
    craft->x184_(true, true);
    VideoSetWide(true);
    fn_7FCCDAAC(&lbl_7FDF6310, false);
    craft->Reset(0x80);
    Placement back;
    fn_7FC40D88(craft, &back);
    if (!IsInSpace()) {
        const f32 height = craft->TurnBackHeight(&back);
        if (height < 5.0f + craft->GetSphere()->mRadius) back.mPos.y += FAbs(5.0f + craft->GetSphere()->mRadius - height);
    }
    const Placement now = craft->mPlace;
    craft->x49c_ = back;
    VecNeg(&back.mAxis.z, &back.mAxis.z);
    VecNeg(&back.mAxis.x, &back.mAxis.x);
    craft->mPlace = back;               // for the camera only
    CameraEdge(lbl_80095DC8, &back);
    craft->mPlace = now;
    craft->TurnLike(&back);
    craft->mHealth.x34_();
}

bool CraftAtEdge(Craft* craft) {
    bool outside = false;
    if (craft->mStatus & kTurningBack) craft->x48c_ += gObjectDelta;
    if (gCraftManager.x0f4_ && craft->OutOfBounds(&gCraftManager.mLimitsMin, &gCraftManager.mLimitsMax, true)) outside = true;
    if (outside) {
        if (!(craft->mStatus & kTurningBack)) fn_7FC408C0(craft);
    } else {
        if (craft->TurnBackDone(0)) {
            craft->Reset(0x80);
            craft->mStatus &= ~kTurningBack;
            SetState(craft, kCraftFlying);
            craft->x48c_ = 0.0f;
            CameraEdgeEnd(lbl_80095DC8, true);
            VideoSetWide(false);
            fn_7FCCDAAC(&lbl_7FDF6310, true);
            craft->TurnLike(&craft->x49c_);
            craft->mHealth.x38_();
            if (craft->mWasAiming) craft->AimStart();
        }
        craft->x4e0_ = craft->GetPosition();
        craft->x4ec_ = true;
    }
    return craft->mStatus & kTurningBack;
}

void fn_7FC40D88(Craft* craft, Placement* out) {
    Vec3 way;
    const Vec3 goal = craft->x490_;
    VecSub(&way, &goal, &craft->x4e0_);
    Vec3 dir = way;
    fn_7FC90D50(&dir);
    Placement back = gGame.x1d4_;
    LookAlong(&back, &dir);
    if (back.mAxis.y.y < 0.0f) {
        VecNeg(&back.mAxis.y, &back.mAxis.y);
        VecNeg(&back.mAxis.x, &back.mAxis.x);
    }
    back.mPos = craft->x4e0_;
    if (!IsInSpace()) {
        const f32 ground = fn_7FC33714(&back.mPos, nullptr);
        if (back.mPos.y < ground + craft->GetSphere()->mRadius) back.mPos.y = ground + craft->GetSphere()->mRadius;
    }
    *out = back;
}

// Nothing in the game calls it. Up to half of the way it goes one way, then back on the other side.
void CraftTurnBackPos(Craft*, Vec3* out, f32 part) {
    VecZero(out);
    f32 share;
    if (part > 0.5f)
        share = 1.0f - (part - 0.5f) / 0.5f;
    else
        share = part / 0.5f;
    out->z = fn_80053A18(Radians(90.0f * share));
    const f32 angle = 270.0f + 270.0f * share;
    out->x = fn_80053A18(Radians(angle));
    if (!(angle >= 450.0)) out->x = (1.0f + out->x) / 2.0f;
    if (part > 0.5f) out->x *= -1.0f;
}

bool CraftTurnBackDone(Craft* craft, u32) {
    if ((craft->mStatus & kTurningBack) && craft->x48c_ >= kTurnBackTime) return true;
    return false;
}

bool CraftTurnBackStep(Craft* craft) {
    const f32 radius = craft->GetSphere()->mRadius;         // not used, both
    const f32 height = craft->GetSphere()->mRadius;
    const f32 part = craft->x48c_ / kTurnBackTime;
    if (part >= 1.0f) {
        craft->TurnLike(&craft->x49c_);
        craft->MoveToPlace(&craft->x49c_);
        return false;
    }
    Placement turned = craft->x49c_;
    VecNeg(&turned.mAxis.z, &turned.mAxis.z);
    VecNeg(&turned.mAxis.x, &turned.mAxis.x);
    Mtx34 m;
    Vec3 pos;
    CraftRollMatrix(&gCraftManager, &m, &turned, kRollBone, part);
    craft->SetRotation(&m);
    fn_7FC90F78(&pos, &m);
    if (!IsInSpace()) {
        const f32 ground = fn_7FC33714(&pos, nullptr);
        if (pos.y < ground + craft->GetSphere()->mRadius) pos.y = ground + craft->GetSphere()->mRadius;
    }
    VecScaledDiff(&craft->mPlace.x30_, &pos, &craft->mPlace.mPos, 1.0f / gObjectDelta);
    if (!IsZero(&craft->mPlace.x30_, 1e-6f)) {
        craft->mPlace.x3c_ = fn_7FC90A9C(&craft->mPlace.x30_);
    } else {
        VecZero(&craft->mPlace.x30_);
        craft->mPlace.x3c_ = 0.0f;
    }
    return true;
}

f32 CraftPitchShare(Craft* craft) {
    if (!gCraftManager.x0f4_) return 1.0f;
    if (craft->IsAboveGround()) return 1.0f;
    if (IsInSpace()) return 1.0f;
    const f32 top = craft->Ceiling();
    const f32 y = craft->mPlace.mPos.y;
    const f32 bottom = gCraftManager.mLimitsMin.y;
    const f32 range = gCraftManager.X128();
    f32 share = 1.0f;
    const f32 pitch = craft->mSteerTurn.x * craft->mPlace.mAxes[1][1];
    if (y >= top - range && pitch < 0.0f) {
        if (y >= top)
            share = 0.0f;
        else
            share = FAbs(top - y) / range;
    } else if (y <= bottom + range && pitch > 0.0f) {
        if (y <= bottom)
            share = 0.0f;
        else
            share = FAbs(bottom - y) / range;
    }
    return share;
}

static inline bool IsLimited(const CraftManager* manager) { return manager->x0f4_; }
static inline const Vec3* LowLimits(const CraftManager* manager) { return &manager->mLimitsMin; }
static inline const Vec3& LowLimits(const CraftManager& manager) { return *LowLimits(&manager); }
static inline const Vec3& PositionOf(const Placement& place) { return place.mPos; }
static inline f32 TimeOut(const Craft* craft) { return craft->x710_; }
static inline void SetTimeOut(Craft* craft, f32 time) { craft->x710_ = time; }
static inline void AddTimeOut(Craft* craft, f32 time) { craft->x710_ += time; }
static inline Vec3& NextVelocity(Craft* craft) { return craft->mNextVelocity; }
static inline f32 NextClimb(const Craft* craft) { return craft->mNextVelocity.y; }
static inline void SetNextClimb(Craft* craft, f32 speed) { craft->mNextVelocity.y = speed; }

// Pushes it back harder the longer it is too high or too low, but not while it points steeply the right way.
bool CraftKeepHeight(Craft* craft) {
    craft->mStatus = craft->GetStatus() & ~kTooHigh;
    if (!IsLimited(&gCraftManager)) return false;
    if (IsInSpace()) return false;
    const f32 top = craft->Ceiling();
    f32 range, bottom, y;
    y = PositionOf(craft->GetPlace()).y;
    bottom = LowLimits(gCraftManager).y;
    range = gCraftManager.X128();
    if (craft->x12c_() < 1.0f)
        range = craft->GetData()->X0a0();
    else if (craft->GetData()->IsAboveGround())
        return false;
    if (y >= top - range) {
        if (y > top) {
            AddTimeOut(craft, gObjectDelta);
            const f32 time = TimeOut(craft);
            const f32 up = craft->GetPlace().mAxes[2][1];
            f32 strength = time / 2.0f;
            if (up > -0.3f) {
                f32 share = 1.0f;
                if (up < 0.3f) share = (0.3f + up) / 0.6f;
                strength *= share;
                if (craft->mNextVelocity.y >= 0.0f) {
                    NextVelocity(craft).y += strength * (top - y);
                } else {
                    const f32 push = strength * (top - y);
                    if (FAbs(NextClimb(craft)) < FAbs(push)) SetNextClimb(craft, craft->mNextVelocity.y + push);
                }
            }
        } else {
            SetTimeOut(craft, 0.0f);
        }
    } else if (y < bottom + gCraftManager.X12c()) {
        if (y < bottom) {
            AddTimeOut(craft, gObjectDelta);
            const f32 time = TimeOut(craft);
            const f32 up = craft->GetPlace().mAxes[2][1];
            f32 strength = time / 2.0f;
            if (up < 0.3f) {
                f32 share = 1.0f;
                if (up > 0.0f) share -= up / 0.3f;
                strength *= share;
                if (craft->mNextVelocity.y >= 0.0f) {
                    NextVelocity(craft).y += strength * (bottom - y);
                } else {
                    const f32 push = strength * (bottom - y);
                    if (FAbs(NextClimb(craft)) < FAbs(push)) SetNextClimb(craft, craft->mNextVelocity.y + push);
                }
            }
        } else {
            SetTimeOut(craft, 0.0f);
        }
    } else {
        SetTimeOut(craft, 0.0f);
    }
    return false;
}
