#pragma once

#include "Engine/ModelPackage.hpp"
#include "Game/Craft.hpp"
#include "Game/EngineGlow.hpp"
#include "Game/SimpleObjects.hpp"
#include "Game/Sounds.hpp"
#include "Game/Stats.hpp"
#include "Game/WObject.hpp"
#include "types.h"

// The star destroyers. The class names are the game's: OBJstarDestroyer flies and carries guns, a command deck
// (OBJsdComDeck) and shield generators (OBJsdShieldGen); OBJstarDestroyerDestroyed is one that already falls apart,
// with three places to bomb (OBJstarDestBombTarget).

struct StarDestroyerGlow : EngineGlow {     // the game's name: FXCraftGlowStarDestroyer
    u8 mKind;                       // +0x250: 0 for the four small engines, 1 for the three big ones
};
CHECK_OFFSETOF(StarDestroyerGlow, mKind, 0x250);
CHECK_SIZEOF(StarDestroyerGlow, 0x254);

struct ObjStarDestroyer : AiObject {
    enum { kNumParts = 4, kNumSystems = 8, kNumGuns = 41 };

    AiMove mMoving;                 // +0x10C
    ObjectId mParts[kNumParts];     // +0x128: three shield generators and the command deck; they move along with its bones
    ObjectId mSystems[kNumSystems]; // +0x138: ion cannons
    ObjectId mGuns[kNumGuns];       // +0x158: a guess
    u32 mLost[2];                   // +0x1FC: bits, of mSystems and then of mGuns
    StarDestroyerGlow mGlow;        // +0x204
    StarDestroyerGlow mSecondGlow;  // +0x458
    LoopSound mSound;               // +0x6AC
};
CHECK_OFFSETOF(ObjStarDestroyer, mGuns, 0x158);
CHECK_OFFSETOF(ObjStarDestroyer, mGlow, 0x204);
CHECK_OFFSETOF(ObjStarDestroyer, mSound, 0x6AC);

// What the level has for them; the parts are numbers of other level objects.
struct LevelStarDestroyer : LevelObject {
    u8 x80_[0x60];
    u32 mParts[ObjStarDestroyer::kNumParts];        // +0xE0: the shield generators first
    u32 mGuns;                      // +0xF0: all of them are made from this one
};
CHECK_OFFSETOF(LevelStarDestroyer, mParts, 0xE0);
struct LevelStarDestroyerDestroyed : LevelObject {
    u8 x80_[0x28];
    u32 mMoreParts;                 // +0xA8
    s32 mPlane;                     // +0xAC: AiSharedSetPlane's, -1 for none
};
CHECK_OFFSETOF(LevelStarDestroyerDestroyed, mPlane, 0xAC);

struct ObjSdShieldGen : ObjSimpleAi {
    s32 mWhich;                     // +0x140: 0 to 2; the last one doesn't burn
    LoopSound mSound;               // +0x144
};
CHECK_OFFSETOF(ObjSdShieldGen, mSound, 0x144);

struct ObjStarDestroyerDestroyed : AiObject {
    enum { kNumParts = 8, kNumMoreParts = 15, kNumTargets = 3 };

    ObjectId mParts[kNumParts];     // +0x10C: what is left of the systems and guns, a guess
    ObjectId mMoreParts[kNumMoreParts];     // +0x12C
    ObjectId mTargets[kNumTargets]; // +0x168: ObjStarDestBombTargets
    bool mDone;                     // +0x174: the targets are bombed
    s32 mPartsWait;                 // +0x178: updates until the parts that the progress says are gone go
};
CHECK_OFFSETOF(ObjStarDestroyerDestroyed, mMoreParts, 0x12C);
CHECK_OFFSETOF(ObjStarDestroyerDestroyed, mPartsWait, 0x178);

struct ObjStarDestBombTarget : AiObject {
    enum { kLastStage = 4, kStageHealth = 150 };

    ObjectId mShip;                 // +0x10C
    s32 mStage;                     // +0x110: 0 whole to 4 gone
    s32 mWhich;                     // +0x114: 0 to 2
};
CHECK_OFFSETOF(ObjStarDestBombTarget, mWhich, 0x114);

const u32* StarDestroyerGlowBones(StarDestroyerGlow* glow);
const GlowParams* StarDestroyerGlowParams(StarDestroyerGlow* glow);
ObjStarDestroyer* ObjStarDestroyerDelete(ObjStarDestroyer* ship, s16 how);
void ObjStarDestroyerUpdate(ObjStarDestroyer* ship);
void ObjStarDestroyerUpdateAsleep(ObjStarDestroyer* ship);
s32 ObjStarDestroyerDamage(ObjStarDestroyer* ship, const HitInfo* hit);     // -1, only what is on it can be destroyed
void ObjStarDestroyerBurnPlayer(ObjStarDestroyer* ship);                    // behind its big engines
bool ObjStarDestroyerX44(ObjStarDestroyer* ship);                           // true
s32 ObjStarDestroyerSceneCue(ObjStarDestroyer* ship, u32 r4, u32 cue, u32 value, f32 time);
void StarDestroyerPauseList(const ObjectId* objects, s32 count, bool pause);
void ObjStarDestroyerPauseParts(ObjStarDestroyer* ship);                    // as the ship itself is
void ObjStarDestroyerDraw(ObjStarDestroyer* ship, s32 pass);

