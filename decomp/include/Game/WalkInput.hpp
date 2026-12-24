#pragma once

#include "Engine/Vec.hpp"
#include "types.h"

// The stick for somebody on foot: the pilot in the hangar.
struct WalkInput {
    enum { kNumGaits = 2 };

    Vec3 mStick;                    // where the stick points, as long as mPush: x to the right, z towards the player
    f32 mPush;                      // +0x0C: how far, 0 to 1
    f32 mAngle;                     // +0x10: degrees, -180 to 180
    f32 mFullAngle;                 // +0x14: the same from 0 to 360
    s8 mEighth;                     // +0x18: which of eight directions, -1 for none
    s32 mKind;                      // +0x1C: the last argument of the last WalkInputGait
    Vec3 mWay;                      // +0x20: the direction in the world, 1 long
    s32 mGait[kNumGaits];           // +0x2C: 0 stands, the higher the faster. The game fills only the first
    s32 mLastGait[kNumGaits];       // +0x34
    f32 mRate[kNumGaits];           // +0x3C: for the animation
    f32 mPart[kNumGaits];           // +0x44: how far between this gait and the next, 0 to 1
    u8 x4c_[8];
    f32 mLastPush[kNumGaits];       // +0x54
    bool mPressed;                  // +0x5C: button 0x800
    bool mHeld;                     // +0x5D
};
CHECK_OFFSETOF(WalkInput, mWay, 0x20);
CHECK_OFFSETOF(WalkInput, mLastPush, 0x54);
CHECK_SIZEOF(WalkInput, 0x60);

void WalkInputStick(WalkInput* input);
void WalkInputClear(WalkInput* input);
void WalkInputUpdate(WalkInput* input);
bool WalkInputWay(WalkInput* input, const void* unused, const Vec3* up);    // as the camera sees it, along the ground; false
void WalkInputGait(WalkInput* input, const void* unused, s32 unused2, s32 kind);
