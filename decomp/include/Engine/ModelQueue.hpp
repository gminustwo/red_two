#pragma once

#include "Engine/ModelPackage.hpp"
#include "Engine/Vec.hpp"
#include "types.h"

// (0x7FD24234 to 0x7FD24970) See-through models wait here until the others are drawn, then the farthest is drawn first.

struct QueuedModel {
    union {
        ModelBody* mBody;
        StaticModel* mStatic;
    };
    u32 mFlags;                     // +0x04
    Mtx34 mPlace;                   // +0x08
    u8 mSecond;                     // +0x38
    u8 mIsStatic;                   // +0x39
    u32 mDetail;                    // +0x3C
    Shadow* mShadow;                // +0x40: these two are not for static ones
    f32 mFade;                      // +0x44
    u32 mLights;                    // +0x48: these four are how things stood when it was put here
    f32 mRendererDetail;            // +0x4C
    ModelColor mColor;              // +0x50: only for static ones
    u32 mWeatherMode;               // +0x54
};
CHECK_OFFSETOF(QueuedModel, mSecond, 0x38);
CHECK_SIZEOF(QueuedModel, 0x58);

void fn_7FD24234();
void fn_7FD24240();
void ModelQueueAdd(ModelBody* body, const Mtx34* place, bool second, u32 flags, u32 detail, Shadow* shadow, f32 depth, f32 fade);
void fn_7FD2458C(StaticModel* model, const Mtx34* place, bool second, u32 flags, u32 detail);
void ModelQueueSwap(s32 a, s32 b);
void ModelQueueSort(s32 first, s32 last);           // by depth, the farthest first
