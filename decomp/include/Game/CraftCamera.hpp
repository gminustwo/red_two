#pragma once

#include "Game/CameraView.hpp"
#include "types.h"

struct LevelObject;

typedef CameraView CraftView;       // its older name, still used for the numbers of the views

// What a blend takes the place and the turn from. Views 0 and 1 are the new and the old one.
enum CameraBlendPos {
    kPosNew,
    kPosOld,
    kPosBetween
};
enum CameraBlendTurn {
    kTurnNew = 3,
    kTurnOld,
    kTurnBetween,
    kTurnBothFromHere,              // both views look from where the camera is
    kTurnOldFromHere,
    kTurnTargetBetween              // looks at a point between both targets
};

// The camera of the player's craft: the view in use and the one it blends from, and which of the craft's views it is.
struct CraftCamera {
    CameraView x000_;               // what this one is for is not known
    bool x380_;
    CameraView mNow;                // +0x384: what the world is drawn with
    CameraView mViews[2];           // +0x704
    bool mActive[2];                // +0xE04: which of the views are in use; the second only while blending
    f32 mBlendTime;                 // +0xE08: 0 for no blend
    f32 mBlendElapsed;              // +0xE0C
    s32 mBlendPos;                  // +0xE10: a CameraBlendPos
    s32 mBlendTurn;                 // +0xE14: a CameraBlendTurn
    bool mBlendSmooth;              // +0xE18
    s32 mWanted;                    // +0xE1C: the view the player picked, 0 while something else has the camera
    s32 mOutside;                   // +0xE20: the last one that isn't the cockpit
    s32 mLast;                      // +0xE24
    bool xe28_;
    u32 mScriptTarget;              // +0xE2C: what view 17 looks at
    f32 mScriptTime;                // +0xE30: seconds left of it

    CraftCamera();
    ~CraftCamera();

    const CameraView* GetView() const { return &mViews[0]; }
    CameraView* GetNow() { return &mNow; }
    CameraView* GetView(u32 which) { return &mViews[which]; }
    bool IsActive() const { return mActive[0]; }
    bool IsActive(u32 which) const { return mActive[which]; }
    s32 GetMode() const { return mViews[0].mMode; }
    s32 GetWanted() const { return mWanted; }
    s32 GetLast() const { return mLast; }
    bool IsMode(s32 mode) const {
        if (IsActive() && GetMode() == mode) return true;
        return false;
    }
    // The same question; which of the two fits a function shows in the size of its stack frame.
    bool IsView(s32 mode) const {
        if (IsActive() && GetView()->Is(mode)) return true;
        return false;
    }
    bool InCockpit() const {
        if (IsActive() && GetView()->Is(CameraView::kCockpit)) return true;
        return false;
    }
};
CHECK_OFFSETOF(CraftCamera, mNow, 0x384);
CHECK_OFFSETOF(CraftCamera, mViews, 0x704);
CHECK_OFFSETOF(CraftCamera, mActive, 0xE04);
CHECK_SIZEOF(CraftCamera, 0xE34);

extern CraftCamera* lbl_80095DC8;

// The same question; which of the two fits a function shows in the size of its stack frame (this one's is smaller).
inline CraftCamera* GetCraftCamera() { return lbl_80095DC8; }
inline bool InCockpit() { return GetCraftCamera()->IsMode(CraftView::kCockpit); }

void CameraSetView(CraftCamera* camera, const CameraView* view, f32 time, bool smooth, s32 pos, s32 turn);
void CameraDropView(CraftCamera* camera, u32 which);
void CameraUpdate(CraftCamera* camera, f32 dt);
void fn_7FC199A8(CraftCamera* camera);
void CameraStartBlend(CraftCamera* camera, bool smooth, s32 pos, s32 turn, f32 time);
bool CameraBlend(CraftCamera* camera, f32 dt);
void CameraEndBlend(CraftCamera* camera);
void CameraPick(CraftCamera* camera, s32 mode, bool atOnce);
void CameraNext(CraftCamera* camera);
void CameraToggleCockpit(CraftCamera* camera, bool atOnce);
void CameraSteer(CraftCamera* camera, f32 x, f32 y);
void CameraFillView(CraftCamera* camera, CameraView* view);
void CameraStartView(CraftCamera* camera, CameraView::Mode mode, f32 time);
void CameraAdjust(CraftCamera* camera, f32 distance, f32 speed, const Vec3* x284, const Vec3* seat, const Vec3* target);
void CameraWatch(CraftCamera* camera, u32 object);
void CameraWatchMore(CraftCamera* camera, u32 object);
void CameraWatchEnd(CraftCamera* camera);
void CameraPauseView(CraftCamera* camera);
void CameraPauseViewEnd(CraftCamera* camera, bool atOnce);
void CameraFlyIn(CraftCamera* camera);
void CameraFlyInUpdate(CraftCamera* camera);
void CameraFlyInEnd(CraftCamera* camera, bool atOnce);
void CameraEdge(CraftCamera* camera, const Placement* place);
void CameraEdgeUpdate(CraftCamera* camera, f32 dt);
void CameraEdgeEnd(CraftCamera* camera, bool atOnce);
bool CameraFindSpot(CraftCamera* camera, const Vec3* from, const Vec3* around, Vec3* out, u32 object);
void CameraDeath(CraftCamera* camera, const Vec3* pos, const RayHit* hit);
void CameraDeathUpdate(CraftCamera* camera);
void CameraKiller(CraftCamera* camera, u32 object);
void CameraKillerUpdate(CraftCamera* camera, f32 dt);
void CameraKillerEnd(CraftCamera* camera);
void CameraScript(CraftCamera* camera, LevelObject* object);
void CameraScriptUpdate(CraftCamera* camera, f32 dt);
void CameraScriptEnd(CraftCamera* camera);

// The one camera there is
bool CameraCreate();
bool CameraDestroy();
void CameraFrame(f32 dt);
CameraView* CameraNow();                    // both of these
CameraView* CameraNowForChange();
void CameraGetFovY(f32* out);
void CameraSetFovY(f32 degrees);
void CameraGetAspect(f32* out);
void CameraSetAspect(f32 aspect);
void CameraGet(Camera* out);
void CameraPut(const Mtx34* place, f32 fovY, f32 aspect);      // ends whatever it was doing
