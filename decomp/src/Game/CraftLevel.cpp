#include "Game/CraftEdge.hpp"

#include "Engine/DebugText.hpp"
#include "Engine/Math.hpp"
#include "Game/Craft.hpp"
#include "Game/CraftBase.hpp"
#include "Game/Level.hpp"
#include "Game/ObjectRegistry.hpp"


// In mStatus. The names of the first two are the game's own words for it, the others guesses.
enum {
    kAutoPitch = 1,
    kAutoRoll = 2,
    kTooHigh = 0x10,
    kKeepSpeed = 0x20,
    kNoSteering = 0x40,
    kNoOtherTurn = 0x80,
    kNoSweep = 0x100,
    kNoLeveling = 0x200,
    kTurnedFor = 0x400,         // x474_ is where it turns
    kNoPitch = 0x1000
};
enum { kPrintLeveling = 8 };    // in x760_

static inline bool HasStatus(const Craft* craft, u32 bits) { return craft->mStatus & bits; }
static inline void SetStatus(Craft* craft, u32 bits) { craft->mStatus |= bits; }
static inline void ClearStatus(Craft* craft, u32 bits) { craft->mStatus &= ~bits; }

static inline bool IsNothing(const Vec3* v) {
    if (0.0f == v->x && 0.0f == v->y && 0.0f == v->z) return true;
    return false;
}

bool CraftLevelsPitch(Craft* craft) {
    if (craft->GetState() == kCraftAtEdge || (!craft->GetData()->IsAboveGround() && (craft->GetStatus() & kTooHigh)) ||
        (craft->GetStatus() & kNoLeveling)) {
        SetStatus(craft, kAutoPitch);
        return true;
    }
    if (!craft->x6f9_) {
        ClearStatus(craft, kAutoPitch);
        return false;
    }
    if (craft->GetData()->IsAboveGround() && craft->x134_(craft->x514_) > 0.0f) {
        ClearStatus(craft, kAutoPitch);
        return false;
    }
    if (0.0f == fn_7FC2EA70(craft->GetInput(), craft->GetInput()->mAxis) &&
        0.0f == fn_7FC2EA70(craft->GetInput(), craft->GetInput()->x10c_) &&
        !(craft->GetInput()->Button(craft->GetInput()->x0e4_) && craft->x170_())) {
        if (FAbs(craft->GetPitch()) > craft->GetData()->X0cc()) {
            if (!CraftNearsLevel(craft)) SetStatus(craft, kAutoPitch);
        } else if (FAbs(craft->GetPitch()) < craft->GetData()->X0d0()) {
            ClearStatus(craft, kAutoPitch);
        }
    } else {
        ClearStatus(craft, kAutoPitch);
    }
    return craft->mStatus & kAutoPitch;
}

// Upright, in a craft that is not near the level.
static inline bool PointsUp(Craft* craft) { return !CraftNearsLevel(craft) && craft->mPlace.mAxes[1][1] > 0.0f; }

bool CraftLevelsBank(Craft* craft) {
    if (craft->GetState() == kCraftAtEdge || (craft->GetStatus() & kNoLeveling)) {
        SetStatus(craft, kAutoRoll);
        return true;
    }
    if (!craft->x6fa_) {
        ClearStatus(craft, kAutoRoll);
        return false;
    }
    if (craft->GetData()->IsAboveGround() && craft->x134_(craft->x514_) > 0.0f) {
        ClearStatus(craft, kAutoRoll);
        return false;
    }
    ClearStatus(craft, kAutoRoll);
    if (craft->x700_ || FAbs(CraftAngleToUp(craft)) < 40.0f) return false;
    if (craft->x701_) return false;
    const bool steep = PointsUp(craft) && FAbs(craft->mPlace.mAxes[2][1]) > 0.45f;
    if ((0.0f == fn_7FC2EA70(craft->GetInput(), craft->GetInput()->mAxis) &&
         0.0f == fn_7FC2EA70(craft->GetInput(), craft->GetInput()->x10c_)) ||
        steep) {
        if (FAbs(craft->GetBank()) > craft->GetData()->X0dc()) {
            if (craft->GetInput()->Button(craft->GetInput()->x0e4_) && craft->x170_())
                ClearStatus(craft, kAutoRoll);
            else
                SetStatus(craft, kAutoRoll);
        }
    }
    return craft->mStatus & kAutoRoll;
}

