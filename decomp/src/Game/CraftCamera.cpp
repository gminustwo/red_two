#include "Game/CraftCamera.hpp"

#include "Engine/Math.hpp"
#include "Engine/Placement.hpp"
#include "Engine/Vec.hpp"
#include "Engine/Video.hpp"
#include "Game/Ai.hpp"
#include "Game/CameraView.hpp"
#include "Game/Craft.hpp"
#include "Game/Game.hpp"
#include "Game/Hud.hpp"
#include "Game/Level.hpp"
#include "Game/Listener.hpp"
#include "Game/ObjectRegistry.hpp"
#include "Game/Stats.hpp"
#include "System/Random.hpp"

#ifdef __MWERKS__
#define EXPANDED                    // the game's compiler expands small functions defined above by itself
#else
#define EXPANDED inline __attribute__((used))
#endif

// Objects

inline f32 Lerp(f32 a, f32 b, f32 t) { return a + t * (b - a); }

static inline bool NearZero(const Vec3* v, f32 most) {
    if (FAbs(v->x) <= most && FAbs(v->y) <= most && FAbs(v->z) <= most) return true;
    return false;
}

static inline bool NearTo(const Vec3* a, const Vec3* b, f32 most) {
    if (FAbs(a->x - b->x) <= most && FAbs(a->y - b->y) <= most && FAbs(a->z - b->z) <= most) return true;
    return false;
}

static inline f32 Length(const Vec3* v) {
    if (NearZero(v, 1e-6f)) return 0.0f;
    return fn_7FC90A9C(v);
}

// VecSub is too deep here for the compiler to expand: it wrote it out as VecSub, after CameraWatch.
static inline f32 Distance(const Vec3* a, const Vec3* b) {
    Vec3 way;
    VecSub(&way, a, b);
    const bool here = NearZero(&way, 1e-6f);
    f32 length;
    if (here)
        length = 0.0f;
    else
        length = fn_7FC90A9C(&way);
    return length;
}

static inline void SetVec(Vec3* v, f32 x, f32 y, f32 z) {
    v->x = x;
    v->y = y;
    v->z = z;
}

static inline Craft* GetCraft() { return gCraftManager.GetCraft(); }
static inline CraftManager* GetCraftManager() { return &gCraftManager; }

static inline bool Parallel(const Vec3* a, const Vec3* b) {
    const f32 dot = VecDot(a, b);
    return fn_7FC8F99C(FAbs(dot), 1.0f, 1e-6f);
}

// The missions, or parts of them, where the ground doesn't matter to the camera.
static inline void CopyView(CameraView* to, const CameraView* from) { *to = *from; }
static inline void TakePlace(CameraView* view, const CameraView* from) { view->mPlace = from->mPlace; }

static inline bool InSpace() {
    if (gGame.mMission == kMissionRazor || gGame.mMission == kMissionIson || gGame.mMission == kMissionEndor ||
        (gGame.mMission == kMissionBespin && gGame.mMissionPart == 0) ||
        (gGame.mMission == kMissionDs2 && gGame.mMissionPart == 1) ||
        (gGame.mMission == kMissionMaw && gGame.mMissionPart == 0) || gGame.mMission == kMissionAsteroids)
        return true;
    return false;
}

static inline f32 Radius(WObject* object) {
    const ObjectSphere* sphere = object->GetSphere();
    const f32 radius = sphere->mRadius;
    return radius;
}

static inline f32 ViewDistance(const Craft* craft) {
    const CraftData* data = craft->GetData();
    const f32 distance = data->x1d4_;
    return distance;
}

static inline void ShowHud(bool on) {
    VideoSetWide(!on);
    fn_7FCCDAAC(&lbl_7FDF6310, on);
}

// Whether the way from one place to the other is free, looked at from both ends.
static inline bool IsFree(const Vec3* from, const Vec3* spot, const Vec3* around, u32 object) {
    Vec3 way;
    RayHit hit;
    u32 kind;
    u32 except;
    VecSub(&way, spot, from);
    f32 length = fn_7FC90D50(&way);
    kind = 9;
    except = object == kNoObject ? GetCraft()->mId : object;
    if (fn_7FCACFA4(from, &way, 14, &hit, &kind, 1, &except, 1, length, 1.0f)) return false;
    if (NearTo(from, around, 1e-6f)) return true;
    VecSub(&way, spot, around);
    length = fn_7FC90D50(&way);
    if (fn_7FCACFA4(around, &way, 14, &hit, &kind, 1, &except, 1, length, 1.0f)) return false;
    return true;
}

// Changes to another view, blending over from the one in use unless time is 0.
void CameraSetView(CraftCamera* camera, const CameraView* view, f32 time, bool smooth, s32 pos, s32 turn) {
    if (time == 0.0f || !camera->mActive[0]) {
        CameraEndBlend(camera);
        CopyView(camera->GetView(0), view);
        camera->mActive[0] = true;
        ListenerCut();
        return;
    }
    if (camera->mBlendTime == 0.0f) {
        CopyView(camera->GetView(1), camera->GetView(0));
        CopyView(camera->GetView(0), view);
        CameraStartBlend(camera, smooth, pos, turn, time);
        return;
    }
    // In the middle of a blend: the old view stays where the camera is now
    TakePlace(camera->GetView(0), camera->GetNow());
    u32* kind = &camera->mViews[0].mTargetKind;
    if (*kind == 1) {
        const Placement* place = ObjectPlace(camera->GetView(0)->mSeat);
        if (place) {
            if (camera->GetView(0)->mFlags & CameraView::kFlag100) {
                Mtx34 m;
                Vec3 offset;
                PlacementMatrix(place, &m);
                fn_7FC9025C(&m, &m);
                fn_7FC8F9F0(&offset, &m, &camera->GetView(0)->mPlace.mPos);
                camera->GetView(0)->mSeatOffsetNow = offset;
                camera->GetView(0)->mSeatOffset = offset;
            }
            *kind = 0;
        }
    }
    CopyView(camera->GetView(1), camera->GetView(0));
    CopyView(camera->GetView(0), view);
    CameraStartBlend(camera, smooth, pos, turn, time);
}

