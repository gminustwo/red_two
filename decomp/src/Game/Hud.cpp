#include "Game/Hud.hpp"

#include "Engine/Math.hpp"
#include "Engine/ModelExtras.hpp"
#include "Engine/ModelPackage.hpp"
#include "Engine/Placement.hpp"
#include "Engine/Renderer.hpp"
#include "Engine/ScreenFade.hpp"
#include "Engine/Vec.hpp"
#include "Game/Craft.hpp"
#include "Game/CraftCamera.hpp"
#include "Game/CraftParts.hpp"
#include "Game/Game.hpp"
#include "Game/HudTexts.hpp"
#include "Game/ObjectRegistry.hpp"
#include "Game/Packages.hpp"
#include "Game/Picture.hpp"
#include "Game/Radar.hpp"
#include "Game/Stats.hpp"
#include "Game/TargetingScreen.hpp"
#include "Game/WObject.hpp"
#include "Game/WingOrders.hpp"
#include "Sdk/GX.hpp"
#include "System/Heap.hpp"
#include "System/Memory.hpp"

// The original's file began with the pictures (Game/Picture.hpp) and went on with the orders (Game/WingOrders.cpp): all of
// them share the data below.

struct ActionStart {                        // the head of a script's action
    u8 mKind;
    u8 x01_[2];
    u8 x03_;
};

extern u8 lbl_800962EE;                     // lives left


enum { kNoSymbol = 13 };
enum { kLeft = 1, kRight = 2, kUp = 4, kDown = 8 };     // OrderPage::mButtons

const GXColor kChosenColor = {0xFD, 0xF7, 0x2A, 0xFF};
const GXColor kMenuColor = {0xB9, 0x84, 0x00, 0xFF};
const GXColor kSymbolColor = {0xFF, 0xFF, 0xFF, 0xFF};
const GXColor kShadowColor = {0x00, 0x00, 0x00, 0xFF};

// A picture's place in a HudArea.
struct HudPlace {
    s16 mX, mY;
    s32 mAlign;             // the point of the picture that goes there, or how it is flipped: 0 to 4 in the tables here
};

// The same part in a cockpit: from a bone of its model along the bone's axes.
struct HudPanel {
    f32 mX, mY;
    f32 mScaleX, mScaleY;   // units for a pixel
    s32 mBone;
};

// How a wireframe is drawn.
struct HudModel {
    f32 mX, mY;             // on the screen: moves the center of the projection
    f32 mZ;
    f32 mScale;
    f32 mPitch;             // degrees for a turn of 1
    f32 mYaw;
    f32 mRoll;
    f32 mPanelScale;        // these three on the cockpit's panel
    f32 mPanelX, mPanelY;
    f32 x28_;
};

Hud lbl_7FDF6310;
Vec3 lbl_7FDF6ECC;          // the panel's origin and a pixel's steps on it, from the camera
Vec3 lbl_7FDF6ED8;
Vec3 lbl_7FDF6EE4;
Mtx34 lbl_7FDF6EF0;         // the camera's, without its position
GXColor lbl_80095FE8;       // the craft's
bool lbl_80095FEC;          // the pictures go onto the panel

HudArea gShieldArea = {0.0f, 375.0f, 0.0f, 0.0f};
HudPlace gShieldPlaces[] = {
    {20, 20, 0}, {20, 20, 0}, {43, 37, 0}, {22, 20, 0}, {20, 1, 0}, {21, 16, 0}, {21, 16, 0}, {21, 16, 0}, {21, 16, 0}
};
HudPanel gShieldPanels[kNumHudCraft] = {
    {-0.014f, -0.013f, 0.0008f, 0.0008f, 15},
    {0.0f, 0.0f, 0.0009f, 0.0009f, 15},
    {-0.019f, -0.018f, 0.0009f, 0.0009f, 10},
    {-0.009f, -0.012f, 0.0007f, 0.0007f, 18},
    {-0.0184f, -0.0174f, 0.0015f, 0.0015f, 14},
    {-0.0184f, -0.0174f, 0.0015f, 0.0015f, 29},
    {-0.0257f, -0.0174f, 0.0014f, 0.0014f, 10},
    {-0.0139f, -0.0146f, 0.0012f, 0.0012f, 22},
    {-0.0184f, -0.0174f, 0.0009f, 0.0009f, 32},
    {-0.014f, -0.0139f, 0.0011f, 0.0011f, 13},
    {-0.014f, -0.0156f, 0.0015f, 0.0015f, 16},
    {-0.0204f, -0.0186f, 0.0013f, 0.0013f, 10},
    {-0.0094f, -0.0134f, 0.0012f, 0.0012f, 27},
    {-0.0184f, -0.0174f, 0.0012f, 0.0012f, 7},
};
HudModel gCraftModels[kNumHudCraft] = {
    {-0.84f, -0.78f, -10.0f, 0.41f, -400.0f, -175.0f, -180.0f, 0.007f, 0.027f, -0.027f},
    {-0.84f, -0.75f, -10.0f, 0.24f, -400.0f, -175.0f, -180.0f, 0.004f, 0.049f, -0.04f},
    {-0.84f, -0.8f, -10.0f, 0.24f, -400.0f, -175.0f, -180.0f, 0.004f, 0.026f, -0.034f},
    {-0.84f, -0.79f, -10.0f, 0.6f, -400.0f, -175.0f, -180.0f, 0.008f, 0.027f, -0.027f},
    {-0.84f, -0.8f, -10.0f, 0.56f, -400.0f, -175.0f, -180.0f, 0.016f, 0.059f, -0.065f},
    {-0.84f, -0.77f, -10.0f, 0.1f, -400.0f, -175.0f, -180.0f, 0.0025f, 0.0575f, -0.0535f},
    {-0.835f, -0.78f, -10.0f, 0.3f, -400.0f, -175.0f, -180.0f, 0.0085f, 0.0465f, -0.0575f},
    {-0.84f, -0.775f, -10.0f, 0.22f, -400.0f, -175.0f, -180.0f, 0.005f, 0.048f, -0.0465f},
    {-0.84f, -0.8f, -10.0f, 0.12f, -400.0f, 350.0f, -750.0f, 0.002f, 0.028f, -0.0365f},
    {-0.84f, -0.735f, -10.0f, 0.28f, -400.0f, -175.0f, -180.0f, 0.005f, 0.0435f, -0.03f},
    {-0.835f, -0.745f, -10.0f, 0.14f, -400.0f, -175.0f, -180.0f, 0.0045f, 0.0625f, -0.05f},
    {-0.835f, -0.78f, -10.0f, 0.315f, -400.0f, -175.0f, -180.0f, 0.0085f, 0.045f, -0.046f},
    {-0.835f, -0.78f, -10.0f, 0.53f, -400.0f, -175.0f, -180.0f, 0.0115f, 0.0525f, -0.0495f},
    {-0.84f, -0.8f, -10.0f, 0.24f, -400.0f, -175.0f, -180.0f, 0.004f, 0.042f, -0.05f},
};
HudModel gWeaponModels[kNumHudCraft] = {
    {0.81f, -0.75f, -10.0f, 0.3f, 0.0f, 0.0f, 0.0f, 0.007f, 0.04f, -0.033f},
    {0.81f, -0.75f, -10.0f, 0.3f, 0.0f, 0.0f, 0.0f, 0.007f, 0.04f, -0.033f},
    {0.81f, -0.75f, -10.0f, 0.3f, 0.0f, 0.0f, 0.0f, 0.0055f, 0.034f, -0.034f},
    {0.81f, -0.75f, -10.0f, 0.3f, 0.0f, 0.0f, 0.0f, 0.007f, 0.04f, -0.033f},
    {0.81f, -0.75f, -10.0f, 0.3f, 0.0f, 0.0f, 0.0f, 0.006f, 0.0495f, -0.053f},
    {0.81f, -0.75f, -10.0f, 0.3f, 0.0f, 0.0f, 0.0f, 0.007f, 0.04f, -0.033f},
    {0.81f, -0.75f, -10.0f, 0.3f, 0.0f, 0.0f, 0.0f, 0.007f, 0.04f, -0.033f},
    {0.81f, -0.75f, -10.0f, 0.3f, 0.0f, 0.0f, 0.0f, 0.01f, 0.083f, -0.083f},
    {0.81f, -0.76f, -10.0f, 0.37f, 0.0f, 0.0f, 0.0f, 0.005f, 0.0285f, -0.0295f},
    {0.81f, -0.75f, -10.0f, 0.3f, 0.0f, 0.0f, 0.0f, 0.003f, 0.0315f, -0.024f},
    {0.81f, -0.76f, -10.0f, 0.265f, 0.0f, 0.0f, 0.0f, 0.006f, 0.0655f, -0.0655f},
    {0.81f, -0.76f, -10.0f, 0.265f, 0.0f, 0.0f, 0.0f, 0.0055f, 0.044f, -0.051f},
    {0.81f, -0.76f, -10.0f, 0.265f, 0.0f, 0.0f, 0.0f, 0.0045f, 0.0485f, -0.0445f},
    {0.81f, -0.75f, -10.0f, 0.3f, 0.0f, 0.0f, 0.0f, 0.007f, 0.043f, -0.0455f},
};