f32 CraftLevelPitchSpeed(Craft* craft) {
    f32 speed = -craft->mPitch * craft->GetData()->X0c8();
    if (HasStatus(craft, kTooHigh)) speed *= 4.0f;
    return speed;
}

f32 CraftLevelBankSpeed(Craft* craft) { return -craft->mBank * craft->GetData()->X0d4(); }

void CraftAutoLevel(Craft* craft) {
    if (craft->LevelsBank()) {
        craft->mOtherTurn.z = craft->LevelBankSpeed();
        if (craft->X760() & kPrintLeveling) DebugPrint("Auto Roll Active - %f\n", craft->mOtherTurn.z);
    } else {
        if (craft->X760() & kPrintLeveling) DebugPrint("Auto Roll Off\n");
    }
    if (craft->LevelsPitch()) {
        craft->mOtherTurn.x = craft->LevelPitchSpeed();
        if (craft->X760() & kPrintLeveling) DebugPrint("Auto Pitch Active - %f\n", craft->mOtherTurn.x);
    } else {
        if (craft->X760() & kPrintLeveling) DebugPrint("Auto Pitch Off\n");
    }
    if (craft->AtEdge()) craft->TurnBackStep();
}

enum { kBrake = 8, kThrottle = 9, kLasers = 10, kMissiles = 11 };       // in CraftInput's mMasks

static inline f32 Largest(f32 a, f32 b, f32 c) { return a > b ? (a > c ? a : c) : (b > c ? b : c); }

static inline bool IsSteered(const Craft* craft) {
    return 0.0f != fn_7FC2EA70(craft->mInput, craft->mInput->mAxis) || 0.0f != fn_7FC2EA70(craft->mInput, craft->mInput->x10c_);
}
static inline f32 LasersNow(const CraftInput* input) {
    const f32 right = fn_7FC2EA70(input, input->x114_[7]);
    const f32 left = fn_7FC2EA70(input, input->x114_[6]);
    return Largest(input->Button(input->mMasks[kLasers]), left, right);
}
static inline f32 BrakeNow(const CraftInput* input) {
    return input->Button(input->mMasks[kBrake]) + fn_7FC2EA70(input, input->x114_[1]);
}
static inline f32 ThrottleNow(const CraftInput* input) {
    return input->Button(input->mMasks[kThrottle]) + fn_7FC2EA70(input, input->x114_[0]);
}
static inline bool IsTouched(const Craft* craft) {
    return IsSteered(craft) || LasersNow(craft->GetInput()) || craft->GetInput()->Button(craft->GetInput()->mMasks[kMissiles]) ||
           ThrottleNow(craft->GetInput()) || craft->GetInput()->Button(craft->GetInput()->mWingsMask) || BrakeNow(craft->GetInput());
}

// One of the objects that the mission's script named is in view.
static inline bool SeesObject() {
    if (!gCraftManager.mObjectCount) return false;
    for (u32 i = 0; i < gCraftManager.mObjectCount; i++) {
        const ObjectId id = LevelObjectFirst(gCraftManager.mObjects[i], nullptr);
        if (id != kNoObject) {
            WObject* object = ObjectById(id);
            if (object && object->mTable->InView(object)) return true;
        }
    }
    return false;
}

