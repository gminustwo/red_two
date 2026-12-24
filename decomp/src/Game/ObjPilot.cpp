#include "Game/ObjPilot.hpp"

#include "Engine/Math.hpp"
#include "Engine/ModelPackage.hpp"
#include "Engine/Placement.hpp"
#include "Engine/Vec.hpp"
#include "Game/CraftParts.hpp"
#include "Game/NewObject.hpp"
#include "Game/ObjectRegistry.hpp"
#include "Game/Packages.hpp"
#include "System/Random.hpp"

extern const u32 lbl_7FDE73A8[];        // OBJPilot

const char* gAsianPilotAnims[DataPilot::kMostAnims] = {
    "asian_ywing/pilot_01_an", "asian_ywing/pilot_02_an", "asian_ywing/pilot_03_an", "asian_ywing/pilot_04_an",
    "asian_ywing/pilot_05_an", "asian_ywing/pilot_06_an", "asian_ywing/pilot_07_an", "asian_ywing/pilot_08_an",
    "asian_ywing/pilot_09_an", "asian_ywing/pilot_10_an", "asian_ywing/pilot_11_an", "asian_ywing/pilot_12_an",
    "asian_ywing/pilot_13_an", "asian_ywing/pilot_14_an", "asian_ywing/pilot_15_an", "asian_ywing/pilot_16_an"};
PilotInfo gAsianPilotInfo = {"asian_ywing", DataPilot::kMostAnims, gAsianPilotAnims, 0};

const char* gBlackPilotAnims[DataPilot::kMostAnims] = {
    "black_awing/pilot_01_an", "black_awing/pilot_02_an", "black_awing/pilot_03_an", "black_awing/pilot_04_an",
    "black_awing/pilot_05_an", "black_awing/pilot_06_an", "black_awing/pilot_07_an", "black_awing/pilot_08_an",
    "black_awing/pilot_09_an", "black_awing/pilot_10_an", "black_awing/pilot_11_an", "black_awing/pilot_12_an",
    "black_awing/pilot_13_an", "black_awing/pilot_14_an", "black_awing/pilot_15_an", "black_awing/pilot_16_an"};
PilotInfo gBlackPilotInfo = {"black_awing", DataPilot::kMostAnims, gBlackPilotAnims, 0};

const char* gWhitePilotAnims[DataPilot::kMostAnims] = {
    "white_bwing/pilot_01_an", "white_bwing/pilot_02_an", "white_bwing/pilot_03_an", "white_bwing/pilot_04_an",
    "white_bwing/pilot_05_an", "white_bwing/pilot_06_an", "white_bwing/pilot_07_an", "white_bwing/pilot_08_an",
    "white_bwing/pilot_09_an", "white_bwing/pilot_10_an", "white_bwing/pilot_11_an", "white_bwing/pilot_12_an",
    "white_bwing/pilot_13_an", "white_bwing/pilot_14_an", "white_bwing/pilot_15_an", "white_bwing/pilot_16_an"};
PilotInfo gWhitePilotInfo = {"white_bwing", DataPilot::kMostAnims, gWhitePilotAnims, 0};

const char* gSullustanPilotAnims[DataPilot::kMostAnims] = {
    "sullustan/pilot_01_an", "sullustan/pilot_02_an", "sullustan/pilot_03_an", "sullustan/pilot_04_an",
    "sullustan/pilot_05_an", "sullustan/pilot_06_an", "sullustan/pilot_07_an", "sullustan/pilot_08_an",
    "sullustan/pilot_09_an", "sullustan/pilot_10_an", "sullustan/pilot_11_an", "sullustan/pilot_12_an",
    "sullustan/pilot_13_an", "sullustan/pilot_14_an", "sullustan/pilot_15_an", "sullustan/pilot_16_an"};
PilotInfo gSullustanPilotInfo = {"sullustan", DataPilot::kMostAnims, gSullustanPilotAnims, 0};