HudArea gWeaponArea = {540.0f, 384.0f, 90.0f, 90.0f};
HudPlace gWeaponPlaces[] = {{0, 0, 0}, {57, 2, 0}, {5, 4, 0}, {9, 21, 0}, {61, 53, 0}, {-9, -10, 0}, {2, 43, 0}};
HudPanel gWeaponPanels[kNumHudCraft] = {
    {0.0059f, 0.0082f, 0.0007f, 0.0007f, 19},
    {0.0f, 0.0f, 0.0012f, 0.0012f, 27},
    {0.0f, 0.0f, 0.0009f, 0.0009f, 18},
    {0.0108f, 0.0103f, 0.0005f, 0.0005f, 14},
    {0.0065f, 0.0163f, 0.001f, 0.001f, 18},
    {0.0065f, 0.0163f, 0.001f, 0.001f, 33},
    {0.0065f, 0.0322f, 0.001f, 0.001f, 18},
    {0.0206f, 0.0244f, 0.0016f, 0.0016f, 14},
    {0.0018f, 0.0021f, 0.0007f, 0.0007f, 36},
    {0.0104f, 0.0054f, 0.0005f, 0.0005f, 21},
    {0.0174f, 0.0163f, 0.0012f, 0.0012f, 20},
    {0.0065f, 0.0163f, 0.001f, 0.001f, 18},
    {0.0096f, 0.0068f, 0.001f, 0.001f, 23},
    {0.0065f, 0.007f, 0.001f, 0.001f, 11},
};

HudArea gMenuArea = {28.0f, 16.0f, 0.0f, 0.0f};
HudPlace gMenuPlaces[] = {
    {20, 20, 0}, {69, 20, 1}, {69, 69, 3}, {20, 69, 2},                     // the quarters of the cross
    {62, 14, 4}, {107, 62, 4}, {62, 111, 4}, {22, 62, 4},                   // the symbols
    {62, 62, 4}, {62, 59, 4}                                                // the middle: for the troops, for R2
};
HudPanel gMenuPanels[kNumHudCraft] = {
    {-0.022f, -0.032f, 0.001f, 0.001f, 9},
    {-0.0285f, -0.0285f, 0.0012f, 0.0012f, 23},
    {-0.001f, -0.0055f, 0.0007f, 0.0007f, 14},
    {-0.0152f, -0.0166f, 0.0007f, 0.0007f, 6},
    {-0.0144f, -0.0133f, 0.001f, 0.001f, 6},
    {-0.0144f, -0.0133f, 0.001f, 0.001f, 21},
    {0.0115f, 0.0079f, 0.0007f, 0.0007f, 22},
    {-0.0098f, 0.0064f, 0.0008f, 0.0008f, 18},
    {0.0107f, 0.0051f, 0.0006f, 0.0006f, 40},
    {0.013f, 0.0099f, 0.0009f, 0.0009f, 17},
    {-0.0076f, -0.0071f, 0.0011f, 0.0011f, 26},
    {0.0115f, 0.0079f, 0.0007f, 0.0007f, 22},
    {0.0064f, 0.0031f, 0.0008f, 0.0008f, 31},
    {-0.0144f, -0.0133f, 0.001f, 0.001f, 19},
};
HudPanel gRadarPanels[kNumHudCraft] = {
    {0.055f, 0.049f, 0.05f, 0.05f, 5},
    {0.066f, 0.065f, 0.075f, 0.075f, 19},
    {0.061f, 0.042f, 0.07f, 0.07f, 22},
    {0.048f, 0.042f, 0.047f, 0.047f, 10},
    {0.0586f, 0.0531f, 0.0591f, 0.0591f, 10},
    {0.0586f, 0.0531f, 0.0591f, 0.0591f, 25},
    {0.0469f, 0.0531f, 0.0552f, 0.0552f, 7},
    {0.0783f, 0.0708f, 0.0823f, 0.0823f, 10},
    {0.0385f, 0.0387f, 0.0414f, 0.0414f, 28},
    {0.0698f, 0.0644f, 0.0623f, 0.0623f, 9},
    {0.0586f, 0.0531f, 0.0591f, 0.0591f, 24},
    {0.0482f, 0.0531f, 0.0514f, 0.0514f, 7},
    {0.0545f, 0.0431f, 0.0524f, 0.0524f, 19},
    {0.047f, 0.0427f, 0.048f, 0.048f, 15},
};

GXColor lbl_7FDCC030[4] = {{0, 0, 0xFF, 0xFF}, {0, 0xFF, 0, 0xFF}, {0xFF, 0xFF, 0, 0xFF}, {0xFF, 0, 0, 0xFF}};
GXColor lbl_7FDCC040[4] = {{0, 0, 0xFF, 0xFF}, {0, 0xFF, 0, 0xFF}, {0xFF, 0xFF, 0, 0xFF}, {0xFF, 0, 0, 0xFF}};
f32 gShieldSteps[4] = {1.5f, 1.01f, 0.5f, 0.0f};
HudArea lbl_7FDCC060 = {0.0f, 0.0f, 640.0f, 480.0f};    // the one in use

static const char* gSymbolNames[Hud::kNumSymbols] = {
    "sComCrForm", "sComCrFlee", "sComCrAttack", "sComCrDefend", "sComCrRetreat", "sComCrRepair",
    "sComCrConfirm", "sComCrCancel", "sComCrTies", "sComCrGuns", "sComCrATST", "sComCrATPT"
};
// Three jump tables and "overlays/", of the pictures' functions. Only their size counts here.
u8 gPictureData[0xA8] = {1};

GXColor lbl_80093DB0 = {0xB9, 0x84, 0x00, 0xFF};        // the craft's color, and the one it blinks in
GXColor lbl_80093DB4 = {0xFF, 0x50, 0x32, 0xFF};
GXColor lbl_80093DB8 = {0xD2, 0xD2, 0xD2, 0xFF};        // the number of lives
f32 lbl_80093DBC = 0.65f;                               // and how large it is
f32 lbl_80093DC0 = 10.0f;                               // seconds it shows
f32 lbl_80093DC4 = 0.4f;                                // how large the number of missiles is
GXColor lbl_80093DC8 = {0xFF, 0xFF, 0xFF, 0x4F};        // the bars' lines, and the bars
GXColor lbl_80093DCC = {0xFF, 0xFF, 0xFF, 0x64};
GXColor lbl_80093DD0 = {0xB9, 0x84, 0x00, 0xFF};        // the weapon
GXColor lbl_80093DD4 = {0xD2, 0xD2, 0xD2, 0xFF};        // the number of missiles
GXColor lbl_80093DD8 = {0xFF, 0xFF, 0xFF, 0xE6};        // the middle of the menu
f32 lbl_80093DDC = 10.0f;                               // seconds until the wingmen ask

static inline Craft* Player() { return gCraftManager.GetCraft(); }

static inline void SetColor(Picture* picture, const GXColor& color, u8 alpha) {
    picture->mRed = color.r;
    picture->mGreen = color.g;
    picture->mBlue = color.b;
    picture->mAlpha = alpha;
}

static inline void CopyColor(Picture* picture, const GXColor& color) {
    *reinterpret_cast<GXColor*>(&picture->mRed) = color;
}

static inline void SetArea(f32 x, f32 y, f32 width, f32 height) {
    lbl_7FDCC060.mX = x;
    lbl_7FDCC060.mY = y;
    if (0.0f == width) width = gGame.mWidth;
    lbl_7FDCC060.mWidth = width;
    if (0.0f == height) height = gGame.mWidth;      // not the height
    lbl_7FDCC060.mHeight = height;
}

static inline void ResetArea() {
    lbl_7FDCC060.mX = 0.0f;
    lbl_7FDCC060.mY = 0.0f;
    lbl_7FDCC060.mWidth = gGame.mWidth;
    lbl_7FDCC060.mHeight = gGame.mWidth;
    lbl_80095FEC = false;
}

