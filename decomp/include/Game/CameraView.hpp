#pragma once

#include "Engine/Camera.hpp"
#include "Engine/Vec.hpp"
#include "Game/Craft.hpp"
#include "types.h"

// One way of looking at the world: a place that follows an object (the seat) and looks at another one (the target).
struct CameraView {
    // The views the player can pick are 1 to 10; the others belong to special moments.
    enum Mode {
        kNoMode,
        kCockpit,
        kMode2,
        kMode3,
        kMode4,
        kMode5,
        kMode6,
        kMode7,
        kMode8,
        kMode9,
        kMode10,
        kWatch,
        kMode12,
        kMode13,                // while the game is paused
        kMode14,                // the craft flies in
        kKiller,
        kAtEdge,
        kScript,
        kNumModes
    };

    // mFlags. The names are guesses, except where the code here shows it.
    enum {
        kFollow = 4,            // mSeat's object carries the view
        kFlag18 = 0x18,
        kFlag20 = 0x20,
        kFlag40 = 0x40,
        kKeepUp = 0x80,         // turns with the target instead of looking at it
        kFlag100 = 0x100,
        kFlag200 = 0x200,
        kFlag400 = 0x400,
        kFlag800 = 0x800,
        kFlag1000 = 0x1000,
        kFlag10000 = 0x10000,
        kWhileInFront = 0x20000     // the view ends once the craft has passed it
    };

    Placement mPlace;
    Mtx34 mView;                // +0x044: from the camera to the world
    Mtx34 mWorld;               // +0x074: from the world to the camera
    Camera mCamera;             // +0x0A4: what draws with it
    u32 mTargetKind;            // +0x268: 0 none, 1 an object, 2 the point x290_, a guess
    u32 mFlags;                 // +0x26C
    f32 mFovY;                  // +0x270: degrees
    f32 mAspect;                // +0x274
    Vec3 x278_;                 // starts as (0, 1, 0)
    Vec3 x284_;                 // starts as 0
    Vec3 mTargetPos;            // +0x290
    u32 mTarget;                // +0x29C: an object's id
    Vec3 mTargetOffset;         // +0x2A0
    Vec3 mTargetOffsetNow;      // +0x2AC: the same at first
    f32 x2b8_;
    s32 mTargetBone;            // +0x2BC: -1 for none
    Vec4 mUpTurn;               // +0x2C0: a rotation that brings mUp above the camera
    Vec4 mUpTurnBefore;         // +0x2D0: the one before the camera tipped over
    Vec3 mUp;                   // +0x2E0: which way is up
    f32 mUpSpeed;               // +0x2EC: how fast it turns there
    f32 mUpBlend;               // +0x2F0: 1 to 0 after it tipped over
    bool mUpOver;               // +0x2F4: it may stay upside down, a guess
    bool x2f5_;                 // the next one is known
    bool mUpsideDown;           // +0x2F6
    u32 mSeat;                  // +0x2F8: an object's id
    Vec3 mSeatPos;              // +0x2FC
    Vec3 mSeatOffset;           // +0x308
    Vec3 mSeatOffsetNow;        // +0x314: the same at first
    Vec3 x320_;
    Vec3 x32c_;                 // starts as mSeatPos
    f32 x338_;                  // a distance, a guess
    f32 x33c_;
    Vec3 mClearPos;             // +0x340: where the target was last in sight, a guess
    f32 x34c_;
    s32 mSeatBone;              // +0x350: -1 for none
    f32 mRayRadius;             // +0x354: goes to the test whether something is in the way
    f32 x358_;
    bool x35c_;
    f32 x360_;
    f32 x364_;
    f32 mSpeed;                 // +0x368: guesses
    f32 mFullSpeed;             // +0x36C
    f32 x370_;
    f32 x374_;
    Mode mMode;                 // +0x378: also a number for CraftGetView
    f32 mTurnRate;              // +0x37C: degrees a second

    CameraView();                               // 7FC1506C, does nothing
    ~CameraView();                              // 7FC15070

    u32 GetSeat() const { return mSeat; }
    f32 GetSpeed() const { return mSpeed; }
    s32 GetMode() const { return mMode; }
    bool Is(s32 mode) const { return GetMode() == mode; }
};
CHECK_OFFSETOF(CameraView, mCamera, 0xA4);
CHECK_OFFSETOF(CameraView, mFlags, 0x26C);
CHECK_OFFSETOF(CameraView, mSeat, 0x2F8);
CHECK_OFFSETOF(CameraView, mSeatBone, 0x350);
CHECK_OFFSETOF(CameraView, mMode, 0x378);
CHECK_SIZEOF(CameraView, 0x380);

