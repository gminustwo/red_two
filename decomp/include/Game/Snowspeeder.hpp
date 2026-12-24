#pragma once

#include "Engine/Glide.hpp"
#include "Game/CraftParts.hpp"
#include "Game/Tie.hpp"
#include "Game/TowCable.hpp"
#include "Game/WObject.hpp"

struct SnowspeederData : CraftData {
    SnowspeederData();
};

struct SnowspeederLasers : CraftLasers {
    u8 mSide;                       // +0x20: 0 or 1, the gun that fires next
};
CHECK_SIZEOF(SnowspeederLasers, 0x24);

// What every craft has comes last here, as in the A-wing: it is a virtual base class.
struct SnowspeederMissiles {
    CraftMissiles* mWeapon;         // &mBase
    u8 mSide;                       // +0x04: 0 or 1, the tube that fires next
    const void* mTable;             // +0x08
    CraftMissiles mBase;            // +0x0C
    s32 mOffset;                    // +0x534: what the compiler moves the pointer by in calls through mBase.mTable
};
CHECK_OFFSETOF(SnowspeederMissiles, mBase, 0xC);
CHECK_SIZEOF(SnowspeederMissiles, 0x538);

struct FloatRange {
    f32 mMin;
    f32 mMax;
};

// A sine whose height changes with each half wave and its speed with every third: the air brakes tremble like that.
struct Flutter {
    f32 mTime;                      // seconds
    f32 mSpeed;                     // +0x04
    f32 mSize;                      // +0x08
    FloatRange mSizes;              // +0x0C
    FloatRange mSpeeds;             // +0x14
    f32 mValue;                     // +0x1C
    u32 mHalves;                    // +0x20: half waves so far

    f32 GetValue() const { return mValue; }
};
CHECK_SIZEOF(Flutter, 0x24);

struct Snowspeeder : Craft {
    SnowspeederLasers mLasers;      // +0x764
    SnowspeederMissiles mMissiles;  // +0x788: never fired
    Glide mLeft;                    // +0xCC0: four brake flaps, 0 to -1 (radians): two that show the turns
    Glide mRight;                   // +0xCE0
    Glide mLeftBrake;               // +0xD00: and two for the brake alone
    Glide mRightBrake;              // +0xD20
    Flutter mLeftFlutter;           // +0xD40
    Flutter mRightFlutter;          // +0xD64
    f32 xd88_;                      // seconds
    f32 xd8c_;                      // 0 to 1, how much higher it may fly; from xd88_
    Glide mGunX;                    // +0xD90: the gun of the cable, radians
    Glide mGunY;                    // +0xDB0
    f32 mGunRest;                   // +0xDD0: seconds since the gun last turned
    f32 mGunTurn;                   // +0xDD4: and since it began to
    f32 mGunLast;                   // +0xDD8: mGunY a frame ago
    LoopSound mSound;               // +0xDDC: of the gun
    TowCable* mCable;               // +0xE44
    f32 mBoostTime;                 // +0xE48: seconds since the last boost began
    f32 mBoostPart;                 // +0xE4C: of the 3 seconds that one lasts

    Snowspeeder();

    f32 GetLeft() const { return mLeft.mValue; }
    f32 GetRight() const { return mRight.mValue; }
};
CHECK_OFFSETOF(Snowspeeder, mLasers, 0x764);
CHECK_OFFSETOF(Snowspeeder, mMissiles, 0x788);
CHECK_OFFSETOF(Snowspeeder, mLeft, 0xCC0);
CHECK_OFFSETOF(Snowspeeder, mLeftFlutter, 0xD40);
CHECK_OFFSETOF(Snowspeeder, xd88_, 0xD88);
CHECK_OFFSETOF(Snowspeeder, mSound, 0xDDC);
CHECK_OFFSETOF(Snowspeeder, mCable, 0xE44);
CHECK_SIZEOF(Snowspeeder, 0xE50);

extern const u32 lbl_7FDC5C18[];    // the cockpit's table of virtual functions
struct SnowspeederCockpit : Cockpit {
    Snowspeeder* mCraft;            // +0x1CC

    SnowspeederCockpit() {
#ifndef __MWERKS__                  // that one does it by itself
        SetTable(this, 0x80, lbl_7FDC5C18);
#endif
        mClass = kCraftSnowspeeder;
    }
};
CHECK_SIZEOF(SnowspeederCockpit, 0x1D0);

// Game/Snowspeeder.cpp
Craft* SnowspeederCreate();
void SnowspeederLoadData(SnowspeederData* data);

// Game/SnowspeederWeapons.cpp
void SnowspeederFire(SnowspeederLasers* lasers, s32 how);
s32 SnowspeederMissileMuzzle(SnowspeederMissiles* missiles, Placement* out, Craft* craft, bool stay);
void SnowspeederWeaponsInit(Snowspeeder* craft, u32 slot, u8 link);
void SnowspeederWeaponsReset(Snowspeeder* craft, u32 slot, u8 link);
void SnowspeederWeaponsClose(Snowspeeder* craft);
void SnowspeederWeaponsUnlock(Snowspeeder* craft);
void SnowspeederWeaponsLock(Snowspeeder* craft);
bool SnowspeederWeaponsDisable(Snowspeeder* craft);
bool SnowspeederWeaponsEnable(Snowspeeder* craft);
f32 SnowspeederLaserCharge(Snowspeeder* craft);
void SnowspeederSetSlot(Snowspeeder* craft, u32 slot);
s32 SnowspeederGetSlot(Snowspeeder* craft);
bool SnowspeederTargets(Snowspeeder* craft, u32* targets, u32* count);
void SnowspeederForgetTargets(Snowspeeder* craft);
void SnowspeederDrawMarks(Snowspeeder* craft, u32 r4);
void SnowspeederWeaponsUpdate(Snowspeeder* craft, f32 dt);
