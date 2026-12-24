#pragma once

#include "Engine/ModelPackage.hpp"
#include "Game/AiMoving.hpp"
#include "Game/AreaTrigger.hpp"
#include "Game/CraftParts.hpp"
#include "Game/EngineGlow.hpp"
#include "Game/GlowLights.hpp"
#include "Game/ObjShips.hpp"
#include "Game/Sounds.hpp"
#include "types.h"

// (0x7FD2170C to 0x7FD23034) The Imperial Lander: it flies along its path, stops at a place on it and goes on when a flag is
// set. OBJimperialATSTLander is the same with a box below it (OBJimperialLanderBox), which it lets go of there; out of the
// box come up to four walkers.

struct ObjImperialLander : AiMovingObject {
    enum Phase { kComing, kSlowing, kWaiting, kLeaving };

    EngineSound mEngine;            // +0x128
    s32 mPhase;                     // +0x1FC
    s32 mFlag;                      // +0x200: it leaves when this one is set; 0 for none
    f32 mSlowsAt;                   // +0x204: these three are lengths along its path
    f32 mStopsAt;
    f32 mFastAt;                    // +0x20C: it has its speed back
    f32 mSpeed;                     // +0x210: before it slowed down
    f32 mFold;                      // +0x214: 0 to 1, how far its wings are folded for the flight, a guess
    u32 mFoldAnim;                  // +0x218
    u32 mPose[3];                   // +0x21C: a BonePose
    bool mNeverStops;               // +0x228: with a box it only gets slow, if nothing holds it there
    ShipGlow mGlow;                 // +0x22C
    GlowLights* mLights;            // +0x484
};
CHECK_OFFSETOF(ObjImperialLander, mFlag, 0x200);
CHECK_OFFSETOF(ObjImperialLander, mPose, 0x21C);
CHECK_OFFSETOF(ObjImperialLander, mGlow, 0x22C);
CHECK_SIZEOF(ObjImperialLander, 0x488);

struct ObjAtstLander : ObjImperialLander {
    ObjectId mBox;                  // +0x488
};
CHECK_SIZEOF(ObjAtstLander, 0x48C);

struct ObjLanderBox : AiObject {
    enum { kMostWalkers = 4 };

    ObjectId mLander;               // +0x10C: kNoObject once it falls
    StateRef* mWalkers;             // +0x110: level objects that may be made when it is open; null after that
    f32 mOpen;                      // +0x114: 0 to 1
    f32 mFallTime;                  // +0x118
    bool mLanded;                   // +0x11C
    bool mLost;                     // +0x11D: the lander was shot down with it
    u32 mPose[3];                   // +0x120: a BonePose
};
CHECK_OFFSETOF(ObjLanderBox, mOpen, 0x114);
CHECK_OFFSETOF(ObjLanderBox, mPose, 0x120);
CHECK_SIZEOF(ObjLanderBox, 0x12C);

// What the level has for them.
struct LevelLander : LevelObject {
    u8 x80_[0x3C];
    u32 mSlowsAt;                   // +0xBC: numbers of the events on its path
    u32 mStopsAt;                   // +0xC0
    StateRef mFlag;                 // +0xC4: it leaves when this is set
    u32 mFastAt;                    // +0xC8
    StateRef mWalkers[ObjLanderBox::kMostWalkers];      // +0xCC: only with a box
};
CHECK_OFFSETOF(LevelLander, mSlowsAt, 0xBC);

// The functions the landers' tables have after AiMovingFaceTable's.
struct LanderFace;
struct LanderFaceTable {
    const TypeInfo* mType;
    s32 mOffset;
    u8 x08_[0x94];
    void (*Stopped)(LanderFace*);                           // +0x9C
    bool (*Wreck)(LanderFace*, const HitInfo* hit);         // +0xA0: its health is gone; true: it stays
    void (*HitSound)(LanderFace*, const HitInfo* hit);
    void (*DeathSound)(LanderFace*, const HitInfo* hit);    // +0xA8
    void (*HitEffect)(LanderFace*, const HitInfo* hit);
    void (*DeathEffect)(LanderFace*, const HitInfo* hit);   // +0xB0
};
CHECK_OFFSETOF(LanderFaceTable, DeathEffect, 0xB0);
struct LanderFace {
    u8 x00_[0x80];
    LanderFaceTable* mTable;
    u8 x84_[0x404];