EXPANDED void CameraDropView(CraftCamera* camera, u32 which) {
    if (camera->mActive[which]) {
        if (which == 0 && camera->mActive[1]) {
            CopyView(camera->GetView(0), camera->GetView(1));
            CameraEndBlend(camera);
            camera->mActive[0] = true;
        } else {
            if (which == 1) CameraEndBlend(camera);
            camera->mActive[which] = false;
        }
    }
}

void CameraUpdate(CraftCamera* camera, f32 dt) {
    if (camera->IsMode(CameraView::kMode14)) CameraFlyInUpdate(camera);
    if (GetCraft() && GetCraft()->mState == kCraftExploding) CameraDeathUpdate(camera);
    if (camera->IsMode(CameraView::kKiller)) CameraKillerUpdate(camera, dt);
    if (gCraftManager.GetCraft() && camera->IsMode(CameraView::kAtEdge) && GetCraft()->mState != 6) CameraEdgeEnd(camera, true);
    if (camera->IsMode(CameraView::kAtEdge)) CameraEdgeUpdate(camera, dt);
    if (camera->IsMode(CameraView::kScript)) CameraScriptUpdate(camera, dt);
    if (camera->mBlendTime == 0.0f) {
        if (camera->mActive[0]) {
            CameraView* view = &camera->mViews[0];
            fn_7FC17A98(view, dt);
            camera->mNow.mPlace = view->mPlace;
            camera->mNow.mView = camera->mViews[0].mView;
            camera->mNow.mWorld = camera->mViews[0].mWorld;
            camera->mNow.mFovY = camera->mViews[0].mFovY;
            camera->mNow.mAspect = camera->mViews[0].mAspect;
        }
    } else {
        Vec3 change;
        fn_7FC17A98(camera->GetView(0), dt);
        fn_7FC17A98(camera->GetView(1), dt);
        if (gCraftManager.GetCraft()) change = camera->mNow.mPlace.mPos;
        CameraBlend(camera, dt);
        if (fn_7FC1523C(camera->GetView(0))) {
            VecSub(&change, &camera->mNow.mPlace.mPos, &change);
            gCraftManager.GetCraft()->x3ac_ = change;
        }
    }
}

// Once drew something for a test, it seems; what is left picks a color and does nothing with it.
static inline void Mark(const void*) {}

static inline void MarkTarget(const CameraView* view) {
    u32 color = 1;
    const u32 kind = view->mTargetKind;
    if (kind == 1 || kind == 2) color = 2;
    if (view->mFlags & CameraView::kFollow) color = 3;
    Mark(reinterpret_cast<const void*>(color));
}

#pragma auto_inline off         // CameraFrame calls it
void fn_7FC199A8(CraftCamera* camera) {
    if (!camera->xe28_) return;
    if (camera->mActive[0]) MarkTarget(&camera->mViews[0]);
    if (camera->mActive[1]) MarkTarget(camera->GetView(1));
}
#pragma auto_inline on

void CameraStartBlend(CraftCamera* camera, bool smooth, s32 pos, s32 turn, f32 time) {
    if (time == 0.0f) return;
    camera->mBlendTime = time;
    camera->mBlendElapsed = 0.0f;
    camera->mBlendPos = pos;
    camera->mBlendTurn = turn;
    camera->mBlendSmooth = smooth;
    camera->mActive[1] = true;
}

static inline f32 Smooth(f32 t) { return t * ((3.0f - 2.0f * t) * t); }

