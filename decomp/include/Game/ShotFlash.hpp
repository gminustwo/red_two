#pragma once

#include "Game/HudSprite.hpp"
#include "types.h"

// The flash of light at a muzzle, for one frame with each shot.

enum ShotFlashKind { kShotFlashGreen, kShotFlashRed, kShotFlashBlue, kShotFlashPinkRed, kNumShotFlashKinds };

struct ShotFlash {
    ShotFlash* mNext;
    Vec3 mPos;              // +0x04: from the camera
    f32 mSize;              // +0x10
    u8 mAlpha;              // +0x14
};
CHECK_SIZEOF(ShotFlash, 0x18);

enum { kMostShotFlashes = 128 };

extern HudSprite gShotFlashSprites[kNumShotFlashKinds];
extern ShotFlash gShotFlashes[kMostShotFlashes];
extern ShotFlash* gShotFlashLists[kNumShotFlashKinds];
extern ShotFlash* gShotFlashesFree;

void ShotFlashSetup(HudSprite* sprite);
void ShotFlashDrawOne(HudSprite* sprite, const Vec3* pos, f32 size, u8 alpha);
void ShotFlashesClear();
// kind: a ShotFlashKind. Nothing farther away than range is drawn.
void ShotFlashAdd(u32 kind, const Vec3* pos, u8 alpha, f32 size, f32 range);
void ShotFlashesOpen();
void ShotFlashesClose();
void ShotFlashesDraw();