// From here on pictures are drawn on a panel of the cockpit.
static inline void SetPanel(ModelHandle model, const Placement* place, s32 bone, f32 x, f32 y, f32 scaleX, f32 scaleY) {
    if (!model || !place) {
        lbl_80095FEC = false;
        return;
    }
    Placement panel;
    Placement fromCamera = *place;
    VecSub(&fromCamera.mPos, &fromCamera.mPos, &gGame.mCamera.mPlace.mPos);
    ModelBonePlace(&panel, model, &fromCamera, bone);
    VecAddScaled(&lbl_7FDF6ECC, &panel.mPos, &panel.mAxis.x, x + -lbl_7FDCC060.mX * scaleX);
    VecAddScaled(&lbl_7FDF6ECC, &lbl_7FDF6ECC, &panel.mAxis.y, lbl_7FDCC060.mY * scaleY - y);
    VecScale(&lbl_7FDF6ED8, &panel.mAxis.x, scaleX);
    VecScale(&lbl_7FDF6EE4, &panel.mAxis.y, -scaleY);
    lbl_80095FEC = true;
}

static inline void DrawAt(Picture* picture, const HudPlace& place, f32 x, f32 y) {
    fn_7FCCA630(picture, place.mX + x, place.mY + y, 1.0f, place.mAlign);
}

static inline void FlatView() {
    Mtx44 flat;
    fn_8002FF74(&flat, 0.0f, gGame.mHeight, 0.0f, gGame.mWidth, 0.0f, 1.0f);
    fn_8003761C(&flat, 1);
    fn_8003785C(60);
}

// A second picture for the opacity.
static inline void LoadAlpha(Picture* picture, const char* name) {
    if ((picture->mAlphaFile = static_cast<PictureFile*>(fn_7FD5A93C(name, nullptr))) != nullptr) {
        fn_7FCC9840(&picture->mAlphaTexture, 0, picture->mAlphaFile, picture->mAlphaFile->mColors,
                    (picture->mFlags & Picture::kFlag4) != 0);
        picture->mFlags |= Picture::kAlphaPicture;
    }
}

void fn_7FCCA824(Hud* hud) {
    fn_7FCC9A64(&hud->mRadar, "sRdFrame", true);
    LoadAlpha(&hud->mRadar, "sRdFrameA");
    fn_7FCC9A64(&hud->mRadarMark, "sRdFrameM", true);
    fn_7FCC9A64(&hud->mShieldFrame, "sLfOuter", true);
    fn_7FCC9A64(&hud->mShieldBar, "sLfInner", true);
    LoadAlpha(&hud->mShieldBar, "sLfCCycleA");
    fn_7FCC9A64(&hud->mHitRing, "sLfCCycle", true);
    hud->mHitRing.mFlags |= Picture::kGlow;
    fn_7FCC9A64(&hud->mNumbers, "sLfNumbers", true);
    hud->mCraftKind = kHudNoCraft;
    hud->mWeaponKind = kHudNoCraft;
    hud->mPanelKind = kHudNoCraft;
    hud->mInCockpit = false;
    hud->mShown = 1.0f;
    hud->mAlpha = 1.0f;
    fn_7FCC9A64(&hud->mWeaponFrame, "sSnFrame", true);
    CopyColor(&hud->mWeaponFrame, kMenuColor);
    fn_7FCC9A64(&hud->mHoming, "sSnHome", true);
    CopyColor(&hud->mHoming, lbl_80093DD0);
    fn_7FCC9A64(&hud->mImpact, "sSnImpact", true);
    CopyColor(&hud->mImpact, lbl_80093DD0);
    fn_7FCC9A64(&hud->mPowerLine, "sSnPwrLn", true);
    hud->mPowerLine.mFlags |= Picture::kGlow;
    fn_7FCC9A64(&hud->mPower, "sSnPwrTr", true);
    fn_7FCC9A64(&hud->mMenu, "sComCross", true);
    fn_7FCC9A64(&hud->mMenuR2, "sComCrossR2", true);
    fn_7FCC9A64(&hud->mMenuTroops, "sComCrossGR", true);
    hud->mMenuState = 5;
    hud->mCanOrder = false;
    hud->x459_ = false;
    hud->mMenuFade = 1.0f;
    hud->x470_ = 6;
    hud->mTargets[0][0].mCount = 0;
    hud->mTargets[0][1].mCount = 0;
    hud->mTargets[1][0].mCount = 0;
    hud->mTargets[1][1].mCount = 0;
    hud->mTroops[0] = 0xFFFF;
    hud->mNextPage = kNoPage;
    hud->mPage = kNoPage;
    hud->mAskedBy = kNoPage;
    hud->x474_ = 2;
    hud->mAskTime = lbl_80093DDC;
    hud->mCalled = false;
    hud->x45b_ = true;
    hud->x45e_ = 0;
    hud->x45f_ = 1;
    for (s32 i = 0; i < Hud::kNumSymbols; ++i) fn_7FCC9A64(&hud->mSymbols[i], gSymbolNames[i], true);
    for (s32 i = 0; i < 2; ++i) {
        for (s32 line = 0; line < Hud::kNumLines; ++line) hud->mLines[i][line] = -1;
    }
    fn_7FCD10B0(hud);
    hud->mHits[0] = 0.0f;
    hud->mHits[1] = 0.0f;
    hud->mHits[2] = 0.0f;
    hud->mHits[3] = 0.0f;
    hud->mShield = 0.0f;
    hud->mPulse = 0.0f;
    hud->x674_ = 0.0f;
    hud->mCraftModel = 0;
    hud->x678_.x = 0.0f;
    hud->x678_.y = 0.0f;
    hud->x678_.z = -1.0f;
    hud->x684_.x = 0.0f;
    hud->x684_.y = 1.0f;
    hud->x684_.z = 0.0f;
    hud->mCraftPitch = 0.0f;
    hud->mCraftYaw = 0.0f;
    hud->mCraftRoll = 0.0f;
    hud->mSecondary = 0;
    hud->mSecondaryTurn = 0.0f;
    hud->mOutTime = 0.0f;
    hud->mOutPulse = 0.0f;
    hud->mOutOfBounds = false;
    RadarNew(&lbl_7FDF6F20);
    TargetingOpen();
    hud->mTexts = nullptr;
    hud->mSecondary2 = false;
}

// fn_7FCC9E20, inlined.
static inline void FreePicture(Picture* picture) {
    fn_7FD34584(lbl_80096200, &picture->mTexture);
    if (picture->mFlags & Picture::kAlphaPicture) fn_7FD34584(lbl_80096200, &picture->mAlphaTexture);
    if (picture->mFile && !(picture->mFlags & Picture::kLent)) {
        HeapFree(picture->mFile);
        if (picture->mFlags & Picture::kAlphaPicture) HeapFree(picture->mAlphaFile);
    }
    picture->mAlphaFile = nullptr;
    picture->mFile = nullptr;
}

void fn_7FCCABD4(Hud* hud) {
    FreePicture(&hud->mRadar);
    FreePicture(&hud->mRadarMark);
    FreePicture(&hud->mShieldFrame);
    FreePicture(&hud->mShieldBar);
    FreePicture(&hud->mHitRing);
    if (hud->mCraftModel) ModelDelete(hud->mCraftModel);
    FreePicture(&hud->mWeaponFrame);
    FreePicture(&hud->mHoming);
    FreePicture(&hud->mImpact);
    FreePicture(&hud->mPowerLine);
    FreePicture(&hud->mPower);
    FreePicture(&hud->mMenu);
    FreePicture(&hud->mMenuR2);
    FreePicture(&hud->mMenuTroops);
    FreePicture(&hud->mNumbers);
    for (s32 i = 0; i < Hud::kNumSymbols; ++i) FreePicture(&hud->mSymbols[i]);
    RadarFree(&lbl_7FDF6F20);
    TargetingClose();
    if (hud->mTexts) HudTextsDelete(hud->mTexts, 1);
}

static inline bool OnPanels() {
    return InCockpit() && Player()->GetCockpit()->mModel;
}

