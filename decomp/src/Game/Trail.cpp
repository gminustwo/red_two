#include "Game/Trail.hpp"

#include "Engine/Math.hpp"
#include "Engine/Placement.hpp"
#include "Engine/Renderer.hpp"
#include "Game/CraftParts.hpp"
#include "Game/NewObject.hpp"
#include "Game/ObjectRegistry.hpp"
#include "Sdk/GX.hpp"
#include "System/Heap.hpp"
#include "System/Runtime.hpp"

extern const u32 gTrailTable[];
extern const TypeInfo lbl_80093B10;     // WObject
extern const TypeInfo lbl_80093B18;     // OBJFXTrail

GXColor lbl_80093B20 = {255, 255, 255, 255};

enum { kTrailKind = 0x38 };

void fn_7FC7AD78(ObjectId* out, f32 length, f32 step, f32 width, f32 growth) {
    gObjectPriority = 4;
    Trail* trail = TrailNew();
    if (trail) {
        TrailInit(trail, length, step, width, growth);
        *out = trail->mId;
    } else {
        *out = kNoObject;
    }
}

static inline Trail* AsTrail(WObject* object) {
    return static_cast<Trail*>(fn_8004DDF8(object, 0x80, &lbl_80093B18, &lbl_80093B10, 0));
}

void fn_7FC7AE18(ObjectId* id) {
    if (*id == kNoObject) return;
    WObject* object = ObjectById(*id);
    if (!object) return;
    Trail* trail = AsTrail(object);
    if (trail) trail->mStopped = true;
}

void fn_7FC7AE74(ObjectId* id, const Placement* place) {
    if (*id == kNoObject) return;
    WObject* object = ObjectById(*id);
    if (!object) return;
    Trail* trail = AsTrail(object);
    if (trail) TrailMove(trail, place);
}

// Null for none
static inline const TrailPoint* Newest(const Trail& trail) {
    if (trail.mCount == 0) return nullptr;
    s32 i = trail.mNext - 1;
    if (i < 0) i = trail.mMost - 1;
    return &trail.mPoints[i];
}

static inline f32 Distance(const Vec3* a, const Vec3* b) {
    Vec3 way;
    VecSub(&way, a, b);
    return fn_7FC90A9C(&way);
}

void TrailMove(Trail* trail, const Placement* place) {
    const TrailPoint* newest = Newest(*trail);
    TrailPoint* head = &trail->mHead;
    head->mPos = place->mPos;
    head->mUp = place->mAxis.y;
    head->mAlpha = 1.0f;
    if (!newest || Distance(&newest->mPos, &place->mPos) >= trail->mStep) {
        TrailAddPoint(trail, place);
        trail->mOnPoint = true;
    } else {
        trail->mOnPoint = false;
    }
}

void TrailInit(Trail* trail, f32 length, f32 step, f32 width, f32 growth) {
    trail->mStep = step;
    trail->mMost = fn_8004F5DC(0.5f + length / step);
    trail->mNext = 0;
    trail->mCount = 0;
    trail->mUnseen = 0;
    trail->mWidth = width;
    trail->mGrowth = growth;
    trail->mOnPoint = false;
    trail->mStopped = false;
    trail->mPoints = static_cast<TrailPoint*>(HeapAlloc(trail->mMost * sizeof(TrailPoint), 8));
    WObjectAddKind(trail, 0);
    WObjectAddKind(trail, kTrailKind);
}

struct NewTrail : NewObject {
    TABLE(NewTrail)
    TrailPoint* mPoints;
    u8 xe4_[0x40];

    NewTrail() {
        SET_TABLE(gTrailTable);
        mPoints = nullptr;
    }
};
CHECK_SIZEOF(NewTrail, sizeof(Trail));

Trail* TrailNew() {
    NewTrail* trail = new NewTrail;
    return reinterpret_cast<Trail*>(trail);
}

static inline void FreeAny(void* memory) {
    if (memory) HeapFree(memory);
}

void TrailDestroy(WObject* object) {
    FreeAny(static_cast<Trail*>(object)->mPoints);
    WObject* trail = object;
    if (trail) trail->mTable->Delete(trail, 1);
}

WObject* TrailDelete(WObject* object, s16 how) {
    if (object) {
        SetTable(object, 0x80, gTrailTable);
        WObjectDelete(object, 0);
        if (how > 0) WObjectFree(object);
    }
    return object;
}

void TrailAddPoint(Trail* trail, const Placement* place) {
    trail->mPoints[trail->mNext].mPos = place->mPos;
    trail->mPoints[trail->mNext].mUp = place->mAxis.y;
    trail->mPoints[trail->mNext].mAlpha = 1.0f;
    trail->mNext = (trail->mNext + 1) % trail->mMost;
    if (trail->mCount < trail->mMost) trail->mCount++;
}

void TrailUpdate(WObject* object) {
    Trail* trail = static_cast<Trail*>(object);
    if (trail->mStopped && trail->mUnseen >= 2) ObjectDelete(trail);
}

static inline void Fade(TrailPoint* point) { point->mAlpha = FClamp(point->mAlpha - gObjectDelta, 0.0f, 1.0f); }

static inline u8 AlphaOf(const TrailPoint* point, f32 fade) { return 128.0f * fade * point->mAlpha; }