void CraftGoHome(Craft* craft, const Placement* home, u32 object, u8 any, bool wait) {
    bool touched;
    if (any)
        touched = IsTouched(craft);
    else
        touched = IsSteered(craft);
    if (touched || (!(craft->mStatus & kTurnedFor) && SeesObject())) {
        craft->mStatus &= ~kTurnedFor;
        craft->x704_ = craft->GetData()->X0e0();
        return;
    }
    if (wait) {
        craft->x704_ -= gObjectDelta;
        if (0.0f != craft->GetData()->X0e0() && craft->x704_ > 0.0f) return;
        craft->x704_ = 0.0f;
    }
    Vec3 way;
    VecSub(&way, &home->mPos, &craft->mPlace.mPos);
    Vec3 dir = way;
    const f32 distance = fn_7FC90D50(&dir);
    bool near = false;
    if (0.0f == craft->mHomeRange) {
        if (object != kNoObject) {
            WObject* target = ObjectResolve(object);
            ObjectSphere sphere;
            target->mTable->FindSphere(target, &sphere);
            near = distance <= 1.5f * sphere.mRadius;
        }
    } else {
        near = distance <= craft->mHomeRange;
    }
    const f32 cosine = VecDot(&dir, &craft->mPlace.mAxis.z);
    if (VecDot(&way, &craft->mPlace.mAxis.z) >= 0.0f || near) {
        if (!(craft->mStatus & kTurnedFor) || FAbs(Degrees(fn_7FC8DE10(cosine))) < craft->GetData()->X0ec()) {
            craft->mStatus &= ~kTurnedFor;
            return;
        }
    }
    Placement to = *home;
    LookAlong(&to, &dir);
    to.mPos = craft->mPlace.mPos;
    Placement now = craft->mPlace;
    PlacementTurnLike(&now, &to, gObjectDelta * Radians(craft->GetData()->X0e8()));
    Mtx34 m;
    PlacementMatrix(&now, &m);
    fn_7FC8F184(&craft->x474_, &m);
    craft->mStatus |= kTurnedFor;
    craft->mStatus |= kNoOtherTurn;
}

f32 CraftGroundShare(Craft* craft, f32 height) {
    const f32 most = craft->mData->x088_;
    if (height >= most) return 0.0f;
    if (height <= 0.0f) return 1.0f;
    const f32 share = (most - height) / most;
    return Clamp(share, 0.0f, 1.0f);
}

// Points y that way; where z would stand on it, z becomes the old y, turned round if that pointed up.
static inline void FixAhead(Placement* place, const Vec3* up) {
    if (fn_7FC8F99C(FAbs(VecDot(&place->mAxis.z, up)), 1.0f, 0.001f)) {
        place->mAxis.z = place->mAxis.y;
        if (place->mAxis.y.y > 0.0f) VecScale(&place->mAxis.z, &place->mAxis.z, -1.0f);
    }
}

void CraftFollowGround(Craft* craft, const Vec3* up, Vec4* rotation) {
    if (craft->x12c_() < 1.0f) {
        craft->mStatus &= ~kTurnedFor;
        if (craft->mSteerTurn.x < 0.0f && craft->mPlace.mAxes[2][1] >= 0.0f) {
            if (craft->x12c_() > 0.3f)
                craft->mSteerTurn.x *= craft->x12c_();
            else
                craft->mStatus |= kNoPitch;
        }
        return;
    }
    if (!IsNothing(&craft->mSteerTurn)) {
        craft->mStatus &= ~kTurnedFor;
        if (craft->x514_ < craft->GetData()->X084() && craft->mSteerTurn.x > 0.0f) craft->mSteerTurn.x *= craft->x134_(craft->x538_);
        return;
    }
    const f32 part = craft->x134_(craft->x514_);
    if (part <= 0.0f) {
        craft->mStatus &= ~kTurnedFor;
        return;
    }
    // the nearer the ground, the more it leans the way that does
    const Vec3 levelUp = gGame.x1d4_.mAxis.y;
    const Vec3 groundUp = *up;
    Vec4 level, ground, between;
    fn_7FC8EBB0(&level, &levelUp, 0.0f);
    fn_7FC8EBB0(&ground, &groundUp, 0.0f);
    Vec3 wanted = *up;
    fn_7FC8F0C4(&between, &level, &ground, part);
    fn_7FC8E9E0(&wanted, up, &between);
    fn_7FC90D50(&wanted);
    Placement to = craft->mPlace;
    FixAhead(&to, &wanted);
    to.mAxis.y = wanted;
    PlacementSquareAround(&to, kAxisY);
    Placement now = craft->mPlace;
    f32 turn = FAbs(Degrees(fn_7FC8DE10(VecDot(&craft->mPlace.mAxis.y, &wanted))));
    turn *= 5.0f;
    if (fn_7FC8F99C(turn, 0.0f, 0.005f)) {
        *rotation = craft->mNextRotation;
        craft->mStatus |= kNoOtherTurn;
        return;
    }
    PlacementTurnLike(&now, &to, gObjectDelta * Radians(turn));
    Mtx34 m;
    PlacementMatrix(&now, &m);
    fn_7FC8F184(rotation, &m);
    craft->mStatus |= kTurnedFor;
    craft->mStatus |= kNoOtherTurn;
}

