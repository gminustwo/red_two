#pragma once

#include "Engine/MovingTexture.hpp"
#include "Sdk/GX.hpp"
#include "types.h"

struct HeightTerrain;

// (0x7FD416C8 to 0x7FD42B47) How the water on the ground made of heights is drawn, or lava: a texture for the color by the angle
// that is looked from, one that the program works out for its small waves (they bend what is read of the others), the sun on it.

struct WaterFrames {                    // a file with several pictures; the pixels follow
    u16 mWidth;
    u16 mHeight;
    u8 mMaxLevel;                       // +0x04
    u8 mNumFrames;
    u8 x06_[0x1A];
};
CHECK_SIZEOF(WaterFrames, 0x20);

struct WaterLook {
    GXTexObj mColor;
    GXTexObj mSpot;                     // +0x20: of the sun
    GXTexObj mReflection;               // +0x40: instead of the renderer's environment map
    bool mHasSpot;                      // +0x60
    bool mHasReflection;
    WaterFrames* mFrames;               // +0x64
    MovingTexture* mBumps;              // +0x68
    GXTexObj mClouds;                   // +0x6C: the ground's own again, for their shadows
    GXColor mAmbient;                   // +0x8C
    GXColor mMaterial;                  // +0x90
    s32 mBlend;                         // +0x94: see fn_7FD34E58
    s32 mColorVertices;                 // +0x98: 1: the lit color comes from the corners
    s32 mAlphaVertices;                 // +0x9C
    bool mFlatFromAbove;                // +0xA0: other colors when the camera is high up
    bool mHasClouds;                    // +0xA1
};
CHECK_OFFSETOF(WaterLook, mHasSpot, 0x60);
CHECK_OFFSETOF(WaterLook, mAmbient, 0x8C);
CHECK_SIZEOF(WaterLook, 0xA4);

extern WaterLook* lbl_80096240;
extern f32 lbl_80096210;                // how far the waves move what is read
extern f32 lbl_80096214;                // how often they repeat, for materials

void WaterLookLoad(f32* waveHeight, f32* waveSpeed);        // loads how the water looks; sets both for the mission
void WaterLookFree();                                       // frees it
void WaterLookSet(const HeightTerrain* terrain);            // sets the chip up for it
void WaterLookSetShine(f32 shine);                          // where the highlight is; see fn_7FD2F7F0
void WaterLookLoadTextures(WaterLook* look, const char* color, const char* spot, const char* bumps, const char* reflection);  // null: none
