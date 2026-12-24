#pragma once

#include "Game/Craft.hpp"
#include "Game/WObject.hpp"
#include "types.h"

// (0x7FD83C70 to 0x7FD844FB) The pilots who listen in the briefing room, 16 of them and of four kinds. The class names,
// OBJPilot, DATAPilot, AsianPilot, BlackPilot, WhitePilot and SullustanPilot, are the game's.

struct ObjPilot : WObject {
    AnimRange mAnim;                // +0xE0
    f32 mTime;                      // +0xEC: frames
    s32 mBone;                      // +0xF0: decides whether it is in view
};
CHECK_SIZEOF(ObjPilot, 0xF4);

// A kind of pilot
struct PilotInfo {
    const char* mModel;
    u32 mNumAnims;
    const char** mAnims;            // one for each seat
    s32 mBone;
};

struct DataPilot;
struct DataPilotTable {
    const TypeInfo* mType;
    s32 mOffset;
    const PilotInfo* (*GetInfo)(DataPilot*);
};
struct DataPilot {
    enum { kMostAnims = 16 };

    ModelAnim* mAnims[kMostAnims];
    DataPilotTable* mTable;         // +0x40
};
CHECK_SIZEOF(DataPilot, 0x44);

enum { kNumBriefingPilots = 16 };

ObjPilot* BriefingPilotNew();
bool BriefingPilotInit(ObjPilot* pilot, const char* model, ModelAnim* anim, s32 bone);
void BriefingPilotDestroy(ObjPilot* pilot);
ObjPilot* BriefingPilotDelete(ObjPilot* pilot, s16 how);
void BriefingPilotUpdate(ObjPilot* pilot);
void BriefingPilotDraw(ObjPilot* pilot, s32 pass);
void BriefingPilotsLoad();          // finds the animations of all kinds
void BriefingPilotsMake();          // 16, the kinds in turn from any of them on
void BriefingPilotsDelete();
