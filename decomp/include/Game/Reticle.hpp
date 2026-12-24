#pragma once

#include "Game/HudSprite.hpp"
#include "types.h"

// The cross that shows where the lasers go: two rings, one behind the other, and a line on each side. It is the first part of
// CraftHealth.
struct Reticle {
    enum { kNear, kFar, kLeftLine, kRightLine, kNumSprites };

    u8 mHidden;                     // counts
    bool x01_;                      // it fades slowly
    bool x02_;                      // it is wanted
    bool x03_;                      // the camera is in mode 11
    f32 mFade;                      // +0x04: 0 to 1
    f32 mWarning;                   // +0x08: 0 to 1, up while the lasers point at a target, a guess: it turns the color
    HudSprite mSprites[kNumSprites];    // +0x0C
};
CHECK_SIZEOF(Reticle, 0xBC);

void ReticleLoad(Reticle* reticle);
void ReticleDrop(Reticle* reticle);
void ReticleReset(Reticle* reticle);
void ReticleUpdate(Reticle* reticle, f32 dt);
void ReticleDraw(Reticle* reticle);
