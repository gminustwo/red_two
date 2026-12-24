#pragma once

#include "Engine/Vec.hpp"
#include "Sdk/GX.hpp"
#include "types.h"

// A picture of a shiny ball as the directional lights light it. Shiny materials take their highlights from it, by the way
// their surface faces the camera.
struct SpecularMap {
    void* mList;                        // the ball
    u32 mListSize;
    GXTexObj mTexture;                  // +0x08
    void* mPixels;                      // +0x28
};
CHECK_SIZEOF(SpecularMap, 0x2C);

SpecularMap* fn_7FD2E030(u16 size, u32 parts, s32 format);      // parts: how many the ball has each way
void fn_7FD2E308(SpecularMap* map, u32 count, const GXColor* colors, const Vec3* ways);     // draws it
