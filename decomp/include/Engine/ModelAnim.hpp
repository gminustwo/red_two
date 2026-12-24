#pragma once

#include "Engine/ModelBody.hpp"
#include "types.h"

// What the animation player reads and writes: src/Engine/ModelAnim.cpp, 0x80009DFC up to 0x8000AC14.

// A model's skeleton file has code that works out one pose. It takes the values of its curves from here. Where a curve
// is at a time, in frames:
struct KeyTrack {
    enum { kFloats = 1, kConstant = 2, kSlopes = 4, kCubics = 8 };      // kFloats: the times

    u8 mKind;
    u8 x01_;
    u16 mNumKeys;
    f32 mValue;                     // +0x04: of a constant; otherwise what the values are multiplied by
    f32 mEnd;                       // +0x08: the last key's time
    s16 mKeys[1];                   // +0x0C: the time, then what gives the values up to the next key
};
CHECK_OFFSETOF(KeyTrack, mKeys, 0x0C);

struct KeyCursor {                  // and where a slot is in it
    f32 mValue;
    const s16* mKey;                // the one before mTime
    const s16* mLast;
    f32 mTime;                      // +0x0C
};
CHECK_SIZEOF(KeyCursor, 0x10);

struct CameraTrack {
    f32 mFocalLength;               // millimeters
    f32 x04_;
    f32 x08_;
    f32 x0c_;
    f32 x10_;
    f32 mWidth;                     // +0x14: of the film, in inches
    f32 mHeight;
};
CHECK_SIZEOF(CameraTrack, 0x1C);

struct LightTrack {
    f32 mColor[3];                  // 0 to 1
    f32 mRange;                     // +0x0C
    f32 mAngle;                     // radians
    f32 x14_;
};
CHECK_SIZEOF(LightTrack, 0x18);

// How each of them is without an animation, as the skeleton file has it
struct RestTrack {
    BoneTrack mTrack;
    s32 mOrder;                     // of the angles
};
CHECK_SIZEOF(RestTrack, 0x68);
struct RestJoint {
    JointTrack mTrack;
    s32 mOrder;
};
CHECK_SIZEOF(RestJoint, 0x54);
struct RestCamera {
    CameraTrack mTrack;
    u16 mBone;                      // +0x1C: counted from 1, 0 for the model itself
    u16 x1e_;
};
CHECK_SIZEOF(RestCamera, 0x20);
struct RestLight {
    LightTrack mTrack;
    u16 mBone;                      // +0x18
    u8 mKind;                       // see ModelLight
    u8 x1b_;
};
CHECK_SIZEOF(RestLight, 0x1C);

// What the skeleton's code gets
struct PoseArguments {
    BoneTrack* mTracks;
    JointTrack* mJoints;
    CameraTrack* mCameras;
    LightTrack* mLights;
    KeyCursor* mCursors;            // +0x10
    void* mValues;
    KeyTrack** mCurves;
    void (*mFollow)(const KeyTrack* track, KeyCursor* cursor, f32 time);
};
CHECK_SIZEOF(PoseArguments, 0x20);

void KeyTrackFollow(const KeyTrack* track, KeyCursor* cursor, f32 time);        // the value at that time
void KeyTrackFollowForCode(const KeyTrack* track, KeyCursor* cursor, f32 time); // the same, called by a skeleton's code
void PoseCodeRun(u8* code, u32 codeSize, PoseArguments* arguments, f32 seconds, f32 frames, f32 framesPerSecond);
void KeyCursorInit(KeyCursor* cursor, const KeyTrack* track);

extern void* gPoseCodeR2;                       // the program's r2 while a skeleton's code has it
