#pragma once

#include "Engine/Vec.hpp"
#include "Game/MissionTables.hpp"
#include "types.h"

// The time of day in a mission: where the sun is, and what of the mission's lists of times and colors holds now. A mission lasts
// ten minutes for this; the time stands still there.

// One of a mission's times (MissionColorKeys). The light has its later color there for 255, and none of it for 0.
struct ColorKey {
    f32 mTime;                      // minutes
    u8 mLater;
};
CHECK_SIZEOF(ColorKey, 8);

// The level's file "sun_0".
struct Sun {
    Vec3 mStart;                    // the light's direction at the start of the day, 1 long
    f32 mWay;                       // +0x0C: degrees; which way it goes from there
    f32 mTurn;                      // +0x10: degrees; how far in the whole day
    u8 x14_[0x30];
};
CHECK_SIZEOF(Sun, 0x44);

extern Sun gSun;
extern Vec3 gSunDirection;          // its light's, 1 long
extern f32 gSunTime;                // minutes since the mission started
extern f32 gSunPart;                // how much of the day is over, 0 to almost 1
extern s32 gSunKey;                 // the last of the mission's times that has passed

bool fn_7FCC9130(Vec3* direction);                      // always true
void fn_7FCC9158(Color* color, const Color* later);     // on the way from one to the other
u8 fn_7FCC9324(u8 value, u8 later);                     // the same for one number
void fn_7FCC9490();                 // once a frame
void fn_7FCC9560();                 // start of the day, before there is a level
void fn_7FCC9590();                 // and with one
void fn_7FCC967C();                 // nothing
void SunFind(Vec3* direction);
void SunNone(Vec3* direction);      // Endurance: no direction at all
