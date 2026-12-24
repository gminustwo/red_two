#include "Game/CraftWake.hpp"
#include "Game/RayTests.hpp"

#include "Engine/Camera.hpp"
#include "Engine/Math.hpp"
#include "Engine/ModelPackage.hpp"
#include "Engine/Placement.hpp"
#include "Engine/Vec.hpp"
#include "Game/CraftBase.hpp"
#include "Game/CraftCamera.hpp"
#include "Game/CraftParts.hpp"
#include "Game/Game.hpp"
#include "Game/ObjectRegistry.hpp"
#include "Game/Vox.hpp"


void CraftSetX70c(Craft* craft, s32 value) { craft->x70c_ = value; }
void CraftSetX6f8(Craft* craft, u8 value) { craft->x6f8_ = value; }
void CraftSetShield(Craft* craft, f32 shield) { craft->mShield = shield; }

// x3a0_ goes along with the craft, less what the camera took back. Where it is off by more, it starts anew.
void CraftFollowCamera(Craft* craft) {
    if (gGame.x1ce_) return;
    Vec3 away, moved, pos;
    VecSub(&away, &craft->mPlace.mPos, &gObjectCamera->mPoints[0]);
    VecSub(&moved, &craft->mMove, &craft->x3ac_);
    VecAdd(&craft->x3a0_, &craft->x3a0_, &moved);
    if (FAbs(VecLengthSq(&away) - VecLengthSq(&craft->x3a0_)) > 1.0f) craft->x3a0_ = away;
    VecAdd(&pos, &gObjectCamera->mPoints[0], &craft->x3a0_);
    craft->SetPosition(&pos);
}

// How far the explosion is, a guess; 0 for a craft that is whole.
static inline s32 ExplosionStep(const Craft* craft) {
    if (craft->GetState() != kCraftDead && craft->GetState() != kCraftExploding) return 0;
    return craft->x73c_;
}

void CraftUpdate(Craft* craft) {
    craft->ClearTurns();
    craft->mStatus &= ~0x20;
    craft->mStatus &= ~0x40;
    craft->mStatus &= ~0x1000;
    craft->mStatus &= ~0x80;
    craft->mStatus &= ~0x100;
    craft->mStatus &= ~0x200;
    craft->mStatus &= ~0x800;
    craft->mStatus &= ~0x2000;
    CraftTakeOptions(craft);
    switch (craft->mState) {
    case kCraftFlyIn:
        craft->x2c4_();
        craft->x18c_();
        craft->x1d4_();
        break;
    case kCraftInScene:
        craft->mHealth.Update(gObjectDelta);
        return;
    case kCraftHeld:
        craft->HoldStep();
        return;
    case kCraftExploding:
        craft->mHealth.Update(gObjectDelta);
        craft->x2c0_();
        if (ExplosionStep(craft) == 2) return;
        break;
    case kCraftGoing:
        craft->mHealth.Update(gObjectDelta);
        craft->x2c4_();
        craft->x18c_();
        craft->GoStep();
        break;
    case kCraftTurning:
        craft->x2c4_();
        craft->x18c_();
        craft->TurnStep();
        if (craft->mState == kCraftFlying) return;
        break;
    case kCraftAtEdge:
        craft->mHealth.Update(gObjectDelta);
        craft->x1d4_();
        break;
    case kCraftFlying:
        craft->x168_(gObjectDelta + craft->x164_());
        craft->Steer();
        craft->mHealth.Update(gObjectDelta);
        craft->x2c4_();
        craft->x18c_();
        craft->x1d4_();
        break;
    case kCraftDead:
        return;
    }
    fn_7FD4F3AC(&craft->mEngine, &craft->mPlace, GetCraftCamera()->InCockpit(), gObjectDelta);
    craft->Fly();
    if (craft->mVoxR2) VoxUpdate(craft->mVoxR2, gObjectDelta);
    if (craft->mVox) VoxUpdate(craft->mVox, gObjectDelta);
    craft->x130_();
    ModelPoseFor(craft, craft->mModel);
    RaysMoveObject(reinterpret_cast<WObject*>(craft), craft->mTreeItem);
    craft->EffectsUpdate();
    const u32 id = craft->mId;
    fn_7FC85E00(id, craft->mModel, &craft->mPlace, craft->mClass, craft->WingsOpen());
    craft->x304_();
}

bool CraftWingsOpen(Craft*) { return true; }
void CraftSetX71c(Craft* craft, f32 value) { craft->x71c_ = value; }
f32 CraftGetX71c(Craft* craft) { return craft->x71c_; }
void fn_7FC31218(Craft*) {}

// -180 to 180
static inline f32 WrapDegrees(f32 angle) {
    f32 rest = fn_7FC8E90C(180.0f + angle, 360.0f);
    if (rest < 0.0f)
        rest += 180.0f;
    else
        rest -= 180.0f;
    return rest;
}