void fn_7FCCB1FC(Hud* hud, f32 dt) {
    hud->mInCockpit = OnPanels();
    TargetingUpdate(dt);
    OrdersUpdate(hud, dt);
    fn_7FCCD32C(hud, dt);
    hud->mSecondaryTurn = fn_7FC8E90C(hud->mSecondaryTurn - 45.0f * dt, 360.0f);
    hud->mOutOfBounds = PlayerOutOfBounds(&gCraftManager);
    if (hud->mOutOfBounds && hud->mOutTime < 1.0f) {
        if ((hud->mOutTime += dt) > 1.0f) hud->mOutTime = 1.0f;
    }
    if (!hud->mOutOfBounds && hud->mOutTime > 0.0f) {
        if ((hud->mOutTime -= dt) < 0.0f) hud->mOutTime = 0.0f;
    }
    hud->mOutPulse = fn_7FC8E90C(hud->mOutPulse + 2.0f * (3.1415927f * dt), 6.2831855f);
    RadarUpdate(&lbl_7FDF6F20, dt);
    if (!hud->mTexts && (gGame.mMission == kMissionTatooine || gGame.mMission == kMissionYavin)) {
        HudTexts* const texts = static_cast<HudTexts*>(MemNew(sizeof(HudTexts)));
        if (texts) HudTextsNew(texts);
        hud->mTexts = texts;
    }
    if (hud->mTexts) HudTextsUpdate(hud->mTexts, dt);
    if (hud->mSecondary2 && !Player()->mHealth.x18_()) {
        ActionStart action;
        action.mKind = 10;
        action.x03_ = 0;
        fn_7FCD1C4C(hud, &action);
    }
}

void fn_7FCCB418(Hud* hud) {
    hud->mInCockpit = OnPanels();
    fn_7FD33BDC(lbl_80096200);
    TargetingPass(3);
    fn_8003785C(60);
    Mtx44 flat;
    fn_8002FF74(&flat, 0.0f, gGame.mHeight, 0.0f, gGame.mWidth, 0.0f, 1.0f);
    fn_8003761C(&flat, 1);
    if (hud->mTexts) {
        HudTextsDraw(hud->mTexts, hud->mShown * hud->mAlpha);
        fn_8003785C(60);
        fn_8003761C(&flat, 1);
    }
    if (!hud->mInCockpit) {
        if (hud->mShown * hud->mAlpha <= 0.0f) {
            hud->mAlpha = 1.0f;
            return;
        }
        RadarDraw(&lbl_7FDF6F20, 0, hud->mAlpha);
        fn_8003785C(60);
        fn_8003761C(&flat, 1);
        fn_7FCCB704(hud);
        RadarDraw(&lbl_7FDF6F20, 1, hud->mAlpha);
        fn_8003785C(60);
        fn_8003761C(&flat, 1);
        fn_7FCCBED8(hud);
        fn_7FCCF65C(hud);
        fn_7FCCDAC8(hud);
    } else if (hud->mPanelKind != kHudNoCraft) {
        const Camera* const camera = &CameraNow()->mCamera;
        SetLens(camera->mFovY, camera->mAspect, camera->mNear, camera->mFar);
        lbl_7FDF6EF0 = camera->mWorld;
        lbl_7FDF6EF0.m[0][3] = 0.0f;
        lbl_7FDF6EF0.m[1][3] = 0.0f;
        lbl_7FDF6EF0.m[2][3] = 0.0f;
        hud->mAlpha = 1.0f;
        RadarDraw(&lbl_7FDF6F20, 0, 1.0f);
        RadarDraw(&lbl_7FDF6F20, 1, 1.0f);
        fn_8003777C(&lbl_7FDF6EF0, 0);
        fn_800377E8(&lbl_7FDF6EF0, 0);
        fn_8003785C(0);
        fn_7FCCBED8(hud);
        fn_7FCCDAC8(hud);
        fn_7FCCF65C(hud);
    }
    hud->mAlpha = 1.0f;
}

static inline void SetGray(Picture* picture, u8 r, u8 g, u8 b, u8 a) {
    picture->mRed = r;
    picture->mGreen = g;
    picture->mBlue = b;
    picture->mAlpha = a;
}

void fn_7FCCB704(Hud* hud) {
    fn_7FCC9EA8(&hud->mRadar);
    SetGray(&hud->mRadar, 255, 255, 255, u8(255.0f * hud->mAlpha));
    fn_7FCCA630(&hud->mRadar, -16.0f, 24.0f, 1.0f, 0);
    if (hud->mOutTime > 0.0f) {
        fn_7FCC9EA8(&hud->mRadarMark);
        SetGray(&hud->mRadarMark, 255, 255, 255,
                u8(hud->mAlpha * (0.5f * (255.0f * hud->mOutTime) * (1.0f + fn_7FC8E860(hud->mOutPulse)))));
        fn_7FCCA630(&hud->mRadarMark, -16.0f, 24.0f, 1.0f, 0);
    }
}

void fn_7FCCB7F8(Hud* hud, Mtx44* projection) {
    const PictureFile* const file = hud->mRadar.mFile;
    const f32 x = file->mWidth + 2;
    const f32 y = file->mHeight - 20;
    const f32 width = gGame.mWidth;
    const f32 height = gGame.mHeight;
    projection->m[0][2] -= (width - (32.0f + x)) / width;
    projection->m[1][2] -= (height - (48.0f + y)) / height;
    if (hud->mInCockpit) {
        const Camera* const camera = &CameraNow()->mCamera;
        MTXPerspective(projection, camera->mFovY, camera->mAspect, camera->mNear, camera->mFar);
    }
}

void fn_7FCCB8FC(Hud* hud, Mtx34* out, f32 z) {
    if (hud->mInCockpit) {
        const Camera* const camera = &CameraNow()->mCamera;
        Placement place = Player()->GetCockpit()->mPlace;
        VecSub(&place.mPos, &place.mPos, &camera->mPlace.mPos);
        ModelBonePlace(&place, Player()->GetCockpit()->mModel, &place, gRadarPanels[hud->mPanelKind].mBone);
        VecAddScaled(&place.mPos, &place.mPos, &place.mAxis.x, gRadarPanels[hud->mPanelKind].mX);
        VecAddScaled(&place.mPos, &place.mPos, &place.mAxis.y, -gRadarPanels[hud->mPanelKind].mY);
        fn_7FC907F8(out, 0.0f, 0.0f, -z);
        fn_7FC9077C(out, gRadarPanels[hud->mPanelKind].mScaleX);
        Mtx34 panel;
        PlacementMatrix(&place, &panel);
        Mtx34 onPanel;
        fn_7FC90610(&onPanel, &panel, out);
        fn_7FC90610(out, &lbl_7FDF6EF0, &onPanel);
    }
}

static inline bool HasFile(const char* name) { return fn_7FD5A8A4(name, nullptr) != nullptr; }

