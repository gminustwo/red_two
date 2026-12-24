#pragma once

#include "types.h"

// The controllers' rumble motors.

// The motor goes on and off mCount times. How long each time lasts is in two lists.
struct RumbleEffect {
    f32 mTime;                      // seconds, all in all
    u16 mCount;
    const f32* mOn;                 // +0x08: seconds, for each time
    const f32* mOff;                // +0x0C

    f32 GetTime() const { return mTime; }
    u16 GetCount() const { return mCount; }
    f32 GetOn(s32 index) const { return mOn[index]; }
    f32 GetOff(s32 index) const { return mOff[index]; }
    f32 GetOnBetween(s32 index, f32 rest) const { return Between(mOn, index, rest); }   // to the next one
    f32 GetOffBetween(s32 index, f32 rest) const { return Between(mOff, index, rest); }

    static f32 Between(const f32* times, s32 index, f32 rest) {
        return (1.0f - rest) * times[index] + rest * times[index + 1];
    }
};
CHECK_SIZEOF(RumbleEffect, 0x10);

// By what CraftRumble takes. The names say when it is used and are guesses where that isn't clear.
enum {
    kRumbleHit = 2,
    kRumbleCrash1 = 5, kRumbleCrash2 = 6, kRumbleCrash3 = 7,    // the harder, the higher
    kNumRumbleEffects = 14
};

const u32 kNoRumble = 0xFFFFFFFF;

struct RumblePad {
    bool mOn;                       // the motor runs
    u8 x01_;
    bool mActive;                   // +0x02
    u8 mFlags;                      // +0x03: 1 while the effect has not begun yet
    const RumbleEffect* mEffect;    // +0x04
    f32 mUntilSwitch;               // +0x08: seconds until the motor goes on or off
    f32 mOnTime;                    // +0x0C: how long it does so now
    f32 mOffTime;                   // +0x10
    f32 mTime;                      // +0x14: seconds since the effect began
    u32 mId;                        // +0x18: or kNoRumble
    u8 mMissed;                     // +0x1C: frames in a row without a reading of the controller

    void Clear() {
        mOn = false;
        mActive = false;
        mFlags = 0;
        mEffect = nullptr;
        mUntilSwitch = 0.0f;
        mOnTime = 0.0f;
        mOffTime = 0.0f;
        mTime = 0.0f;
        mId = kNoRumble;
    }

    bool IsOn() const { return mOn; }
    bool IsActive() const { return mActive; }
    f32 GetUntilSwitch() const { return mUntilSwitch; }
    f32 GetOnTime() const { return mOnTime; }
    f32 GetOffTime() const { return mOffTime; }
    f32 GetTime() const { return mTime; }
    u8 GetMissed() const { return mMissed; }

    void SetOn(bool on) { mOn = on; }
    void SetActive(bool active) { mActive = active; }
    void SetUntilSwitch(f32 time) { mUntilSwitch = time; }
    void SetOnTime(f32 time) { mOnTime = time; }
    void SetOffTime(f32 time) { mOffTime = time; }
    void SetId(u32 id) { mId = id; }
    void SetMissed(u8 missed) { mMissed = missed; }
    void ClearFlag(u8 flag) { mFlags &= ~flag; }
    void Advance(f32 dt) { mTime += dt; }
    void CountDown(f32 dt) { mUntilSwitch -= dt; }
    void Miss() { mMissed++; }

    // Of the effect
    f32 GetLength() const { return mEffect->GetTime(); }
    u16 GetCount() const { return mEffect->GetCount(); }
    f32 GetOn(s32 index) const { return mEffect->GetOn(index); }
    f32 GetOff(s32 index) const { return mEffect->GetOff(index); }
    f32 GetOnBetween(s32 index, f32 rest) const { return mEffect->GetOnBetween(index, rest); }
    f32 GetOffBetween(s32 index, f32 rest) const { return mEffect->GetOffBetween(index, rest); }
};
CHECK_SIZEOF(RumblePad, 0x20);

struct Rumble {
    enum { kNumPads = 4 };

    bool mOff;                      // by the option, or before GameModeOpen
    bool mPaused;                   // until the player touches the controller
    RumblePad mPads[kNumPads];      // +0x04
    u32 mNextId;                    // +0x84

    bool IsOff() const { return mOff || mPaused; }
};
CHECK_SIZEOF(Rumble, 0x88);

extern Rumble gRumble;
extern bool gRumbleReady;

Rumble* RumbleDtor(Rumble* rumble, s16 kind);
bool RumbleInit(Rumble* rumble);
void RumbleClose(Rumble* rumble);
void RumbleReset(Rumble* rumble);
u32 RumbleStart(Rumble* rumble, u32 pad, const RumbleEffect* effect);   // -> its id, or kNoRumble
void RumbleStop(Rumble* rumble, u32 pad);
void RumbleStopId(Rumble* rumble, u32 id);
void RumbleUpdate(Rumble* rumble, f32 dt);
