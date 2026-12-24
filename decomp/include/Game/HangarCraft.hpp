#pragma once

#include "Engine/Vec.hpp"
#include "Game/Craft.hpp"
#include "Game/CraftParts.hpp"
#include "Game/ObjShips.hpp"
#include "Game/Sounds.hpp"
#include "Game/WObject.hpp"
#include "types.h"

// The craft that stand in the hangar. The class name, OBJhangarCraft, is the game's. They sway a little where they hang,
// and once the player has chosen one it gets its pilots, its glow and its flames for the flight out.

// Game::mMission in the hangars
enum {
    kLevelHangar18 = 18,
    kLevelHangar19,
    kLevelHangar20,
    kLevelHangar21
};

// The level object of one (kObjHangarCraft).
struct LevelHangarCraft {
    u8 x00_[0x50];
    u32 mCraft;                     // +0x50: a HangarCraft
    s32 mNumber;                    // +0x54: tells apart those of the same kind, for the decorations
    u32 mHides;                     // +0x58: whether another craft takes its place
    u32 mHiddenBy;                  // +0x5C: which
    s32 mScene;                     // +0x60: how the pilot gets in
    u8 x64_[4];
    s32 mLocked;                    // +0x68: it is there but can't be flown
    s32 mStill;                     // +0x6C: it doesn't sway
};
CHECK_OFFSETOF(LevelHangarCraft, mStill, 0x6C);

// One number for each way it moves.
struct HangarSway {
    f32 mYaw;
    f32 mPitch;
    f32 mRoll;
    f32 mRise;
};

struct QuadItem;
struct ObjHangarCraft : WObject {
    enum { kMostShapes = 8, kPilots = 2 };

    EngineSound mEngine;            // +0x0E0
    s32 mCraft;                     // +0x1B4: a HangarCraft
    bool mOffered;                  // +0x1B8: it is there at all
    bool mSways;                    // +0x1B9
    bool mUsable;                   // +0x1BA: it can be flown in the mission
    bool mChosen;                   // +0x1BB: the player got in; its cockpit is lit
    bool mLeaves;                   // +0x1BC: a scene moves it now
    bool mCalamari;                 // +0x1BD: the model with the other pilot
    ModelHandle mPilots[kPilots];   // +0x1C0
    s16 mPilotBones[kPilots];       // +0x1C8
    Mtx34 mMatrix;                  // +0x1CC: mPlace as a matrix
    u8 mShapes[kMostShapes][0x44];  // +0x1FC: around it, for whether the player stands there
    s32 mShapeKinds[kMostShapes];   // +0x41C: see AreaTriggerKind
    s32 mNumShapes;                 // +0x43C
    bool mPlayerNear;               // +0x440
    QuadItem* mRays;                // +0x444
    const LevelHangarCraft* mRecord;    // +0x448: what it was made from
    Placement mRest;                // +0x44C: where it is without the sway
    HangarSway mPhases;             // +0x490: -1 to 1
    HangarSway mSpeeds;             // +0x4A0
    HangarSway mSizes;              // +0x4B0: degrees and, for the last, how far
    const struct ModelAnim* mAnim;  // +0x4C0: may be null
    BonePose* mPose;                // +0x4C4
    CraftGlow* mGlows[2];           // +0x4C8: these are made by HangarCraftMakeEngines; null before, and what it has none of
    CraftFlames* mFlames[2];        // +0x4D0
};
CHECK_OFFSETOF(ObjHangarCraft, mCraft, 0x1B4);
CHECK_OFFSETOF(ObjHangarCraft, mMatrix, 0x1CC);
CHECK_OFFSETOF(ObjHangarCraft, mRecord, 0x448);
CHECK_OFFSETOF(ObjHangarCraft, mSizes, 0x4B0);
CHECK_SIZEOF(ObjHangarCraft, 0x4D8);

extern ObjectId gHangarOfCraft;     // the ids of the hangar and of the pilot, for the craft
extern ObjectId gPilotOfCraft;
void HangarCraftMakeEngines(ObjHangarCraft* craft);                    // makes its glow and flames
WObject* HangarCraftNew();
void HangarCraftDestroy(ObjHangarCraft* craft);
ObjHangarCraft* HangarCraftDelete(ObjHangarCraft* craft, s16 how);
bool HangarCraftInit(ObjHangarCraft* craft, LevelObject* record);   // false: not offered now, so it is gone again
void HangarCraftUpdate(ObjHangarCraft* craft);
void HangarCraftUpdateAsleep(ObjHangarCraft* craft);
void HangarCraftDraw(ObjHangarCraft* craft, s32 pass);
void HangarCraftSwayStart(ObjHangarCraft* craft, bool leaves);      // more and faster when it leaves
void HangarCraftSway(ObjHangarCraft* craft);
bool HangarCraftX44(ObjHangarCraft* craft, bool leaves);
void HangarCraftSetChosen(ObjHangarCraft* craft, bool chosen);
void HangarCraftMakePilots(ObjHangarCraft* craft);
struct ModelDrawPart;
void HangarCraftCallback(ObjHangarCraft* craft, ModelDrawPart* part);  // for its materials
void HangarCraftLight(ObjHangarCraft* craft, ModelDrawPart* part);

// What hides the lit or the unlit glass of a cockpit: true if the material is one that takes the matrix now
bool CockpitLightXWing(ModelDrawPart* part, bool calamari, bool lit, const Mtx34* matrix);
bool CockpitLightAWing(ModelDrawPart* part, bool calamari, bool lit, const Mtx34* matrix);
bool CockpitLightBWing(ModelDrawPart* part, bool calamari, bool lit, const Mtx34* matrix);

// Where the engines are
const u32* HangarNsfFlamesBones(ShipFlames* flames);
const u32* HangarNsfGlowBones(ShipGlow* glow);
const u32* HangarShuttleFlamesBones(ShipFlames* flames);
const u32* HangarShuttleGlowBones(ShipGlow* glow);
const u32* HangarSkyhopperFlamesBones(ShipFlames* flames);
const u32* HangarSkyhopperGlowBones(ShipGlow* glow);
const u32* HangarSlaveWideFlamesBones(ShipFlames* flames);
const u32* HangarSlaveFlamesBones(ShipFlames* flames);
const u32* HangarSlaveWideGlowBones(ShipGlow* glow);
const u32* HangarSlaveGlowBones(ShipGlow* glow);
const u32* HangarCloudCarFlamesBones(ShipFlames* flames);
const u32* HangarCloudCarGlowBones(ShipGlow* glow);
const u32* HangarFalconFlamesBones(ShipFlames* flames);
const u32* HangarFalconGlowBones(ShipGlow* glow);
const u32* HangarBWingFlamesBones(ShipFlames* flames);
const u32* HangarBWingGlowBones(ShipGlow* glow);
const u32* HangarAWingFlamesBones(ShipFlames* flames);
const u32* HangarAWingGlowBones(ShipGlow* glow);
const u32* HangarYWingFlamesBones(ShipFlames* flames);
const u32* HangarYWingGlowBones(ShipGlow* glow);
const u32* HangarXWingFlamesBones(ShipFlames* flames);
const u32* HangarXWingGlowBones(ShipGlow* glow);
const u32* HangarXWingInnerGlowBones(ShipGlow* glow);
