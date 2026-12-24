#pragma once

#include "Engine/Vec.hpp"
#include "Engine/Math.hpp"
#include "Engine/Placement.hpp"
#include "Game/Craft.hpp"

f32 fn_7FC35CE4(const Vec3* a, const Vec3* b);      // the dot product

// Notes where the craft is and where it goes, and turns it over to that (state 4). Every craft with moving wings has this
// inside a function of its own.
inline void SendCraft(Craft* craft, u32 what, const Placement* to) {
    if (craft->mState == 4) return;
    craft->x64c_ = what;
    craft->mGoTo = *to;
    craft->mFromSpeed = craft->mPlace.x3c_;
    craft->mFromPos = craft->mPlace.mPos;
    craft->mFromRotation = craft->mRotation;
    craft->x6b8_ = craft->mRotation;
    craft->x6b4_ = 0.0f;

    Mtx34 fromMatrix, toMatrix;
    Vec4 fromRotation, toRotation;
    PlacementMatrix(&craft->mPlace, &fromMatrix);
    PlacementMatrix(to, &toMatrix);
    fn_7FC8F184(&fromRotation, &fromMatrix);
    fn_7FC8F184(&toRotation, &toMatrix);
    const f32 cosine = fromRotation.w * toRotation.w +
                       fn_7FC35CE4(reinterpret_cast<const Vec3*>(&fromRotation), reinterpret_cast<const Vec3*>(&toRotation));
    const f32 angle = FAbs(fn_7FC8DE10(cosine));
    craft->mTurnTime = angle / craft->GetData()->GetTurnRate();
    if (craft->mState != 4) craft->mLastState = *(volatile CraftState*)&craft->mState;
    craft->mState = CraftState(4);
    craft->mPlace.x3c_ = 0.0f;
    VecZero(&craft->mPlace.x30_);
}