// Returns whether the camera was moved.
bool CameraBlend(CraftCamera* camera, f32 dt) {
    if (camera->mBlendTime == 0.0f) return false;
    camera->mBlendElapsed += dt;
    if (camera->mBlendElapsed >= camera->mBlendTime) {
        // Not the angle and the aspect: they stay as the last step left them
        camera->GetNow()->mPlace = camera->GetView(0)->mPlace;
        camera->GetNow()->mView = camera->GetView(0)->mView;
        camera->GetNow()->mWorld = camera->GetView(0)->mWorld;
        CameraEndBlend(camera);
        return true;
    }
    f32 t = camera->mBlendElapsed / camera->mBlendTime;
    if (camera->mBlendSmooth) t = Smooth(t);

    Vec3 newPos = camera->mViews[0].mPlace.mPos;
    Vec3 oldPos = camera->mViews[1].mPlace.mPos;
    Vec3 pos;
    switch (camera->mBlendPos) {
    case kPosNew:
        pos = newPos;
        break;
    case kPosOld:
        pos = oldPos;
        break;
    case kPosBetween: {
        Vec3 way;
        VecSub(&way, &newPos, &oldPos);
        VecAddScaled(&pos, &oldPos, &way, t);
        break;
    }
    }
    if (dt != 0.0f) {
        CameraView* now = &camera->mNow;
        VecSub(&now->mPlace.x30_, &pos, &now->mPlace.mPos);
        VecScale(&now->mPlace.x30_, &now->mPlace.x30_, 1.0f / dt);
        now->mPlace.x3c_ = fn_7FC90A9C(&now->mPlace.x30_);
    }
    CameraView* now = &camera->mNow;
    camera->mNow.mPlace.mPos = pos;

    Mtx34 m;
    fn_7FC8FC80(&m);
    switch (camera->mBlendTurn) {
    case kTurnNew:
        PlacementMatrix(&camera->mViews[0].mPlace, &m);
        break;
    case kTurnOld:
        PlacementMatrix(&camera->mViews[1].mPlace, &m);
        break;
    case kTurnBetween: {
        Mtx34 newMatrix, oldMatrix;
        Vec4 newTurn, oldTurn, turn;
        PlacementMatrix(&camera->mViews[0].mPlace, &newMatrix);
        PlacementMatrix(&camera->mViews[1].mPlace, &oldMatrix);
        fn_7FC8F184(&newTurn, &newMatrix);
        fn_7FC8F184(&oldTurn, &oldMatrix);
        fn_7FC8F0C4(&turn, &oldTurn, &newTurn, t);
        fn_7FC8F304(&m, &turn);
        break;
    }
    case kTurnBothFromHere: {
        CameraView view;
        Vec4 newTurn, oldTurn, turn;
        view = camera->mViews[0];
        view.mPlace = camera->mNow.mPlace;
        view.mPlace.mPos = pos;
        fn_7FC17A98(&view, dt);
        PlacementMatrix(&view.mPlace, &m);
        fn_7FC8F184(&newTurn, &m);
        view = camera->mViews[1];
        view.mPlace = camera->mNow.mPlace;
        view.mPlace.mPos = pos;
        fn_7FC17A98(&view, dt);
        PlacementMatrix(&view.mPlace, &m);
        fn_7FC8F184(&oldTurn, &m);
        fn_7FC8F0C4(&turn, &oldTurn, &newTurn, t);
        fn_7FC8F304(&m, &turn);
        break;
    }
    case kTurnOldFromHere: {
        CameraView view;
        view = camera->mViews[1];
        view.mPlace = camera->mNow.mPlace;
        view.mPlace.mPos = pos;
        fn_7FC17A98(&view, dt);
        PlacementMatrix(&view.mPlace, &m);
        break;
    }
    case kTurnTargetBetween: {
        Vec3 target;
        VecSub(&target, &camera->mViews[1].mTargetPos, &camera->mViews[0].mTargetPos);
        VecAddScaled(&target, &camera->mViews[0].mTargetPos, &target, t);
        now->mTargetPos = target;
        fn_7FC15F1C(now, dt);
        PlacementMatrix(&now->mPlace, &m);
        break;
    }
    }

    CameraView* last = &camera->mNow;
    PlacementFromScaledMatrix(&last->mPlace, &m);
    last->mPlace.mPos = pos;
    PlacementSquare(&last->mPlace);
    PlacementMatrix(&last->mPlace, &last->mView);
    fn_7FC9025C(&last->mWorld, &last->mView);
    last->mFovY = Lerp(camera->mViews[1].mFovY, camera->mViews[0].mFovY, t);
    last->mAspect = Lerp(camera->mViews[1].mAspect, camera->mViews[0].mAspect, t);
    return true;
}

EXPANDED void CameraEndBlend(CraftCamera* camera) {
    camera->mBlendTime = 0.0f;
    camera->mBlendElapsed = 0.0f;
    camera->mBlendPos = kPosBetween;
    camera->mBlendTurn = kTurnBetween;
    camera->mActive[1] = false;
}

EXPANDED void CameraPick(CraftCamera* camera, s32 mode, bool atOnce) {
    if (camera->GetWanted() == CameraView::kNoMode) return;
    camera->mWanted = mode;
    f32 time = 0.5f;
    if (camera->GetWanted() == CameraView::kCockpit || atOnce) time = 0.0f;
    CameraStartView(camera, *reinterpret_cast<CameraView::Mode*>(&camera->mWanted), time);
}

void CameraNext(CraftCamera* camera) {
    if (camera->GetWanted() == CameraView::kNoMode) return;
    u32 next = camera->mWanted + 1;
    if (next >= CameraView::kNumModes) next = CameraView::kCockpit;
    CameraPick(camera, next, false);
}

void CameraToggleCockpit(CraftCamera* camera, bool atOnce) {
    if (camera->GetWanted() != CameraView::kNoMode) {
        if (camera->GetWanted() == CameraView::kCockpit) {
            if (camera->mOutside != CameraView::kNoMode)
                CameraPick(camera, camera->mOutside, atOnce);
            else
                CameraPick(camera, CameraView::kMode3, atOnce);
            camera->mViews[0].mFlags |= CameraView::kFlag10000;
        } else if (GetCraft() && GetCraft()->x334_()) {
            CameraPick(camera, CameraView::kCockpit, atOnce);
        }
    }
}

// The craft's own answers. These belong to its class, but the game has them here.
bool fn_7FC1A2DC(Craft* craft) {
    if (craft->mState != kCraftFlying) return false;
    return true;
}

// Which view comes next, by the way the stick goes: left, right, up, down
#define V(a, b, c, d) {CameraView::a, CameraView::b, CameraView::c, CameraView::d}
extern const u32 kNextView[CameraView::kNumModes][4] = {
    V(kNoMode, kNoMode, kNoMode, kNoMode),
    V(kCockpit, kCockpit, kCockpit, kCockpit),
    V(kMode2, kMode3, kMode6, kMode5),
    V(kMode2, kMode4, kMode8, kMode7),
    V(kMode3, kMode4, kMode10, kMode9),
    V(kMode2, kMode3, kMode2, kMode5),
    V(kMode2, kMode3, kMode6, kMode2),
    V(kMode2, kMode4, kMode3, kMode7),
    V(kMode2, kMode4, kMode8, kMode3),
    V(kMode3, kMode4, kMode4, kMode9),
    V(kMode3, kMode4, kMode10, kMode4),
};
#undef V