void HudCraftSymbols(Hud* hud) {
    if (hud->mCraftModel) ModelDelete(hud->mCraftModel);
    hud->mCraftModel = 0;
    s32 kind;
    switch (Player()->GetClass()) {
        case kCraftAWing: hud->mPanelKind = kHudAWing; kind = kHudAWing; break;
        case kCraftBWing: hud->mPanelKind = kHudBWing; kind = kHudBWing; break;
        case kCraftXWing: hud->mPanelKind = kHudXWing; kind = kHudXWing; break;
        case kCraftCloudCar: hud->mPanelKind = kHudCloudCar; kind = kHudCloudCar; break;
        case kCraftSnowspeeder: hud->mPanelKind = kHudSnowspeeder; kind = kHudSnowspeeder; break;
        case kCraftSkyhopper: hud->mPanelKind = kHudSkyhopper; kind = kHudSkyhopper; break;
        case kCraftShuttle: hud->mPanelKind = kHudShuttle; kind = kHudShuttle; break;
        case kCraftTie: hud->mPanelKind = kHudTie; kind = kHudTie; break;
        case kCraftYWing: hud->mPanelKind = kHudYWing; kind = kHudYWing; break;
        case kCraftFalcon: hud->mPanelKind = kHudFalcon; kind = kHudFalcon; break;
        case kCraftNsf: hud->mPanelKind = kHudNsf; kind = kHudNsf; break;
        case kCraftSlave: hud->mPanelKind = kHudSlave; kind = kHudSlave; break;
        case kCraftVader: hud->mPanelKind = kHudVader; kind = kHudVader; break;
        case kCraftRudi: hud->mPanelKind = kHudRudi; kind = kHudRudi; break;
        default: hud->mPanelKind = kHudNoCraft; kind = kHudNoCraft; break;
    }

    if (fn_7FD5A8A4("plSymbol/plSymbol_cl", nullptr) && !PackageExists("plSymbol")) {
        ModelFiles files;
        files.mSkeleton = reinterpret_cast<ModelSkeleton*>(fn_7FD5A8A4("plSymbol/plSymbol_su", nullptr));
        files.mGeometry = reinterpret_cast<ModelGeometry*>(fn_7FD5A8A4("plSymbol/plSymbol_ge", nullptr));
        files.mTextures = reinterpret_cast<ModelTextures*>(fn_7FD5A8A4("plSymbol/plSymbol_si", nullptr));
        files.mCollision = reinterpret_cast<ModelCollision*>(fn_7FD5A8A4("plSymbol/plSymbol_cl", nullptr));
        opkgRegisterStaticPackage("plSymbol", &files, 0);
    }
    if (PackageExists("plSymbol")) {
        hud->mCraftModel = ModelNew("plSymbol", 0);
        ModelMakeWireFrame(hud->mCraftModel);
        hud->mCraftKind = kind;
    } else {
        hud->mCraftKind = kHudNoCraft;
    }

    if (fn_7FD5A8A4("plSecondary/plSecondary_cl", nullptr) && !PackageExists("plSecondary")) {
        ModelFiles files;
        files.mSkeleton = reinterpret_cast<ModelSkeleton*>(fn_7FD5A8A4("plSecondary/plSecondary_su", nullptr));
        files.mGeometry = reinterpret_cast<ModelGeometry*>(fn_7FD5A8A4("plSecondary/plSecondary_ge", nullptr));
        files.mTextures = reinterpret_cast<ModelTextures*>(fn_7FD5A8A4("plSecondary/plSecondary_si", nullptr));
        files.mCollision = reinterpret_cast<ModelCollision*>(fn_7FD5A8A4("plSecondary/plSecondary_cl", nullptr));
        opkgRegisterStaticPackage("plSecondary", &files, 0);
    }
    if (fn_7FD5A8A4("plSecondary2/plSecondary2_cl", nullptr) && !PackageExists("plSecondary2")) {
        ModelFiles files;
        files.mSkeleton = reinterpret_cast<ModelSkeleton*>(fn_7FD5A8A4("plSecondary2/plSecondary2_su", nullptr));
        files.mGeometry = reinterpret_cast<ModelGeometry*>(fn_7FD5A8A4("plSecondary2/plSecondary2_ge", nullptr));
        files.mTextures = reinterpret_cast<ModelTextures*>(fn_7FD5A8A4("plSecondary2/plSecondary2_si", nullptr));
        files.mCollision = reinterpret_cast<ModelCollision*>(fn_7FD5A8A4("plSecondary2/plSecondary2_cl", nullptr));
        opkgRegisterStaticPackage("plSecondary2", &files, 0);
    }
    if (PackageExists("plSecondary")) {
        if (hud->mCraftKind == kHudYWing && gGame.mMission == kMissionDs1) {
            hud->mSecondary = ModelNew("plSecondary2", 0);
        } else {
            hud->mSecondary = ModelNew("plSecondary", 0);
        }
        ModelMakeWireFrame(hud->mSecondary);
        hud->mWeaponKind = kind;
    } else {
        hud->mWeaponKind = kHudNoCraft;
    }
}

void HudCraftSymbolsDrop(Hud* hud) {
    if (hud->mCraftModel) ModelDelete(hud->mCraftModel);
    hud->mCraftModel = 0;
    if (PackageExists("plSymbol")) PackageDrop("plSymbol");
    if (hud->mSecondary) ModelDelete(hud->mSecondary);
    hud->mSecondary = 0;
    if (PackageExists("plSecondary")) PackageDrop("plSecondary");
    if (PackageExists("plSecondary2")) PackageDrop("plSecondary2");
}

void fn_7FCCBECC(Hud* hud) { hud->x674_ = lbl_80093DC0; }

void fn_7FCCBED8(Hud* hud) {
    Mtx44 projection;
    Mtx34 m;
    // 0 to 1 and back over the time the number of lives shows, half a second for each.
    const f32 left = hud->x674_;
    f32 lives;
    if (left < 0.0f) {
        lives = 0.0f;
    } else if (left > lbl_80093DC0 - 0.5f) {
        lives = (lbl_80093DC0 - left) / 0.5f;
    } else if (left < 0.5f) {
        lives = left / 0.5f;
    } else {
        lives = 1.0f;
    }
    SetArea(gShieldArea.mX, gShieldArea.mY, gShieldArea.mWidth, gShieldArea.mHeight);
    if (hud->mInCockpit) {
        SetPanel(Player()->GetCockpit()->mModel, &Player()->GetCockpit()->mPlace, gShieldPanels[hud->mPanelKind].mBone,
                 gShieldPanels[hud->mPanelKind].mX, gShieldPanels[hud->mPanelKind].mY,
                 gShieldPanels[hud->mPanelKind].mScaleX, gShieldPanels[hud->mPanelKind].mScaleY);
    }
    hud->mShieldBar.mAlpha = u8(192.0f * hud->mAlpha);
    fn_7FCC9EA8(&hud->mShieldBar);
    DrawAt(&hud->mShieldBar, gShieldPlaces[1], 0.0f, 0.0f);
    hud->mShieldFrame.mAlpha = u8(255.0f * hud->mAlpha);
    fn_7FCC9EA8(&hud->mShieldFrame);
    DrawAt(&hud->mShieldFrame, gShieldPlaces[0], 0.0f, 0.0f);

    if (hud->mCraftKind != kHudNoCraft && hud->mCraftModel) {
        ModelSetColor(hud->mCraftModel, lbl_80095FE8.r, lbl_80095FE8.g, lbl_80095FE8.b,
                      u8(lbl_80095FE8.a * ((1.0f - 0.5f * lives) * hud->mAlpha)));
        if (hud->mInCockpit) {
            Mtx34 panel;
            Placement place = Player()->GetCockpit()->mPlace;
            VecSub(&place.mPos, &place.mPos, &gGame.mCamera.mPlace.mPos);
            ModelBonePlace(&place, Player()->GetCockpit()->mModel, &place, gShieldPanels[hud->mPanelKind].mBone);
            VecAddScaled(&place.mPos, &place.mPos, &place.mAxis.x, gCraftModels[hud->mCraftKind].mPanelX);
            VecAddScaled(&place.mPos, &place.mPos, &place.mAxis.y, gCraftModels[hud->mCraftKind].mPanelY);
            PlacementMatrix(&place, &panel);
            fn_7FC8FEC4(&m, gCraftModels[hud->mCraftKind].mPanelScale);
            fn_7FC908C0(&m, hud->mCraftYaw);
            fn_7FC90820(&m, hud->mCraftPitch);
            fn_7FC90960(&m, hud->mCraftRoll);
            fn_7FC90610(&m, &panel, &m);
            fn_7FC90610(&m, &lbl_7FDF6EF0, &m);
            fn_7FD33D10(lbl_80096200, 7);
            ModelDrawWireFrame(hud->mCraftModel, &m, 6, 1);
            fn_7FD33D10(lbl_80096200, 3);
            fn_8003777C(&lbl_7FDF6EF0, 0);
            fn_800377E8(&lbl_7FDF6EF0, 0);
            fn_8003785C(0);
        } else {
            MTXPerspective(&projection, 100.0f, 1.3333334f, 1.0f, 100000.0f);
            projection.m[0][2] -= gCraftModels[hud->mCraftKind].mX;
            projection.m[1][2] -= gCraftModels[hud->mCraftKind].mY;
            fn_8003761C(&projection, 0);
            fn_7FC8FEC4(&m, gCraftModels[hud->mCraftKind].mScale);
            fn_7FC908C0(&m, hud->mCraftYaw);
            fn_7FC90820(&m, hud->mCraftPitch);
            fn_7FC90960(&m, hud->mCraftRoll);
            fn_7FC907F8(&m, 0.0f, 0.0f, gCraftModels[hud->mCraftKind].mZ);
            ModelDrawWireFrame(hud->mCraftModel, &m, 6, 1);
            fn_8002FF74(&projection, 0.0f, gGame.mHeight, 0.0f, gGame.mWidth, 0.0f, 1.0f);
            fn_8003761C(&projection, 1);
            fn_8003785C(60);
        }
    }

    s32 i = 0;
    while (i < Hud::kNumHits && 0.0f == hud->mHits[i]) ++i;
    if (i < Hud::kNumHits) {
        fn_7FCC9EA8(&hud->mHitRing);
        hud->mHitRing.mAlpha = u8(255.0f * hud->mAlpha);
        DrawAt(&hud->mHitRing, gShieldPlaces[1], 0.0f, 0.0f);
    }
    if (hud->x674_ > 0.0f) {
        SetColor(&hud->mNumbers, lbl_80093DB8, u8(255.0f * (lives * hud->mAlpha)));
        fn_7FCC9EA8(&hud->mNumbers);
        fn_7FCCA348(&hud->mNumbers, gShieldPlaces[2].mX, gShieldPlaces[2].mY, (lbl_800962EE + 9) % 10, 10, 1,
                    lbl_80093DBC, gShieldPlaces[2].mAlign);
    }
    ResetArea();
}

