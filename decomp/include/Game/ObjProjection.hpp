#pragma once

#include "Game/Briefing.hpp"
#include "Game/WObject.hpp"
#include "Sdk/GX.hpp"
#include "types.h"

// (0x7FD844FC to 0x7FD862CB) The holograms of the levels over the table of the briefing room. All show parts of one
// movie, 4 by 4 pictures; three columns of two rows are in view at a time. The class name OBJProjection is the game's.

// How the hologram of one mission flickers. It stays with the mission, the objects are passed around.
struct ProjectionFlicker {
    f32 mBrightness;                // goes to 0 at the end
    f32 mTint;                      // +0x04: these two make its color
    f32 mTintTarget;
    f32 mTintWait;                  // +0x0C: seconds until the next target
    u8 mStep;                       // +0x10: 0 to 3, isn't used
    f32 mFlash;                     // +0x14
    f32 mFlashSpeed;
    f32 mSize;                      // +0x1C: of the picture, 1 is whole
    f32 mSizeTarget;
    f32 mSizeWait;                  // +0x24
};
CHECK_SIZEOF(ProjectionFlicker, 0x28);

struct ObjProjection : WObject {
    enum { kRows = 12, kColumns = 16, kNumPoints = kRows * kColumns, kNumBuffers = 4, kNoPicture = -1 };

    f32 mTurn;                      // +0xE0: degrees to the side and up
    f32 mRise;
    u32 mPicture;                   // +0xE8: its place in the movie
    Vec3* mPointsOf[kNumBuffers];   // +0xEC: one of them is drawn while the next is filled
    Vec3* mPoints;                  // +0xFC
    GXColor* mColorsOf[kNumBuffers];        // +0x100
    GXColor* mColors;               // +0x110
    u8 mBuffer;                     // +0x114
    GXColor mTint;                  // +0x115
    GXColor mNoise;                 // +0x119: how much of the noise and of the picture is seen
    GXColor mFlash;                 // +0x11D: isn't used
    Mtx34 mNoiseMatrix;             // +0x124: for the texture
    Mtx34 mPictureMatrix;           // +0x154
    f32 mLeft;                      // +0x184: how bright its edges are, may be out of 0 to 1
    f32 mRight;
    f32 mTop;                       // +0x18C
    f32 mBottom;
    f32 mBrightness;                // +0x194: the room's
    ProjectionFlicker* mFlicker;    // +0x198: null for none
    bool mFading;                   // +0x19C
};
CHECK_OFFSETOF(ObjProjection, mNoiseMatrix, 0x124);
CHECK_SIZEOF(ObjProjection, 0x1A0);

// All missions
struct ProjectionWheel {
    enum { kColumns = 13, kRows = 2 };

    f32 mTurn;                      // degrees
    f32 mRise;
    BriefingMission (*mMissions)[kColumns];
    u32 mNumColumns;                // +0x0C
    ProjectionFlicker* mFlickers[kRows];    // +0x10: arrays
};
CHECK_SIZEOF(ProjectionWheel, 0x18);

ProjectionFlicker* ProjectionFlickerInit(ProjectionFlicker* flicker);
bool ProjectionInit(ObjProjection* object, ProjectionFlicker* flicker, f32 turn, f32 rise);
void ProjectionDestroy(ObjProjection* object);
ObjProjection* ProjectionDelete(ObjProjection* object, s16 how);
void ProjectionUpdate(ObjProjection* object);
void ProjectionMakeList();
void ProjectionDraw(ObjProjection* object, s32 pass);
void ProjectionsLoad();                 // loads the noise
void ProjectionsMake(BriefingMission (*missions)[ProjectionWheel::kColumns], f32 turn, f32 rise);    // makes the holograms
void ProjectionsDelete();                 // and deletes them
bool ProjectionsUpdate(f32 brightness);   // each frame; true: the movie is over
bool ProjectionsTurn(f32 turn, f32 rise);       // turns the wheel there; true: it is there
void ProjectionsFade();                 // makes them fade and ends the movie
void ProjectionWheelOpen(ProjectionWheel* wheel, BriefingMission (*missions)[ProjectionWheel::kColumns], f32 turn, f32 rise);
void ProjectionWheelClose(ProjectionWheel* wheel);
bool ProjectionWheelTurn(ProjectionWheel* wheel, f32 turn, f32 rise);
bool ProjectionWheelUpdate(ProjectionWheel* wheel, f32 brightness);
