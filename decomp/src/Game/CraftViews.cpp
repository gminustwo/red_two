#include "Engine/Vec.hpp"
#include "Game/ChaserView.hpp"
#include "Game/Craft.hpp"
#include "Game/CraftCamera.hpp"
#include "Game/CraftParts.hpp"
#include "Game/Game.hpp"
#include "Game/ObjectRegistry.hpp"
#include "Game/Voice.hpp"

// What the craft does with its camera: the player's buttons for it, and where the views sit unless its class says otherwise.

#ifdef __MWERKS__
#define EXPANDED inline             // also called, so each is in the program as well
#else
#define EXPANDED inline __attribute__((used))
#endif

static inline CraftCamera* Cam() { return lbl_80095DC8; }

// The state is read again on purpose: the game does so too.
static inline void SetState(Craft* craft, s32 state) {
    if (craft->mState != state) craft->mLastState = *(volatile CraftState*)&craft->mState;
    craft->mState = CraftState(state);
}

// The missions that begin in the middle of things
static inline bool NoFlyIn() {
    if ((gGame.mMission == kMissionDs1 && gGame.mMissionPart == 2) || (gGame.mMission == kMissionDs2 && gGame.mMissionPart > 0)) return true;
    return false;
}

static inline f32 AspectOf(const CameraView* view) { return view->mAspect; }
static inline f32 AspectNow() { return AspectOf(Cam()->GetView(0)); }

void CraftStartView(Craft* craft, s32 view, bool flyIn, f32 time) {
    if (flyIn && !Cam()->IsMode(CameraView::kMode14) && (!NoFlyIn() || gCraftManager.x6d5_)) {
        CraftInputHold(craft->mInput);
        SetState(craft, kCraftFlyIn);
        CameraFlyIn(Cam());
        CameraSetAspect(AspectNow());
    } else {
        if (view == CameraView::kNoMode) view = Cam()->mLast;
        if (view == CameraView::kCockpit)
            CameraStartView(Cam(), CameraView::Mode(view), 0.0f);
        else
            CameraStartView(Cam(), CameraView::Mode(view), time);
        CameraSetAspect(AspectNow());
    }
}

static inline bool Inverted(const CraftInput* input, u32 axis) {
    if (axis == CraftInput::kNoAxis) return false;
    return input->mInverted[axis];
}

EXPANDED f32 CameraStickY(const CraftInput* input) {
    f32 y = input->Axis(input->x114_[5]);
    if (Inverted(input, input->x114_[5])) y *= -1.0f;
    return y;
}

EXPANDED f32 CameraStickX(const CraftInput* input) {
    f32 x = input->Axis(input->x114_[4]);
    if (Inverted(input, input->x114_[4])) x *= -1.0f;
    return x;
}

// The view the player picks again once he lets go of the stick: the usual one of the three outside.
static inline s32 PlainView(s32 view) {
    switch (view) {
    case CameraView::kMode2:
    case CameraView::kMode5:
    case CameraView::kMode6:
        return CameraView::kMode2;
    case CameraView::kMode3:
    case CameraView::kMode7:
    case CameraView::kMode8:
        return CameraView::kMode3;
    case CameraView::kMode4:
    case CameraView::kMode9:
    case CameraView::kMode10:
        return CameraView::kMode4;
    default:
        return CameraView::kNoMode;
    }
}

static inline bool LooksOut() {
    if (Cam()->IsActive() && Cam()->GetView()->mFlags & CameraView::kFlag200 && 0.0f == Cam()->mBlendTime) return true;
    return false;
}