// The color for x, between those of the two nearest steps; the steps go down.
void fn_7FCCC7AC(GXColor* out, f32 x, const f32* steps, const GXColor* colors, s32 count) {
    s32 i = 0;
    for (; i < count - 1; ++i) {
        if (steps[i + 1] <= x) break;
    }
    f32 part = x - steps[i + 1];
    if (part > steps[i]) {
        part = 0.0f;
    } else if (part < 0.0f) {
        part = 1.0f;
    } else {
        part = 1.0f - part / (steps[i] - steps[i + 1]);
    }
    out->r = colors[i].r + u8(0.5f + part * (colors[i + 1].r - colors[i].r));
    out->g = colors[i].g + u8(0.5f + part * (colors[i + 1].g - colors[i].g));
    out->b = colors[i].b + u8(0.5f + part * (colors[i + 1].b - colors[i].b));
    out->a = colors[i].a + u8(0.5f + part * (colors[i + 1].a - colors[i].a));
}

const GXColor lbl_8005D0C0[3] = {{0xFF, 0xFF, 0xFF, 0xFF}, {0xFF, 0, 0, 0xFF}, {0, 0, 0, 0xFF}};
const f32 lbl_8005D0CC[3] = {1.0f, 0.5f, 0.0f};

void fn_7FCCC940(u16* palette, const f32* hits, const f32* places) {
    u8 ring[256][3];
    MemSet(ring, 0, sizeof(ring));
    s32 i;
    for (i = 0; i < Hud::kNumHits; ++i, ++hits, ++places) {
        if (0.0f != *hits) {
            GXColor color;
            fn_7FCCC7AC(&color, *hits, lbl_8005D0CC, lbl_8005D0C0, 3);
            const s32 size = s32(32.0f * fn_80053A18(0.7853982f + 2.3561945f * (1.0f - *hits)));
            s32 sum;
            s32 at = s32(*places) % 254;
            for (s32 k = size; k > 0; --k, at = (at + 254) % 255) {
                sum = ring[at][0] + k * color.r / size;
                ring[at][0] = sum > 255 ? 255 : sum;
                sum = ring[at][1] + k * color.g / size;
                ring[at][1] = sum > 255 ? 255 : sum;
                sum = ring[at][2] + k * color.b / size;
                ring[at][2] = sum > 255 ? 255 : sum;
            }
            at = (s32(*places) + 1) % 254;
            for (s32 k = size - 1; k > 0; --k, at = (at + 1) % 255) {
                sum = ring[at][0] + k * color.r / size;
                ring[at][0] = sum > 255 ? 255 : sum;
                sum = ring[at][1] + k * color.g / size;
                ring[at][1] = sum > 255 ? 255 : sum;
                sum = ring[at][2] + k * color.b / size;
                ring[at][2] = sum > 255 ? 255 : sum;
            }
        }
    }
    i = 0;
    palette[0] = i;
    for (; i < 255; ++i) {
        palette[i + 1] = 0x8000 | (ring[i][0] >> 3) << 10 | (ring[i][1] >> 3) << 5 | ring[i][2] >> 3;
    }
}

// Fills full entries of a palette with colors from one to the other and empty ones with nothing.
void fn_7FCCCDF0(u16* palette, const GXColor* from, const GXColor* to, s32 full, s32 empty, bool backwards) {
    s32 at = backwards ? full + empty - 1 : 0;
    s32 i;
    if (full > 0) {
        f32 r;
        f32 g;
        f32 b;
        f32 part = 0.0f;
        const f32 step = 1.0f / full;
        r = to->r - from->r;
        g = to->g - from->g;
        b = to->b - from->b;
        for (i = 0; i < full; ++i) {
            const s32 red = from->r + s32(r * part);
            const s32 green = from->g + s32(g * part);
            const s32 blue = from->b + s32(b * part);
            palette[at] = 0x8000 | (red >> 3) << 10 | (green >> 3) << 5 | blue >> 3;
            part += step;
            at = backwards ? at - 1 : at + 1;
        }
    }
    for (i = 0; i < empty; ++i) {
        palette[at] = 0;
        at = backwards ? at - 1 : at + 1;
    }
}

// The bar's colors at its two ends, for each of gShieldSteps.
GXColor lbl_7FDCC458[4] = {
    {0x42, 0x4B, 0xE1, 0xFF}, {0x40, 0xC4, 0x27, 0xFF}, {0xF0, 0xED, 0x2C, 0xFF}, {0xC3, 0x3A, 0x26, 0xFF}
};
GXColor lbl_7FDCC468[4] = {
    {0x42, 0x4B, 0xE1, 0xFF}, {0x40, 0xC4, 0x27, 0xFF}, {0x75, 0x62, 0x00, 0xFF}, {0xC8, 0x25, 0x25, 0xFF}
};

static inline s32 AtMost(s32 x, s32 most) {
    if (x > most) return most;
    return x;
}
static inline f32 Smaller(f32 x, f32 most) {
    if (x > most) return most;
    return x;
}
static inline f32 Between(f32 x, f32 low, f32 high) {
    if (x > high) return high;
    if (x < low) return low;
    return x;
}

void fn_7FCCD32C(Hud* hud, f32 dt) {
    const f32 part = Player()->ShieldPart();
    const f32 shield = part > 1.0f ? 1.5f : part < 0.0f ? 0.0f : part;
    s32 count;
    f32 change = 0.0f;
    if ((change = shield - hud->mShield) != 0.0f) {
        const f32 most = dt;
        hud->mShield += Between(change, -most, most);
        GXColor from;
        fn_7FCCC7AC(&from, hud->mShield, gShieldSteps, lbl_7FDCC458, 4);
        GXColor to;
        fn_7FCCC7AC(&to, hud->mShield, gShieldSteps, lbl_7FDCC468, 4);
        count = s32(21.0f * hud->mShield);
        count = count > 21 ? 21L : count;
        fn_7FCCCDF0(&hud->mShieldBar.mFile->mColors[1], &from, &to, count, 21 - count, true);
    }

    if (hud->mCraftKind != kHudNoCraft && shield < 0.2f && shield > 0.0f) {
        hud->mPulse = fn_7FC8E90C(hud->mPulse + 2.0f * dt, 1.0f);
        const f32 pulse = 0.5f * (1.0f + fn_80053A18(2.0f * (3.1415927f * hud->mPulse)));
        lbl_80095FE8.r = lbl_80093DB0.r + s32(pulse * (lbl_80093DB4.r - lbl_80093DB0.r));
        lbl_80095FE8.g = lbl_80093DB0.g + s32(pulse * (lbl_80093DB4.g - lbl_80093DB0.g));
        lbl_80095FE8.b = lbl_80093DB0.b + s32(pulse * (lbl_80093DB4.b - lbl_80093DB0.b));
        lbl_80095FE8.a = lbl_80093DB0.a;
    } else {
        lbl_80095FE8 = lbl_80093DB0;
    }

    count = 0;
    for (s32 i = count; i < Hud::kNumHits; ++i) {
        if (0.0f != hud->mHits[i]) {
            if ((hud->mHits[i] -= 2.0f * dt) <= 0.0f) {
                hud->mHits[i] = 0.0f;
            } else {
                ++count;
            }
        }
    }
    if (count > 0) fn_7FCCC940(hud->mHitRing.mFile->mColors, hud->mHits, hud->mHitPlaces);
    if (hud->x674_ > 0.0f) hud->x674_ -= dt;

    // How fast the craft turns, seen from above, and then how fast it climbs.
    Vec3 way;
    fn_7FC8F7C4(&way, &gCraftManager.mCraft->mPlace.mAxis.z, &gGame.x1d4_.mAxis.y);
    fn_7FC90D50(&way);
    Vec3 side;
    f32 turn = 1000.0f * (1.0f - VecDot(&way, &hud->x678_));
    if (turn > 0.0f) {
        turn = Smaller(turn, 0.2f);
        fn_7FC8FC40(&side, &way, &hud->x678_);
        if (VecDot(&side, &gGame.x1d4_.mAxis.y) < 0.0f) turn = -turn;
    } else {
        turn = 0.0f;
    }
    hud->mCraftYaw += 0.025f * (turn * gCraftModels[hud->mCraftKind].mYaw - hud->mCraftYaw);
    hud->mCraftRoll += 0.025f * (turn * gCraftModels[hud->mCraftKind].mRoll - hud->mCraftRoll);
    hud->x678_ = way;

    fn_7FC8F7C4(&way, &hud->x684_, &gCraftManager.mCraft->mPlace.mAxis.x);
    fn_7FC90D50(&way);
    f32 climb = 1000.0f * (1.0f - VecDot(&way, &Player()->mPlace.mAxis.z));
    if (climb > 0.0f) {
        climb = Smaller(climb, 0.2f);
        fn_7FC8FC40(&side, &way, &hud->x678_);
        if (VecDot(&side, &gGame.x1d4_.mAxis.y) >= 0.0f) climb = -climb;
    } else {
        climb = 0.0f;
    }
    if (climb < 0.0f) {
        climb -= turn;
        if (climb > 0.0f) climb = 0.0f;
    } else {
        climb -= turn;
        if (climb < 0.0f) climb = 0.0f;
    }
    hud->mCraftPitch += 0.025f * (climb * gCraftModels[hud->mCraftKind].mPitch - hud->mCraftPitch);
    hud->x684_ = gCraftManager.mCraft->mPlace.mAxis.z;
}

