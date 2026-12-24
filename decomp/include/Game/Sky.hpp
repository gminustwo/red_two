#pragma once

#include "Engine/Glide.hpp"
#include "Engine/Placement.hpp"
#include "Engine/Turn.hpp"
#include "Engine/Vec.hpp"
#include "Engine/VertexMesh.hpp"
#include "Game/CraftParts.hpp"
#include "Game/HudSprite.hpp"
#include "Game/VolFog.hpp"
#include "Game/WObject.hpp"
#include "types.h"

// OBJsky: what surrounds a mission, drawn around the camera: the model "sky<mission>", and more by mission: clouds, the sun,
// a moon, planets, other models. In some missions the craft flies through turbulence, and then the sky turns instead of it.

struct SkySun {
    f32 mWidth;
    f32 mHeight;
    ImageHeader* mImage;
    HudSprite mSprite;              // +0x0C
};
CHECK_SIZEOF(SkySun, 0x38);

struct SkyMoon {
    ImageHeader* mImage;
    HudSprite mSprite;              // +0x04
};
CHECK_SIZEOF(SkyMoon, 0x30);

// A layer of fog that reaches as far as one can see; its texture stays in place while the camera moves.
struct SkyFog {
    HudSprite mSprite;
    bool x2c_;                      // on top of the fog, a guess: "fogTop"
    f32 mU;                         // +0x30: the place on the texture
    f32 mV;
    f32 mStart;                     // +0x38: of the fog in front of it
    f32 mEnd;
};
CHECK_SIZEOF(SkyFog, 0x40);

struct SkyCloudLayer {
    enum { kNumClouds = 24 };

    Vec3 mPos[kNumClouds];
    Vec3 mSpeed[kNumClouds];        // +0x120
    f32 mWidth[kNumClouds];         // +0x240
    f32 mHeight[kNumClouds];        // +0x2A0
    u8 mTexture;                    // +0x300: of the first half; the second has the next one
};
CHECK_SIZEOF(SkyCloudLayer, 0x304);

struct SkyClouds {
    enum { kNumHorizons = 3, kMostTextures = 4, kMostLayers = 4 };

    u32 mHorizons[kNumHorizons];    // models "sky08hori1" to "3", far clouds that turn; 0 for none
    f32 mAngles[kNumHorizons];      // +0x00C: degrees
    HudSprite mTextures[kMostTextures];     // +0x018
    FogPuffs* mPuffs;               // +0x0C8: in front of the camera while it is in the fog; or null
    SkyFog* mFog;                   // +0x0CC: may be null
    HudSprite* mUpperFog;           // +0x0D0: the texture of a second one above it, may be null
    bool mHasHorizons;              // +0x0D4
    SkyCloudLayer mLayers[kMostLayers];     // +0x0D8
    s32 mNumLayers;                 // +0xCE8
    s32 mNumTextures;               // +0xCEC
    SkySun* mSun;                   // +0xCF0: may be null
};
CHECK_OFFSETOF(SkyClouds, mLayers, 0xD8);
CHECK_OFFSETOF(SkyClouds, mNumLayers, 0xCE8);
CHECK_SIZEOF(SkyClouds, 0xCF4);

