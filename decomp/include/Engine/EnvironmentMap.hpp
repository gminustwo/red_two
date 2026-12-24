#pragma once

#include "Engine/Vec.hpp"
#include "Sdk/GX.hpp"
#include "types.h"

// (0x7FD2AD30 to 0x7FD2B934) What shiny things reflect: six pictures, the sides of a cube, drawn each frame on a ball the way
// it looks from the camera, into one small round picture.

struct EnvironmentMap {
    void* mBall;                    // a display list: a half ball with its reflections as texture coordinates
    u32 mBallSize;
    GXTexObj mTexture;              // +0x008: the round picture
    void* mPixels;                  // +0x028
    GXTexObj* mSides[6];            // +0x02C: left, front, right, back, top, bottom
    GXTexObj mOwnSides[6];          // +0x044: when they are from the level's resources
    bool mFromResources;            // +0x104
    GXTexObj* mOldSides[6];         // +0x108: while others are in use
    GXTexObj mOtherSides[6];        // +0x120
    bool mOther;                    // +0x1E0
};
CHECK_OFFSETOF(EnvironmentMap, mOwnSides, 0x44);
CHECK_OFFSETOF(EnvironmentMap, mOldSides, 0x108);
CHECK_SIZEOF(EnvironmentMap, 0x1E4);

// The sides are the resources "envMap/lft", "envMap/frt" and so on, or else such files in the folder `name`.
EnvironmentMap* fn_7FD2AD30(u16 size, s32 steps, s32 format, const char* name);
void fn_7FD2B254(EnvironmentMap* map);                              // frees it
void fn_7FD2B2D8(EnvironmentMap* map, void* const* pictures);       // six others: an ImageHeader and its pixels each
void fn_7FD2B35C(EnvironmentMap* map);                              // the old ones again
void fn_7FD2B3C8(EnvironmentMap* map, const Mtx34* camera, const GXColor* color);