// The four kinds. The game's compiler makes their tables and fills in the pointers to them when the game starts.
#ifdef __MWERKS__
struct NewDataPilot {
    ModelAnim* mAnims[DataPilot::kMostAnims];

    virtual const PilotInfo* GetInfo() = 0;
};
struct AsianPilot : NewDataPilot {
    virtual const PilotInfo* GetInfo() { return &gAsianPilotInfo; }
};
struct BlackPilot : NewDataPilot {
    virtual const PilotInfo* GetInfo() { return &gBlackPilotInfo; }
};
struct WhitePilot : NewDataPilot {
    virtual const PilotInfo* GetInfo() { return &gWhitePilotInfo; }
};
struct SullustanPilot : NewDataPilot {
    virtual const PilotInfo* GetInfo() { return &gSullustanPilotInfo; }
};
#define PILOT(name) reinterpret_cast<DataPilot*>(&name)
#else
struct AsianPilot : DataPilot {};
struct BlackPilot : DataPilot {};
struct WhitePilot : DataPilot {};
struct SullustanPilot : DataPilot {};
#define PILOT(name) static_cast<DataPilot*>(&name)
#endif

AsianPilot gAsianPilot;
BlackPilot gBlackPilot;
WhitePilot gWhitePilot;
SullustanPilot gSullustanPilot;
ObjectId gBriefingPilots[kNumBriefingPilots];
u8 gNumBriefingPilots;

struct NewObjPilot : NewObject {
    TABLE(NewObjPilot)
    u8 xe0_[0x14];

    NewObjPilot() { SET_TABLE(lbl_7FDE73A8); }
};
CHECK_SIZEOF(NewObjPilot, sizeof(ObjPilot));

static inline void Drop(WObject* object) {
    WObject* const it = object;
    if (it) it->mTable->Delete(it, 1);
}

ObjPilot* BriefingPilotNew() {
    NewObjPilot* const pilot = new NewObjPilot;
    return reinterpret_cast<ObjPilot*>(pilot);
}

static inline void KeepTime(ObjPilot* pilot) {
    if (pilot->mTime >= pilot->mAnim.mEnd) pilot->mTime = pilot->mAnim.mStart + (pilot->mTime - pilot->mAnim.mEnd);
}

bool BriefingPilotInit(ObjPilot* pilot, const char* model, ModelAnim* anim, s32 bone) {
    WObjectAddKind(pilot, 4);
    PlacementReset(&pilot->mPlace);
    pilot->mModel = ModelNew(model, 0);
    ModelPrepareAnim(pilot->mModel, anim, &pilot->mAnim);
    ModelAnimRange(pilot->mModel, pilot->mAnim.mAnim, &pilot->mAnim);
    ModelStartAnim(pilot->mModel, &pilot->mAnim, 0);
    ModelSetFlags(pilot->mModel, 0x10000, 0);
    pilot->mBone = bone;
    pilot->mTime = pilot->mAnim.mStart + 1.0f / 255.0f * ((pilot->mAnim.mEnd - pilot->mAnim.mStart) * s32(Random() & 0xFF));
    KeepTime(pilot);
    return true;
}

void BriefingPilotDestroy(ObjPilot* pilot) {
    ModelDelete(pilot->mModel);
    Drop(pilot);
}

// The compiler's form of the destructor: how > 0 frees the memory as well.
ObjPilot* BriefingPilotDelete(ObjPilot* pilot, s16 how) {
    if (pilot) {
        SetTable(pilot, 0x80, lbl_7FDE73A8);
        WObjectDelete(pilot, 0);
        if (how > 0) WObjectFree(pilot);
    }
    return pilot;
}

void BriefingPilotUpdate(ObjPilot* pilot) {
    ModelSetAnimTime(pilot->mModel, pilot->mTime, 0);
    ModelPose(pilot->mModel);
    pilot->mTime += 24.0f * gObjectDelta;
    KeepTime(pilot);
}

