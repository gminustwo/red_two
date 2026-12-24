#include "Game/WaterEffects.hpp"

#include "Engine/Math.hpp"
#include "Engine/Placement.hpp"
#include "Game/Effects.hpp"
#include "Game/ObjectRegistry.hpp"
#include "System/Heap.hpp"
#include "System/Memory.hpp"

WaterEffects gWaterEffects;

void WaterEffectsInit(s32 maxSplashes, s32 maxRipples) {
    MemClear(&gWaterEffects, sizeof(gWaterEffects));
    if (maxSplashes > 0) {
        gWaterEffects.mModels[WaterEffects::kSplash] = EffectModelLoad("_watersplash/watersplash", false, false, false);
        gWaterEffects.mEffects[WaterEffects::kSplash] =
            static_cast<WaterEffect*>(HeapAlloc(maxSplashes * sizeof(WaterEffect), 0));
        gWaterEffects.mUsed[WaterEffects::kSplash] = IndexListNew(maxSplashes);
    }
    if (maxRipples > 0) {
        gWaterEffects.mModels[WaterEffects::kRipple] = EffectModelLoad("_waterripple/waterripple", true, true, false);
        gWaterEffects.mEffects[WaterEffects::kRipple] =
            static_cast<WaterEffect*>(HeapAlloc(maxRipples * sizeof(WaterEffect), 0));
        gWaterEffects.mUsed[WaterEffects::kRipple] = IndexListNew(maxRipples);
    }
}

void WaterEffectsClose() {
    IndexListDelete(gWaterEffects.mUsed[WaterEffects::kSplash]);
    HeapFree(gWaterEffects.mEffects[WaterEffects::kSplash]);
    IndexListDelete(gWaterEffects.mUsed[WaterEffects::kRipple]);
    HeapFree(gWaterEffects.mEffects[WaterEffects::kRipple]);
    for (long i = WaterEffects::kNumKinds - 1; i >= 0; i--) {
        if (gWaterEffects.mModels[i]) StaticModelDelete(gWaterEffects.mModels[i]);
    }
    MemClear(&gWaterEffects, sizeof(gWaterEffects));
}

void WaterEffectsClear() {
    u16 i, next;
    if (gWaterEffects.mEffects[WaterEffects::kSplash]) {
        i = IndexListFirst(gWaterEffects.mUsed[WaterEffects::kSplash]);
        if (i != IndexList::kNone) {
            do {
                next = IndexListNext(gWaterEffects.mUsed[WaterEffects::kSplash], i);
                IndexListGive(gWaterEffects.mUsed[WaterEffects::kSplash], i);
                i = next;
            } while (i != IndexList::kNone);
        }
    }
    if (gWaterEffects.mEffects[WaterEffects::kRipple]) {
        i = IndexListFirst(gWaterEffects.mUsed[WaterEffects::kRipple]);
        if (i != IndexList::kNone) {
            do {
                next = IndexListNext(gWaterEffects.mUsed[WaterEffects::kRipple], i);
                IndexListGive(gWaterEffects.mUsed[WaterEffects::kRipple], i);
                i = next;
            } while (i != IndexList::kNone);
        }
    }
}

void WaterEffectsUpdate(f32 dt) {
    if (gWaterEffects.mEffects[WaterEffects::kSplash]) {
        u16 next, i;
        i = IndexListFirst(gWaterEffects.mUsed[WaterEffects::kSplash]);
        if (i != IndexList::kNone) {
            do {
                next = IndexListNext(gWaterEffects.mUsed[WaterEffects::kSplash], i);
                WaterEffect* const effect = &gWaterEffects.mEffects[WaterEffects::kSplash][i];
                WaterSplashUpdate(effect, i, dt);
                i = next;
            } while (i != IndexList::kNone);
        }
    }
    if (gWaterEffects.mEffects[WaterEffects::kRipple]) {
        u16 next, i;
        i = IndexListFirst(gWaterEffects.mUsed[WaterEffects::kRipple]);
        if (i != IndexList::kNone) {
            do {
                next = IndexListNext(gWaterEffects.mUsed[WaterEffects::kRipple], i);
                WaterEffect* const effect = &gWaterEffects.mEffects[WaterEffects::kRipple][i];
                WaterRippleUpdate(effect, i, dt);
                i = next;
            } while (i != IndexList::kNone);
        }
    }
}

void WaterEffectsDraw(const Camera* camera) {
    u16 i;
    if (gWaterEffects.mEffects[WaterEffects::kSplash] &&
        IndexListFirst(gWaterEffects.mUsed[WaterEffects::kSplash]) != IndexList::kNone) {
        i = IndexListFirst(gWaterEffects.mUsed[WaterEffects::kSplash]);
        while (i != IndexList::kNone) {
            WaterEffect* effect = &gWaterEffects.mEffects[WaterEffects::kSplash][i];
            Mtx34 place;
            const f32 delay = effect->mNow.mDelay;
            if (delay == 0.0f) {
                fn_7FC90610(&place, &camera->mWorld, PlacementMatrixStretched(&effect->mPlace, &place, &effect->mNow.mSize));
                StaticModelSetColor(gWaterEffects.mModels[WaterEffects::kSplash], effect->mColor.r, effect->mColor.g,
                                    effect->mColor.b, effect->mColor.a);
                StaticModelDraw(gWaterEffects.mModels[WaterEffects::kSplash], &place, 0, 0);
            }
            i = IndexListNext(gWaterEffects.mUsed[WaterEffects::kSplash], i);
        }
    }
    if (gWaterEffects.mEffects[WaterEffects::kRipple] &&
        IndexListFirst(gWaterEffects.mUsed[WaterEffects::kRipple]) != IndexList::kNone) {
        i = IndexListFirst(gWaterEffects.mUsed[WaterEffects::kRipple]);
        while (i != IndexList::kNone) {
            WaterEffect* effect = &gWaterEffects.mEffects[WaterEffects::kRipple][i];
            Mtx34 place;
            const f32 delay = effect->mNow.mDelay;
            if (delay == 0.0f) {
                fn_7FC90610(&place, &camera->mWorld, PlacementMatrixStretched(&effect->mPlace, &place, &effect->mNow.mSize));
                StaticModelSetColor(gWaterEffects.mModels[WaterEffects::kRipple], effect->mColor.r, effect->mColor.g,
                                    effect->mColor.b, effect->mColor.a);
                StaticModelDraw(gWaterEffects.mModels[WaterEffects::kRipple], &place, 0, 0);
            }
            i = IndexListNext(gWaterEffects.mUsed[WaterEffects::kRipple], i);
        }
    }
}

