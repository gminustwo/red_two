#pragma once

#include "Engine/Vec.hpp"
#include "Game/Craft.hpp"
#include "Game/Level.hpp"
#include "Game/Picture.hpp"
#include "Game/WObject.hpp"
#include "Sdk/GX.hpp"
#include "types.h"

// The radar of the HUD: a flat map seen at a slant, bent like the inside of a lens, with a dot for every object on a stem to
// where it stands on the map, and the way to the mission's next goal: an arc at the edge, and an arrow when it lies steeply
// above or below.

// A map lies under the dots, one pixel for so many units of the world.
struct RadarMap {
    Picture mPicture;
    Vec3 mPos;              // +0x5C: of its first pixel
    f32 mPixel;             // +0x68: the size of a pixel
    f32 mPerX;              // +0x6C: one divided by the width of the map
    f32 mPerZ;
    f32 mSizeX;             // +0x74: the part of the map that shows
    f32 mSizeZ;
    bool mSmooth;           // +0x7C: only written, a guess
    bool mUseAlpha;         // +0x7D: its opacity counts too
};
CHECK_OFFSETOF(RadarMap, mPos, 0x5C);
CHECK_SIZEOF(RadarMap, 0x80);

// A level object that tells where to go, as long as its conditions hold.
struct RadarGoal {
    enum { kKind = 0x21 };

    struct Condition {
        StateRef mFlag;     // has to be set, if there is one
        StateRef mCounter;
        s32 mCompare;       // +0x08: how the counter is compared: ==, !=, <, <=, >, >=
        s32 mValue;
    };

    u8 x00_[0x10];
    Vec3 mPos;              // +0x10
    u8 x1c_[0x10];
    StateRef mObject;       // +0x2C: moves with what was made from this level object
    Condition mFrom;        // +0x30: it counts from here on
    Condition mUntil;       // +0x40: and until this holds
};
CHECK_OFFSETOF(RadarGoal, mUntil, 0x40);

struct Radar {
    enum { kMaxMaps = 1, kMaxGoals = 32, kMaxFound = 127 };
    enum ArrowState { kArrowHidden, kArrowAppears, kArrowDisappears };

    Placement mPlace;       // the camera's, level
    f32 mRange;             // +0x044: the largest distance it shows
    f32 mMapRange;          // +0x048: half of what the map shows; more, since the edge is bent
    f32 mBend;              // +0x04C: how strongly the map is
    ObjectId* mFound;       // +0x050: room for kMaxFound
    f32 mFovY;              // +0x054: of its own camera
    f32 mAspect;
    f32 mNear;
    f32 mFar;               // +0x060
    f32 mTilt;              // +0x064: degrees
    f32 mAway;              // +0x068: how far it is from the camera, less than 0
    f32 mHeight;            // +0x06C: of the dots over the map
    f32 mStem;              // +0x070: and how much their real height adds
    f32 mRadius;            // +0x074
    f32 mNoise;             // +0x078: how much it is jammed, 0 to 1; less than 0 while that fades
    RadarMap mMaps[kMaxMaps];           // +0x07C
    s32 mNumMaps;           // +0x0FC
    Picture mEdge;          // +0x100: the shape of the radar
    Picture mLens;          // +0x15C: where each point of the map goes
    Picture mArc;           // +0x1B8
    Picture mStatic;        // +0x214: random pixels
    bool mNotLoaded;        // +0x270: the next update does that
    bool mTurnsAll;         // +0x271: in space it turns with the camera around all axes
    bool mFixedHeight;      // +0x272: the camera is taken to be at mCameraHeight
    f32 mCameraHeight;      // +0x274
    s32 mGoal;              // +0x278: the nearest one, -1 for none
    s32 mNumGoals;          // +0x27C: -1 until they are looked for
    RadarGoal* mGoals[kMaxGoals];       // +0x280
    Vec3 mGoalPos;          // +0x300
    Vec3 mGoalSeen;         // +0x30C: from the camera
    Vec3 mGoalWay;          // +0x318: the direction there
    f32 mGoalTime;          // +0x324: the arc blinks while this goes from 0 to 1
    u8 mArrowState;         // +0x328
    f32 mArrow;             // +0x32C: 0 to 1, from the arc to the arrow
    GXColor x330_;          // white, only written

    const Vec3* GetGoalPos() const { return mGoal >= 0 ? &mGoalPos : nullptr; }
};
CHECK_OFFSETOF(Radar, mNoise, 0x78);
CHECK_OFFSETOF(Radar, mNumMaps, 0xFC);
CHECK_OFFSETOF(Radar, mStatic, 0x214);
CHECK_OFFSETOF(Radar, mGoal, 0x278);
CHECK_OFFSETOF(Radar, mGoalPos, 0x300);
CHECK_OFFSETOF(Radar, mArrow, 0x32C);
CHECK_SIZEOF(Radar, 0x334);

// The dots, sorted by what they stand for. The first one is the goal, if there is one.
struct RadarDots {
    enum { kMax = 127, kNumGroups = 4 };
    enum {                  // mLooks; the lower two bits are the color
        kColor = 3,
        kWhite = 4,
        kAbove = 8,         // the camera's height
        kJammed = 0x40,     // not drawn
        kFlat = 0x80        // drawn without its height
    };

    Vec3 mPos[kMax];
    f32 mStems[kMax];       // +0x5F4
    u8 mLooks[kMax];        // +0x7F0
    u8 mOrder[kMax];        // +0x86F: the dots' numbers
    u8 x8ee_[0xFE];
    s32 mFirst;             // +0x9EC: 1 with a goal, else 0
    s32 mEnds[kNumGroups];  // +0x9F0: behind the last one of each group
};
CHECK_OFFSETOF(RadarDots, mLooks, 0x7F0);
CHECK_OFFSETOF(RadarDots, mFirst, 0x9EC);
CHECK_SIZEOF(RadarDots, 0xA00);

extern Radar lbl_7FDF6F20;

void RadarSetUpDots(Radar* radar, u8 alpha);                // gets ready to draw dots and lines
void RadarMakeLens(Radar* radar);                           // makes the lens and the static
void RadarDrawMap(Radar* radar, f32 alpha);                 // draws the map
void RadarDrawArc(Radar* radar, f32 alpha);                 // draws the arc
void RadarDrawArrow(Radar* radar, f32 alpha);               // draws the arrow
void RadarMakeHeightMap(Radar* radar);                      // makes a map from the heights of the ground
void RadarLoad(Radar* radar);                               // loads it, after RadarNew
void RadarNew(Radar* radar);                                // a new level
void RadarFree(Radar* radar);                               // frees it
void RadarUpdate(Radar* radar, f32 dt);                     // once a frame
void RadarFindDots(Radar* radar, RadarDots* dots);          // finds the objects
void RadarDraw(Radar* radar, s32 pass, f32 alpha);          // draws: 0 the map and what is below the camera, 1 what is above
void RadarFindGoal(Radar* radar, const Vec3* pos);          // finds the goal
void RadarJam(Radar* radar, bool on);                       // jams it, or lets it recover
