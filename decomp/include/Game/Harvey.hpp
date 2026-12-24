#pragma once

#include "Engine/Vec.hpp"
#include "Game/WObject.hpp"
#include "types.h"

// The battle in the distance: shots and fireballs around the camera, by nobody. The game's names for the classes are
// FXHarveyBase, FXHarveyDS1, FXHarveyBespin, FXHarveyEndor and FXHarveyRazor, after the missions that have one.

struct Harvey;
struct HarveyTable {
    const TypeInfo* mType;
    s32 mOffset;
    Harvey* (*Delete)(Harvey*, s16 how);        // +0x08: the destructor; how > 0 frees the memory too
    void (*Update)(Harvey*, f32 dt);
    void (*Note)(Harvey*, const Vec3* pos, const char* name);   // +0x10: a ship is there; once a frame for each
};
struct Harvey {
    HarveyTable* mTable;
};

// Something that fires bursts from one place
struct HarveyLaser {
    Vec3 mPos;
    Vec3 mDir;              // +0x0C
    f32 mLife;              // +0x18: seconds
    f32 mNext;              // +0x1C: seconds until the next shot
    u8 mLeft;               // +0x20: shots of this burst
    s32 mKind;              // +0x24: of the bolts
    f32 mWidth;             // +0x28
    f32 mLength;            // +0x2C
    f32 mSpeed;             // +0x30
    u8 mBurst;              // +0x34: how many shots
    u32 mFlash;             // +0x38: a MuzzleFlashKind
    bool mActive;           // +0x3C
};
CHECK_OFFSETOF(HarveyLaser, mBurst, 0x34);
CHECK_SIZEOF(HarveyLaser, 0x40);

// These two around the camera
struct HarveyDs1 : Harvey {
    enum { kNumLasers = 8 };
    f32 mNext;              // +0x04: seconds until the next fireball
    HarveyLaser mLasers[kNumLasers];
};
CHECK_SIZEOF(HarveyDs1, 0x208);
struct HarveyBespin : Harvey {
    enum { kNumLasers = 8 };
    f32 mNext;
    HarveyLaser mLasers[kNumLasers];
};
CHECK_SIZEOF(HarveyBespin, 0x208);

struct HarveyEndor : Harvey {
    enum { kNumLasers = 6 };
    u32 mCount;             // +0x04: ships so far in this frame
    Vec3 mSum;              // +0x08: of their places
    Vec3 mMiddle;           // +0x14: of the last frame's
    bool mHasMiddle;        // +0x20
    f32 mNextNear;          // +0x24: seconds until the next fireballs near the camera
    f32 mNext;              // +0x28: and far away
    bool x2c_;
    HarveyLaser mLasers[kNumLasers];    // +0x30
};
CHECK_OFFSETOF(HarveyEndor, mLasers, 0x30);
CHECK_SIZEOF(HarveyEndor, 0x1B0);

struct HarveyRazor : Harvey {
    u32 mCount;             // +0x04
    Vec3 mShips[2];         // +0x08: the star destroyer and the other one
    f32 mNext;              // +0x20: seconds until the next fireballs
    bool mBeenThere;        // +0x24: the player was near the star destroyer
};
CHECK_SIZEOF(HarveyRazor, 0x28);

bool HarveyIsOff();         // in some cutscenes and parts of missions
// Around a place, or far ahead of the camera if that is null. False if the camera looks straight up or down.
bool HarveyLaserStart(HarveyLaser* laser, s32 kind, u8 burst, u32 flash, const Vec3* around, bool level, f32 width, f32 length,
                      f32 speed, f32 radius);
bool HarveyLaserUpdate(HarveyLaser* laser, f32 dt);         // false once it is over
HarveyLaser* HarveyLaserInit(HarveyLaser* laser);

Harvey* HarveyDelete(Harvey* harvey, s16 how);
Harvey* HarveyDs1Delete(Harvey* harvey, s16 how);
Harvey* HarveyBespinDelete(Harvey* harvey, s16 how);
Harvey* HarveyEndorDelete(Harvey* harvey, s16 how);
Harvey* HarveyRazorDelete(Harvey* harvey, s16 how);
void HarveyDs1Update(HarveyDs1* ds1, f32 dt);
void HarveyBespinUpdate(HarveyBespin* bespin, f32 dt);
void HarveyEndorUpdate(HarveyEndor* endor, f32 dt);
void HarveyRazorUpdate(HarveyRazor* razor, f32 dt);
void HarveyNote(Harvey* harvey, const Vec3* pos, const char* name);     // does nothing
void HarveyEndorNote(HarveyEndor* endor, const Vec3* pos, const char* name);
void HarveyRazorNote(HarveyRazor* razor, const Vec3* pos, const char* name);    // "stardest" or another

void fn_7FC7F2D0();                                         // makes the mission's
void fn_7FC7F4AC();
void fn_7FC7F4EC(f32 dt);
void fn_7FC7F524(const Vec3* pos, const char* name);        // to Note