void CameraSteer(CraftCamera* camera, f32 x, f32 y) {
    if (camera->GetWanted() != CameraView::kNoMode && !camera->IsView(CameraView::kCockpit) && camera->mBlendTime == 0.0f) {
        if (GetCraft() && !GetCraft()->x338_()) return;
        if (x != 0.0f || y != 0.0f) {
            const u32 view = camera->mWanted;
            s32 way;
            if (x != 0.0f) {
                if (x < 0.0f)
                    way = 0;
                else
                    way = 1;
            } else if (y != 0.0f) {
                if (y < 0.0f)
                    way = 3;
                else
                    way = 2;
            }
            const u32 next = kNextView[view][way];
            if (next != view) {
                CameraPick(camera, next, false);
                gStats.x38_ += 1.0f;
            }
        }
    }
}

bool fn_7FC1A474(Craft* craft) {
    if (craft->mState != kCraftFlying) return false;
    return true;
}

// Sets up one of the craft's own views, mMode.
void CameraFillView(CraftCamera*, CameraView* view) {
    fn_7FC15468(view, GetCraft()->ViewTargetObject(), nullptr, -1);
    fn_7FC154D0(view, GetCraft()->ViewSeat(), ViewDistance(GetCraft()), nullptr, -1);
    view->mFovY = 40.0f;
    switch (view->mMode) {
    case 1:
        view->mFlags |= CameraView::kKeepUp | CameraView::kFlag100;
        view->mFlags |= CameraView::kFlag200;
        view->mFovY = 55.0f;
        break;
    case 2:
        view->mFlags |= CameraView::kKeepUp;
        view->mFlags |= CameraView::kFlag18;
        view->mFlags |= CameraView::kFlag40;
        view->mFlags |= CameraView::kFlag800;
        view->mFlags |= CameraView::kFlag1000;
        break;
    case 5:
    case 6:
    case 7:
    case 8:
    case 9:
    case 10:
        view->mFlags |= CameraView::kFlag20 | CameraView::kFlag40;
        view->mFlags |= CameraView::kFlag1000;
        break;
    case 14:
    case 16:
        view->mFlags |= CameraView::kFlag20;
        view->mFlags |= CameraView::kFlag400;
        break;
    default:
        view->mFlags |= CameraView::kFlag18;
        view->mFlags |= CameraView::kFlag20 | CameraView::kFlag40;
        view->mFlags |= CameraView::kFlag800;
        view->mFlags |= CameraView::kFlag1000;
        break;
    }
    view->mFlags |= CameraView::kFlag10000;
    ViewOffset offset;
    offset.mKind = 0;
    CraftGetView(&gCraftManager, view->mMode, &offset);
    fn_7FC1529C(view, &offset);
    const f32 speed = view->mFullSpeed;
    view->mPlace.x3c_ = speed;
}

u32 fn_7FC1A660(Craft* craft) { return craft->mId; }
u32 fn_7FC1A668(Craft* craft) { return craft->mId; }

void CameraStartView(CraftCamera* camera, CameraView::Mode mode, f32 time) {
    if (camera->mWanted == CameraView::kNoMode) {
        camera->mWanted = mode;
        if (mode != CameraView::kCockpit) camera->mOutside = mode;
    } else if (mode != CameraView::kCockpit) {
        camera->mOutside = mode;
    }
    camera->mLast = mode;
    CameraView view;
    fn_7FC150B0(&view);
    view.mMode = mode;
    CameraFillView(camera, &view);
    fn_7FC18E08(&view);
    view.mPlace.x3c_ = view.mSpeed;
    VecScale(&view.mPlace.x30_, &view.mPlace.mAxis.z, view.mPlace.x3c_);
    CameraSetView(camera, &view, time, false, kPosBetween, kTurnBetween);
}

static inline bool IsPlayer(u32 object) {
    if (!GetCraft() || object != GetCraft()->mId) return false;
    return true;
}

// Moves the view that sits on the craft: each frame, by the craft itself.
void CameraAdjust(CraftCamera* camera, f32 distance, f32 speed, const Vec3* x284, const Vec3* seat, const Vec3* target) {
    if (camera->mActive[0]) {
        if (camera->GetView(0)->mTargetKind == 1 && IsPlayer(camera->GetView(0)->mSeat) &&
            (camera->GetView(0)->mFlags & CameraView::kFollow) && (camera->GetView(0)->mFlags & CameraView::kFlag40)) {
            CameraView* view = camera->GetView(0);
            view->x338_ = distance;
            view->mSpeed = speed * view->mFullSpeed;
        }
        if (x284) {
            Vec3* to = &camera->GetView(0)->x284_;
            *to = *x284;
        } else {
            VecZero(&camera->mViews[0].x284_);
        }
        if (seat) {
            camera->mViews[0].mSeatOffset = *seat;
            camera->mViews[0].mSeatOffsetNow = *seat;
        }
        if (target) {
            camera->mViews[0].mTargetOffset = *target;
            camera->mViews[0].mTargetOffsetNow = *target;
        }
    }
    if (camera->mActive[1]) {
        if (camera->GetView(1)->mTargetKind == 1 && IsPlayer(camera->GetView(1)->mSeat) &&
            (camera->GetView(1)->mFlags & CameraView::kFollow) && (camera->GetView(1)->mFlags & CameraView::kFlag40)) {
            CameraView* view = camera->GetView(1);
            view->x338_ = distance;
            view->mSpeed = speed * view->mFullSpeed;
        }
    }
}

f32 fn_7FC1AB20(Craft* craft) { return craft->mData->mMaxSpeed * craft->x484_; }

// Behind the craft, farther away the farther the object is.
static inline CraftHealth& Health(Craft* craft) { return craft->mHealth; }