ObjSdShieldGen* ObjSdShieldGenDelete(ObjSdShieldGen* shield, s16 how);
void ObjSdShieldGenDraw(ObjSdShieldGen* shield, s32 pass);
bool ObjSdShieldGenWreck(ObjSdShieldGen* shield, const HitInfo* hit);
void ObjSdShieldGenUpdate(ObjSdShieldGen* shield);
s32 ObjSdShieldGenDamage(ObjSdShieldGen* shield, HitInfo* hit);
bool ObjSdShieldGenStunned(ObjSdShieldGen* shield, HitInfo* hit);
void ObjSdShieldGenDeathSound(ObjSdShieldGen* shield, const HitInfo* hit);
ObjSimpleAi* ObjSdComDeckDelete(ObjSimpleAi* deck, s16 how);
void ObjSdComDeckDraw(ObjSimpleAi* deck, s32 pass);
bool ObjSdComDeckWreck(ObjSimpleAi* deck, const HitInfo* hit);
void ObjSdComDeckDeathSound(ObjSimpleAi* deck, const HitInfo* hit);

ObjStarDestroyerDestroyed* ObjStarDestroyerDestroyedDelete(ObjStarDestroyerDestroyed* ship, s16 how);
void ObjStarDestroyerDestroyedUpdate(ObjStarDestroyerDestroyed* ship);
void ObjStarDestroyerDestroyedUpdateAsleep(ObjStarDestroyerDestroyed* ship);
s32 ObjStarDestroyerDestroyedDamage(ObjStarDestroyerDestroyed* ship, const HitInfo* hit);   // -1
// Gives a bomb that hit one of its targets to the least damaged one, or to `target` itself once it is done.
s32 ObjStarDestroyerDestroyedPassHit(ObjStarDestroyerDestroyed* ship, HitInfo* hit, ObjectId target);
void ObjStarDestroyerDestroyedDraw(ObjStarDestroyerDestroyed* ship, s32 pass);

ObjStarDestBombTarget* ObjBombTargetDelete(ObjStarDestBombTarget* target, s16 how);
void ObjBombTargetUpdate(ObjStarDestBombTarget* target);
void ObjBombTargetDraw(ObjStarDestBombTarget* target, s32 pass);
s32 ObjBombTargetDamage(ObjStarDestBombTarget* target, HitInfo* hit);       // only bombs count
void ObjBombTargetSetStage(ObjStarDestBombTarget* target, s32 stage);
bool ObjBombTargetWreck(ObjStarDestBombTarget* target, const HitInfo* hit); // true: on to the next stage
void ObjBombTargetHitSound(ObjStarDestBombTarget* target, const HitInfo* hit);
void ObjBombTargetDeathSound(ObjStarDestBombTarget* target, const HitInfo* hit);
void ObjBombTargetHitEffect(ObjStarDestBombTarget* target, const HitInfo* hit);
void ObjBombTargetDeathEffect(ObjStarDestBombTarget* target, const HitInfo* hit);

// For each: the memory, before the destructor, and the set-up from the level's record (false: it is gone).
WObject* ObjStarDestroyerNew();
void ObjStarDestroyerDestroy(ObjStarDestroyer* ship);       // what is lost goes into the progress
bool ObjStarDestroyerInit(ObjStarDestroyer* ship, const LevelStarDestroyer* record);
bool ObjSdShieldGenLoad(LevelObject* record);               // false; the level doesn't make them by itself
WObject* ObjSdShieldGenNew();
void ObjSdShieldGenDestroy(ObjSdShieldGen* shield);
bool ObjSdShieldGenInit(ObjSdShieldGen* shield, const LevelObject* record);
bool ObjSdComDeckLoad(LevelObject* record);                 // false
WObject* ObjSdComDeckNew();
void ObjSdComDeckDestroy(ObjSimpleAi* deck);
bool ObjSdComDeckInit(ObjSimpleAi* deck, const LevelObject* record);
WObject* ObjStarDestroyerDestroyedNew();
void ObjStarDestroyerDestroyedDestroy(ObjStarDestroyerDestroyed* ship);
bool ObjStarDestroyerDestroyedInit(ObjStarDestroyerDestroyed* ship, LevelStarDestroyerDestroyed* record);
ObjStarDestBombTarget* ObjBombTargetNew();
void ObjBombTargetDestroy(ObjStarDestBombTarget* target);
bool ObjBombTargetInit(ObjStarDestBombTarget* target, const ObjStarDestroyerDestroyed* ship, s32 which);