// A vertex: its color is the picture's alpha alone, in the green of an RGB565.
static inline void Vertex(const Vec3* pos, u8 alpha) {
    GXPosition3f32(pos->x, pos->y, pos->z);
    gGxFifo.mU16 = alpha << 3;
}

static inline void SetColor(const GXColor* color) { fn_80034614(4, *color); }

void TrailDraw(WObject* object, s32 pass) {
    Trail* trail = static_cast<Trail*>(object);
    if (pass != 2) return;
    TrailPoint* point = trail->First();
    bool seen = false;
    if (point) {
        TrailPoint* before;
        if (trail->mOnPoint) {
            Fade(point);
            before = point;
            point = trail->Next();
        } else {
            before = &trail->mHead;
        }
        if (point) {
            fn_7FD33BDC(lbl_80096200);
            fn_80036468(0, 15, 15, 15, 12);
            fn_8003656C(0, 0, 0, 0, 1, 0);
            fn_800364E8(0, 7, 7, 7, 5);
            fn_8003662C(0, 0, 0, 0, 1, 0);
            fn_80036AEC(0, 255, 255, 4);
            SetColor(&lbl_80093B20);
            fn_800347C8(4, 1, 1, 0, 0, 2, 1);
            fn_80036A18(7, 0, 0, 7, 0);
            fn_80036F74(1, 4, 5, 0);
            fn_800370F8(1, 3, 0);
            fn_80037170(1);
            fn_8003477C(1);
            fn_80036C8C(1);
            fn_80032AA4(0);
            fn_800322F4();
            fn_80031E54(9, 1);
            fn_80031E54(11, 1);
            fn_80032340(0, 9, 1, 4, 0);
            fn_80032340(0, 11, 0, 0, 0);
            fn_800333A4(0);
            fn_8003777C(&gObjectCamera->mWorld, 0);
            fn_8003785C(0);
            fn_80036920(0, 1, 0);

            Vec3 way, wayBefore, upBefore, up, upEdgeBefore, side, sideBefore, wayMean, upMean;
            Vec3 now[4], then[4];
            GXColor unused;             // something of four bytes stood here
            f32 fadeBefore, fade, widthBefore = 1.0f, width = 1.0f;
            fadeBefore = 1.0f;
            const f32 growth = trail->mGrowth / f32(trail->mMost);
            bool going = false;
            Vec3* const newWay = &wayMean;
            Vec3* const newUp = &upMean;
            for (u32 i = 0; point; i++) {
                VecSub(&way, &point->mPos, &before->mPos);
                const Vec3 *u, *w;
                if (going) {
                    VecScaledSum(newWay, &way, &wayBefore, 0.5f);
                    fn_7FC90D24(newWay);
                    VecScaledSum(newUp, &point->mUp, &upBefore, 0.5f);
                    fn_7FC90D24(newUp);
                    w = newWay;
                    u = newUp;
                } else {
                    w = &way;
                    u = &point->mUp;
                }
                fn_7FC8FC40(&side, u, w);
                fn_7FC8FC40(&up, w, &side);
                fn_7FC90D24(&side);
                fn_7FC90D24(&up);
                if (!going) {
                    sideBefore = side;
                    upEdgeBefore = up;
                }
                const u32 half = trail->mCount / 2;
                if (i > half)
                    fade = 1.0f - FAtMost(f32(i - half) / f32(half), 1.0f);
                else
                    fade = 1.0f;
                u8 any;
                u32 alpha, alphaBefore = AlphaOf(before, fadeBefore);
                alpha = AlphaOf(point, fade);
                if ((any = alphaBefore) || (any = alpha)) {
                    f32 size = trail->mWidth * widthBefore;
                    seen = true;
                    VecAddScaled(&then[0], &before->mPos, &upEdgeBefore, size);
                    VecAddScaled(&then[1], &before->mPos, &sideBefore, size);
                    size = -size;
                    VecAddScaled(&then[2], &before->mPos, &upEdgeBefore, size);
                    VecAddScaled(&then[3], &before->mPos, &sideBefore, size);
                    size = trail->mWidth * width;
                    VecAddScaled(&now[0], &point->mPos, &up, size);
                    VecAddScaled(&now[1], &point->mPos, &side, size);
                    size = -size;
                    VecAddScaled(&now[2], &point->mPos, &up, size);
                    VecAddScaled(&now[3], &point->mPos, &side, size);
                    fn_80033130(0x98, 0, 10);
                    for (u32 k = 0; k < 4; k++) {
                        Vertex(&now[k], alpha);
                        Vertex(&then[k], alphaBefore);
                    }
                    Vertex(&now[0], alpha);
                    Vertex(&then[0], alphaBefore);
                }
                point->mAlpha = FClamp(point->mAlpha - gObjectDelta, 0.0f, 1.0f);
                widthBefore = width;
                width = FAtMost(width + growth, 5.0f);
                fadeBefore = fade;
                wayBefore = way;
                upBefore = point->mUp;
                sideBefore = side;
                upEdgeBefore = up;
                before = point;
                going = true;
                point = trail->Next();
            }
            fn_80036920(0, 0, 0);
        }
    }
    Fade(&trail->mHead);
    if (!seen)
        trail->mUnseen++;
    else
        trail->mUnseen = 0;
}