// Marks where a hit came from on the ring around the shield, and shakes the craft's model.
void fn_7FCCD8E4(Hud* hud, const Placement* place, const HitInfo* hit) {
    if (!hit->mWhere) return;
    const Vec3* from;
    WObject* shooter;
    if (hit->mShooter != 0xFFFFFFFF && (shooter = ObjectById(hit->mShooter)) != nullptr) {
        from = &shooter->mPlace.mPos;
    } else {
        from = &hit->mWhere->mSpot;
    }
    Vec3 way;
    VecSub(&way, &place->mPos, from);
    fn_7FC8F7C4(&way, &way, &place->mAxis.y);
    fn_7FC90D24(&way);
    f32 angle = 1.0f + VecDot(&way, &place->mAxis.z);
    if (VecDot(&way, &place->mAxis.x) < 0.0f) angle += 2.0f;
    angle = angle < 0.0f ? 0.0f : angle > 4.0f ? 4.0f : angle;
    for (s32 i = 0; i < Hud::kNumHits; ++i) {
        if (0.0f == hud->mHits[i]) {
            hud->mHits[i] = 1.0f;
            hud->mHitPlaces[i] = 255.0f * (0.25f * angle);
            break;
        }
    }
    if (angle - 1.0f < 2.0f) {
        hud->mCraftRoll += 360.0f;
        hud->mCraftYaw += 360.0f;
    } else {
        hud->mCraftRoll -= 360.0f;
        hud->mCraftYaw -= 360.0f;
    }
}

void fn_7FCCDAAC(Hud* hud, bool on) { hud->mShown = on ? 1.0f : 0.0f; }

// Fills the palette of a bar from its end: the part of it that is full gets colors from one to the other.
static inline void PaintBar(Picture* picture, const GXColor& from, const GXColor& to, s32 size, f32 full) {
    u16* const colors = picture->mFile->mColors;
    s32 i = size;
    const s32 count = s32(size * full);
    f32 part = 0.0f;
    const f32 step = 1.0f / count;
    for (; i > size - count; --i) {
        const s32 r = from.r + s32(part * (to.r - from.r));
        const s32 g = from.g + s32(part * (to.g - from.g));
        const s32 b = from.b + s32(part * (to.b - from.b));
        colors[i] = 0x8000 | (r >> 3) << 10 | (g >> 3) << 5 | b >> 3;
        part += step;
    }
    for (; i >= 0; --i) colors[i] = 0;
}

void fn_7FCCDAC8(Hud* hud) {
    const GXColor chargeFrom = {0x6B, 0x81, 0xFF, 0xFF};
    const GXColor chargeTo = {0x00, 0x04, 0x73, 0xFF};
    const GXColor powerFrom = {0xFF, 0xD4, 0x5D, 0xFF};
    const GXColor powerTo = {0xFF, 0x53, 0x0E, 0xFF};
    const GXColor boostFrom = {0xFD, 0xF7, 0x2A, 0xFF};
    const GXColor boostTo = {0xB9, 0x84, 0x00, 0xFF};

    const s32 slot = Player()->mHealth.GetSlot();
    SetArea(gWeaponArea.mX, gWeaponArea.mY, gWeaponArea.mWidth, gWeaponArea.mHeight);
    if (hud->mInCockpit) {
        SetPanel(Player()->GetCockpit()->mModel, &Player()->GetCockpit()->mPlace, gWeaponPanels[hud->mPanelKind].mBone,
                 gWeaponPanels[hud->mPanelKind].mX, gWeaponPanels[hud->mPanelKind].mY,
                 gWeaponPanels[hud->mPanelKind].mScaleX, gWeaponPanels[hud->mPanelKind].mScaleY);
    }
    fn_7FCC9EA8(&hud->mWeaponFrame);
    hud->mWeaponFrame.mAlpha = u8(255.0f * hud->mAlpha);
    DrawAt(&hud->mWeaponFrame, gWeaponPlaces[0], 0.0f, 0.0f);

    if (hud->mWeaponKind != kHudNoCraft) {
        if (slot == 1 || slot == 3) {
            if ((hud->mCraftKind == kHudSkyhopper && hud->mSecondary2) ||
                (hud->mCraftKind == kHudYWing && gGame.mMission != kMissionDs1)) {
                fn_7FCC9EA8(&hud->mImpact);
                hud->mImpact.mAlpha = u8(255.0f * hud->mAlpha);
                DrawAt(&hud->mImpact, gWeaponPlaces[1], 0.0f, 0.0f);
            } else {
                fn_7FCC9EA8(&hud->mHoming);
                hud->mHoming.mAlpha = u8(255.0f * hud->mAlpha);
                DrawAt(&hud->mHoming, gWeaponPlaces[1], 0.0f, 0.0f);
            }
        }
        if (slot == 2 || slot == 3) {
            fn_7FCC9EA8(&hud->mImpact);
            hud->mImpact.mAlpha = u8(255.0f * hud->mAlpha);
            DrawAt(&hud->mImpact, gWeaponPlaces[2], 0.0f, 0.0f);
        }

        if (hud->mWeaponKind != kHudNoCraft && hud->mSecondary) {
            ModelSetColor(hud->mSecondary, lbl_80093DD0.r, lbl_80093DD0.g, lbl_80093DD0.b, u8(255.0f * hud->mAlpha));
            Mtx34 m;
            if (hud->mInCockpit) {
                Placement place = Player()->GetCockpit()->mPlace;
                VecSub(&place.mPos, &place.mPos, &gGame.mCamera.mPlace.mPos);
                ModelBonePlace(&place, Player()->GetCockpit()->mModel, &place, gWeaponPanels[hud->mPanelKind].mBone);
                VecAddScaled(&place.mPos, &place.mPos, &place.mAxis.x, gWeaponModels[hud->mCraftKind].mPanelX);
                VecAddScaled(&place.mPos, &place.mPos, &place.mAxis.y, gWeaponModels[hud->mCraftKind].mPanelY);
                Mtx34 panel;
                PlacementMatrix(&place, &panel);
                fn_7FC8FEC4(&m, gWeaponModels[hud->mCraftKind].mPanelScale);
                fn_7FC908C0(&m, hud->mSecondaryTurn);
                fn_7FC90610(&m, &panel, &m);
                fn_7FC90610(&m, &lbl_7FDF6EF0, &m);
                fn_7FD33D10(lbl_80096200, 7);
                ModelDrawWireFrame(hud->mSecondary, &m, 6, 1);
                fn_7FD33D10(lbl_80096200, 3);
                fn_8003777C(&lbl_7FDF6EF0, 0);
                fn_800377E8(&lbl_7FDF6EF0, 0);
                fn_8003785C(0);
            } else {
                Mtx44 projection;
                MTXPerspective(&projection, 100.0f, 1.3333334f, 1.0f, 100000.0f);
                projection.m[0][2] -= gWeaponModels[hud->mCraftKind].mX;
                projection.m[1][2] -= gWeaponModels[hud->mCraftKind].mY;
                fn_8003761C(&projection, 0);
                fn_7FC8FEC4(&m, gWeaponModels[hud->mCraftKind].mScale);
                fn_7FC908C0(&m, hud->mSecondaryTurn);
                fn_7FC907F8(&m, 0.0f, 0.0f, -10.0f);
                ModelDrawWireFrame(hud->mSecondary, &m, 6, 1);
                fn_8002FF74(&projection, 0.0f, gGame.mHeight, 0.0f, gGame.mWidth, 0.0f, 1.0f);
                fn_8003761C(&projection, 1);
                fn_8003785C(60);
            }
        }

        if (hud->mWeaponKind != kHudSnowspeeder) {
            CopyColor(&hud->mNumbers, lbl_80093DD4);
            hud->mNumbers.mAlpha = u8(255.0f * hud->mAlpha);
            fn_7FCC9EA8(&hud->mNumbers);
            const s32 count = Player()->mHealth.x18_();
            if (count >= 10) {
                fn_7FCCA348(&hud->mNumbers, gWeaponPlaces[4].mX - 27.0f * lbl_80093DC4, gWeaponPlaces[4].mY, count / 10 - 1,
                            10, 1, lbl_80093DC4, gWeaponPlaces[4].mAlign);
            }
            fn_7FCCA348(&hud->mNumbers, gWeaponPlaces[4].mX, gWeaponPlaces[4].mY, (count + 9) % 10, 10, 1, lbl_80093DC4,
                    gWeaponPlaces[4].mAlign);
        }
    }

    PaintBar(&hud->mPowerLine, powerFrom, powerTo, 171, Player()->mHealth.x54_());
    switch (hud->mCraftKind) {
        case kHudAWing:
        case kHudSnowspeeder:
        case kHudNsf:
            PaintBar(&hud->mPower, boostFrom, boostTo, 55, Player()->BoostCharge());
            break;
        case kHudBWing:
        case kHudYWing:
            PaintBar(&hud->mPower, chargeFrom, chargeTo, 55, Player()->mHealth.GetHealth());
            break;
        case kHudSkyhopper:
            if (Player()->mHealth.GetHealth() <= 0.0f) {
                PaintBar(&hud->mPower, boostFrom, boostTo, 55, Player()->BoostCharge());
            } else {
                PaintBar(&hud->mPower, chargeFrom, chargeTo, 55, Player()->mHealth.GetHealth());
            }
            break;
        default:
            PaintBar(&hud->mPower, chargeFrom, chargeTo, 55, 0.0f);
            break;
    }
    SetColor(&hud->mPowerLine, lbl_80093DC8, u8(lbl_80093DC8.a * hud->mAlpha));
    SetColor(&hud->mPower, lbl_80093DCC, u8(lbl_80093DCC.a * hud->mAlpha));
    fn_7FCC9EA8(&hud->mPowerLine);
    DrawAt(&hud->mPowerLine, gWeaponPlaces[5], 0.0f, 0.0f);
    fn_7FCC9EA8(&hud->mPower);
    DrawAt(&hud->mPower, gWeaponPlaces[6], 0.0f, 0.0f);
    ResetArea();
}