static inline void SetState(Craft* craft, CraftState state) {
    if (craft->GetState() != state) craft->mLastState = craft->GetState();
    craft->mState = state;
}

static inline f32 MaxSpeed(Craft* craft) { return craft->x234_(); }

void CameraWatch(CraftCamera* camera, u32 object) {
    if (camera->IsView(CameraView::kCockpit)) return;
    CameraView view;
    fn_7FC150B0(&view);
    const Placement* place = ObjectPlace(object);
    Vec3 offset;
    SetVec(&offset, 0.0f, 10.0f, -20.0f - Distance(&place->mPos, &GetCraft()->GetPosition()));
    fn_7FC15468(&view, GetCraft()->GetId(), nullptr, -1);
    fn_7FC154D0(&view, GetCraft()->GetId(), GetCraft()->GetData()->x1d4_, &offset, -1);
    view.mFovY = 40.0f;
    view.mFlags |= CameraView::kFlag20 | CameraView::kFlag40;
    view.mFlags |= CameraView::kFlag800;
    view.mFlags |= CameraView::kFlag1000;
    view.mMode = CameraView::kWatch;
    fn_7FC18E08(&view);
    const f32 speed = 1.5f * MaxSpeed(GetCraft());
    view.mSpeed = speed;
    view.mFullSpeed = view.mSpeed;
    view.mPlace.x3c_ = view.mSpeed;
    CameraSetView(camera, &view, 1.0f, false, kPosBetween, kTurnBetween);
}

void CameraWatchMore(CraftCamera* camera, u32 object) {
    if (!camera->IsView(CameraView::kWatch)) return;
    const Placement* place = ObjectPlace(object);
    Vec3 offset;
    SetVec(&offset, 0.0f, 10.0f, -20.0f - Distance(&place->mPos, &GetCraft()->GetPosition()));
    fn_7FC154D0(camera->GetView(0), GetCraft()->GetId(), GetCraft()->GetData()->x1d4_, &offset, -1);
}

void CameraWatchEnd(CraftCamera* camera) {
    if (!camera->IsMode(CameraView::kWatch)) return;
    camera->mWanted = CameraView::kNoMode;
    gCraftManager.GetCraft()->StartView(camera->mLast, false, 1.0f);
}

void CameraPauseView(CraftCamera* camera) {
    if (camera->IsView(CameraView::kCockpit) || camera->IsView(CameraView::kMode13)) return;
    if (GetCraftManager()->GetCraft() && GetCraftManager()->GetCraft()->GetState() != kCraftFlying) return;
    CameraView view;
    fn_7FC150B0(&view);
    view.mMode = CameraView::kMode13;
    CameraFillView(camera, &view);
    fn_7FC18E08(&view);
    view.mPlace.x3c_ = view.mSpeed;
    CameraSetView(camera, &view, 0.5f, false, kPosBetween, kTurnBetween);
}

void CameraPauseViewEnd(CraftCamera* camera, bool atOnce) {
    if (!camera->IsMode(CameraView::kMode13)) return;
    camera->mWanted = CameraView::kNoMode;
    if (lbl_80095DC8->mBlendTime != 0.0f) camera->mViews[0].mFlags |= CameraView::kFlag100;
    GetCraft()->StartView(camera->GetLast(), false, atOnce ? 0.0f : 0.5f);
}

// Moves the view to where something is in the way of the craft. False if that is too close to it.
static inline bool Unblock(CameraView* view) {
    Vec3 way;
    RayHit hit;
    u32 kind;
    u32 except;
    VecSub(&way, &view->mPlace.mPos, &GetCraft()->mPlace.mPos);
    const f32 length = fn_7FC90D50(&way);
    kind = 9;
    except = GetCraft()->mId;
    if (fn_7FCACFA4(&view->mPlace.mPos, &way, 14, &hit, &kind, 1, &except, 1, length, 2.0f)) {
        if (hit.mPart < 0.5f) return false;
        view->mPlace.mPos = hit.mPos;
    }
    return true;
}

// The craft flies in past the camera.
void CameraFlyIn(CraftCamera* camera) {
    if (camera->IsMode(CameraView::kMode14)) return;
    CameraView view;
    fn_7FC150B0(&view);
    view.mMode = CameraView::kMode14;
    CameraFillView(camera, &view);
    fn_7FC18E08(&view);
    if (!Unblock(&view)) {
        view.mSeatOffsetNow.x *= -1.0f;     // the other side, then
        view.mSeatOffset.x *= -1.0f;
        fn_7FC18E08(&view);
        const bool clear = Unblock(&view);  // not used
    }
    view.x35c_ = true;
    view.mFlags &= ~CameraView::kFollow;
    view.mPlace.x3c_ = view.mSpeed;
    CameraSetView(camera, &view, 0.0f, false, kPosBetween, kTurnBetween);
}

void CameraFlyInUpdate(CraftCamera* camera) {
    if (!camera->IsMode(CameraView::kMode14) || camera->mBlendTime != 0.0f) return;
    const CameraView* view = &camera->mViews[0];
    const Placement* place = ObjectPlace(view->mTarget);
    Vec3 way;
    VecSub(&way, &place->mPos, &view->mPlace.mPos);
    fn_7FC90D50(&way);
    if (VecDot(&way, &place->mAxis.z) >= 0.0f) CameraFlyInEnd(camera, false);
}

void CameraFlyInEnd(CraftCamera* camera, bool atOnce) {
    if (GetCraft()->mState == kCraftFlyIn) {
        SetState(GetCraft(), kCraftFlying);
        Health(GetCraft()).x38_();
    }
    if (camera->IsMode(CameraView::kMode14)) {
        camera->mWanted = CameraView::kNoMode;
        GetCraft()->StartView(0, false, atOnce ? 0.0f : 2.0f);
    }
}

