#pragma once

#include "Engine/Vec.hpp"
#include "Game/SimpleObjects.hpp"
#include "Game/WObject.hpp"
#include "types.h"

// The upgrades for the craft that lie around in the missions (OBJtechUpgrade): sparks run over them, and they shrink when
// they are taken.
struct ObjTechUpgrade : ObjSimple {
    enum { kNumLayers = 5 };

    AiMove mMove;                   // +0x11C
    f32 mTaken;                     // +0x138: 1 to 0 while it goes away; 0 before
    Vec3 mAngles[kNumLayers];       // +0x13C: these four as in IonSparks
    Vec3 mSpeeds[kNumLayers];       // +0x178
    f32 mScaleX;                    // +0x1B4
    f32 mScaleY;
};
CHECK_OFFSETOF(ObjTechUpgrade, mTaken, 0x138);
CHECK_SIZEOF(ObjTechUpgrade, 0x1BC);

WObject* ObjTechUpgradeNew();
void ObjTechUpgradeDestroy(ObjTechUpgrade* upgrade);
bool ObjTechUpgradeInit(WObject* object, LevelObject* record);
ObjTechUpgrade* ObjTechUpgradeDelete(ObjTechUpgrade* upgrade, s16 how);
void ObjTechUpgradeUpdate(ObjTechUpgrade* upgrade);
void ObjTechUpgradeTake(ObjTechUpgrade* upgrade);           // ScriptActions: the player has it now
void ObjTechUpgradeDraw(ObjTechUpgrade* upgrade, s32 pass);
