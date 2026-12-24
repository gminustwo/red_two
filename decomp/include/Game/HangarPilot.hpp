#pragma once

#include "Engine/AnimHandler.hpp"
#include "Engine/Turn.hpp"
#include "Engine/Vec.hpp"
#include "Game/CameraView.hpp"
#include "Game/Craft.hpp"
#include "Game/WObject.hpp"
#include "Game/WalkInput.hpp"
#include "types.h"

// The pilot who walks around in the hangar. The class name, OBJhangarPilot, is the game's. There is only one at a time:
// what belongs to walking and to the camera is kept outside of the object.

enum HangarPilotKind {              // LevelObject::mScript of the level object
    kPilotLuke,
    kPilotVader                     // with a cape, Game/VaderCape.hpp
};

struct Cloth;
struct LargeVector;
struct PhysicsCollider;
struct QuadItem;
struct SphereCollider;
struct ObjHangarPilot : WObject {
    s32 mKind;                      // +0x0E0: a HangarPilotKind
    QuadItem* mRays;                // +0x0E4: its place in the tree of objects that can be hit
    Cloth* mCape;                   // +0x0E8: these are null without a cape
    PhysicsCollider* mGround;       // +0x0EC: always null
    SphereCollider** mSpheres;      // +0x0F0: around the bones, against the cape
    LargeVector* mHeld;             // +0x0F4: where the cape hangs on him
    Mtx34** mBones;                 // +0x0F8: the cape's bones in the model
    Mtx34** mBoneParents;           // +0x0FC
    Vec3 x100_;                     // (0, 1, 0), like the next
    Vec3 x10c_;
    u8 x118_[0x1C];
    bool x134_;                     // cleared each frame
    Vec3 mChest;                    // +0x138: a bit above the feet
    Vec3 mWalkFrom;                 // +0x144: goes to WalkInputWay, which doesn't use it
    Vec3 mUp;                       // +0x150
    Placement mWalked;              // +0x15C: where the walking has brought it; it is drawn there
    u8 x1a0_[0x2C];
    bool mFirstPerson;              // +0x1CC
    f32 mViewWait;                  // +0x1D0: seconds until the view can be changed again
    Vec3 mLook;                     // +0x1D4: where he looks in first person: degrees down, to the side
};
CHECK_OFFSETOF(ObjHangarPilot, x134_, 0x134);
CHECK_OFFSETOF(ObjHangarPilot, mWalked, 0x15C);
CHECK_OFFSETOF(ObjHangarPilot, mFirstPerson, 0x1CC);
CHECK_SIZEOF(ObjHangarPilot, 0x1E0);

struct HangarPilotState {
    enum { kStand, kShuffle, kWalk, kJog, kRun, kNumGaits };
    enum { kFeet = 2 };
    struct Turning {
        f32 mSpeed;                 // degrees a second
        f32 mAngle;                 // to where he wants to go
    };

    AnimHandler* mAnims;
    s32 mAnimSet;
    AnimId mAnimIds[kNumGaits];     // +0x008: -1 for the two that Vader doesn't have
    AnimTrack* mTrack;              // +0x01C: what plays; null when it stopped by itself
    u8 x20_[8];
    s32 mMoves;                     // +0x028: 0 stands, 1 walks
    s32 mGait;                      // +0x02C
    bool mGaitChanged;              // +0x030
    bool mWalks;                    // +0x031
    Placement mStart;               // +0x034: he keeps the height of it
    u8 x78_[0xC];
    Turning mTurn;                  // +0x084
    WalkInput mInput;               // +0x08C
    u8 xec_[8];
    Turn mLookTurn;                 // +0x0F4: in first person
    Vec3 mEyes;                     // +0x174: above his feet
    bool mPosed;                    // +0x180: the model is done for this frame
    bool x181_;                     // cleared with it
    CameraView mOutside;            // +0x184: from behind him
    CameraView mInside;             // +0x504: from his eyes
    s32 mZoom;                      // +0x884: 0 to 2, the farthest
    bool mZoomHeld;                 // +0x888: the stick has to go back first
    bool mLocked;                   // +0x889: he got into a craft
    u8 mAlpha;                      // +0x88A: 0 when the camera is too close
    s32 x88c_;                      // 1
    s32 mWalkKind;                  // +0x890: for WalkInputGait
    u8 mFootDown[kFeet];            // +0x894
    f32 mFootWait[kFeet];           // +0x898: seconds without a new footstep
    u32 mBreath;                    // +0x8A0: the sound of Vader's
    f32 mBreathWait;                // +0x8A4
};
CHECK_OFFSETOF(HangarPilotState, mInput, 0x8C);
CHECK_OFFSETOF(HangarPilotState, mLookTurn, 0xF4);
CHECK_OFFSETOF(HangarPilotState, mOutside, 0x184);
CHECK_OFFSETOF(HangarPilotState, mZoom, 0x884);
CHECK_OFFSETOF(HangarPilotState, mFootDown, 0x894);
CHECK_SIZEOF(HangarPilotState, 0x8A8);

s32 HangarPilotOnAnim(AnimTrack* track, AnimEvent* event);
void HangarPilotSetGait(s32 gait);
bool HangarPilotLoad(LevelObject* record);
void HangarPilotUnload();
WObject* HangarPilotNew();
void HangarPilotDestroy(ObjHangarPilot* pilot);
ObjHangarPilot* HangarPilotDelete(ObjHangarPilot* pilot, s16 how);
void HangarPilotSetViews(ObjHangarPilot* pilot, bool onlyOutside);
void HangarPilotLoadModel(ObjHangarPilot* pilot);
bool HangarPilotInit(ObjHangarPilot* pilot, LevelObject* record);
void HangarPilotDraw(ObjHangarPilot* pilot, s32 pass);
void HangarPilotSwitchView(ObjHangarPilot* pilot);          // button X
void HangarPilotFade(ObjHangarPilot* pilot);                // gone where the camera would be inside of him
void HangarPilotLook(ObjHangarPilot* pilot);                // around, in first person
void HangarPilotZoom(ObjHangarPilot* pilot);
void HangarPilotUpdate(ObjHangarPilot* pilot);
void HangarPilotPose(ObjHangarPilot* pilot);
void HangarPilotMove(ObjHangarPilot* pilot);
void fn_7FD636EC(WObject* pilot);                           // he stops for good
void HangarPilotInput(ObjHangarPilot* pilot);
bool HangarPilotWalk(ObjHangarPilot* pilot);                // true: he just stopped, and stands in the same frame
void HangarPilotStep(ObjHangarPilot* pilot);
void HangarPilotPushAway(ObjHangarPilot* pilot);            // from walls around him
void HangarPilotGo(ObjHangarPilot* pilot);                  // on by his speed, along what is in the way
void HangarPilotFindChest(ObjHangarPilot* pilot);
bool HangarPilotX44(ObjHangarPilot* pilot, bool pause);
bool HangarPilotIsVader(const ObjHangarPilot* pilot);
