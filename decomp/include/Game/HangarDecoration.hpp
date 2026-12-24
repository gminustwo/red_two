#pragma once

#include "Game/Craft.hpp"
#include "Game/WObject.hpp"
#include "types.h"

// Things that stand around in the hangar, some of them only with a certain craft or without it. The class name,
// OBJhangarDecoration, is the game's.

// The level object of one (kObjHangarDecoration). Each condition names a craft by the two numbers in LevelHangarCraft.
struct LevelHangarDecoration {
    enum When {
        kAlways,
        kWith,                      // only when it is there
        kWithout
    };

    u8 x00_[0x50];
    u32 mWhenThere;                 // +0x50: a When
    u32 mThere;                     // +0x54
    s32 mThereNumber;               // +0x58
    u32 mWhenUsable;                // +0x5C: a When: whether the craft may be flown in the mission
    u32 mUsable;                    // +0x60
    s32 mUsableNumber;              // +0x64
};
CHECK_SIZEOF(LevelHangarDecoration, 0x68);

struct QuadItem;
struct ObjHangarDecoration : WObject {
    LevelObject* mRecord;           // +0xE0: what it was made from, a LevelHangarDecoration
    QuadItem* mRays;                // +0xE4: its place in the tree of objects that can be hit
};
CHECK_SIZEOF(ObjHangarDecoration, 0xE8);

WObject* HangarDecorationNew();
void HangarDecorationDestroy(ObjHangarDecoration* object);
ObjHangarDecoration* HangarDecorationDelete(ObjHangarDecoration* object, s16 how);
bool HangarDecorationFitsCraft(ObjHangarDecoration* object);        // both conditions decide whether it stays
bool HangarDecorationFitsUsable(ObjHangarDecoration* object);
bool HangarDecorationInit(ObjHangarDecoration* object, LevelObject* record);
void HangarDecorationUpdate(ObjHangarDecoration* object);
void HangarDecorationDraw(ObjHangarDecoration* object, s32 pass);
bool HangarDecorationX44(ObjHangarDecoration* object);