// The craft is turned back at the edge of the level: seen from the place given.
void CameraEdge(CraftCamera* camera, const Placement* place) {
    if (camera->IsMode(CameraView::kAtEdge)) return;
    CameraView view;
    fn_7FC150B0(&view);
    view.mMode = CameraView::kAtEdge;
    CameraFillView(camera, &view);
    view.x35c_ = true;
    view.mPlace = *place;
    VecAddScaled(&view.mPlace.mPos, &view.mPlace.mPos, &view.mPlace.mAxis.x, 1.7f * GetCraft()->GetSphere()->mRadius);
    if (!InSpace()) {
        view.mPlace.mPos.y += 1.2f * GetCraft()->GetSphere()->mRadius;
        fn_7FC19320(&view, 5.0f);
    } else {
        VecAddScaled(&view.mPlace.mPos, &view.mPlace.mPos, &view.mPlace.mAxis.y,
                     1.2f * GetCraft()->GetSphere()->mRadius);
    }
    VecSubScaled(&view.mPlace.mPos, &view.mPlace.mPos, &place->mAxis.z, GetCraft()->GetSphere()->mRadius);
    view.mFlags &= ~CameraView::kFollow;
    view.mAspect = 2.1f;
    view.mPlace.x3c_ = 20.0f;
    VecScale(&view.mPlace.x30_, &place->mAxis.z, view.mPlace.x3c_);
    CameraSetView(camera, &view, 0.0f, false, kPosBetween, kTurnBetween);
}

void CameraEdgeUpdate(CraftCamera* camera, f32 dt) {
    if (!camera->IsMode(CameraView::kAtEdge)) return;
    CameraView* view = &camera->mViews[0];
    VecAddScaled(&view->mPlace.mPos, &view->mPlace.mPos, &view->mPlace.x30_, dt);
    if (!InSpace()) fn_7FC19320(&camera->mViews[0], 5.0f);
}

void CameraEdgeEnd(CraftCamera* camera, bool atOnce) {
    if (!camera->IsMode(CameraView::kAtEdge)) return;
    camera->mWanted = CameraView::kNoMode;
    GetCraft()->StartView(0, false, atOnce ? 0.0f : 2.0f);
}

// Looks for a free place near one, seen from another. Ten tries.
bool CameraFindSpot(CraftCamera*, const Vec3* from, const Vec3* around, Vec3* out, u32 object) {
    if (NearTo(from, around, 1e-6f)) return false;
    Placement place;
    place.mPos = *around;
    VecSub(&place.mAxis.z, around, from);
    const f32 length = fn_7FC90D50(&place.mAxis.z);
    if (Parallel(&place.mAxis.z, &gGame.x1d4_.mAxis.y)) return false;
    place.mAxis.y = gGame.x1d4_.mAxis.y;
    PlacementSquare(&place);
    for (u32 i = 0; i < 10; i++) {
        place.mPos = *around;
        f32 side = RandomFloatRange(-50.0f, 50.0f);
        if (side < 0.0f)
            side -= 20.0f;
        else
            side += 20.0f;
        f32 ahead;
        if (FAbs(side) > 10.0f)
            ahead = RandomFloatRange(-length / 2.0f, length / 4.0f);
        else
            ahead = RandomFloatUpTo(length / 4.0f);
        const f32 up = RandomFloatUpTo(20.0f);
        VecAddScaled(&place.mPos, &place.mPos, &place.mAxis.x, side);
        VecAddScaled(&place.mPos, &place.mPos, &place.mAxis.z, ahead);
        VecAddScaled(&place.mPos, &place.mPos, &place.mAxis.y, up);
        if (IsFree(from, &place.mPos, around, object)) {
            *out = place.mPos;
            return true;
        }
    }
    return false;
}

// The craft is lost: seen from a place near where it was, or from the wreck's own view.
void CameraDeath(CraftCamera* camera, const Vec3* pos, const RayHit* hit) {
    CameraView view;
    bool chase;
    fn_7FC150B0(&view);
    fn_7FC15468(&view, GetCraft()->GetId(), nullptr, -1);
    view.mFovY = 40.0f;
    view.mAspect = 2.1f;
    view.mFlags |= CameraView::kFlag400;
    view.mMode = CameraView::kNoMode;
    const Placement* place = ObjectPlace(GetCraft()->GetId());
    Mtx34 m;
    PlacementMatrix(place, &m);
    view.mPlace = *place;
    chase = false;
    if (pos && RandomFloat() < 0.2f) chase = true;
    if (!pos || chase) {
        bool push = true;
        if (!chase) {
            Vec3 from, around;
            VecAddScaled(&from, &GetCraft()->mPlace.mPos, &GetCraft()->mPlace.mAxis.z, -GetCraft()->GetSphere()->mRadius);
            VecAddScaled(&around, &GetCraft()->mPlace.mPos, &gGame.x1d4_.mAxis.y, 5.0f * GetCraft()->GetSphere()->mRadius);
            if (CameraFindSpot(camera, &from, &around, &view.mPlace.mPos, kNoObject)) {
                if (IsFree(&GetCraft()->mPlace.mPos, &view.mPlace.mPos, &GetCraft()->mPlace.mPos, kNoObject))
                    push = false;
                else
                    view.mPlace.mPos = place->mPos;
            }
        }
        if (push) {
            Vec3 move;
            if (hit)
                VecScale(&move, &hit->mNormal, 2.0f * GetCraft()->GetSphere()->mRadius);
            else
                VecScale(&move, &place->mAxis.z, -40.0f);
            Vec3 way = move;
            RayHit wall;
            u32 kind;
            u32 except;
            const f32 length = fn_7FC90D50(&way);
            kind = 9;
            except = gCraftManager.GetCraft()->GetId();
            if (fn_7FCACFA4(&view.mPlace.mPos, &way, 14, &wall, &kind, 1, &except, 1, length, 0.5f)) {
                if (wall.mPart < 0.0f) wall.mPart = 0.0f;
                if (wall.mPart > 1.0f) wall.mPart = 1.0f;
                VecScale(&move, &move, wall.mPart);
            }
            VecAdd(&view.mPlace.mPos, &view.mPlace.mPos, &move);
        }
        if (chase) {
            fn_7FC154D0(&view, GetCraft()->GetId(), GetCraft()->x30c_(), nullptr, -1);
            view.mFlags |= CameraView::kFlag40;
        }
    } else {
        view.mPlace = gGame.x1d4_;
        view.mPlace.mPos = *pos;
        CameraFindSpot(camera, &GetCraft()->mPlace.mPos, pos, &view.mPlace.mPos, kNoObject);
        fn_7FC154D0(&view, GetCraft()->GetId(), GetCraft()->x30c_(), nullptr, -1);
        view.mFlags |= CameraView::kFlag40;
        if (RandomFloat() > 0.3f) view.mFlags |= CameraView::kWhileInFront;
    }
    fn_7FC19320(&view, 5.0f);
    fn_7FC8F9F0(&view.mTargetPos, &m, &view.mTargetOffset);
    fn_7FC15F1C(&view, 1.0f);
    view.mSpeed = 1.5f * GetCraft()->x234_();
    view.mFullSpeed = view.mSpeed;
    view.mPlace.x3c_ = view.mSpeed;
    CameraSetView(camera, &view, 0.0f, false, kPosBetween, kTurnBetween);
}

