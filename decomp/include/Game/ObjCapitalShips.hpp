#pragma once

#include "Engine/ModelPackage.hpp"
#include "Game/AiMoving.hpp"
#include "Game/CraftParts.hpp"
#include "Game/EngineGlow.hpp"
#include "Game/GlowLights.hpp"
#include "Game/Sounds.hpp"
#include "Game/Turret.hpp"
#include "types.h"

// The big ships that fly by themselves. The class names are the game's: OBJcapitalShip is the part they all have,
// OBJrebelCruiser, OBJrebelCruiserIson, OBJblockadeRunner and its OBJblockadeRunnerSlaveGun, OBJrebelTransport,
// OBJcalamariCruiser, OBJcalamariHeadquarter and OBJimperialTanker are made from it.

struct CapitalShip : AiMovingObject {
    EngineSound mEngine;            // +0x128
};
CHECK_OFFSETOF(CapitalShip, mEngine, 0x128);
CHECK_SIZEOF(CapitalShip, 0x1FC);

// The functions its table has after AiMovingFaceTable's.
struct CapitalFace;
struct CapitalFaceTable {
    const TypeInfo* mType;
    s32 mOffset;
    u8 x08_[0x94];
    bool (*Wreck)(CapitalFace*, const HitInfo* hit);        // +0x9C: its health is gone; true: it stays
    void (*HitSound)(CapitalFace*, const HitInfo* hit);     // +0xA0
    void (*DeathSound)(CapitalFace*, const HitInfo* hit);
    void (*UpdateSound)(CapitalFace*);                      // +0xA8: where the engine is heard
    void (*HitEffect)(CapitalFace*, const HitInfo* hit);
    void (*DeathEffect)(CapitalFace*, const HitInfo* hit);  // +0xB0
};
CHECK_OFFSETOF(CapitalFaceTable, DeathEffect, 0xB0);
struct CapitalFace {
    u8 x00_[0x80];
    CapitalFaceTable* mTable;
    u8 x84_[0x178];

    bool Wreck(const HitInfo* hit) { return mTable->Wreck(this, hit); }
    void HitSound(const HitInfo* hit) { mTable->HitSound(this, hit); }
    void DeathSound(const HitInfo* hit) { mTable->DeathSound(this, hit); }
    void UpdateSound() { mTable->UpdateSound(this); }
    void HitEffect(const HitInfo* hit) { mTable->HitEffect(this, hit); }
    void DeathEffect(const HitInfo* hit) { mTable->DeathEffect(this, hit); }
};
CHECK_SIZEOF(CapitalFace, sizeof(CapitalShip));

// The glow at some of the engines. The number says which of the ship's engines, for ships with several sizes of them.
struct CapitalGlow : EngineGlow {
    u8 mKind;                       // +0x250
};
CHECK_OFFSETOF(CapitalGlow, mKind, 0x250);
CHECK_SIZEOF(CapitalGlow, 0x254);
struct BlockadeRunnerGlow : EngineGlow {
    s32 mVariant;                   // +0x250: the ship's
};
CHECK_SIZEOF(BlockadeRunnerGlow, 0x254);

struct RebelCruiser : CapitalShip {     // OBJrebelCruiserIson is the same
    EngineGlow mGlow;               // +0x1FC
};
CHECK_SIZEOF(RebelCruiser, 0x44C);

struct BlockadeRunner : CapitalShip {
    enum { kNumGuns = 2 };

    BlockadeRunnerGlow mGlow;       // +0x1FC
    s32 mVariant;                   // +0x450: 0 or 1, of two models
    ObjectId mGuns[kNumGuns];       // +0x454: SlaveGuns
    f32 mTurn;                      // +0x45C: of something that goes around, radians
    u32 mPose[3];                   // +0x460: a BonePose
};
CHECK_OFFSETOF(BlockadeRunner, mPose, 0x460);
CHECK_SIZEOF(BlockadeRunner, 0x46C);

// A turret of the blockade runner; the ship moves it along and updates it.
struct SlaveGun : Turret {
    s32 mWhich;                     // +0x348: 0 or 1
    ObjectId mShip;                 // +0x34C: the owner of its shots
    s32 mVariant;                   // +0x350: the ship's
};
CHECK_OFFSETOF(SlaveGun, mShip, 0x34C);
CHECK_SIZEOF(SlaveGun, 0x354);

struct LevelBlockadeRunner : LevelObject {
    u8 x80_[0x3C];
    LevelSight mSight;              // +0xBC: the guns'
};
CHECK_OFFSETOF(LevelBlockadeRunner, mSight, 0xBC);