static inline void Normalize(Vec4* q) {
    Vec3* v = reinterpret_cast<Vec3*>(q);
    const f32 scale = 1.0f / fn_7FC8E954(q->w * q->w + VecLengthSq(v));
    VecScale(v, v, scale);
    q->w *= scale;
}

bool CraftSetTurn(Craft* craft, const Vec4* rotation) {
    craft->mRotation = *rotation;
    Normalize(&craft->mRotation);
    Mtx34 m;
    const Vec3 pos = craft->mPlace.mPos;
    fn_7FC8F304(&m, &craft->mRotation);
    PlacementFromScaledMatrix(&craft->mPlace, &m);
    craft->mPlace.mPos = pos;
    PlacementSquareClean(&craft->mPlace);
    CraftFindInLevel(craft);
    PlacementMatrix(&craft->x600_, &m);
    fn_7FC354BC(&m, reinterpret_cast<Vec3*>(&craft->mPitch));
    craft->mPitch = WrapDegrees(craft->mPitch);
    craft->x444_ = WrapDegrees(craft->x444_);
    craft->mBank = WrapDegrees(craft->mBank);
    if (VecDot(&craft->x5bc_.mAxis.y, &craft->mPlace.mAxis.x) > 0.0f)
        craft->x44c_ = true;
    else
        craft->x44c_ = false;
    if (craft->mCockpit) {
        craft->mCockpit->mPlace.mAxis.z = craft->mPlace.mAxis.z;
        craft->mCockpit->mPlace.mAxis.y = craft->mPlace.mAxis.y;
        craft->mCockpit->mPlace.mAxis.x = craft->mPlace.mAxis.x;
    }
    return true;
}

void CraftSetRotation(Craft* craft, const Mtx34* m) {
    Vec4 rotation;
    fn_7FC8F184(&rotation, m);
    craft->x114_(&rotation);
}

void CraftTurnLike(Craft* craft, const Placement* place) {
    Mtx34 m;
    PlacementMatrix(place, &m);
    craft->SetRotation(&m);
}

void CraftSetPosition(Craft* craft, const Vec3* pos) {
    craft->mPlace.mPos = *pos;
    if (craft->mCockpit) craft->mCockpit->mPlace.mPos = *pos;
    RaysMoveObject(reinterpret_cast<WObject*>(craft), craft->mTreeItem);
}

void CraftMoveToPlace(Craft* craft, const Placement* place) { craft->SetPosition(&place->mPos); }

void CraftMoveToMatrix(Craft* craft, const Mtx34* m) {
    Vec3 pos;
    fn_7FC90F78(&pos, m);
    craft->SetPosition(&pos);
}

static inline void SetLevel(Craft* craft, const Placement* level, bool both) {
    craft->x5bc_ = *level;
    if (both) gGame.x1d4_ = craft->x5bc_;
}

void fn_7FC315E8(Craft* craft, const Placement* level, bool both) { SetLevel(craft, level, both); }

void fn_7FC31654(Craft* craft, const Vec3* up) {
    Vec3 ahead, side;
    Placement level;
    if (FAbs(up->z) < FAbs(up->x) || FAbs(up->z) < FAbs(up->y)) {
        ahead.x = 0.0f;
        ahead.y = 0.0f;
        ahead.z = 1.0f;
    } else {
        ahead.x = 0.0f;
        ahead.y = 1.0f;
        ahead.z = 0.0f;
    }
    fn_7FC8FC40(&side, up, &ahead);
    fn_7FC8FC40(&ahead, &side, up);
    PlacementReset(&level);
    level.mAxis.y = *up;
    level.mAxis.z = ahead;
    PlacementSquare(&level);
    SetLevel(craft, &level, false);
}

// The turn is worked out, but never used.
void fn_7FC317B0(Craft* craft) {
    Mtx34 m;
    Placement level;
    fn_7FC8FF80(&m, craft->mHome->mAngles.x);
    fn_7FC908C0(&m, craft->mHome->mAngles.y);
    fn_7FC90960(&m, craft->mHome->mAngles.z);
    fn_7FC907C8(&m, &craft->mHome->mPos);
    PlacementReset(&level);
    level.mPos = craft->mHome->mPos;
    SetLevel(craft, &level, true);
}

void CraftFindInLevel(Craft* craft) {
    Mtx34 m;
    Vec4 rotation;
    Placement level;                    // left over, it seems: not used
    PlacementMatrix(&craft->x5bc_, &m);
    fn_7FC8FD64(&m, &craft->mPlace.mPos, 3);
    fn_7FC9025C(&m, &m);
    fn_7FC8F184(&rotation, &m);
    craft->x600_ = craft->GetPlace();
    PlacementRotate(&craft->x600_, &rotation);
}
