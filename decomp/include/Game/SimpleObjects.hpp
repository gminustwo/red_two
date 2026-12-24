#pragma once

#include "Engine/Vec.hpp"
#include "Game/Craft.hpp"
#include "Game/Stats.hpp"
#include "Game/WObject.hpp"
#include "types.h"

// Objects that stand still: a model, a place among the things rays can hit, and what happens when they are hit. The class
// names are the game's: OBJsimple can't be destroyed, OBJsimpleAI can, OBJdsObstacle, OBJdsDeflectorTower and OBJdsExhaust
// belong to the Death Star. Many buildings elsewhere are made from the first two.

struct ObjSimple : WObject {
    LevelObject* mRecord;           // +0xE0: what it was made from
    Mtx34 mMatrix;                  // +0xE4: mPlace as a matrix
    QuadItem* mRays;                // +0x114
    LevelObject* mMadeFrom;         // +0x118: mRecord again; what is made and deleted with the object goes by this one
};
CHECK_OFFSETOF(ObjSimple, mRays, 0x114);
CHECK_SIZEOF(ObjSimple, 0x11C);

// The functions its table has where WObjectTable has others.
struct ObjSimpleFace;
struct ObjSimpleFaceTable {
    const TypeInfo* mType;
    s32 mOffset;
    u8 x08_[0x4C];
    void (*HitSound)(ObjSimpleFace*, const HitInfo* hit);       // +0x54
    void (*HitEffect)(ObjSimpleFace*, const HitInfo* hit);
};
CHECK_OFFSETOF(ObjSimpleFaceTable, HitSound, 0x54);
struct ObjSimpleFace {
    u8 x00_[0x80];
    ObjSimpleFaceTable* mTable;
    u8 x84_[0x98];

    void HitSound(const HitInfo* hit) { mTable->HitSound(this, hit); }
    void HitEffect(const HitInfo* hit) { mTable->HitEffect(this, hit); }
};
CHECK_SIZEOF(ObjSimpleFace, sizeof(ObjSimple));

struct ObjSimpleAi : AiObject {
    Mtx34 mMatrix;                  // +0x10C
    u8 mWrecked;                    // +0x13C: it has the model of its ruin
    u8 x13d_[3];
};
CHECK_OFFSETOF(ObjSimpleAi, mWrecked, 0x13C);
CHECK_SIZEOF(ObjSimpleAi, 0x140);

struct ObjSimpleAiFace;
struct ObjSimpleAiFaceTable {
    const TypeInfo* mType;
    s32 mOffset;
    u8 x08_[0x60];
    bool (*Wreck)(ObjSimpleAiFace*, const HitInfo* hit);        // +0x68: its health is gone; true: it stays, as a ruin
    void (*HitSound)(ObjSimpleAiFace*, const HitInfo* hit);
    void (*DeathSound)(ObjSimpleAiFace*, const HitInfo* hit);   // +0x70
    void (*HitEffect)(ObjSimpleAiFace*, const HitInfo* hit);
    void (*DeathEffect)(ObjSimpleAiFace*, const HitInfo* hit);  // +0x78
};
CHECK_OFFSETOF(ObjSimpleAiFaceTable, DeathEffect, 0x78);
struct ObjSimpleAiFace {
    u8 x00_[0x80];
    ObjSimpleAiFaceTable* mTable;
    u8 x84_[0xBC];

    bool Wreck(const HitInfo* hit) { return mTable->Wreck(this, hit); }
    void HitSound(const HitInfo* hit) { mTable->HitSound(this, hit); }
    void DeathSound(const HitInfo* hit) { mTable->DeathSound(this, hit); }
    void HitEffect(const HitInfo* hit) { mTable->HitEffect(this, hit); }
    void DeathEffect(const HitInfo* hit) { mTable->DeathEffect(this, hit); }
};
CHECK_SIZEOF(ObjSimpleAiFace, sizeof(ObjSimpleAi));
#define AiFace(object) reinterpret_cast<ObjSimpleAiFace*>(object)

// The exhaust port. A torpedo that comes near enough is taken over, turned down and led into it.
struct ObjExhaust : ObjSimple {
    enum { kMost = 8 };

    ObjectId mCaught[kMost];        // +0x11C: the torpedoes it leads, kNoObject for none
    ObjectId mNear[kMost];          // +0x13C: all that are near
    Vec3 mLast[kMost];              // +0x15C: where those were
    f32 mTurned[kMost];             // +0x1BC: how far the caught ones follow it, 0 to 1
    f32 mCatchRange;                // +0x1DC
    f32 mCatchRangeAided;           // +0x1E0: the same with the targeting computer on
    f32 mNearRange;                 // +0x1E4
};
CHECK_OFFSETOF(ObjExhaust, mNear, 0x13C);
CHECK_OFFSETOF(ObjExhaust, mTurned, 0x1BC);
CHECK_SIZEOF(ObjExhaust, 0x1E8);

