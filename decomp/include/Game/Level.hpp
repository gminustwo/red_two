#pragma once

#include "Engine/Vec.hpp"
#include "Game/Craft.hpp"
#include "Game/WObject.hpp"
#include "types.h"

// The level: the file "dat" with everything that stands in it, and what becomes of its level objects while the mission
// runs. A level object waits in the list of pending ones until its flag and its counter let it appear. The object made
// from it is awake while it is near the camera, and asleep, just a place, when it is not.

// Names a flag or a counter of the mission: the number in the low half, the type above it. As in Game/AreaTrigger.hpp.
typedef u32 StateRef;

// Lists of what is in the file.
struct LevelPlace {
    u8 x00_[0xC];
    const char* mName;      // +0x0C: distances from here, like all the names, until LevelDataLoad
    Vec3 mPos;              // +0x10
};
struct LevelRoute {
    u8 x00_[0xC];
    const char* mName;      // +0x0C
    u8 x10_[0x14];
    u8* x24_;               // two more distances
    s32 x28_;               // how many are at x2c_, probably
    u8* x2c_;
    s32 x30_;               // set to 0xFFFF
};
struct LevelNamed {
    u8 x00_[0xC];
    const char* mName;      // +0x0C
};
struct LevelNamed2 {
    u8 x00_[0xC];
    const char* mName;      // +0x0C
    u8 x10_[0xC];
    u8* x1c_;
    u8 x20_[4];
    u8* x24_;
};

// The file. All pointers are distances until LevelDataLoad: the lists' from the start of the file, their entries' from
// the start of the list. Only mObjects' entries count from the start of the file too.
struct LevelData {
    u32 mNumSpawns;
    LevelObject** mSpawns;  // +0x04: the ones that make objects
    u8 x08_[8];
    u32 mNumPlaces;
    LevelPlace** mPlaces;   // +0x14
    u32 mNumRoutes;
    LevelRoute** mRoutes;   // +0x1C
    u8 x20_[0x10];
    u32 x30_;
    LevelNamed** x34_;
    u32 x38_;
    LevelNamed** x3c_;
    u32 x40_;
    LevelNamed2** x44_;
    u8 x48_[8];
    u32 mNumObjects;
    LevelObject** mObjects; // +0x54: everything by its number, from 1
    u32 x58_;
    u8* x5c_;
    u32 x60_;
    LevelObject** x64_;     // level objects or null; the distances of those that aren't follow the list, from there
    u8* x68_;
    u32 mNumFlagNames;
    char** mFlagNames;      // +0x70
    u32 mNumCounterNames;
    char** mCounterNames;   // +0x78
};
CHECK_OFFSETOF(LevelData, mRoutes, 0x1C);
CHECK_OFFSETOF(LevelData, mObjects, 0x54);
CHECK_SIZEOF(LevelData, 0x7C);

// The lists' heads are nodes too. In both kinds the last list holds the free nodes.
struct AwakeNode {
    AwakeNode* mPrev;
    AwakeNode* mNext;
    ObjectId mObject;       // +0x08
    f32 mRangeSq;           // +0x0C: how far it may be from the camera, on top of the view distance; may be negative
};
struct AsleepNode {
    AsleepNode* mPrev;
    AsleepNode* mNext;
    LevelObject* mObject;   // +0x08
    Vec3 mPos;              // +0x0C
    f32 mRangeSq;           // +0x18
};
CHECK_SIZEOF(AsleepNode, 0x1C);

struct LevelNodes {
    enum { kNumLists = 4, kFree = kNumLists };

    AwakeNode mAwake[kNumLists + 1];
    s32 mNumAwake[kNumLists + 1];           // +0x050
    AsleepNode mAsleep[kNumLists + 1];      // +0x064: the first has the nearest ones, the others take turns
    s32 mNumAsleep[kNumLists + 1];          // +0x0F0
    AwakeNode* mAwakeNodes;                 // +0x104: where the nodes are
    AsleepNode* mAsleepNodes;
    f32 mRangeSq;                           // +0x10C: the view distance and 500, both squared
    LevelInstance* mInstances;              // +0x110
    LevelInstance* mFreeInstances;
};
CHECK_OFFSETOF(LevelNodes, mAsleep, 0x64);
CHECK_SIZEOF(LevelNodes, 0x118);

// What one mission leaves for another: flags and counters with the names the level's data gives them.
struct LevelVar {
    enum { kFree = 0, kFlag = 1, kCounter = 2 };
    enum { kNumVars = 64 };

    char mName[0x40];
    u8 mKind;               // +0x40
    u8 mFlag;
    s32 mValue;             // +0x44
};
CHECK_SIZEOF(LevelVar, 0x48);

struct Level {
    LevelData* mData;
    f32 mMinX;              // +0x04: around all level objects, in whole cells of 4
    f32 mMinZ;
    f32 mMaxX;
    f32 mMaxZ;
    s32 mCellsX;            // +0x14
    s32 mCellsZ;
    u8 x1c_[0x28];
};
CHECK_SIZEOF(Level, 0x44);

