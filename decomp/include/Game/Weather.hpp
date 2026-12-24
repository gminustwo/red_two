#pragma once

#include "Engine/Material.hpp"
#include "Sdk/GX.hpp"
#include "types.h"

// The mission's fog: thickest around a height in the world, with a second layer higher up in some missions. It is drawn by
// color stages of its own, from a small texture that tells how thick it is by distance and by angle, a guess.

struct Fog {
    f32 mStart[2];                      // for the low layer and the high one: the heights where it begins
    f32 mEnd[2];                        // +0x08: and ends
    f32 mNear;                          // +0x10: the same for the distance
    f32 mFar;
    GXColor mLowColor;                  // +0x18: of the fog below the horizon, a guess
    GXColor mHighColor;                 // +0x1C
    u8 mDensity;                        // +0x20
};
CHECK_SIZEOF(Fog, 0x24);

struct Weather {
    s32 mMode;                          // 0 none, 1 only while the camera is in it, 2 always
    bool mTwoLayers;                    // +0x04
    bool mBelow;                        // +0x05: the fog lies below its height
    bool mFromLow;                      // +0x06: the high layer is drawn first, a guess
    u8 mWaves;                          // +0x07: comes and goes a little
    f32 mEdge[2];                       // +0x08: added to the ends for the camera
    f32 mRate;                          // +0x10: how fast it gets thicker inside
    Fog mTo;                            // +0x14: mPart 1
    Fog mFrom;                          // +0x38: mPart 0
    Fog mNow;                           // +0x5C
    u16 mWidth;                         // +0x80: of the texture
    u16 mHeight;
    u32 mSize;                          // +0x84
    u8* mPixels;
    GXTexObj mTexture;                  // +0x8C
    f32 xac_;                           // +0xAC: how much of it there is around the camera, 0 to 1
    bool mSaved;                        // +0xB0
    f32 mPart;                          // +0xB4: where between mFrom and mTo it is
    f32 mPartFrom;                      // +0xB8: that moves from here
    f32 mPartTo;
    f32 mTime;                          // +0xC0: 0 to 1, 1 when it is there
    f32 mSpeed;
    f32 mDrawnInside;                   // +0xC8: what the texture was made for
    u8 mDrawnDensity;                   // +0xCC
    u8 mOld[0x80];                      // +0xCD: see WeatherSave
};
CHECK_OFFSETOF(Weather, xac_, 0xAC);
CHECK_OFFSETOF(Weather, mOld, 0xCD);
CHECK_SIZEOF(Weather, 0x150);
extern Weather* lbl_80096180;

void WeatherInit();
void WeatherSetFog(u8 density, u8 r, u8 g, u8 b, u8 waves, f32 rate, f32 start, f32 end, f32 near, f32 far, f32 edge);
void WeatherSetFrom(u8 density, u8 r, u8 g, u8 b, f32 start, f32 end, f32 near, f32 far);
void WeatherAddLayer(u8 r, u8 g, u8 b, f32 start, f32 end, f32 edge);
void WeatherSetAbove(u8 above);
void fn_7FD2CF2C(f32 part, f32 seconds);                    // moves to mFrom (0) or mTo (1)
void WeatherSave();
void WeatherRestore();
void WeatherUpdate(f32 dt);
void WeatherAddStages(TevStages* stages, u8 lowOnly);       // the fog as the last stages of a color
