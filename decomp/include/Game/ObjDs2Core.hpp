#pragma once

#include "Engine/ModelPackage.hpp"
#include "Game/AiMoving.hpp"
#include "Game/Level.hpp"
#include "Game/SimpleObjects.hpp"
#include "Sdk/GX.hpp"
#include "types.h"

// The core of the second Death Star, src/Game/ObjDs2Core.cpp. The names are the game's: OBJds2Core, OBJds2CoreTower,
// OBJCutsceneShield, OBJds2Fire.

// The sparks of an ion cannon, once more: over a tower's model.
struct Ds2Sparks {
    enum { kNumLayers = 5 };

    bool mOn;
    Vec3 mAngles[kNumLayers];       // +0x04: see IonSparks
    Vec3 mSpeeds[kNumLayers];       // +0x40
    f32 mScaleX;                    // +0x7C: both flicker
    f32 mScaleY;
};
CHECK_SIZEOF(Ds2Sparks, 0x84);

// The shield around the reactor: a ball with those sparks, and a thin beam from top to bottom.
struct Ds2Shield {
    enum { kNumLayers = Ds2Sparks::kNumLayers };

    bool mOn;
    bool mInScene;                  // a cutscene's: right at its object; while there is one, the others aren't drawn
    WObject* mObject;               // +0x04
    Vec3 mAngles[kNumLayers];       // +0x08
    Vec3 mSpeeds[kNumLayers];       // +0x44
    f32 mScaleX;                    // +0x80
    f32 mScaleY;
    f32 mBallAlpha;                 // +0x88: 0 to 1
    f32 mBeamAlpha;
    f32 mSize;                      // +0x90: 1 at first
};
CHECK_SIZEOF(Ds2Shield, 0x94);

struct ObjDs2Core : ObjSimpleAi {
    bool mShown;                    // +0x140: the player is in the last part of the tunnel
};
CHECK_SIZEOF(ObjDs2Core, 0x144);

struct ObjDs2CoreTower : ObjSimpleAi {
    Ds2Shield mShield;              // +0x140: two models have it
    Ds2Sparks mSparks;              // +0x1D4: and a third one these
};
CHECK_OFFSETOF(ObjDs2CoreTower, mSparks, 0x1D4);
CHECK_SIZEOF(ObjDs2CoreTower, 0x258);

// The shield when it bursts: it grows and goes out.
struct ObjCutsceneShield : WObject {
    Ds2Shield mShield;              // +0xE0
    f32 mGrowth;                    // +0x174: for each second
    f32 mFadeWait;                  // +0x178: seconds until the ball fades
    f32 mBallFade;                  // +0x17C: for each second
    f32 mBeamFade;                  // +0x180
    s16 mFramesLeft;                // +0x184: once it is over, see ObjCutsceneShieldDestroy
    bool mActive;                   // +0x186
};
CHECK_OFFSETOF(ObjCutsceneShield, mGrowth, 0x174);
CHECK_SIZEOF(ObjCutsceneShield, 0x188);

// The wall of fire that follows the player out: near it, flames of a movie cover the picture.
struct ObjDs2Fire : AiMovingObject {
    u32 mSound;                     // +0x128
    u8 mSpan;                       // +0x12C: both by its distance
    u8 mVolume;                     // +0x12D: louder near the camera
    u8 x12e_[2];
    void* mModelTexture;            // +0x130: the model's own; nothing here reads it
    GXTexObj mTexture;              // +0x134
    f32 mFar;                       // +0x154: farther away nothing is seen of it
    f32 mNear;                      // +0x158: nearer it is as strong as it gets
    f32 mAngle;                     // +0x15C: radians
    bool x160_;                     // false
};

struct LevelDs2Fire : LevelObject {
    u8 x80_[0x3C];
    f32 mFar;                       // +0xBC
    f32 mNear;
};
CHECK_OFFSETOF(LevelDs2Fire, mFar, 0xBC);
CHECK_OFFSETOF(ObjDs2Fire, mTexture, 0x134);
CHECK_SIZEOF(ObjDs2Fire, 0x164);

WObject* ObjDs2CoreNew();
bool ObjDs2CoreInit(ObjDs2Core* core, const LevelObject* record);
void ObjDs2CoreDestroy(ObjDs2Core* core);
ObjDs2Core* ObjDs2CoreDelete(ObjDs2Core* core, s16 how);
void ObjDs2CoreUpdate(ObjDs2Core* core);
void ObjDs2CoreDraw(ObjDs2Core* core, s32 pass);
bool ObjDs2CoreWreck(ObjDs2Core* core, const HitInfo* hit);
void ObjDs2CoreDeathSound(ObjDs2Core* core, const HitInfo* hit);

void Ds2ShieldsOpen();                                          // for the mission in the Death Star: makes the ball
void Ds2ShieldsClose();
void Ds2ShieldInit(Ds2Shield* shield, bool inScene);
void Ds2ShieldHurt(Ds2Shield* shield);                          // the player's craft while it is near
void Ds2ShieldDraw(Ds2Shield* shield);

WObject* ObjDs2CoreTowerNew();
bool ObjDs2CoreTowerInit(ObjDs2CoreTower* tower, const LevelObject* record);
void ObjDs2CoreTowerDestroy(ObjDs2CoreTower* tower);
ObjDs2CoreTower* ObjDs2CoreTowerDelete(ObjDs2CoreTower* tower, s16 how);
bool ObjDs2CoreTowerWreck(ObjDs2CoreTower* tower, const HitInfo* hit);
void ObjDs2CoreTowerUpdate(ObjDs2CoreTower* tower);
void ObjDs2CoreTowerDraw(ObjDs2CoreTower* tower, s32 pass);
void ObjDs2CoreTowerDeathSound(ObjDs2CoreTower* tower, const HitInfo* hit);

ObjCutsceneShield* ObjCutsceneShieldNew();
void ObjCutsceneShieldDestroy(ObjCutsceneShield* object);       // the first time it only goes out, a few frames before
ObjCutsceneShield* ObjCutsceneShieldDelete(ObjCutsceneShield* object, s16 how);
bool ObjCutsceneShieldInit(ObjCutsceneShield* object, const Placement* place, f32 size, f32 time);
void ObjCutsceneShieldUpdate(ObjCutsceneShield* object);
void ObjCutsceneShieldDraw(ObjCutsceneShield* object, s32 pass);

WObject* ObjDs2FireNew();
bool ObjDs2FireInit(ObjDs2Fire* fire, const LevelObject* record);
void ObjDs2FireDestroy(ObjDs2Fire* fire);
ObjDs2Fire* ObjDs2FireDelete(ObjDs2Fire* fire, s16 how);
void ObjDs2FireUpdate(ObjDs2Fire* fire);
void ObjDs2FireDraw(ObjDs2Fire* fire, s32 pass);
void ObjDs2FireDrawMovie(ObjDs2Fire* fire);
