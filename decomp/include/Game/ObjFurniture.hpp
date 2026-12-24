#pragma once

#include "Game/Craft.hpp"
#include "Game/WObject.hpp"
#include "types.h"

// (0x7FD862CC to 0x7FD86C77) The briefing room itself: four quarters of the wall, which unfold when the room opens, the
// middle and the table, whose light flickers on after a while. The class name OBJFurniture is the game's.

enum FurnitureKind {                // from 0 to 3 a quarter of the wall
    kFurnitureTableDark = -3,
    kFurnitureTableLit,
    kFurnitureAlways
};

struct ObjFurniture : WObject {
    s32 mKind;                      // +0xE0
    AnimRange mAnim;
    f32 mTime;                      // +0xF0: frames
    f32 mWait;                      // +0xF4: seconds before the animation starts
};
CHECK_SIZEOF(ObjFurniture, 0xF8);

struct FurnitureTimer {             // on for some seconds
    bool mOn;
    f32 mTime;
};

void FurnitureDestroy(ObjFurniture* furniture);
ObjFurniture* FurnitureDelete(ObjFurniture* furniture, s16 how);
void FurnitureUpdate(ObjFurniture* furniture);
void FurnitureDraw(ObjFurniture* furniture, s32 pass);
void FurnitureLoad();                 // finds the animation of the wall
void FurnitureMakeAll();                 // makes the furniture
void FurnitureDeleteAll();                 // and deletes it
void FurnitureUpdateLight();                 // the timer of the table's light, each frame
void FurnitureTimerStart(FurnitureTimer* timer);
void FurnitureTimerUpdate(FurnitureTimer* timer);
