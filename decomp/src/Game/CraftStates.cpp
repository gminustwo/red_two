#include "Game/CraftSend.hpp"
#include "Game/CraftStates.hpp"
#include "Game/ObjectRegistry.hpp"
#include "Game/Stats.hpp"
#include "Game/WObject.hpp"

// The state is read again on purpose: the game does so too.
static inline void SetState(Craft* craft, s32 state) {
    if (craft->mState != state) craft->mLastState = *(volatile CraftState*)&craft->mState;
    craft->mState = CraftState(state);
}

void CraftSendOver(Craft* craft) { craft->mHealth.x34_(); }

void CraftSendTo(Craft* craft, u32 what, const Placement* to) { SendCraft(craft, what, to); }

f32 fn_7FC35CE4(const Vec3* a, const Vec3* b) { return VecDot(a, b); }

void CraftHold(Craft* craft) {
    SetState(craft, kCraftHeld);
    craft->mFromSpeed = 0.0f;
    craft->x6b4_ = 0.0f;
    VecZero(&craft->mPlace.x30_);
    craft->mPlace.x3c_ = 0.0f;
}

bool CraftIsSent(Craft* craft) {
    if (craft->mState == kCraftGoing || craft->mState == kCraftTurning || craft->mState == kCraftHeld) return true;
    return false;
}

void CraftSendOnto(Craft* craft, u32 object, const Placement* to) {
    if (craft->mState != kCraftFlying) return;
    if (const WObject* target = ObjectById(object)) {
        const Vec3* up = reinterpret_cast<const Vec3*>(target->mPlace.mAxes[1]);
        Vec3 pos;
        VecSubScaled(&pos, &to->mPos, up, VecDot(&to->mPos, up));
        VecAddScaled(&pos, &pos, up, VecDot(&craft->mPlace.mPos, up));
        craft->SetPosition(&pos);
    }
    SetState(craft, kCraftGoing);
    craft->x64c_ = object;
    craft->mGoTo = *to;
    craft->mFromSpeed = craft->mPlace.x3c_;
    craft->mFromPos = craft->mPlace.mPos;
    craft->mFromRotation = craft->mRotation;
    craft->x6b4_ = 0.0f;

    Vec4 toRotation, fromRotation;
    Mtx34 toMatrix, fromMatrix;
    PlacementMatrix(&craft->mPlace, &fromMatrix);
    PlacementMatrix(to, &toMatrix);
    fn_7FC8F184(&fromRotation, &fromMatrix);
    fn_7FC8F184(&toRotation, &toMatrix);
    const f32 cosine = fromRotation.w * toRotation.w +
                       fn_7FC35CE4(reinterpret_cast<const Vec3*>(&fromRotation), reinterpret_cast<const Vec3*>(&toRotation));
    const f32 angle = FAbs(fn_7FC8DE10(cosine));
    craft->mTurnTime = angle / craft->GetData()->GetTurnRate();
    craft->x1e8_();
}

void CraftSetGoTo(Craft* craft, const Placement* to) { craft->mGoTo = *to; }

static inline CraftState StateOf(const Craft* craft) {
    const CraftState state = craft->mState;
    return state;
}

void CraftFree(Craft* craft) {
    craft->mHealth.x38_();
    const CraftState state = craft->mState;
    if (state == kCraftGoing || StateOf(craft) == kCraftTurning || StateOf(craft) == kCraftHeld) {
        if (craft->mState != kCraftFlying) craft->mLastState = craft->GetState();
        craft->mState = kCraftFlying;
        craft->x64c_ = kNoObject;
    }
}

u32 CraftNumForces(Craft* craft) { return craft->mNumForces; }
u8 fn_7FC36034(Craft* craft) { return craft->x715_; }
u8 fn_7FC3603C(Craft* craft) { return craft->x716_; }

bool fn_7FC36044(Craft*, const HitInfo* hit) {
    switch (hit->mKind) {
    case 1:
    case 2:
    case 3:
    case 4:
        return true;
    }
    return false;
}

const CraftEngine* CraftGetEngine(Craft* craft, u32 engine) { return &craft->mEngines[engine]; }

bool fn_7FC3607C(Craft*) { return true; }
bool fn_7FC36084(Craft*) { return true; }

// A craft without moving wings.
f32 CraftNoWingPosition(Craft*) { return 1.0f; }
bool CraftNoWingsClosed(Craft*) { return false; }
bool CraftNoWingsMoving(Craft*) { return false; }
bool fn_7FC360A4(Craft*) { return false; }
bool fn_7FC360AC(Craft*) { return false; }
void CraftNoPoseModel(Craft*) {}
CraftTurret* CraftGetTurret(Craft* craft, u32 turret) { return &craft->mTurrets[turret]; }
bool CraftNoViewPos(Craft*, Vec3*, s32) { return false; }
bool CraftNoViewTarget(Craft*, Vec3*, s32) { return false; }
f32 CraftGetX484(Craft* craft) { return craft->x484_; }

// What only some craft's weapons do.
void fn_7FC360E0(CraftHealth*) {}
void fn_7FC360E4(CraftHealth*) {}
void fn_7FC360E8(CraftHealth*) {}
void fn_7FC360EC(CraftHealth*) {}
void fn_7FC360F0(CraftHealth*) {}
bool fn_7FC360F4(CraftHealth*) { return false; }
