#pragma once

#include "Engine/Vec.hpp"
#include "Game/Craft.hpp"
#include "Sdk/GX.hpp"
#include "types.h"

// The targeting computer's picture: what the camera sees, copied and drawn again in one color, on a screen that swings into
// view. The TIEs and the Falcon's turret have it in their cockpits all the time. While a bomb is aimed the screen shows the
// ground from above instead.

struct Camera;

struct TargetingScreen {
    enum State {
        kOpening,
        kOpen,
        kClosing
    };
    enum { kNumColors = 256 };

    void* mPixels;                  // the memory of both pictures, null while there is none
    u16* mColors;                   // +0x004: the palette
    u8* mPictures[2];               // +0x008: half as large as the screen
    GXTexObj mTextures[2];          // +0x010: the pictures by the palette
    GXTexObj mColorTexture;         // +0x050: the first one's memory with its colors, for bombs
    GXTlutObj mPalette;             // +0x070
    u32 mModel;                     // +0x07C: "tgtComp", 0 until it is needed
    f32 mShown;                     // +0x080: 0 to 1
    bool mOn;                       // +0x084
    bool mBombView;                 // +0x085
    bool mInTie;                    // +0x086: in a TIE's cockpit, which has a screen of its own
    bool mInTurret;                 // +0x087: in the Falcon's
    bool mHasBuffers;               // +0x088
    bool mOutside;                  // +0x089: it isn't on the screen
    s32 mState;                     // +0x08C
    f32 mBlurX;                     // +0x090: how far the picture's copies are apart
    f32 mBlurY;
    Placement mBombCamera;          // +0x098
    Vec3 mBombWay;                  // +0x0DC: from the craft to where a bomb hits; the last one stays
    Vec3 mBombAim;                  // +0x0E8
    Vec3 mBombSpot;                 // +0x0F4: where that is in the picture, 0 to 1; no z
    Vec3 mCorners[4];               // +0x100: of the model's screen, in pixels; no z
    u16 mLeft;                      // +0x130
    u16 mWidth;
    u16 mTop;
    u16 mHeight;
    u16 mPictureWidth;              // +0x138
    u16 mPictureHeight;
    Placement mPlace;               // +0x13C: the model's
    Mtx34 mMatrix;                  // +0x180
    Vec3 mPos;                      // +0x1B0

    bool IsOn() const { return mOn || mInTie; }
    bool IsShown() const { return IsOn() || mInTurret; }
};
CHECK_OFFSETOF(TargetingScreen, mPalette, 0x70);
CHECK_OFFSETOF(TargetingScreen, mState, 0x8C);
CHECK_OFFSETOF(TargetingScreen, mCorners, 0x100);
CHECK_OFFSETOF(TargetingScreen, mPlace, 0x13C);
CHECK_SIZEOF(TargetingScreen, 0x1BC);

extern TargetingScreen gTargetingScreen;

void TargetingOpen();
void TargetingClose();
void TargetingRect();
void TargetingPicture();
void TargetingDraw();
void TargetingFilter();
void TargetingLookAtBomb(Camera* camera);
void TargetingUpdate(f32 dt);
void TargetingBuffers();
void TargetingPass(s32 pass);
void fn_7FCD812C(bool bomb);                // turns it on
void fn_7FCD8304(bool slowly, bool bomb);   // turns it off, or with bomb only the view for bombs
bool fn_7FCD84A4(bool notBomb);             // whether it is on
bool fn_7FCD84E0();                         // whether it is on for a bomb
bool fn_7FCD850C();                         // whether it is on and moving
bool fn_7FCD8550();                         // whether it shows, but not for a bomb