f32 fn_7FC1C2E8(Craft* craft) { return craft->mData->x1d4_; }

void CameraDeathUpdate(CraftCamera* camera) {
    if (!GetCraft()) return;
    switch (GetCraft()->GetState()) {
    case kCraftExploding:
        u32* flags = &camera->GetView(0)->mFlags;
        if ((*flags & CameraView::kFollow) && camera->GetView(0)->GetSeat() == GetCraft()->GetId()) {
            camera->GetView(0)->mSpeed = 0.9f * GetCraft()->GetSpeed();
            camera->GetView(0)->mFullSpeed = camera->GetView(0)->GetSpeed();
            if ((*flags & CameraView::kWhileInFront) && !fn_7FC19248(&camera->mViews[0]))
                *flags &= ~CameraView::kWhileInFront;
        }
        break;
    }
}

// Five seconds around the object that did it.
void CameraKiller(CraftCamera* camera, u32 object) {
    gCraftManager.GetCraft()->x340_();
    CameraView view;
    fn_7FC150B0(&view);
    view.mMode = CameraView::kKiller;
    fn_7FC15468(&view, object, nullptr, -1);
    view.mFlags |= CameraView::kFlag100 | CameraView::kFlag400 | CameraView::kFlag1000;
    Vec3 offset;
    offset.x = 0.0f;
    offset.y = 50.0f;
    offset.z = 50.0f;
    WObject* killer = ObjectById(object);
    if (killer) {
        const f32 radius = Radius(killer);
        offset.x = 0.0f;
        offset.y = 2.5f * radius;
        offset.z = 2.5f * radius;
    }
    fn_7FC154D0(&view, object, 1.0f, &offset, -1);
    view.mAspect = 2.1f;
    view.mFovY = 40.0f;
    fn_7FC18E08(&view);
    view.mFullSpeed = 90.0f;
    view.mSpeed = view.mFullSpeed;
    view.mPlace.x3c_ = view.mSpeed;
    view.x364_ = 0.0f;
    CameraSetView(camera, &view, 0.0f, false, kPosBetween, kTurnBetween);
    ShowHud(false);
}

void CameraKillerUpdate(CraftCamera* camera, f32 dt) {
    if (!camera->IsMode(CameraView::kKiller)) return;
    camera->mViews[0].x370_ += dt;
    if (camera->mViews[0].x370_ > 5.0f)
        CameraKillerEnd(camera);
    else {
        Vec3* offset = &camera->mViews[0].mSeatOffsetNow;
        fn_7FC90F94(offset, offset, &gGame.x1d4_.mAxis.y, dt * camera->mViews[0].mSpeed);
    }
}

void CameraKillerEnd(CraftCamera* camera) {
    if (!camera->IsMode(CameraView::kKiller)) return;
    camera->mWanted = CameraView::kNoMode;
    GetCraft()->StartView(0, false, 0.0f);
    Craft* craft = GetCraft();
    craft->x344_();
    ShowHud(true);
}