struct RebelTransport : CapitalShip {
    CapitalGlow mGlow;              // +0x1FC
    CapitalGlow mSmallGlow;         // +0x450
    bool mNoFade;                   // +0x6A4: it doesn't fade in the distance, a guess
};
CHECK_OFFSETOF(RebelTransport, mNoFade, 0x6A4);

struct CalamariCruiser : CapitalShip {  // OBJcalamariHeadquarter is the same
    CapitalGlow mGlow;              // +0x1FC
    CapitalGlow mSecondGlow;        // +0x450
    AiGun mGun;                     // +0x6A4
    s32 mShot;                      // +0x758: the muzzle that fires next
};
CHECK_OFFSETOF(CalamariCruiser, mShot, 0x758);

struct ImperialTanker : CapitalShip {
    enum { kNumGlowGroups = 3 };

    GlowLights mLights;             // +0x1FC
    CapitalGlow mGlow;              // +0x28C
    CapitalGlow mSecondGlow;        // +0x4E0
    CapitalGlow mThirdGlow;         // +0x734
};
CHECK_OFFSETOF(ImperialTanker, mThirdGlow, 0x734);

void CapitalShipUpdate(CapitalShip* ship);
void CapitalShipUpdateAsleep(CapitalShip* ship);
bool CapitalShipX44(CapitalShip* ship);                     // true
s32 CapitalShipSceneCue(CapitalShip* ship, u32 r4, u32 cue, u32 value, f32 time);
void CapitalShipUpdateSound(CapitalShip* ship);
void CapitalShipDraw(CapitalShip* ship, s32 pass);
s32 CapitalShipDamage(CapitalShip* ship, HitInfo* hit);     // -> the health that is left, -1 for one that has none
bool CapitalShipWreck(CapitalShip* ship, const HitInfo* hit);       // false: it goes away
void CapitalShipHitSound(CapitalShip* ship, const HitInfo* hit);
void CapitalShipDeathSound(CapitalShip* ship, const HitInfo* hit);
void CapitalShipHitEffect(CapitalShip* ship, const HitInfo* hit);
void CapitalShipDeathEffect(CapitalShip* ship, const HitInfo* hit);
CapitalShip* CapitalShipDelete(CapitalShip* ship, s16 how);

const u32* RebelCruiserGlowBones(EngineGlow* glow);
void RebelCruiserUpdateSound(RebelCruiser* ship);
void RebelCruiserDeathSound(RebelCruiser* ship, const HitInfo* hit);
void RebelCruiserUpdate(RebelCruiser* ship);
void RebelCruiserDraw(RebelCruiser* ship, s32 pass);
RebelCruiser* RebelCruiserDelete(RebelCruiser* ship, s16 how);
const GlowParams* RebelCruiserGlowParams(EngineGlow* glow);

const u32* RebelCruiserIsonGlowBones(EngineGlow* glow);
void RebelCruiserIsonDeathSound(RebelCruiser* ship, const HitInfo* hit);
void RebelCruiserIsonDraw(RebelCruiser* ship, s32 pass);
RebelCruiser* RebelCruiserIsonDelete(RebelCruiser* ship, s16 how);
const GlowParams* RebelCruiserIsonGlowParams(EngineGlow* glow);

const u32* BlockadeRunnerGlowBones(BlockadeRunnerGlow* glow);
WObject* BlockadeRunnerNew();
void BlockadeRunnerDeathSound(BlockadeRunner* ship, const HitInfo* hit);
void BlockadeRunnerUpdate(BlockadeRunner* ship);
void BlockadeRunnerDraw(BlockadeRunner* ship, s32 pass);
BlockadeRunner* BlockadeRunnerDelete(BlockadeRunner* ship, s16 how);
const GlowParams* BlockadeRunnerGlowParams(BlockadeRunnerGlow* glow);
SlaveGun* SlaveGunDelete(SlaveGun* gun, s16 how);
bool SlaveGunUpdate(SlaveGun* gun);                         // whether it turned: the ship's model has to be posed again
void SlaveGunFire(SlaveGun* turret, AiGun* gun);

const u32* RebelTransportGlowBones(CapitalGlow* glow);
void RebelTransportDeathSound(RebelTransport* ship, const HitInfo* hit);
void RebelTransportDraw(RebelTransport* ship, s32 pass);
bool RebelTransportX44(RebelTransport* ship, bool r4, bool on);     // on: mNoFade
RebelTransport* RebelTransportDelete(RebelTransport* ship, s16 how);
const GlowParams* RebelTransportGlowParams(CapitalGlow* glow);