void CraftCameraControl(Craft* craft) {
    if (Cam() && Cam()->IsActive()) {
        if (Cam()->IsView(CameraView::kMode14)) {
            if (craft->mInput->mPressed & 0x300) CameraFlyInEnd(Cam(), true);
        } else if (!Cam()->IsView(CameraView::kAtEdge)) {
            if (craft->mState == kCraftFlying && craft->mChaser) ChaserViewUpdate(craft->mChaser, gObjectDelta);

            if (craft->x338_() && craft->mInput->Button(craft->mInput->mMasks[1])) {
                if (Cam()->IsView(CameraView::kWatch) && craft->mChaser)
                    ChaserViewEnd(craft->mChaser);
                else
                    CameraNext(Cam());
            } else if (craft->x334_() && craft->mInput->Button(craft->mInput->mMasks[5])) {
                if (Cam()->IsView(CameraView::kWatch) && craft->mChaser)
                    ChaserViewEnd(craft->mChaser);
                else
                    CameraToggleCockpit(Cam(), false);
            } else if (craft->x338_()) {
                const f32 x = FAbs(CameraStickX(craft->mInput)) < 0.3 ? 0.0f : CameraStickX(craft->mInput);
                const f32 y = FAbs(CameraStickY(craft->mInput)) < 0.5 ? 0.0f : CameraStickY(craft->mInput);
                if (x || y) {
                    if (Cam()->IsView(CameraView::kWatch) && craft->mChaser)
                        ChaserViewEnd(craft->mChaser);
                    else
                        CameraSteer(lbl_80095DC8, x, y);
                } else if (!craft->mChaser || !Cam()->IsView(CameraView::kWatch)) {
                    const s32 now = Cam()->mViews[0].mMode;
                    const s32 plain = PlainView(now);
                    if (now != CameraView::kNoMode && plain != CameraView::kNoMode && now != plain) CameraPick(Cam(), plain, false);
                }
            }

            craft->AimControl();
            Vec3 head, seat, target;
            bool hasSeat, hasTarget = false;
            VecZero(&head);
            if (LooksOut() && craft->mCockpit) {
                head = *craft->mCockpit->GetHeadAngles();
                CockpitHeadPosition(craft->GetCockpit(), &seat);
                hasSeat = true;
            } else {
                VecZero(&head);
                const s32 view = Cam()->GetView()->GetMode();
                hasSeat = craft->ViewPos(&seat, view);
                hasTarget = craft->ViewTarget(&target, view);
            }
            // x308_ is asked first: the game's compiler takes the arguments from the last to the first
            CameraAdjust(lbl_80095DC8, craft->x30c_(), craft->x308_(), &head, hasSeat ? &seat : nullptr, hasTarget ? &target : nullptr);
        }
    }
}

// The voice says who did it, and the camera turns to him.
void CraftShowKiller(Craft* craft, u32 killer, s32 voice) {
    if (voice >= 0) VoiceEnqueue(voice, 0x40, 0);
    if (ObjectById(killer)) CameraKiller(Cam(), killer);
}

static inline void SetVec(Vec3* v, f32 x, f32 y, f32 z) {
    v->x = x;
    v->y = y;
    v->z = z;
}

// All of these are 1.3 times rounder numbers, and the places 1.40625 times that.
static inline f32 Scaled(f32 x) { return f32(x * 1.3); }
static inline f32 Place(f32 x) { return f32(x * (1.3 * 1.40625)); }

void CraftViewCockpit(Craft* craft, ViewOffset* out) {
    out->mKind = 0;
    if (!craft->mCockpit) {
        VecZero(&out->mPos);
        out->mKind = 1;
    } else {
        out->mPos = *craft->mCockpit->X104();
        out->mKind = 1;
    }
}

void fn_7FC401D8(Craft* craft, ViewOffset* out) {
    SetVec(&out->mTarget, 0.0f, 0.0f, 0.0f);
    SetVec(&out->mPos, 0.0f, Place(Scaled(1.5f)), Place(-3.5f));
    out->x1c_ = Scaled(240.0f);
    out->mKind = 7;
}

void fn_7FC40210(Craft* craft, ViewOffset* out) {
    SetVec(&out->mTarget, 0.0f, Place(0.75f), Place(41.0f));
    SetVec(&out->mPos, 0.0f, Place(3.375f), Place(Scaled(-8.0f)));
    out->x1c_ = Scaled(210.0f);
    out->mKind = 7;
}

void fn_7FC40250(Craft* craft, ViewOffset* out) {
    SetVec(&out->mTarget, 0.0f, Place(0.75f), Place(40.0f));
    SetVec(&out->mPos, 0.0f, Place(3.5f), Place(-30.0f));
    out->x1c_ = Scaled(210.0f);
    out->mKind = 7;
}

void fn_7FC40290(Craft* craft, ViewOffset* out) {
    SetVec(&out->mTarget, 0.0f, 0.0f, Place(41.0f));
    SetVec(&out->mPos, 0.0f, 10.0f, Place(Scaled(-8.0f)));
    out->x1c_ = Scaled(210.0f);
    out->mKind = 7;
}

void fn_7FC402CC(Craft* craft, ViewOffset* out) {
    SetVec(&out->mTarget, 0.0f, 0.0f, 0.0f);
    SetVec(&out->mPos, 20.0f, -20.0f, 150.0f);
    out->x1c_ = Scaled(210.0f);
    out->mKind = 7;
}

void fn_7FC40308(Craft* craft, ViewOffset* out) {
    SetVec(&out->mTarget, 0.0f, 0.0f, 0.0f);
    SetVec(&out->mPos, 10.0f, -10.0f, 100.0f);
    out->x1c_ = Scaled(210.0f);
    out->mKind = 7;
}