// A script shows an object that is about to be destroyed.
void CameraScript(CraftCamera* camera, LevelObject* record) {
    if (camera->IsMode(CameraView::kScript)) return;
    if (gGame.x219_ || gGame.mInScene || gGame.x21a_) return;
    const u32 object = LevelObjectFirst(record, nullptr);
    if (object != kNoObject) ObjectById(object);
    GetCraft()->x340_();
    CraftInputHold(CraftInputGet());
    CameraView view;
    fn_7FC150B0(&view);
    fn_7FC15468(&view, object, nullptr, -1);
    view.mFovY = 40.0f;
    view.mAspect = 2.1f;
    view.mFlags |= CameraView::kFlag400;
    view.mMode = CameraView::kScript;
    const Placement* place = ObjectPlace(object);
    Mtx34 m;
    PlacementMatrix(place, &m);
    view.mPlace = *place;
    bool push = true;
    Vec3 from = place->mPos;
    Vec3 around;
    VecAddScaled(&around, &place->mPos, &place->x30_, 2.0f);
    if (CameraFindSpot(camera, &from, &around, &view.mPlace.mPos, object)) {
        if (IsFree(&place->mPos, &view.mPlace.mPos, &place->mPos, object))
            push = false;
        else
            view.mPlace.mPos = place->mPos;
    }
    if (push) {
        Vec3 move;
        VecScale(&move, &place->mAxis.z, -40.0f);
        Vec3 way = move;
        RayHit wall;
        u32 kind;
        u32 except;
        const f32 length = fn_7FC90D50(&way);
        kind = 9;
        except = object;
        if (fn_7FCACFA4(&view.mPlace.mPos, &way, 14, &wall, &kind, 1, &except, 1, length, 0.5f)) {
            if (wall.mPart < 0.0f) wall.mPart = 0.0f;
            if (wall.mPart > 1.0f) wall.mPart = 1.0f;
            VecScale(&move, &move, wall.mPart);
        }
        VecAdd(&view.mPlace.mPos, &view.mPlace.mPos, &move);
    }
    fn_7FC19320(&view, 5.0f);
    fn_7FC8F9F0(&view.mTargetPos, &m, &view.mTargetOffset);
    fn_7FC15F1C(&view, 1.0f);
    view.mSpeed = 1.5f * place->x3c_;
    view.mFullSpeed = view.mSpeed;
    view.mPlace.x3c_ = view.mSpeed;
    CameraSetView(camera, &view, 0.0f, false, kPosBetween, kTurnBetween);
    VideoSetWide(true);
    camera->mScriptTime = 4.0f;
    camera->mScriptTarget = object;
}

void CameraScriptUpdate(CraftCamera* camera, f32 dt) {
    if (!camera->IsMode(CameraView::kScript)) return;
    camera->mScriptTime -= dt;
    if (camera->mScriptTime < 3.0f && camera->mScriptTarget != kNoObject) {
        HurtObject(camera->mScriptTarget, 10000, kNoObject);
        camera->mScriptTarget = kNoObject;
    }
    if (camera->mScriptTime < 2.0f) {
        if (CraftInputGet()->GetPressed() & 0x300)
            CameraScriptEnd(camera);
        else if (camera->mScriptTime <= 0.0f)
            CameraScriptEnd(camera);
    }
}

void CameraScriptEnd(CraftCamera* camera) {
    if (!camera->IsMode(CameraView::kScript)) return;
    camera->mScriptTime = 0.0f;
    camera->mViews[0].mMode = CameraView::kNoMode;
}

CraftCamera::CraftCamera() {
    mWanted = CameraView::kNoMode;
    mOutside = CameraView::kMode3;
    mLast = CameraView::kMode3;
    mActive[0] = false;
    mActive[1] = false;
    CameraEndBlend(this);
    xe28_ = false;
    mScriptTarget = kNoObject;
    mScriptTime = 0.0f;
}

CraftCamera::~CraftCamera() {
    mWanted = CameraView::kNoMode;
    CameraEndBlend(this);
    mActive[0] = false;
    mActive[1] = false;
    xe28_ = false;
    x380_ = false;
    mScriptTarget = kNoObject;
}

bool CameraCreate() {
    lbl_80095DC8 = new CraftCamera;
    fn_7FC150B0(lbl_80095DC8->GetNow());
    fn_7FC150B0(lbl_80095DC8->GetView(0));
    fn_7FC150B0(lbl_80095DC8->GetView(1));
    fn_7FC150B0(&lbl_80095DC8->x000_);
    lbl_80095DC8->x380_ = false;
    return true;
}

bool CameraDestroy() {
    if (lbl_80095DC8) delete lbl_80095DC8;
    return true;
}

void CameraFrame(f32 dt) {
    if (!lbl_80095DC8) return;
    CameraUpdate(lbl_80095DC8, dt);
    fn_7FC14C8C(&CameraNow()->mCamera);
    fn_7FC199A8(lbl_80095DC8);
}

CameraView* CameraNow() {
    if (lbl_80095DC8) return &lbl_80095DC8->mNow;
    return nullptr;
}

CameraView* CameraNowForChange() {
    if (lbl_80095DC8) return &lbl_80095DC8->mNow;
    return nullptr;
}

void CameraGetFovY(f32* out) {
    if (out && lbl_80095DC8) *out = lbl_80095DC8->mNow.mFovY;
}

void CameraSetFovY(f32 degrees) {
    if (lbl_80095DC8) lbl_80095DC8->mNow.mFovY = degrees;
}

void CameraGetAspect(f32* out) {
    if (out && lbl_80095DC8) *out = lbl_80095DC8->mNow.mAspect;
}

void CameraSetAspect(f32 aspect) {
    if (lbl_80095DC8) lbl_80095DC8->mNow.mAspect = aspect;
}

void CameraGet(Camera* out) { fn_7FC15438(&lbl_80095DC8->mNow, out); }

static inline CameraView* Now() { return &lbl_80095DC8->mNow; }

void CameraPut(const Mtx34* place, f32 fovY, f32 aspect) {
    if (lbl_80095DC8->mActive[1]) CameraDropView(lbl_80095DC8, 1);
    if (lbl_80095DC8->mActive[0]) CameraDropView(lbl_80095DC8, 0);
    CameraView* now = Now();
    PlacementFromScaledMatrix(&now->mPlace, place);
    VecZero(&now->mPlace.x30_);
    now->mPlace.x3c_ = 0.0f;
    now->mFovY = fovY;
    now->mAspect = aspect;
    PlacementMatrix(&now->mPlace, &now->mView);
    fn_7FC9025C(&now->mWorld, &now->mView);
    fn_7FC14C8C(&now->mCamera);
}
