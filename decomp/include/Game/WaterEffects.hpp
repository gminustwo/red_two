#pragma once

#include "Engine/Camera.hpp"
#include "Engine/Glide.hpp"
#include "Engine/ModelPackage.hpp"
#include "Engine/Vec.hpp"
#include "Game/MissionTables.hpp"
#include "Game/WObject.hpp"
#include "System/IndexList.hpp"
#include "types.h"

// Splashes and ripples on water: two models that grow, fade out and may follow an object.

struct WaterEffect {
    union {
        Placement mPlace;           // only the axes and the position are used, the rest is overwritten:
        struct {
            u8 x00_[0x30];
            Vec3 mSize;             // +0x30
            f32 mDelay;             // +0x3C: seconds until it shows
            f32 mFadeFrom;          // +0x40: how far it is, 0 to 1, when it starts to fade
        } mNow;
    };
    Vec3 mGrowth;                   // +0x44
    Vec3 mStart;                    // +0x50: the size at first
    Color mColor;                   // +0x5C
    ObjectId mObject;               // +0x60: it stays where it was on this one
    Vec3 mOnObject;                 // +0x64
    Glide mDone;                    // +0x70: 0 to 1
    u8 mAlpha;                      // +0x90: at first

};
CHECK_OFFSETOF(WaterEffect, mColor, 0x5C);
CHECK_OFFSETOF(WaterEffect, mDone, 0x70);
CHECK_SIZEOF(WaterEffect, 0x94);

struct WaterEffects {
    enum { kSplash, kRipple, kNumKinds };

    IndexList* mUsed[kNumKinds];
    WaterEffect* mEffects[kNumKinds];       // +0x08: null for none of them
    StaticModel* mModels[kNumKinds];        // +0x10
};
CHECK_SIZEOF(WaterEffects, 0x18);

extern WaterEffects gWaterEffects;

void WaterEffectsInit(s32 maxSplashes, s32 maxRipples);
void WaterEffectsClose();
void WaterEffectsClear();
void WaterEffectsUpdate(f32 dt);
void WaterEffectsDraw(const Camera* camera);
void WaterSplashUpdate(WaterEffect* effect, u16 index, f32 dt);
void WaterRippleUpdate(WaterEffect* effect, u16 index, f32 dt);
// from and to are sizes and may be null, color too. The effect lasts `seconds` and is `age` seconds old already.
void WaterSplashAdd(const Placement* place, ObjectId object, const Vec3* from, const Vec3* to, const Color* color,
                    f32 seconds, f32 age, f32 fadeFrom, f32 delay);
void WaterRippleAdd(const Placement* place, ObjectId object, const Vec3* from, const Vec3* to, const Color* color,
                    f32 seconds, f32 age, f32 fadeFrom, f32 delay);