// Near the ground the nose goes up from it, near the ceiling down.
void CraftKeepOffGround(Craft* craft, const Vec3* up, Vec4* rotation) {
    bool high = false;
    f32 share;                  // not used
    if (craft->x12c_() < 1.0f) {
        high = true;
        share = craft->x12c_();
    } else if (craft->x538_ < craft->GetData()->X084()) {
        share = craft->x134_(craft->x538_);
    } else {
        return;
    }
    Mtx34 m;
    Placement to;
    fn_7FC8F304(&m, rotation);
    PlacementReset(&to);
    PlacementFromMatrix(&to, &m);
    if ((high && VecDot(&to.mAxis.z, up) <= 0.0f) || (!high && VecDot(&to.mAxis.z, up) >= 0.0f)) return;
    FixAhead(&to, up);
    to.mAxis.y = *up;
    PlacementSquareAround(&to, kAxisX);
    Placement now;
    PlacementReset(&now);
    PlacementFromMatrix(&now, &m);
    f32 turn = FAbs(Degrees(fn_7FC8DE10(VecDot(&now.mAxis.z, &to.mAxis.z))));
    if (!high)
        turn *= 4.0f;
    else
        turn *= 2.0f;
    if (!fn_7FC8F99C(turn, 0.0f, 0.005f)) {
        PlacementTurnLike(&now, &to, gObjectDelta * Radians(turn));
        PlacementMatrix(&now, &m);
        fn_7FC8F184(rotation, &m);
    }
}

// The same near the top and the bottom of the level, which counts for craft that fly freely.
void CraftKeepInHeight(Craft* craft, const Vec3* up, Vec4* rotation) {
    if (gCraftManager.x0f4_ && !IsInSpace()) {
        bool high = false;
        const f32 top = craft->Ceiling();
        const f32 bottom = gCraftManager.mLimitsMin.y;
        const f32 y = craft->mPlace.mPos.y;
        const f32 range = gCraftManager.X128();
        if (y < top - range && y > bottom + range) return;
        if (y >= top - range) high = true;
        Mtx34 m;
        Placement to;
        fn_7FC8F304(&m, rotation);
        PlacementReset(&to);
        PlacementFromMatrix(&to, &m);
        if ((high && VecDot(&to.mAxis.z, up) <= 0.0f) || (!high && VecDot(&to.mAxis.z, up) >= 0.0f)) return;
        FixAhead(&to, up);
        if (to.mAxis.y.y >= 0.0f)
            to.mAxis.y = *up;
        else
            VecScale(&to.mAxis.y, up, -1.0f);
        VecSubScaled(&to.mAxis.z, &to.mAxis.z, &to.mAxis.y, VecDot(&to.mAxis.z, &to.mAxis.y));
        PlacementSquareAround(&to, kAxisZ);
        Placement now;
        PlacementReset(&now);
        PlacementFromMatrix(&now, &m);
        f32 turn = FAbs(Degrees(fn_7FC8DE10(VecDot(&now.mAxis.z, &to.mAxis.z))));
        turn *= 2.0f;
        if (!fn_7FC8F99C(turn, 0.0f, 0.005f)) {
            PlacementTurnLike(&now, &to, gObjectDelta * Radians(turn));
            PlacementMatrix(&now, &m);
            fn_7FC8F184(rotation, &m);
        }
    }
}