struct Sky : WObject {
    union {                         // +0x0E0: by mission
        struct {                    // with clouds and nothing else: Hoth
            SkyClouds* mClouds;
            VertexMesh* mMesh;      // Tatooine: may be null
        } mTatooine;
        struct {                    // both Death Star missions of the first film, a guess
            u32 mStars;
            u32 mPlanet;
            u32 mRim;
            u32* mPlanetPose;
            u32* mRimPose;
            f32 mPlanetTime;        // +0x0F4: these two are parts of their animations
            f32 mRimTime;           // +0x0F8: seconds from the middle
            f32 mWay;               // +0x0FC: how far the planet has come, 0 to 1
        } mSpace;
        struct {
            u32 mNebula;
        } mIson;
        struct {
            u32 mAsteroids[2];
            u32 mPlanet;            // in the second part: "Atmosphere"
            u32 mHoleOuter;
            u32 mHoleInner;
            f32 mHoleAngle;         // +0x0F4: degrees; the inner one turns half as fast
            f32 mHoleTilt;          // +0x0F8
            f32 mHoleHeight;        // +0x0FC: these are angles too
            f32 mHoleSide;          // +0x100
            f32 mHoleDistance;      // +0x104
        } mMaw;
        struct {
            u32 mPlanet;
            SkyMoon* mMoon;
        } mRazor;
        struct {
            SkyClouds* mClouds;
            u32 mFarClouds;
            f32 mAngle;             // of them
        } mKothlis;
        struct {
            u32 mModels[3];         // the first is the atmosphere in the first part; the others are rings of clouds
            f32 mAngles[3];
            SkyClouds* mClouds;     // +0x0F8: in the second part
        } mPrefsbelt;
        struct {
            SkyClouds* mClouds;
            u32 mCity;              // in the first part
        } mBespin;
        struct {
            u32 mStars;
            u32 mMoon;              // Endor itself
            u32 mMoonSky;
            u32 mDeathStar;
            u32 mSun;
            u32 mRebels;            // the fleet, in the second part
            f32 mStretch;           // +0x0F8: these are for the first three
            f32 mMoonHeight;        // +0x0FC
            f32 mStarsHeight;       // +0x100
            f32 mFollow;            // +0x104: how far the Death Star follows the camera, 1 all the way
            f32 mSkyAngle;          // +0x108
            f32 mTilt;              // +0x10C
            f32 mTurn;              // +0x110
        } mEndor;
        struct {
            u32 mFields[2];
        } mAsteroids;
        struct {
            u32 mYavin;
            u32 mCrown;
            SkyClouds* mClouds;
            f32 mTilt;
            f32 mTurn;
            f32 mTime;              // +0x0F4: a part of the animation
            u32* mPose;
        } mYavin;
        u32 mWords[13];
    };
    Vec3 mOffset;                   // +0x114: from the camera
    bool mTurbulence;               // +0x120
    f32 mNextGust;                  // +0x124: seconds
    f32 mTurnSpeed;                 // +0x128: degrees a second
    Vec3 mAxis;                     // +0x12C: around this
    Glide mSpeedGlide;              // +0x138
    Turn mAxisTurn;                 // +0x158
    Placement mTurned;              // +0x1D8
    bool mOnlyModel;                // +0x21C: draws nothing but "sky<mission>"
};
CHECK_OFFSETOF(Sky, mOffset, 0x114);
CHECK_OFFSETOF(Sky, mAxisTurn, 0x158);
CHECK_OFFSETOF(Sky, mTurned, 0x1D8);
CHECK_SIZEOF(Sky, 0x220);

extern Vec3 gSkySunPos;             // toward the sun, see Sun.cpp
extern ObjectId gSkyId;             // the sky of the mission or kNoObject
extern f32 gSkyTime;                // seconds of the mission's day
extern Vec3 gSkyDown;               // straight down, or where that is in the turning sky

void SkySpriteDraw(HudSprite* sprite, const Vec3* pos, f32 width, f32 height);      // faces the camera, always as large
void SkyFogDraw(SkyFog* fog, HudSprite* upper);             // upper may be null
void SkyCloudDraw(HudSprite* sprite, const Vec3* pos, f32 width, f32 length);       // lies flat
void SkyOpen();                                             // makes the one of the mission, if the disc has one
bool SkyInit(Sky* sky);                                     // true
void SkyDestroy(Sky* sky);
WObject* SkyDelete(WObject* sky, s16 how);
void SkyTurn(Sky* sky);                                     // the turbulence
void SkyUpdate(Sky* sky);
void SkyDraw(Sky* sky, s32 pass);
SkyMoon* SkyMoonDelete(SkyMoon* moon, s16 how);
void SkyMoonInit(SkyMoon* moon);
void SkyMoonDraw(SkyMoon* moon);
void SkyCloudsInit(SkyClouds* clouds, Sky* sky, bool horizons, bool sun);
SkyClouds* SkyCloudsDelete(SkyClouds* clouds, s16 how);
void SkyCloudStart(SkyClouds* clouds, s32 layer, s32 cloud, bool ahead);    // ahead: not all in one row, for the first time
void SkyCloudsUpdate(SkyClouds* clouds, f32 time, f32 dt);
// height: the sun's and the horizon's, added there in units of their own; add: only to the horizon's, meters
void SkyCloudsDraw(SkyClouds* clouds, const Vec3* sun, f32 height, f32 add);
void SkyStaticInit();                                       // called by Main
