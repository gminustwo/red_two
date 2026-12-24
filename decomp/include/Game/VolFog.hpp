#pragma once

#include "Game/ObjectRegistry.hpp"
#include "Game/Ai.hpp"
#include "Game/WObject.hpp"
#include "Sdk/GX.hpp"
#include "System/IndexList.hpp"
#include "types.h"

// A cloud that a craft can fly into (the game's name for the class: OBJVolFog). Its model is drawn into two small pictures of
// its depth, whose difference is how much fog lies in between; while the camera is inside, puffs come out of its middle.

struct FogPuff {
    Vec3 mPos;                      // in front of the camera
    Vec3 mWay;                      // +0x0C: 1 long
    f32 mDone;                      // +0x18: of the way
    f32 mLength;                    // +0x1C
    f32 mWidth;                     // +0x20: both grow with every frame
    f32 mHeight;
    f32 mAngle;                     // +0x28: radians
    f32 mAlpha;                     // +0x2C: of the way only, 0 to 1
    GXColor mColor;
};
CHECK_OFFSETOF(FogPuff, mAlpha, 0x2C);
CHECK_SIZEOF(FogPuff, 0x34);

struct FogPuffs {
    enum { kMostPuffs = 80 };

    IndexList* mUsed;
    FogPuff mPuffs[kMostPuffs];     // +0x04

    FogPuffs() : mUsed(IndexListNew(kMostPuffs)) {}
};
CHECK_SIZEOF(FogPuffs, 0x1044);

struct VolFogObject : AiObject {
    void AddKind(s32 kind) { WObjectAddKind(this, kind); }
    void Init(WObject* self, const LevelObject* record) { AiObjectInit(this, self, record); }
    void Close() { AiObjectDestroy(this); }
    void UpdateObject() { AiObjectUpdate(this); }
};
CHECK_SIZEOF(VolFogObject, 0x10C);

struct VolFog : AiMove, VolFogObject {
    enum { kWidth = 320, kHeight = 240, kNumPictures = 2 };

    FogPuffs mPuffs;                // +0x0128
    const u32* mFogTable;           // +0x116C: the whole object's own, see VolFogFace
    void* mPixels[kNumPictures];    // +0x1170
    GXTexObj mPictures[kNumPictures];           // +0x1178: the near sides, then the far ones
    Vec3 mRadii;                    // +0x11B8
    f32 mLargest;                   // +0x11C4: of them
    Vec3 mStretch;                  // +0x11C8
    GXColor mColor;                 // +0x11D4
    Mtx34 mToWorld;                 // +0x11D8
    Mtx34 mFromWorld;               // +0x1208
    f32 mNextPuff;                  // +0x1238: seconds
    f32 mSoundWait;                 // +0x123C
    u8 mInside;                     // +0x1240: the camera was, in the last frame
};
CHECK_OFFSETOF(VolFog, mFogTable, 0x116C);
CHECK_OFFSETOF(VolFog, mRadii, 0x11B8);
CHECK_SIZEOF(VolFog, 0x1244);

// The whole object as its own table sees it; the object part's table is in there too, from +0x08 on.
struct VolFogFace;
struct VolFogFaceTable {
    const TypeInfo* mType;
    s32 mOffset;
    u8 x08_[0x68];
    VolFog* (*Delete)(VolFogFace*, s16 how);    // +0x70
    void (*Destroy)(VolFogFace*);
    void (*Update)(VolFogFace*);                // +0x78
    void (*UpdateAsleep)(VolFogFace*);
    void (*Draw)(VolFogFace*, s32 pass);        // +0x80
};
CHECK_OFFSETOF(VolFogFaceTable, Delete, 0x70);
struct VolFogFace {
    u8 x0000_[0x116C];
    VolFogFaceTable* mTable;
    u8 x1170_[0xD4];

    void Delete(s16 how) { mTable->Delete(this, how); }
    void Update() { mTable->Update(this); }
};

void FogPuffInit(FogPuff* puff, const GXColor* color);
bool FogPuffUpdate(FogPuff* puff, f32 alpha);               // false at the end of its way
void FogPuffsSetUpDraw(GXTexObj* texture);
void FogPuffDraw(const FogPuff* puff);
void FogPuffsAdd(FogPuffs* puffs, const GXColor* color);
void FogPuffsUpdate(FogPuffs* puffs, f32 alpha);
void FogPuffsDraw(FogPuffs* puffs);
FogPuffs* FogPuffsInit(FogPuffs* puffs);                    // the constructor
FogPuffs* FogPuffsDelete(FogPuffs* puffs, s16 how);
void FogPuffsLoad();
void FogPuffsUnload();
VolFog* VolFogNew();
WObject* VolFogObjectDelete(WObject* object, s16 how);
bool VolFogInit(VolFog* fog, const LevelObject* record);
void VolFogDestroy(VolFog* fog);
VolFog* VolFogDelete(VolFog* fog, s16 how);
void VolFogUpdate(VolFog* fog);
void VolFogUpdateAsleep(VolFog* fog);
void VolFogDrawObjects(const Mtx34* fromWorld, const Vec3* pos, const Vec3* radii);
void VolFogFillScreen();
void VolFogSetUpDraw(VolFog* fog, const Mtx34* place, const Mtx34* fromWorld, u8 inside);
void VolFogDraw(VolFog* fog, s32 pass);
bool VolFogLoad();                                          // true
void VolFogUnload();
void VolFogReset();
void fn_7FC89838();                                         // nothing
