#pragma once

#include "Engine/Camera.hpp"
#include "Engine/Glide.hpp"
#include "Engine/Placement.hpp"
#include "Game/MissionTables.hpp"
#include "Game/ParticleEmitter.hpp"
#include "Game/WObject.hpp"
#include "System/IndexList.hpp"
#include "types.h"

// Thin lines that rush past the player's craft in the missions in space. All of them run the same way; an emitter around the
// camera makes them.

struct SpeedLine {
    f32 mAlong;             // these three are its front's place in gSpeedLines.mPlace
    f32 mLength;            // +0x04
    f32 mSpeed;             // +0x08
    f32 mX;                 // +0x0C
    f32 mY;                 // +0x10
    f32 mLife;              // +0x14: seconds left
    u8 mColor;              // +0x18: number of its front's color; the end's is the next
};
CHECK_SIZEOF(SpeedLine, 0x1C);

struct SpeedLines {
    enum { kMost = 384, kNumColors = 2 };

    bool mOn;
    SpeedLine* mLines;      // +0x04
    IndexList* mUsed;       // +0x08
    ObjectId mEmitter;      // +0x0C
    Placement mPlace;       // +0x10: z is their way
    Placement mStart;       // +0x54: the same, but at the origin
    f32 mLength;            // +0x98: these two times the lines' own
    f32 mSpeed;             // +0x9C
    f32 mStrength;          // +0xA0: 0 to 1
    Glide mStrengthGlide;   // +0xA4
    Vec3 mDir;              // +0xC4
    Color* mColors;         // +0xD0: kNumColors times front and end
};
CHECK_OFFSETOF(SpeedLines, mStart, 0x54);
CHECK_OFFSETOF(SpeedLines, mStrengthGlide, 0xA4);
CHECK_SIZEOF(SpeedLines, 0xD4);

extern SpeedLines gSpeedLines;

void SpeedLinesSetUpDraw(const Camera* camera);
bool SpeedLineMake(NewParticle* particle, f32 dt);
bool SpeedLinesInit();
void SpeedLinesClose();
void SpeedLinesDraw(const Camera* camera);
void SpeedLinesUpdate(f32 dt);
void SpeedLinesClear();
bool SpeedLinesFollow(f32 dt);                  // the craft and the camera; false without them
bool SpeedLinesStart(const Vec3* dir);
void SpeedLinesSetDir(const Vec3* dir);
void SpeedLinesSetStrength(f32 strength);       // up in 2 seconds, down in 1