// Parts of a level object's record; where they are depends on its kind.
struct LevelHealth {
    s32 x00_;               // unless 0, no object is made
    StateRef mFlag;         // +0x04: this flag has to be set
    StateRef mCounter;      // +0x08: and this counter has to be
    s32 mLeast;             // +0x0C: at least this
    s32 mFull;              // +0x10
    s32 mRandom;            // +0x14: up to this on top of it
    u32 mDeathScript;       // +0x18: the scripts are distances from the start of the level object, 0 for none
    s32 mIonShield;         // +0x1C
    u32 mStunScript;        // +0x20: when an ion cannon has taken the shield
    f32 mStunTime;          // +0x24
    u32 mRecoverScript;     // +0x28
};
CHECK_SIZEOF(LevelHealth, 0x2C);
struct LevelMovement;       // these two are in Game/AiMover.hpp
struct LevelSpeed;
struct LevelSight;          // Game/Ai.hpp

// A level object of the kind kObjGroup: it makes one of a few level objects at a time.
struct LevelGroup {
    enum { kNumObjects = 5 };

    u8 x00_[0x24];
    u32 mUsed;              // +0x24: a bit for each object there is
    u8 x28_[4];
    u32 mScript;            // +0x2C: distance from here to a script, 0 for none
    StateRef mCounter;      // +0x30: counts the objects made
    u32 mObjects[kNumObjects];      // +0x34: their numbers
};
CHECK_OFFSETOF(LevelGroup, mObjects, 0x34);

// A pending level object, by number in a list.
struct PendingNode {
    u16 mPrev;
    u16 mNext;
    LevelObject* mObject;
};
enum { kNoPending = 0xFFFF };

struct PendingGrid {        // one cell with nothing in it: nothing here uses it
    u16 x00_;
    u16 mSize;
    f32 x04_[5];
    u16 mCells[2];          // +0x18: mSize * mSize pairs
};
CHECK_SIZEOF(PendingGrid, 0x1C);

extern Level gLevel;
extern LevelNodes gNodes;
extern LevelVar gVars[LevelVar::kNumVars];

s32 LevelDataLoad(s32 mission);
void LevelDataUnload();
void LevelUpdate();                                         // each frame: makes the objects whose time has come

LevelObject* LevelObjectByNumber(u16 number);               // null if there is none
LevelObject* LevelObjectByName(const char* name);
u32 LevelNextOfKind(u16 kind, u32 after);                   // -> a number, 0xFFFF if there are no more
s32 LevelObjectHealth(const LevelObject* object);           // full health, or -1
void LevelObjectDisable(LevelObject* object, bool disable);
bool LevelObjectMayAppear(const LevelObject* object);       // whether its flag and its counter allow it
ObjectId LevelObjectSpawn(LevelObject* object);             // makes the object now

void LevelPendingInit();
void LevelPendingFree();
void LevelNodesInit();
void LevelNodesFree();
bool LevelObjectAwake(LevelObject* object, WObject* made, f32 range);       // false: it was too far away and is gone
bool LevelObjectSleep(LevelObject* object, WObject* made, const Placement* place);      // made, place may be null
void LevelCheckAwake();                                     // a quarter of the awake objects
void LevelCheckAsleep();                                    // the near sleeping ones and a third of the others
void LevelNearAll();                                        // all sleeping ones count as near ones

void LevelObjectAddInstance(LevelObject* object, ObjectId made);
void LevelObjectRemoveInstance(LevelObject* object, ObjectId made);
extern u32 lbl_7FDE8294[4];         // the mission's flags
extern s32 lbl_7FDE82A4[128];       // and its counters

// The number of a flag or a counter, -1 for none.
static inline s32 StateNumber(StateRef ref) {
    const u16 number = ref;
    if (number == 0 || number == 0xFFFF) return -1;
    if ((ref >> 16 & 0xFF) == 0) return number - 1;
    return number;
}

static inline bool TestFlag(s32 number) {
    if (number > 0 && number < 0x80) return (lbl_7FDE8294[number >> 5 & 3] & 1 << (number & 31)) != 0;
    return false;
}

ObjectId LevelObjectFirst(const LevelObject* object, LevelInstance** next);     // made from it, or -1; next may be null
ObjectId LevelObjectNext(LevelInstance** next);

void LevelVarsClear();
void LevelSetFlag(s32 name, bool flag);                     // names are numbers from 1
bool LevelGetFlag(s32 name, bool* flag);                    // false if no mission set it
void LevelSetCounter(s32 name, s32 value);
bool LevelGetCounter(s32 name, s32* value);

LevelMovement* LevelObjectMovement(const LevelObject* object);      // null for kinds that don't have it
LevelHealth* LevelObjectHealthPart(const LevelObject* object);
LevelSpeed* LevelObjectSpeed(const LevelObject* object);
LevelSight* LevelObjectSight(const LevelObject* object);
void* fn_7FC21BF8(const LevelObject* record);               // the second LevelSight of a few kinds
void* fn_7FC21C18(const LevelObject* record);               // its LevelBehavior (Game/Ai.hpp)

bool LevelLoadKind(LevelObject* object);                    // what a kind of object needs, once; -> true
void LevelUnloadKinds();
void LevelResetKinds(s32 mission);
void LevelUnloadAllKinds();

void LevelGroupInit(LevelGroup* group);
bool LevelGroupSpawn(LevelGroup* group, s32 which);         // -1 for a random one
void* LevelFindAnimation(const char* model, u32* size);     // the resource with "_an" behind the model's name