// Only what is less than 45 degrees off the middle of the view
void BriefingPilotDraw(ObjPilot* pilot, s32 pass) {
    Mtx34 matrix, bone;
    Vec3 way, place;
    switch (pass) {
    case 1:
        PlacementMatrix(&pilot->mPlace, &matrix);
        fn_7FC90610(&bone, ModelBoneInModel(pilot->mModel, pilot->mBone, nullptr), &matrix);
        place.x = bone.m[0][3];
        place.y = bone.m[1][3];
        place.z = bone.m[2][3];
        VecSub(&way, &place, &gObjectCamera->mPlace.mPos);
        fn_7FC90D50(&way);
        if (VecDot(&way, &gObjectCamera->mPlace.mAxis.z) >= 0.7071f) pilot->xdc_ = ModelDraw(pilot->mModel, 0, &matrix, 0, 0.0f);
        break;
    }
}

static inline void LoadAnims(DataPilot* data) {
    for (u32 i = 0; i < data->mTable->GetInfo(data)->mNumAnims; i++)
        data->mAnims[i] = static_cast<ModelAnim*>(fn_7FD5A8A4(data->mTable->GetInfo(data)->mAnims[i], nullptr));
}

void BriefingPilotsLoad() {
    LoadAnims(PILOT(gAsianPilot));
    LoadAnims(PILOT(gBlackPilot));
    LoadAnims(PILOT(gWhitePilot));
    LoadAnims(PILOT(gSullustanPilot));
}

// What sits on one seat (the struct is what makes the stack as large as the game's)
struct PilotSeat {
    const char* mModel;
    ModelAnim* mAnim;
    s32 mBone;
};

static inline ObjectId MakePilot(DataPilot* data, u32 number) {
    PilotSeat seat;
    gObjectPriority = 15;
    ObjPilot* const pilot = BriefingPilotNew();
    seat.mAnim = data->mAnims[number];
    seat.mModel = data->mTable->GetInfo(data)->mModel;
    seat.mBone = data->mTable->GetInfo(data)->mBone;
    BriefingPilotInit(pilot, seat.mModel, seat.mAnim, seat.mBone);
    return pilot->mId;
}

void BriefingPilotsMake() {
    gNumBriefingPilots = 0;
    s32 kind = Random() & 3;
    ObjectId id;
    for (u32 i = 0; i < kNumBriefingPilots; i++) {
        switch (kind) {
        case 0: id = MakePilot(PILOT(gAsianPilot), i); break;
        case 1: id = MakePilot(PILOT(gBlackPilot), i); break;
        case 2: id = MakePilot(PILOT(gWhitePilot), i); break;
        case 3: id = MakePilot(PILOT(gSullustanPilot), i); break;
        }
        gBriefingPilots[gNumBriefingPilots++] = id;
        kind = (kind + 1) & 3;
    }
}

void BriefingPilotsDelete() {
    for (u32 i = 0; i < gNumBriefingPilots; i++) ObjectDeleteById(gBriefingPilots[i]);
}

#ifndef __MWERKS__
const PilotInfo* SullustanPilotGetInfo(DataPilot*) { return &gSullustanPilotInfo; }
const PilotInfo* WhitePilotGetInfo(DataPilot*) { return &gWhitePilotInfo; }
const PilotInfo* BlackPilotGetInfo(DataPilot*) { return &gBlackPilotInfo; }
const PilotInfo* AsianPilotGetInfo(DataPilot*) { return &gAsianPilotInfo; }

extern DataPilotTable lbl_7FDE74A0, lbl_7FDE7478, lbl_7FDE7450, lbl_7FDE7428;
void __sinit_ObjPilot_cpp() {
    gAsianPilot.mTable = &lbl_7FDE74A0;
    gBlackPilot.mTable = &lbl_7FDE7478;
    gWhitePilot.mTable = &lbl_7FDE7450;
    gSullustanPilot.mTable = &lbl_7FDE7428;
}
#endif
