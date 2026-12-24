#include "Engine/ModelQueue.hpp"

#include "Engine/ModelBody.hpp"
#include "Engine/Renderer.hpp"
#include "Engine/StaticModel.hpp"
#include "Game/Weather.hpp"

enum { kMaxQueued = 512 };

QueuedModel gQueued[kMaxQueued];
u16 gQueueOrder[kMaxQueued];
f32 gQueueDepths[kMaxQueued];
u16 gNumQueued;
extern u32 lbl_8009619C;                                    // the lights in use, a guess

void fn_7FD24234() { gNumQueued = 0; }

void fn_7FD24240() {
    if (gNumQueued == 0) return;
    if (gNumQueued >= 2) {
        if (gNumQueued == 2 && gQueueDepths[0] < gQueueDepths[1])
            ModelQueueSwap(0, 1);
        else if (gNumQueued > 2)
            ModelQueueSort(0, gNumQueued - 1);
    }
    fn_7FD2DED4(1);
    fn_7FD341D0(lbl_80096200, 1.0f);
    for (u32 i = 0; i < gNumQueued; i++) {
        QueuedModel* const item = &gQueued[gQueueOrder[i]];
        if (item->mIsStatic) {
            u32 mode;
            StaticModel* const model = item->mStatic;
            const ModelColor color = StaticModelColor(model);
            if (item->mLights != 1) fn_7FD2DED4(item->mLights);
            if (1.0f != item->mRendererDetail) fn_7FD341D0(lbl_80096200, item->mRendererDetail);
            mode = fn_7FD2CF18(item->mWeatherMode);
            fn_7FD276B8(model, &item->mColor);
            fn_7FD276CC(model, &item->mPlace, item->mSecond, item->mFlags | 0x80, item->mDetail);
            fn_7FD276B8(model, &color);
            fn_7FD2CF18(mode);
            if (item->mLights != 1) fn_7FD2DED4(1);
            if (1.0f != item->mRendererDetail) fn_7FD341D0(lbl_80096200, 1.0f);
        } else {
            ModelBody* const body = item->mBody;
            if (item->mLights != 1) fn_7FD2DED4(item->mLights);
            if (1.0f != item->mRendererDetail) fn_7FD341D0(lbl_80096200, item->mRendererDetail);
            const u32 mode = fn_7FD2CF18(item->mWeatherMode);
            fn_7FD25E08(body, &item->mPlace, item->mSecond, item->mFlags | 0x80, 0.0f, item->mShadow, item->mDetail, 0,
                        item->mFade);
            fn_7FD2CF18(mode);
            if (item->mLights != 1) fn_7FD2DED4(1);
            if (1.0f != item->mRendererDetail) fn_7FD341D0(lbl_80096200, 1.0f);
        }
    }
}

void ModelQueueAdd(ModelBody* body, const Mtx34* place, bool second, u32 flags, u32 detail, Shadow* shadow, f32 depth, f32 fade) {
    if (gNumQueued >= kMaxQueued) return;
    gQueueDepths[gNumQueued] = depth;
    gQueueOrder[gNumQueued] = gNumQueued;
    QueuedModel* const item = &gQueued[gNumQueued++];
    item->mBody = body;
    item->mFlags = flags;
    item->mPlace = *place;
    item->mSecond = second;
    item->mIsStatic = false;
    item->mDetail = detail;
    item->mShadow = shadow;
    item->mFade = fade;
    item->mLights = lbl_8009619C;
    item->mRendererDetail = fn_7FD341C8(lbl_80096200);
    item->mWeatherMode = lbl_80096180->mMode;
}

void fn_7FD2458C(StaticModel* model, const Mtx34* place, bool second, u32 flags, u32 detail) {
    if (gNumQueued >= kMaxQueued) return;
    gQueueDepths[gNumQueued] = -place->m[2][3];
    gQueueOrder[gNumQueued] = gNumQueued;
    QueuedModel* const item = &gQueued[gNumQueued++];
    item->mStatic = model;
    item->mFlags = flags;
    item->mPlace = *place;
    item->mSecond = second;
    item->mIsStatic = true;
    item->mDetail = detail;
    item->mLights = lbl_8009619C;
    item->mRendererDetail = fn_7FD341C8(lbl_80096200);
    item->mColor = StaticModelColor(model);
    item->mWeatherMode = lbl_80096180->mMode;
}

void ModelQueueSwap(s32 a, s32 b) {
    const u16 old = gQueueOrder[a];
    gQueueOrder[a] = gQueueOrder[b];
    gQueueOrder[b] = old;
}

void ModelQueueSort(s32 first, s32 last) {
    if (first >= last) return;
    ModelQueueSwap(first, (first + last) >> 1);
    s32 middle = first;
    for (s32 i = first + 1; i <= last; i++)
        if (gQueueDepths[gQueueOrder[i]] > gQueueDepths[gQueueOrder[first]]) ModelQueueSwap(++middle, i);
    ModelQueueSwap(first, middle);
    ModelQueueSort(first, middle - 1);
    ModelQueueSort(middle + 1, last);
}
