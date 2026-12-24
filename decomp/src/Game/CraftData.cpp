#include "Game/AWing.hpp"
#include "Game/BWing.hpp"
#include "Game/CloudCar.hpp"
#include "Game/CraftNumbers.hpp"
#include "Game/CraftParts.hpp"
#include "Game/Falcon.hpp"
#include "Game/FalconGun.hpp"
#include "Game/Nsf.hpp"
#include "Game/Rudi.hpp"
#include "Game/Shuttle.hpp"
#include "Game/Skyhopper.hpp"
#include "Game/Slave.hpp"
#include "Game/Snowspeeder.hpp"
#include "Game/Vader.hpp"
#include "Game/XWing.hpp"
#include "Game/YWing.hpp"
#include "System/Heap.hpp"
#include "System/Runtime.hpp"
#include "System/Str.hpp"

extern const u32 lbl_7FDBE36C[];    // the data's table of virtual functions

CraftDataList gCraftData;
DestructorEntry gCraftDataDtor;

extern const char* kDefaultName;        // "box", the model

CraftData::CraftData() {
#ifndef __MWERKS__          // that one does it by itself
    SetTable(this, 0, lbl_7FDBE36C);
#endif
    CraftDataLoad(this);
}

// The compiler's form of a destructor: kind says whether to free the memory as well.
CraftData* fn_7FC2F1AC(CraftData* data, s16 kind) {
    if (data) {
        SetTable(data, 0, lbl_7FDBE36C);
        if (kind > 0) MemDelete(data);
    }
    return data;
}

static inline void SetBolts(CraftData* data, u32 weak, u32 weakMore, u32 strong, u32 strongMore) {
    data->mBolts[0][0] = weak;
    data->mBolts[0][1] = weakMore;
    data->mBolts[1][0] = strong;
    data->mBolts[1][1] = strongMore;
}

// What every craft starts with; its own class changes most of it.
void CraftDataLoad(CraftData* data) {
    data->mScale = 0.9f;
    data->mSide = kSideRebels;
    SetMinSpeed(data, Scaled(0.0f) * GetScale(data));
    data->mMaxSpeed = Scaled(0.0f) * GetScale(data);
    data->mBoostSpeed = Scaled(0.0f) * GetScale(data);
    data->x018_ = 0.0f;
    data->x01c_ = 0.0f;
    data->x020_ = 0.0f;
    data->x024_ = 0.0f;
    data->x028_ = 0.0f;
    data->x02c_ = 0.0f;
    data->x034_ = 0.0f;
    data->x038_ = 0.0f;
    data->x03c_ = 0.0f;
    data->x044_ = 0.0f;
    data->x048_ = 0.0f;
    data->x04c_ = 0.0f;
    data->x05c_ = 1.6f;
    data->x060_ = 1.75f;
    data->x0f4_ = 100.0f;
    data->x0f8_ = 100.0f;
    data->x0fc_ = 0;
    data->x0fd_ = false;
    data->x104_ = 10.0f;
    data->x064_ = 0.6f;
    data->x068_ = 0.65f;
    data->x06c_ = 1.9f;
    data->x070_ = 0.6f;
    data->x074_ = 0.7f;
    data->x078_ = 0.75f;
    data->mAboveGround = false;
    data->x084_ = 9.0f;
    data->x088_ = 18.0f;
    data->x08c_ = 65.0f;
    data->x090_ = 20.0f;
    data->x094_ = 20.0f;
    data->x098_ = -20.0f;
    data->x09c_ = 120.0f;
    data->x0a0_ = 20.0f;
    data->x0a4_ = 50.0f;
    data->x0a8_ = 3.0f;
    data->x0ac_ = 0.0f;
    data->x0b0_ = 4.0f;
    data->x0b4_ = 0.0f;
    data->x0b8_ = 3.0f;
    data->x0bc_ = 20.0f;
    data->x0c0_ = 1.0f;
    data->x0c4_ = 2.0f;
    data->mLaserPause = 0.2f;
    data->mLaserWait = 0.1f;
    SetBolts(data, 10, 15, 20, 30);
    data->mBoltTime = 400.0f;
    data->mBoltLength = 0.4f;
    data->mBoltWidth = 40.0f;
    data->x134_ = 0.0f;
    data->x138_ = 0.0f;
    data->x170_ = 1;
    data->mMissileCount[0] = -1;
    data->mMissileCount[1] = -1;
    data->mMissileCount[2] = -1;
    data->mMissileCount[3] = -1;
    StrCopyN(data->mName, kDefaultName, sizeof(data->mName));
    data->mName[31] = 0;
    data->x1cc_ = 1;
    data->x1d0_ = 3;
    data->x1d4_ = 10.96875f;
    data->x1d8_ = -25.0f;
    data->x1dc_ = 20.0f;
    data->x1e0_ = -75.0f;
    data->x1e4_ = 75.0f;
    data->x1e8_ = 100.0f;
    data->x1ec_ = 100.0f;
    data->x050_ = 1.15f;
    data->x054_ = 1.15f;
    data->x058_ = 1.15f;
    data->x030_ = 60.0f;
    data->x040_ = 45.0f;
    data->x07c_ = 1000.0f;
    data->x0c8_ = 0.75f;
    data->x0cc_ = 60.0f;
    data->x0d0_ = 0.05f;
    data->x0d4_ = 2.0f;
    data->x0d8_ = 75.0f;
    data->x0dc_ = 0.05f;
    data->x0e0_ = 0.0f;
    data->x0e4_ = 1;
    data->x0e8_ = 100.0f;
    data->x0ec_ = 15.0f;
    data->mTurnRate = 3.0f;
    data->x208_ = 0.85f;
    data->x20c_ = 0.85f;
    data->x108_ = 15.0f;
    data->x10c_ = 310.0f;
    data->mChaserFindRange = 110.0f;
    data->mChaserKeepRange = 210.0f;
    data->mChaserFindAngle = 60.0f;
    data->mChaserKeepAngle = 60.0f;
    data->mChaserMinTime = 0.5f;
    data->mChaserStayTime = 2.0f;
    data->x100_ = 0.25f;
}