void ObjSimpleUpdate(ObjSimple* object);
void ObjSimpleDraw(ObjSimple* object, s32 pass);
void ObjSimplePlace(ObjSimple* object);                     // after it was moved
bool ObjSimpleX44(ObjSimple* object);                       // true
s32 ObjSimpleSceneCue(ObjSimple* object, u32 r4, u32 cue, u32 value, f32 time);
s32 ObjSimpleDamage(ObjSimple* object, const HitInfo* hit); // -1
void ObjSimpleHitSound(ObjSimple* object, const HitInfo* hit);
void ObjSimpleHitEffect(ObjSimple* object, const HitInfo* hit);
ObjSimple* ObjSimpleDelete(ObjSimple* object, s16 how);
WObject* ObjObstacleNew();
bool ObjObstacleInit(ObjSimple* obstacle, const LevelObject* record);
void ObjObstacleDestroy(ObjSimple* obstacle);
ObjSimple* ObjObstacleDelete(ObjSimple* object, s16 how);

// Both pairs are for the classes made from it, too. model: null for the record's. False if it isn't awake.
bool fn_7FD8B35C(ObjSimple* object, LevelObject* record, const char* model);
void fn_7FD8B2F0(ObjSimple* object);                        // before its destructor
// side: as in Ai.hpp, 0 leaves out what the record says about it. behaves: false for one that does nothing by itself.
bool fn_7FD8B4C4(ObjSimpleAi* object, const LevelObject* record, s32 side, bool behaves, const char* model);
void fn_7FD8B464(ObjSimpleAi* object);                      // before its destructor
void ObjSimpleAiUpdate(ObjSimpleAi* object);
void ObjSimpleAiPlace(ObjSimpleAi* object);
bool ObjSimpleAiX44(ObjSimpleAi* object);                   // true
s32 ObjSimpleAiSceneCue(ObjSimpleAi* object, u32 r4, u32 cue, u32 value, f32 time);
void ObjSimpleAiDraw(ObjSimpleAi* object, s32 pass);
s32 ObjSimpleAiDamage(ObjSimpleAi* object, HitInfo* hit);   // -> the health that is left, -1 for one that has none
// Gives it the model of its ruin; null for the one its own model's name leads to. False if there is none.
bool ObjSimpleAiRuin(ObjSimpleAi* object, const char* model);
bool ObjSimpleAiWreck(ObjSimpleAi* object, const HitInfo* hit);     // false: it goes away
void ObjSimpleAiHitSound(ObjSimpleAi* object, const HitInfo* hit);
void ObjSimpleAiDeathSound(ObjSimpleAi* object, const HitInfo* hit);
void ObjSimpleAiHitEffect(ObjSimpleAi* object, const HitInfo* hit);
void ObjSimpleAiDeathEffect(ObjSimpleAi* object, const HitInfo* hit);
ObjSimpleAi* ObjSimpleAiDelete(ObjSimpleAi* object, s16 how);

WObject* ObjTowerNew();
bool ObjTowerInit(WObject* object, LevelObject* record);
void ObjTowerDestroy(ObjSimpleAi* tower);
ObjSimpleAi* ObjTowerDelete(ObjSimpleAi* tower, s16 how);
void ObjTowerDraw(ObjSimpleAi* tower, s32 pass);
bool ObjTowerWreck(ObjSimpleAi* tower, const HitInfo* hit);
void ObjTowerDeathSound(ObjSimpleAi* tower, const HitInfo* hit);

WObject* ObjExhaustNew();
bool ObjExhaustInit(ObjExhaust* exhaust, const LevelObject* record);
void ObjExhaustDestroy(ObjExhaust* exhaust);
ObjExhaust* ObjExhaustDelete(ObjExhaust* exhaust, s16 how);
bool ObjExhaustGetPoint(ObjExhaust* exhaust, s32 which, Vec3* out);     // 10 above it
void ObjExhaustUpdate(ObjExhaust* exhaust);
bool ObjExhaustAddNear(ObjExhaust* exhaust, ObjectId torpedo);          // whether it was in the list already
bool ObjExhaustRemoveNear(ObjExhaust* exhaust, ObjectId torpedo);       // whether it was in the list
bool ObjExhaustCatch(ObjExhaust* exhaust, ObjectId torpedo);            // the same for the caught ones
bool ObjExhaustForget(ObjExhaust* exhaust, ObjectId torpedo);
void ObjExhaustHit(ObjExhaust* exhaust);                                // a torpedo went in
void ObjExhaustMissed(ObjExhaust* exhaust, const Vec3* where);          // one blew up there
void ObjExhaustDraw(ObjExhaust* exhaust, s32 pass);
s32 ObjExhaustFindPoint(ObjExhaust* exhaust, const Vec3* from, const Vec3* dir);        // 0