// What a ray hit, from fn_7FCACFA4.
struct RayHit {
    Vec3 mSpot;                 // on what it hit, a guess
    Vec3 mPos;                  // +0x0C
    Vec3 x18_;                  // +0x18: the same as one of them
    Vec3 mNormal;               // +0x24: a guess, things are pushed away from the hit along it
    Vec3 x30_;
    f32 mPart;                  // +0x3C: how far along the ray, 0 to 1
    f32 mDistance;              // +0x40: the same in units
    f32 x44_;                   // these two: the volume of what it hit, 0 for the ground
    f32 x48_;
    s32 mWhat;                  // +0x4C: 0 an object; the others are kinds of ground, 1 or 3 seem the terrain itself
    s32 mShape;                 // +0x50: 7 for a ray that begins inside, a guess
    s32 x54_;
    u32 mObject;                // +0x58: its id
    s32 x5c_;                   // the part of the model, a guess

    u32 GetObject() const { return mObject; }
};
CHECK_OFFSETOF(RayHit, mPart, 0x3C);
CHECK_OFFSETOF(RayHit, mObject, 0x58);
CHECK_SIZEOF(RayHit, 0x60);

// The first thing on the way. kinds: only these; except: not these objects, a guess. The second one is as thick as radius.
bool fn_7FCACF5C(const Vec3* from, const Vec3* way, u32 what, RayHit* hit, const u32* kinds, s32 numKinds, const u32* except,
                 s32 numExcept, f32 length);         // the same as fn_7FCACF80
bool fn_7FCACF80(const Vec3* from, const Vec3* way, u32 what, RayHit* hit, const u32* kinds, s32 numKinds, const u32* except,
                 s32 numExcept, f32 length);
bool fn_7FCACFA4(const Vec3* from, const Vec3* way, u32 what, RayHit* hit, const u32* kinds, s32 numKinds, const u32* except,
                 s32 numExcept, f32 length, f32 radius);
// The same with one object. part: 0 as usual.
bool fn_7FCACFC4(u32 object, const Vec3* from, const Vec3* way, u32 what, s32 part, RayHit* hit, f32 length, f32 radius);

void fn_7FC14C8C(Camera* camera);                               // sets it up for the current view's angle and aspect
f32 fn_7FC14B78(f32 x);                                         // meters to the game's unit, a guess
void fn_7FC14C6C(Camera* camera, const Placement* place, f32 aspect, f32 fovY);
void fn_7FC153C0();                                             // the camera for the world again
void fn_7FC150B0(CameraView* view);                             // the starting values
bool fn_7FC1523C(CameraView* view);                             // whether it sits on the player's craft
void fn_7FC1529C(CameraView* view, const ViewOffset* offset);   // takes over what offset's mKind has a bit for
void fn_7FC15438(CameraView* view, Camera* out);                // a copy of mCamera
void fn_7FC15468(CameraView* view, u32 object, const Vec3* offset, s32 bone);              // looks at it from now on
void fn_7FC154D0(CameraView* view, u32 object, f32 x338, const Vec3* offset, s32 bone);    // sits on it from now on
bool fn_7FC15540(CameraView* view, Vec3* out);                  // where the target is
bool fn_7FC1568C(CameraView* view, Vec3* out, bool ignoreWalls, f32 dt);   // where the seat is; false if it is gone
void fn_7FC15F1C(CameraView* view, f32 dt);                     // turns to the target, all the way: dt is not used
void fn_7FC1683C(CameraView* view);                             // jumps to a seat from where the target can be seen
void fn_7FC17A98(CameraView* view, f32 dt);                     // the update

// The end of that file
void fn_7FC18968(CameraView* view);
bool fn_7FC18A10(CameraView* view, const Vec3* pos, u32 object);
bool fn_7FC18BA4(CameraView* view, u32 object);
void fn_7FC18D50(CameraView* view, const Placement* to, f32 dt);
void fn_7FC18E08(CameraView* view);
bool fn_7FC19248(CameraView* view);
void fn_7FC19320(CameraView* view, f32 height);
