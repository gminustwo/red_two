#pragma once

#include "Game/AiMoving.hpp"
#include "Game/SimpleObjects.hpp"
#include "Game/Sounds.hpp"
#include "types.h"

// Tatooine's buildings and what moves between them. The game's names for the classes: OBJtatooineBuildings, an OBJsimpleAI,
// and OBJtatooineMovingThing with OBJjabbasBarge, OBJtatooineBantha, OBJtatooineDewback, OBJtatooineSandcrawler,
// OBJtatooineR2D2 and OBJtatooineC3PO.

typedef AiMovingObject TatooineThing;

struct TatooineThingFace;
struct TatooineThingFaceTable {
    const TypeInfo* mType;
    s32 mOffset;
    u8 x08_[0x60];
    bool (*Wreck)(TatooineThingFace*, const HitInfo* hit);      // +0x68: its health is gone; true: it stays, none does
    void (*HitEffect)(TatooineThingFace*, const HitInfo* hit);
    void (*HitSound)(TatooineThingFace*, const HitInfo* hit);   // +0x70
    void (*DeathSound)(TatooineThingFace*, const HitInfo* hit);
};
CHECK_OFFSETOF(TatooineThingFaceTable, DeathSound, 0x74);
struct TatooineThingFace {
    u8 x00_[0x80];
    TatooineThingFaceTable* mTable;
    u8 x84_[0xA4];

    bool Wreck(const HitInfo* hit) { return mTable->Wreck(this, hit); }
    void HitEffect(const HitInfo* hit) { mTable->HitEffect(this, hit); }
    void HitSound(const HitInfo* hit) { mTable->HitSound(this, hit); }
    void DeathSound(const HitInfo* hit) { mTable->DeathSound(this, hit); }
};
CHECK_SIZEOF(TatooineThingFace, sizeof(TatooineThing));

struct TatooineLoudThing : TatooineThing {      // the barge and the bantha
    LoopSound mSound;               // +0x128
};
CHECK_OFFSETOF(TatooineLoudThing, mSound, 0x128);
struct TatooineSandcrawler : TatooineThing {
    EngineSound mEngine;            // +0x128
};
CHECK_OFFSETOF(TatooineSandcrawler, mEngine, 0x128);

WObject* TatooineBuildingsNew();
void TatooineBuildingsDestroy(ObjSimpleAi* building);
bool TatooineBuildingsInit(ObjSimpleAi* building, LevelObject* record);     // false: it isn't awake
ObjSimpleAi* TatooineBuildingsDelete(ObjSimpleAi* building, s16 how);
void TatooineBuildingsDraw(ObjSimpleAi* building, s32 pass);
bool TatooineBuildingsWreck(ObjSimpleAi* building, const HitInfo* hit);     // false
void TatooineBuildingsDeathSound(ObjSimpleAi* building, const HitInfo* hit);

bool TatooineThingInit(TatooineThing* thing, LevelObject* record, s32 side);     // side: as in Ai.hpp; true
void TatooineThingUpdate(TatooineThing* thing);
void TatooineThingDraw(TatooineThing* thing, s32 pass);
s32 TatooineThingDamage(TatooineThing* thing, HitInfo* hit);    // -> the health that is left, -1 for one that has none
bool TatooineThingWreck(TatooineThing* thing, const HitInfo* hit);          // false
void TatooineThingHitEffect(TatooineThing* thing, const HitInfo* hit);
void TatooineThingHitSound(TatooineThing* thing, const HitInfo* hit);
void TatooineThingDeathSound(TatooineThing* thing, const HitInfo* hit);     // nothing
TatooineThing* TatooineThingDelete(TatooineThing* thing, s16 how);

WObject* TatooineBargeNew();
void TatooineBargeDestroy(TatooineLoudThing* thing);
bool TatooineBargeInit(TatooineLoudThing* thing, LevelObject* record);
TatooineThing* TatooineBargeDelete(TatooineThing* thing, s16 how);
void TatooineBargeDeathSound(TatooineThing* thing, const HitInfo* hit);
void TatooineBargeUpdate(TatooineLoudThing* thing);
WObject* TatooineBanthaNew();
void TatooineBanthaDestroy(TatooineLoudThing* thing);
bool TatooineBanthaInit(TatooineLoudThing* thing, LevelObject* record);
TatooineThing* TatooineBanthaDelete(TatooineThing* thing, s16 how);
void TatooineBanthaUpdate(TatooineLoudThing* thing);
WObject* TatooineDewbackNew();
void TatooineDewbackDestroy(TatooineThing* thing);
bool TatooineDewbackInit(TatooineThing* thing, LevelObject* record);
TatooineThing* TatooineDewbackDelete(TatooineThing* thing, s16 how);
WObject* TatooineSandcrawlerNew();
void TatooineSandcrawlerDestroy(TatooineSandcrawler* thing);
bool TatooineSandcrawlerInit(TatooineSandcrawler* thing, LevelObject* record);
TatooineThing* TatooineSandcrawlerDelete(TatooineThing* thing, s16 how);
void TatooineSandcrawlerUpdate(TatooineSandcrawler* thing);
void TatooineSandcrawlerDeathSound(TatooineThing* thing, const HitInfo* hit);
WObject* TatooineR2D2New();
void TatooineR2D2Destroy(TatooineThing* thing);
bool TatooineR2D2Init(TatooineThing* thing, LevelObject* record);
TatooineThing* TatooineR2D2Delete(TatooineThing* thing, s16 how);
WObject* TatooineC3PONew();
void TatooineC3PODestroy(TatooineThing* thing);
bool TatooineC3POInit(TatooineThing* thing, LevelObject* record);
TatooineThing* TatooineC3PODelete(TatooineThing* thing, s16 how);