const u32* CalamariCruiserGlowBones(CapitalGlow* glow);
void CalamariCruiserUpdateSound(CalamariCruiser* ship);
void CalamariCruiserUpdate(CalamariCruiser* ship);
void CalamariCruiserDeathSound(CalamariCruiser* ship, const HitInfo* hit);
void CalamariCruiserDraw(CalamariCruiser* ship, s32 pass);
void CalamariCruiserFire(CalamariCruiser* ship, AiGun* gun);
CalamariCruiser* CalamariCruiserDelete(CalamariCruiser* ship, s16 how);
const GlowParams* CalamariCruiserGlowParams(CapitalGlow* glow);

const u32* CalamariHeadquarterGlowBones(CapitalGlow* glow);
void CalamariHeadquarterUpdateSound(CalamariCruiser* ship);
void CalamariHeadquarterUpdate(CalamariCruiser* ship);
void CalamariHeadquarterDeathSound(CalamariCruiser* ship, const HitInfo* hit);
void CalamariHeadquarterDraw(CalamariCruiser* ship, s32 pass);
void CalamariHeadquarterFire(CalamariCruiser* ship, AiGun* gun);
CalamariCruiser* CalamariHeadquarterDelete(CalamariCruiser* ship, s16 how);
const GlowParams* CalamariHeadquarterGlowParams(CapitalGlow* glow);

const u32* ImperialTankerGlowBones(CapitalGlow* glow);
void ImperialTankerUpdate(ImperialTanker* ship);
void ImperialTankerUpdateAsleep(ImperialTanker* ship);
void ImperialTankerDeathSound(ImperialTanker* ship, const HitInfo* hit);
void ImperialTankerDraw(ImperialTanker* ship, s32 pass);
const GlowGroup* ImperialTankerGetGroups(ImperialTanker* ship, u32* count);     // of mLights
const u32* ImperialTankerGetBones(ImperialTanker* ship, u32 group);
ImperialTanker* ImperialTankerDelete(ImperialTanker* ship, s16 how);
const GlowParams* ImperialTankerGlowParams(CapitalGlow* glow);

// What all of them do first. side: 2 is the player's, 1 the enemies', a guess. model: null for the record's.
enum CapitalSetUpFlags { kCapitalShadow = 1 };
bool CapitalShipSetUp(CapitalShip* ship, const LevelObject* record, s32 side, u32 flags, const char* model);   // true

// For each: the memory, before the destructor, and the set-up from the level's record (true).
WObject* RebelCruiserNew();
void RebelCruiserDestroy(RebelCruiser* ship);
bool RebelCruiserInit(RebelCruiser* ship, const LevelObject* record);
WObject* RebelCruiserIsonNew();
void RebelCruiserIsonDestroy(RebelCruiser* ship);
bool RebelCruiserIsonInit(RebelCruiser* ship, const LevelObject* record);
bool BlockadeRunnerLoad();                                  // false
void BlockadeRunnerDestroy(BlockadeRunner* ship);
bool BlockadeRunnerInit(BlockadeRunner* ship, LevelBlockadeRunner* record);
bool SlaveGunLoad();                                        // false
SlaveGun* SlaveGunNew();
void SlaveGunDestroy(SlaveGun* gun);
bool SlaveGunInit(SlaveGun* gun, LevelBlockadeRunner* record, const BlockadeRunner* ship, s32 which, s32 variant,
                  const char* model);                       // false: it is gone
WObject* RebelTransportNew();
void RebelTransportDestroy(RebelTransport* ship);
bool RebelTransportInit(RebelTransport* ship, const LevelObject* record);
WObject* CalamariCruiserNew();
void CalamariCruiserDestroy(CalamariCruiser* ship);
bool CalamariCruiserInit(CalamariCruiser* ship, const LevelObject* record);
WObject* CalamariHeadquarterNew();
void CalamariHeadquarterDestroy(CalamariCruiser* ship);
bool CalamariHeadquarterInit(CalamariCruiser* ship, const LevelObject* record);
WObject* ImperialTankerNew();
void ImperialTankerDestroy(ImperialTanker* ship);
bool ImperialTankerInit(ImperialTanker* ship, const LevelObject* record);
const u32* ImperialTankerLightsBones(GlowLights* lights, u32 group);
const GlowGroup* ImperialTankerLightsGroups(GlowLights* lights, u32* count);