// An order's symbol with its shadow.
static inline void DrawSymbol(Hud* hud, const OrderPage* page, u8 direction, u8 button, u8 chosen, u8 alpha) {
    if ((page->mButtons & button) && page->mSymbols[direction] != kNoSymbol) {
        Picture* const symbol = &hud->mSymbols[page->mSymbols[direction]];
        fn_7FCC9EA8(symbol);
        SetColor(symbol, kShadowColor, alpha);
        DrawAt(symbol, gMenuPlaces[4 + direction], 1.5f, 1.5f);
        symbol->mRed = (chosen == direction ? kChosenColor : kSymbolColor).r;
        symbol->mGreen = (chosen == direction ? kChosenColor : kSymbolColor).g;
        symbol->mBlue = (chosen == direction ? kChosenColor : kSymbolColor).b;
        symbol->mAlpha = alpha;
        DrawAt(symbol, gMenuPlaces[4 + direction], 0.0f, 0.0f);
    }
}

// The symbols of one page; chosen: the direction in another color, 0xFF for none.
void fn_7FCCF048(Hud* hud, s32 page, u8 chosen, f32 opacity) {
    const u8 alpha = u8(hud->mAlpha * (hud->mMenuAlpha * opacity));
    if (alpha) {
        DrawSymbol(hud, &hud->mPages[page], 0, kUp, chosen, alpha);
        DrawSymbol(hud, &hud->mPages[page], 1, kRight, chosen, alpha);
        DrawSymbol(hud, &hud->mPages[page], 2, kDown, chosen, alpha);
        DrawSymbol(hud, &hud->mPages[page], 3, kLeft, chosen, alpha);
    }
}

// What stands in the middle of the cross on one of the pages.
static inline void DrawMiddle(Hud* hud, Picture* picture, const HudPlace& place, f32 opacity) {
    SetColor(picture, lbl_80093DD8, u8(opacity * (hud->mAlpha * (f32(lbl_80093DD8.a * hud->mMenuAlpha) / 255.0f))));
    fn_7FCC9EA8(picture);
    DrawAt(picture, place, 0.0f, 0.0f);
}

void fn_7FCCF65C(Hud* hud) {
    u8 chosen = 0xFF;
    if (hud->mMenuState == 5 || 0.0f == hud->mMenuAlpha / 255.0f * hud->mAlpha) return;
    SetArea(gMenuArea.mX, gMenuArea.mY, gMenuArea.mWidth, gMenuArea.mHeight);
    if (hud->mInCockpit) {
        SetPanel(Player()->GetCockpit()->mModel, &Player()->GetCockpit()->mPlace, gMenuPanels[hud->mPanelKind].mBone,
                 gMenuPanels[hud->mPanelKind].mX, gMenuPanels[hud->mPanelKind].mY,
                 gMenuPanels[hud->mPanelKind].mScaleX, gMenuPanels[hud->mPanelKind].mScaleY);
    }
    fn_7FCC9EA8(&hud->mMenu);

    // An order was given: three fading copies of that side of the cross move out, and the symbol blinks.
    if (hud->mMenuState == 3) {
        s32 i;
        s32 copies = 3;
        const f32 way = 1.0f - 0.5f * (1.0f + fn_80053884(3.1415927f * (1.0f - hud->mMenuTime)));
        for (i = 0; i < copies; ++i) {
            SetColor(&hud->mMenu, kMenuColor, u8(hud->mMenuAlpha * (1.0f - way) / (0.5f * (3 - i))));
            const f32 move = 25.0f * (way / (i + 1));
            switch (hud->mDirection) {
                case 0:
                    DrawAt(&hud->mMenu, gMenuPlaces[0], 0.0f, -move);
                    DrawAt(&hud->mMenu, gMenuPlaces[1], 0.0f, -move);
                    break;
                case 1:
                    DrawAt(&hud->mMenu, gMenuPlaces[1], move, 0.0f);
                    DrawAt(&hud->mMenu, gMenuPlaces[2], move, 0.0f);
                    break;
                case 2:
                    DrawAt(&hud->mMenu, gMenuPlaces[2], 0.0f, move);
                    DrawAt(&hud->mMenu, gMenuPlaces[3], 0.0f, move);
                    break;
                case 3:
                    DrawAt(&hud->mMenu, gMenuPlaces[3], -move, 0.0f);
                    DrawAt(&hud->mMenu, gMenuPlaces[0], -move, 0.0f);
                    break;
            }
        }
        i = s32(8.0f * hud->mMenuTime);
        if (i & 1) chosen = hud->mDirection;
    }

    SetColor(&hud->mMenu, kMenuColor, u8(hud->mMenuAlpha * hud->mAlpha));
    DrawAt(&hud->mMenu, gMenuPlaces[0], 0.0f, 0.0f);
    DrawAt(&hud->mMenu, gMenuPlaces[1], 0.0f, 0.0f);
    DrawAt(&hud->mMenu, gMenuPlaces[2], 0.0f, 0.0f);
    DrawAt(&hud->mMenu, gMenuPlaces[3], 0.0f, 0.0f);
    fn_7FCCF048(hud, hud->mPage, chosen, hud->mMenuFade);
    if (hud->mNextPage != kNoPage) fn_7FCCF048(hud, hud->mNextPage, chosen, 1.0f - hud->mMenuFade);
    if (hud->mPage == kPageTroops) {
        DrawMiddle(hud, &hud->mMenuTroops, gMenuPlaces[8], hud->mMenuFade);
    } else if (hud->mNextPage == kPageTroops) {
        DrawMiddle(hud, &hud->mMenuTroops, gMenuPlaces[8], 1.0f - hud->mMenuFade);
    }
    if (hud->mPage == kPageShield) {
        DrawMiddle(hud, &hud->mMenuR2, gMenuPlaces[9], hud->mMenuFade);
    } else if (hud->mNextPage == kPageShield) {
        DrawMiddle(hud, &hud->mMenuR2, gMenuPlaces[9], 1.0f - hud->mMenuFade);
    }
    ResetArea();
}
