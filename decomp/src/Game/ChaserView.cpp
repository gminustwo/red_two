#include "Engine/Math.hpp"
#include "Game/ChaserView.hpp"
#include "Game/Craft.hpp"
#include "Game/CraftCamera.hpp"
#include "Game/CraftParts.hpp"
#include "Game/ObjectRegistry.hpp"
#include "Game/Vox.hpp"
#include "System/Heap.hpp"

const f32 kFar = 1e37f;
const f32 kDegrees = 57.29578f;

ChaserView::ChaserView() { ChaserViewReset(this); }

// The compiler's form of a destructor: kind says whether to free the memory as well.
ChaserView* fn_7FC2D888(ChaserView* view, s16 kind) {
    if (view) {
        ChaserViewReset(view);
        if (kind > 0) MemDelete(view);
    }
    return view;
}

void ChaserViewReset(ChaserView* view) {
    view->mOn = false;
    view->mTime = 0.0f;
    view->mObject = kNoObject;
    view->mLast = kNoObject;
    view->mWait = 0.0f;
    view->mFindRange = 100.0f;
    view->mKeepRange = 150.0f;
    view->mFindAngle = 30.0f;
    view->mKeepAngle = 45.0f;
    view->mMinTime = 2.0f;
    view->mStayTime = 0.0f;
}

static inline f32 Distance(ObjectId id) {
    const Placement& own = gCraftManager.mCraft->GetPlace();
    const Placement* place = ObjectPlace(id);
    if (!place) return kFar;
    Vec3 way;
    VecSub(&way, &place->mPos, &own.mPos);
    return fn_7FC90A9C(&way);
}

bool ChaserViewSees(ChaserView* view, ObjectId id, f32 range, f32 angle) {
    if (Distance(id) > range) return false;
    const Placement& own = gCraftManager.mCraft->GetPlace();
    const Placement* place = ObjectPlace(id);
    if (!place) return false;
    const WObject* object = ObjectById(id);
    if (!object || object->mSide == gCraftManager.mCraft->mSide) return false;
    if (VecDot(&own.mAxis.z, &place->mAxis.z) < 0.0f) return false;
    if (fn_7FC8F99C(place->x3c_, 0.0f, 1e-6f)) return false;
    Vec3 way;
    VecSub(&way, &place->mPos, &own.mPos);
    fn_7FC90D50(&way);
    VecScale(&way, &way, -1.0f);
    const f32 cosine = VecDot(&way, &own.mAxis.z);
    if (cosine < 0.0f) return false;
    if (FAbs(kDegrees * fn_7FC8DE10(cosine)) < angle) return true;
    return false;
}

ObjectId ChaserViewFind(ChaserView* view) {
    enum { kMost = 5 };
    Placement from;
    Vec3 dir;
    ObjectSearch search;
    ObjectId found[kMost];
    f32 straight = 1.0f;        // the cosine of no angle at all
    const f32 cosine = fn_80053884(view->GetFindAngle());
    const f32 range = view->GetFindRange();
    const s32 kinds[2] = {0x30, kNumObjectKinds};
    from = gCraftManager.mCraft->GetPlace();
    search.mHow = kSearchNearestFirst | kSearchCone;
    search.mWidth = straight;
    search.mCosine = cosine;
    search.mNear = 0.0f;
    VecScale(&dir, &from.mAxis.z, -range);
    const s32 count = ObjectsFind(found, kMost, &from, &dir, &search, kinds);
    if (count == 0) return kNoObject;
    for (s32 i = 0; i < count; i++) {
        if (view->mLast != found[i] && ChaserViewSees(view, found[i], view->GetFindRange(), view->GetFindAngle())) return found[i];
    }
    return kNoObject;
}

static inline bool Watching() { return GetCraftCamera()->IsMode(CameraView::kWatch); }
static inline void StopWatching() {
    if (Watching()) CameraWatchEnd(lbl_80095DC8);
}

void ChaserViewEnd(ChaserView* view) {
    if (view->mOn) {
        view->mLast = view->mObject;
        view->mWait = 10.0f;
        view->mOn = false;
        view->mObject = kNoObject;
    }
    StopWatching();
}

void ChaserViewUpdate(ChaserView* view, f32 dt) {
    if (!gCraftManager.GetCraft()->x338_() || GetCraftCamera()->IsMode(CameraView::kMode14) || !gCraftManager.mCraft->X714()) {
        view->Stop();
        StopWatching();
        return;
    }
    view->mWait -= dt;
    if (view->GetWait() > 0.0f) return;
    if (view->GetStayTime() != 0.0f && view->IsOn() && Watching() && view->GetTime() < view->GetMinTime() + view->GetStayTime() &&
        view->HasObject() && ObjectById(view->GetObject())) {
        view->mTime += dt;
        return;
    }
    if (view->HasObject() && !ChaserViewSees(view, view->GetObject(), view->GetKeepRange(), view->GetKeepAngle())) {
        view->Stop();
    }
    const ObjectId old = view->GetObject();
    if (old == kNoObject) {
        view->mObject = ChaserViewFind(view);
        if (view->GetObject() == view->GetLast()) view->mObject = kNoObject;
    }
    if (view->HasObject()) {
        if (!view->IsOn()) {
            view->Start(view->GetObject());
        }
        if ((old != view->GetObject() || !Watching()) && view->GetTime() > view->GetMinTime()) {
            CameraWatch(lbl_80095DC8, view->GetObject());
            if (gCraftManager.mCraft->GetVox()) VoxRequest(gCraftManager.mCraft->GetVox(), 2);
        }
    } else {
        StopWatching();
    }
    if (view->IsOn()) {
        view->mTime += dt;
        if (Watching() && view->HasObject()) CameraWatchMore(lbl_80095DC8, view->GetObject());
    } else {
        view->mTime = 0.0f;
    }
}