    void Stopped() { mTable->Stopped(this); }
    bool Wreck(const HitInfo* hit) { return mTable->Wreck(this, hit); }
    void HitSound(const HitInfo* hit) { mTable->HitSound(this, hit); }
    void DeathSound(const HitInfo* hit) { mTable->DeathSound(this, hit); }
    void HitEffect(const HitInfo* hit) { mTable->HitEffect(this, hit); }
    void DeathEffect(const HitInfo* hit) { mTable->DeathEffect(this, hit); }
};
CHECK_SIZEOF(LanderFace, sizeof(ObjImperialLander));

// For both; the numbers are LevelLander's. All these are true.
bool LanderInit(ObjImperialLander* lander, const LevelObject* record, u32 slows, u32 stops, u32 fast, StateRef flag, bool withBox);
WObject* ObjImperialLanderNew();
bool ObjImperialLanderInit(ObjImperialLander* lander, const LevelObject* record);
void ObjImperialLanderDestroy(ObjImperialLander* lander);
void ObjImperialLanderUpdate(ObjImperialLander* lander);
void ObjImperialLanderStopped(ObjImperialLander* lander);               // nothing
void ObjImperialLanderUpdateAsleep(ObjImperialLander* lander);
bool ObjImperialLanderX44(ObjImperialLander* lander, bool on, s32, s32, s32);
s32 ObjImperialLanderSceneCue(ObjImperialLander* lander, u32 r4, u32 cue, u32 value, f32 time);
void ObjImperialLanderDraw(ObjImperialLander* lander, s32 pass);
s32 ObjImperialLanderDamage(ObjImperialLander* lander, HitInfo* hit);
bool ObjImperialLanderWreck(ObjImperialLander* lander, const HitInfo* hit);
void ObjImperialLanderHitSound(ObjImperialLander* lander, const HitInfo* hit);
void ObjImperialLanderDeathSound(ObjImperialLander* lander, const HitInfo* hit);
void ObjImperialLanderHitEffect(ObjImperialLander* lander, const HitInfo* hit);
void ObjImperialLanderDeathEffect(ObjImperialLander* lander, const HitInfo* hit);
const GlowGroup* ObjImperialLanderLightGroups(GlowLights* lights, u32* count);
const u32* ObjImperialLanderLightBones(GlowLights* lights, u32 group);
const GlowGroup* ObjAtstLanderLightGroups(GlowLights* lights, u32* count);
const u32* ObjAtstLanderLightBones(GlowLights* lights, u32 group);
void ObjImperialLanderGlowStart(ShipGlow* glow, const WObject* object, u8 kind);       // kind: 1 for the one with a box
const u32* ObjImperialLanderGlowBones(ShipGlow* glow);
const GlowParams* ObjImperialLanderGlowParams(ShipGlow* glow);
ObjImperialLander* ObjImperialLanderDelete(ObjImperialLander* lander, s16 how);

bool ObjAtstLanderLoad(LevelObject* record);                            // keeps the walkers from being made with the level; false
WObject* ObjAtstLanderNew();
bool ObjAtstLanderInit(ObjAtstLander* lander, LevelObject* record);     // makes the box too
void ObjAtstLanderDestroy(ObjAtstLander* lander);
void ObjAtstLanderDeathSound(ObjAtstLander* lander, const HitInfo* hit);
void ObjAtstLanderUpdate(ObjAtstLander* lander);
void ObjAtstLanderStopped(ObjAtstLander* lander);                       // lets go of the box
ObjAtstLander* ObjAtstLanderDelete(ObjAtstLander* lander, s16 how);

WObject* ObjLanderBoxNew();
bool ObjLanderBoxInit(ObjLanderBox* box, const ObjAtstLander* lander, StateRef* walkers);
void ObjLanderBoxDestroy(ObjLanderBox* box);
ObjLanderBox* ObjLanderBoxDelete(ObjLanderBox* box, s16 how);
void ObjLanderBoxUpdate(ObjLanderBox* box);
void ObjLanderBoxDraw(ObjLanderBox* box, s32 pass);
void ObjLanderBoxDrop(ObjLanderBox* box);
s32 ObjLanderBoxDamage(ObjLanderBox* box, HitInfo* hit);
bool ObjLanderBoxWreck(ObjLanderBox* box, const HitInfo* hit);
void ObjLanderBoxHitSound(ObjLanderBox* box, const HitInfo* hit);
void ObjLanderBoxDeathSound(ObjLanderBox* box, const HitInfo* hit);
void ObjLanderBoxHitEffect(ObjLanderBox* box, const HitInfo* hit);
void ObjLanderBoxDeathEffect(ObjLanderBox* box, const HitInfo* hit);
