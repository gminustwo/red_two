#pragma once

#include "Game/Craft.hpp"
#include "Game/WObject.hpp"
#include "types.h"

// A piece of the level that rides on another object: a model, and its place among the things rays can hit. The class name is
// the game's: OBJattached.
struct Attached : WObject {
    u32 mNumber;                    // +0xE0: of the level object that it is on
    ObjectId mParent;               // +0xE4: the object made from that, looked for until there is one
    QuadItem* mRays;                // +0xE8
    Placement mOffset;              // +0xEC: its place in the parent's own space
};
CHECK_OFFSETOF(Attached, mOffset, 0xEC);

WObject* AttachedNew();
bool AttachedInit(Attached* object, const LevelObject* record);     // true
void AttachedDestroy(Attached* object);
Attached* AttachedDelete(Attached* object, s16 how);
void AttachedUpdate(Attached* object);
void AttachedDraw(Attached* object, s32 pass);
void AttachedUpdateAsleep(Attached* object);