CraftDataList* fn_7FC2F4D4(CraftDataList* list, s16 kind) {
    if (list) {
        CraftDataListClear(list);
        if (kind > 0) MemDelete(list);
    }
    return list;
}

void CraftDataListFill(CraftDataList* list, u32 count) {
    if (list->mData) CraftDataListClear(list);
    list->mData = static_cast<CraftData**>(MemNewArray(count * sizeof(CraftData*)));
    for (u32 i = 0; i < count; i++) list->mData[i] = nullptr;
    list->mData[kCraftXWing] = new XWingData;
    list->mData[kCraftBWing] = new BWingData;
    list->mData[kCraftAWing] = new AWingData;
    list->mData[kCraftCloudCar] = new CloudCarData;
    list->mData[kCraftSnowspeeder] = new SnowspeederData;
    list->mData[kCraftYWing] = new YWingData;
    list->mData[kCraftFalcon] = new FalconData;
    list->mData[kCraftFalconGun] = new FalconGunData;
    list->mData[kCraftTie] = new TieData;
    list->mData[kCraftVader] = new VaderData;
    list->mData[kCraftSkyhopper] = new SkyhopperData;
    list->mData[kCraftShuttle] = new ShuttleData;
    list->mData[kCraftSlave] = new SlaveData;
    list->mData[kCraftNsf] = new NsfData;
    list->mData[kCraftRudi] = new RudiData;
    for (u32 i = 0; i < count; i++) {
        if (!list->mData[i]) list->mData[i] = new CraftData;
    }
    list->mCount = count;
}

static inline void Delete(CraftData* data) {
    if (data) data->Delete(1);
}

void CraftDataListClear(CraftDataList* list) {
    for (u32 i = 0; i < list->mCount; i++) {
        if (list->mData[i]) Delete(list->mData[i]);
    }
    MemDeleteArray(list->mData);
    list->mData = nullptr;
    list->mCount = 0;
}

static inline CraftDataList* Construct(CraftDataList* list) {
    list->mData = nullptr;
    list->mCount = 0;
    return list;
}

// Made by the compiler: constructs the global object and registers its destructor.
void CraftDataStaticInit() {
    fn_8004D65C(Construct(&gCraftData), reinterpret_cast<void*>(fn_7FC2F4D4), &gCraftDataDtor);
}
