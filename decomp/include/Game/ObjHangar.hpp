#pragma once

#include "Game/ObjectRegistry.hpp"
#include "Game/WObject.hpp"
#include "types.h"

// The hangar itself, OBJhangar in the game's type information: the room, and what the button does at a craft. The craft
// tell it when the pilot comes near them (HangarSetNear).

// The level object (kObjHangar).
struct LevelHangar {
    u8 x00_[0x50];
    s32 mKind;                      // +0x50: a HangarKind
};

struct QuadItem;
struct ModelDrawPart;
struct ObjHangar : WObject {
    s32 mKind;                      // +0xE0: a HangarKind
    ObjectId mNear;                 // +0xE4: the craft the pilot stands at
    s32 mNearCraft;                 // +0xE8: which HangarCraft that is, -1 for none
    bool mLocked;                   // +0xEC: it can't be flown in the mission
    QuadItem* mRays;                // +0xF0: its place in the tree of objects that can be hit
};
CHECK_OFFSETOF(ObjHangar, mLocked, 0xEC);
CHECK_SIZEOF(ObjHangar, 0xF4);

extern ObjectId gHangarPilot;       // the pilot who walks around; set by his object
extern ObjectId lbl_800957A8;       // the hangar again, for the pilot, whose file has it

WObject* HangarNew();
void HangarDestroy(ObjHangar* hangar);
ObjHangar* HangarDelete(ObjHangar* hangar, s16 how);
bool HangarInit(ObjHangar* hangar, LevelObject* record);
void HangarUpdateObject(ObjHangar* hangar);
void HangarDrawObject(ObjHangar* hangar, s32 pass);
void HangarCallback(void* hangar, ModelDrawPart* part);         // for its materials
bool HangarHidePart(ObjHangar* hangar, ModelDrawPart* part);
void HangarSetNear(ObjHangar* hangar, s32 craft, ObjectId object, bool locked, s32 scene);     // craft -1: he went away
bool HangarX44(ObjHangar* hangar);