static inline f32 PartLeft(f32 done, f32 from) { return (1.0f - done) / (1.0f - from); }

// The splash and the ripple have the same code but for their list.
static inline void EffectUpdate(WaterEffect* effect, s32 kind, u16 index, f32 dt) {
    Mtx34 m;
    Vec3 size;
    if (effect->mNow.mDelay > 0.0f) {
        if ((effect->mNow.mDelay -= dt) > 0.0f) return;
        effect->mNow.mDelay = 0.0f;
    }
    if (!(effect->mDone.mDone >= 1.0f)) {
        const f32 done = effect->mDone.mValue;
        if (done < 0.5f)
            size.y = effect->mStart.y + 2.0f * (effect->mGrowth.y * done);
        else
            size.y = effect->mStart.y + 2.0f * (effect->mGrowth.y * (1.0f - done));     // and down again
        size.x = effect->mStart.x + 2.0f * (effect->mGrowth.x * done);
        size.z = effect->mStart.z + 2.0f * (effect->mGrowth.z * done);
        effect->mNow.mSize = size;
        const f32 now = GlideUpdate(&effect->mDone, dt);
        if (now > effect->mNow.mFadeFrom) {
            const f32 left = PartLeft(now, effect->mNow.mFadeFrom);
            effect->mColor.a = FClamp(effect->mAlpha * left, 0.0f, 255.0f);
        }
        if (effect->mObject != kNoObject) {
            const Placement* place = ObjectPlace(effect->mObject);
            if (place) {
                fn_7FC8F9F0(&effect->mPlace.mPos, PlacementMatrix(place, &m), &effect->mOnObject);
            } else {
                effect->mObject = kNoObject;
            }
        }
    } else {
        IndexListGive(gWaterEffects.mUsed[kind], index);
    }
}

void WaterSplashUpdate(WaterEffect* effect, u16 index, f32 dt) { EffectUpdate(effect, WaterEffects::kSplash, index, dt); }
void WaterRippleUpdate(WaterEffect* effect, u16 index, f32 dt) { EffectUpdate(effect, WaterEffects::kRipple, index, dt); }

static inline void Set(Vec3* v, f32 x, f32 y, f32 z) {
    v->x = x;
    v->y = y;
    v->z = z;
}

static inline void EffectAdd(s32 kind, const Placement* place, ObjectId object, const Vec3* from, const Vec3* to,
                             const Color* color, f32 seconds, f32 age, f32 fadeFrom, f32 delay) {
    if (!gWaterEffects.mEffects[kind]) return;
    const u16 index = IndexListTake(gWaterEffects.mUsed[kind]);
    if (index == IndexList::kNone) return;
    WaterEffect* effect = &gWaterEffects.mEffects[kind][index];
    effect->mPlace = *place;
    if (from)
        effect->mNow.mSize = *from;
    else
        Set(&effect->mNow.mSize, 0.1f, 0.1f, 0.1f);
    effect->mStart = effect->mNow.mSize;
    if (to)
        VecSub(&effect->mGrowth, to, from);
    else
        Set(&effect->mGrowth, 10.0f, 10.0f, 10.0f);
    effect->mNow.mFadeFrom = fadeFrom / seconds;
    if (color)
        effect->mColor = *color;
    else
        effect->mColor.r = effect->mColor.g = effect->mColor.b = effect->mColor.a = 255;
    effect->mAlpha = effect->mColor.a;
    effect->mNow.mDelay = delay;
    GlideStart(&effect->mDone, 0.0f, 1.0f, seconds, kGlideSine, nullptr);
    GlideJump(&effect->mDone, age / seconds);
    WObject* const on = ObjectById(object);
    if (on) {
        effect->mObject = object;
        Mtx34 m;
        fn_7FC904DC(&m, PlacementMatrix(&on->mPlace, &m));
        fn_7FC8F9F0(&effect->mOnObject, &m, &effect->mPlace.mPos);
    } else {
        effect->mObject = kNoObject;
    }
}

void WaterSplashAdd(const Placement* place, ObjectId object, const Vec3* from, const Vec3* to, const Color* color,
                    f32 seconds, f32 age, f32 fadeFrom, f32 delay) {
    EffectAdd(WaterEffects::kSplash, place, object, from, to, color, seconds, age, fadeFrom, delay);
}

void WaterRippleAdd(const Placement* place, ObjectId object, const Vec3* from, const Vec3* to, const Color* color,
                    f32 seconds, f32 age, f32 fadeFrom, f32 delay) {
    EffectAdd(WaterEffects::kRipple, place, object, from, to, color, seconds, age, fadeFrom, delay);
}
