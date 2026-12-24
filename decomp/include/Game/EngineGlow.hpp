#pragma once

#include "Engine/ModelPackage.hpp"
#include "Engine/Placement.hpp"
#include "Game/CraftParts.hpp"
#include "Game/HudSprite.hpp"
#include "types.h"

// The glow and the flames at the engines of the ships. CraftGlow.cpp calls these; the classes there keep only the outside.

// A light over an engine or a lamp, drawn by Flares.
struct Flare {
    enum { kNone = 0xFFFF };

    f32 mFade;              // 0 to 1: it comes and goes
    f32 mSize;              // +0x04
    f32 mTurn;              // +0x08: how much it turns with its place on the screen
    f32 mGrown;             // +0x0C: 1, up to 1.5 while it blinds
    f32 mClear;             // +0x10: what is closer than this can't hide it
    f32 mGlareRange;        // +0x14: how near the camera must be to be blinded, 0: never
    bool mGrows;            // +0x18
    bool mNew;              // +0x19
    u8 mSeen;               // +0x1A
    u8 mTurnToLook;         // +0x1B: counts to 7; on 0 it looks whether it is hidden
    u8 mBrightness;         // +0x1C
    s32 mKind;              // +0x20: a FlareKind or kNone
};
CHECK_SIZEOF(Flare, 0x24);
void fn_7FC7F74C(Flare* flare, const Placement* place, f32 forward);

struct GlowParams {
    u32 mCount;             // one at each bone
    f32 mForward;           // +0x04: how far before the bone
    f32 mSize;              // +0x08
    f32 mFlicker;           // +0x0C
    u8 mAlpha;              // +0x10
    u8 mFlareBrightness;    // +0x11
    f32 mFlareSize;         // +0x14
    f32 mFlareTurn;         // +0x18
    u8 mFlareGrows;         // +0x1C
    f32 mGlareRange;        // +0x20
};
CHECK_SIZEOF(GlowParams, 0x24);

// CraftGlow and CraftFlames as they are here. Both have virtual functions, spelled out because the pointer to them comes last.
struct EngineGlow;
struct EngineGlowTable {
    u8 x00_[8];
    const GlowParams* (*Params)(EngineGlow*);   // +0x08
    const u32* (*Bones)(EngineGlow*);           // +0x0C
};
struct EngineGlow {
    enum { kMost = 16 };

    ModelHandle mModel;
    s32 mSprite;                    // +0x004: of gEngineGlowSprites, or Flare::kNone
    f32 mStretch;                   // +0x008: how much wider than high
    Flare mFlares[kMost];           // +0x00C
    EngineGlowTable* mTable;        // +0x24C

    const GlowParams* Params() { return mTable->Params(this); }
    const u32* Bones() { return mTable->Bones(this); }
};
CHECK_OFFSETOF(EngineGlow, mTable, 0x24C);

struct EngineFlames;
struct EngineFlamesTable {
    u8 x00_[8];
    const PlasmaParams* (*Params)(EngineFlames*);   // +0x08
    const u32* (*Bones)(EngineFlames*);             // +0x0C
};
struct EngineFlames {
    u8 x00_[4];
    f32 mLevel;                     // +0x04: 0 to 1
    f32 mWanted;                    // +0x08: what it moves to
    f32 x0c_;
    f32 mRest;                      // +0x10: the level when the craft doesn't get faster
    f32 mSpeed;                     // +0x14: the craft's before this frame
    f32 mLow;                       // +0x18: the range it is in
    f32 mHigh;
    ModelHandle mModel;             // +0x20
    EngineFlamesTable* mTable;      // +0x24

    const PlasmaParams* Params() { return mTable->Params(this); }
    const u32* Bones() { return mTable->Bones(this); }
};
CHECK_OFFSETOF(EngineFlames, mTable, 0x24);

enum { kNumEngineGlowSprites = 6 };

struct EngineGlowKind {
    s32 mSprite;
    s32 mFlare;                     // a FlareKind or Flare::kNone
    f32 mStretch;
};
extern const EngineGlowKind kEngineGlowKinds[20];   // by CraftClass, a guess

extern void* gEngineGlowImages[kNumEngineGlowSprites];
extern HudSprite gEngineGlowSprites[kNumEngineGlowSprites];

void EngineGlowSetup(HudSprite* sprite);
void EngineGlowDrawOne(const HudSprite* sprite, const Placement* place, f32 size, f32 flicker, f32 forward, f32 stretch);
void fn_7FC7618C(EngineGlow* glow, const Placement* place, u32 r5);                         // draws it
void EngineGlowsOpen();
void EngineGlowsClose();
void fn_7FC76410(EngineGlow* glow, s32 kind, ModelHandle model);                    // starts it
void fn_7FC7650C(EngineGlow* glow);                                                 // ends it
void FlamesSetup(EngineFlames* flames);
void FlameDraw(EngineFlames* flames, const Mtx34* place, f32 width, f32 length, f32 radius, f32 flicker, u32 sides,
               const GXColor* colors, f32 alpha, f32 aspect);
void fn_7FC773D0(EngineFlames* flames, f32 speed, f32 low, f32 high, ModelHandle model, f32 rest);  // starts them
void fn_7FC773FC(EngineFlames* flames, const Placement* place);                     // updates them
void fn_7FC77514(EngineFlames* flames, const Placement* place, s32 pass);           // draws them, only in pass 2