static inline f32 LengthOf(const Vec3* v) { return IsZero(v, 1e-6f) ? 0.0f : fn_7FC90A9C(v); }

static inline f32 Dot4(const Vec4* a, const Vec4* b) {
    return a->w * b->w + VecDot(reinterpret_cast<const Vec3*>(a), reinterpret_cast<const Vec3*>(b));
}

static inline f32 Lerp(f32 a, f32 b, f32 t) { return a + t * (b - a); }

void CraftGoStep(Craft* craft) {
    Mtx34 m;
    Vec4 to;
    Vec3 speed;
    const WObject* object = ObjectById(craft->x64c_);
    craft->mStatus |= kKeepSpeed;
    craft->mStatus |= kNoSteering;
    craft->mStatus |= kNoSweep;
    craft->mStatus |= kNoOtherTurn;
    if (!object) {
        craft->Free();
        return;
    }
    Vec3 way;
    VecSub(&way, &craft->mGoTo.mPos, &craft->mPlace.mPos);
    LengthOf(&way);             // not used
    PlacementMatrix(&craft->mGoTo, &m);
    fn_7FC8F184(&to, &m);
    craft->x474_ = craft->mRotation;
    const f32 angle = FAbs(Degrees(fn_7FC8DE10(Dot4(&craft->mRotation, &to))));
    if (craft->x6b4_ > 0.5f + craft->GetData()->GetTurnRate()) {
        craft->Hold();
        return;
    }
    craft->x6b4_ += gObjectDelta;
    f32 part = Clamp(craft->x6b4_ / craft->GetData()->GetTurnRate(), 0.0f, 1.0f);
    part = fn_7FC68038(7, part, 0.0f, 1.0f, false);
    speed.x = Lerp(craft->mFromPos.x, craft->mGoTo.mPos.x, part);
    speed.y = Lerp(craft->mFromPos.y, craft->mGoTo.mPos.y, part);
    speed.z = Lerp(craft->mFromPos.z, craft->mGoTo.mPos.z, part);
    VecSub(&speed, &speed, &craft->mPlace.mPos);
    VecScale(&speed, &speed, 1.0f / gObjectDelta);
    craft->mPlace.x3c_ = fn_7FC90A9C(&speed);
    craft->mPlace.x30_ = speed;
    if (angle >= 1.0f) fn_7FC8F0C4(&craft->x6b8_, &craft->mFromRotation, &to, part);
}

void CraftHoldStep(Craft* craft) {
    Vec3 way;
    VecSub(&way, &craft->mGoTo.mPos, &craft->mPlace.mPos);
    if (!IsNothing(&way)) {
        VecScale(&craft->mPlace.x30_, &way, 1.0f / gObjectDelta);
        craft->mPlace.x3c_ = fn_7FC90A9C(&craft->mPlace.x30_);
        craft->Move();
    } else {
        VecZero(&craft->mPlace.x30_);
        craft->mPlace.x3c_ = 0.0f;
        VecZero(&craft->mMove);
    }
}

// Three seconds up from what it stood on, faster and faster.
void CraftTurnStep(Craft* craft) {
    const WObject* object = ObjectById(craft->x64c_);
    craft->mStatus |= kKeepSpeed;
    craft->mStatus |= kNoSteering;
    craft->mStatus |= kNoSweep;
    craft->mStatus |= kNoLeveling;
    if (!object) {
        craft->Free();
        return;
    }
    craft->x6b4_ += gObjectDelta;
    f32 part = craft->x6b4_ / 3.0f;
    if (part > 1.0f) {
        SetState(craft, kCraftFlying);
        return;
    }
    part = Clamp(part, 0.0f, 1.0f);
    Vec3 speed = object->mPlace.mAxis.y;
    const f32 length = part * craft->mData->mMinSpeed;
    VecScale(&speed, &speed, length);
    craft->mPlace.x3c_ = length;
    craft->mPlace.x30_ = speed;
}
