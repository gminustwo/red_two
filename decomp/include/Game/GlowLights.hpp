#pragma once

#include "Game/WObject.hpp"
#include "types.h"

// The small lights on the outside of ships and buildings that glow and blink, and the ones with a beam (LGLW in the game's
// type information). A class for each owner says which lights there are and which bones of its model they sit on.

enum GlowColor { kGlowWhite, kGlowBlue, kGlowGreen, kGlowRed, kGlowYellow, kNumGlowColors };

enum GlowMode {
    kGlowBlinkOn,                   // blinks, on at first
    kGlowBlinkOff,                  // blinks, off at first
    kGlowBlinkRandom,               // blinks, each on or off at first
    kGlowBlinkPairs,                // the same, but two neighbors alike
    kGlowSteady,
    kGlowBeam                       // steady, with a beam along the bone's z axis
};

// Lights that look alike. The times are in seconds.
struct GlowGroup {
    u32 mCount;
    s32 mColor;                     // +0x04: a GlowColor
    s32 mMode;                      // +0x08: a GlowMode
    f32 mOffTime;
    f32 mFadeInTime;                // +0x10
    f32 mOnTime;
    f32 mFadeOutTime;
    f32 mCone;                      // +0x1C: the cosine of how far from the front it can be seen, -1 for all around
    f32 mBrightness;                // +0x20
    f32 mSize;                      // +0x24: from edge to edge
    f32 mTowardsCamera;             // +0x28: how far it is moved, so that the hull doesn't hide it
    f32 mStart;                     // +0x2C: how much of the first phase is over at the beginning
};
CHECK_SIZEOF(GlowGroup, 0x30);

enum GlowPhase { kGlowOff, kGlowFadeIn, kGlowOn, kGlowFadeOut };

struct GlowState {
    f32 mLevel;                     // 0 to 1
    f32 mTime;                      // left in the phase
    s32 mPhase;                     // +0x08: a GlowPhase
};
CHECK_SIZEOF(GlowState, 0xC);

struct GlowLights;
struct GlowLightsTable {
    u8 x00_[8];
    const GlowGroup* (*GetGroups)(GlowLights*, u32* count);     // +0x08
    const u32* (*GetBones)(GlowLights*, u32 group);             // +0x0C
};

struct GlowLights {
    GlowState* mStates[32];         // for each group, one for each light
    f32 mBeamLength;                // +0x80
    f32 mBeamSpread;                // +0x84: how much wider the beam gets for each unit of its length
    bool mReady;                    // +0x88
    GlowLightsTable* mTable;        // +0x8C

    const GlowGroup* GetGroups(u32* count) { return mTable->GetGroups(this, count); }
    const u32* GetBones(u32 group) { return mTable->GetBones(this, group); }
};
CHECK_SIZEOF(GlowLights, 0x90);

// The same as the constructors of their owners see them: those set the tables of the base classes first.
struct NewGlowLights {
    u8 x00_[0x88];
    bool mReady;
    const u32* mTable;
};
CHECK_SIZEOF(NewGlowLights, sizeof(GlowLights));

void GlowLightsOpen(GlowLights* lights);
void GlowLightsClose(GlowLights* lights);
void GlowLightsUpdate(GlowLights* lights, const WObject* owner);    // and puts the ones to be seen on the lists for this frame

// The lists of all owners
void GlowsDraw();
void GlowBeamsDraw();
void GlowFilesLoad();
void GlowFilesFree();
void GlowsAndBeamsDraw();
