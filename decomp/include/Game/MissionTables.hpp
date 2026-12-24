#pragma once

#include "Engine/Vec.hpp"
#include "types.h"

// What the missions look like and need: tables by mission, some of them by its part as well.
enum { kNumMissions = 26, kNumMissionParts = 4, kNumMissionPhases = kNumMissions * kNumMissionParts };

struct Color {
    u8 r, g, b, a;
};
CHECK_SIZEOF(Color, 4);

struct ColorKey;                    // time and color; fn_7FCC9158 reads them

struct MissionFog {
    s32 mType;                      // as GXSetFog takes it
    Color mColor;
    f32 mStart;
    f32 mEnd;
};
CHECK_SIZEOF(MissionFog, 0x10);

// Handed to TerrainSetup.
struct MissionTerrain {
    u8 x00_[0x10];
    f32 x10_;
    u8 x14_[4];
    f32 x18_;
};
CHECK_SIZEOF(MissionTerrain, 0x1C);

struct MissionView {
    s32 x00_;
    f32 mTerrainDistance;           // +0x04: how far the terrain is drawn (TerrainRows gets it)
    f32 x08_;
    u8 x0c_[4];
    MissionFog mFog[kNumMissionParts];              // +0x10
    MissionTerrain mTerrain;                        // +0x50
    u8 x6c_[4];
    const ColorKey* mColorKeys[kNumMissionParts];   // +0x70
};
CHECK_SIZEOF(MissionView, 0x80);

// Two directional lights at most.
struct SunColors {
    Color mColors[2];
};
struct SunAngles {
    f32 mPitch;                     // degrees; guessed from the order of the rotations
    f32 mHeading;
};

s32 MissionPhase();                                 // mission * 4 + part
u32 MissionAmbient();                               // a Color
u8 fn_7FC07D90();
u8 fn_7FC07DB0();
s32 MissionSuns(const Vec3** directions, const Color** colors);     // both may be null; the number of suns
f32 fn_7FC0806C();
f32 fn_7FC08090();
f32 fn_7FC080B4();
u8 fn_7FC080D8();
f32 fn_7FC080F8();
f32 fn_7FC0811C();
f32 fn_7FC08140();
u32 fn_7FC08164();                                  // bytes
u32 fn_7FC08198();
const u8* fn_7FC081C4();
void fn_7FC081E4(f32* a, f32* b, f32* c, f32* d);
bool fn_7FC0824C();
u32 fn_7FC0826C();
u32 fn_7FC0828C();                                  // bytes
u32 fn_7FC083C4();
u32 fn_7FC083E8();
void fn_7FC0840C();
f32 fn_7FC08410();
f32 MissionTerrainDistance();
f32 fn_7FC08484();
s32 fn_7FC084A8();
void MissionGetTerrain(MissionTerrain* terrain);
void fn_7FC08578(void* out);
const ColorKey* MissionColorKeys();
void MissionFogOn(f32 scale);
void MissionFogOff();
// Where the player picks a craft before a mission.
struct MissionHangar {
    s32 mHangar;                    // the level, 18 to 21
    s32 x04_;                       // one of 14 cases for HangarMask
    u32 x08_;                       // these two may be craft, a bit each
    u32 x0c_;
    u32 x10_;
};
CHECK_SIZEOF(MissionHangar, 0x14);
const MissionHangar* MissionSetHangar();            // of the next mission; null when that one starts without a hangar
