#ifndef __MWERKS__
#define AI_CALLED [[clang::noinline]]   // the game calls the constructor of AI here
#endif

#include "Game/ObjAWing.hpp"
#include "Game/Game.hpp"

#include "Engine/Math.hpp"
#include "Engine/ModelPackage.hpp"
#include "Engine/Placement.hpp"
#include "Game/Ai.hpp"
#include "Game/AiObjects.hpp"
#include "Game/Bolts.hpp"
#include "Game/CraftWeapons.hpp"
#include "Game/Level.hpp"
#include "Game/NewObject.hpp"
#include "Game/ObjectRegistry.hpp"
#include "Game/RayTests.hpp"
#include "Game/Sounds.hpp"
#include "Game/Wingmen.hpp"
#include "System/Runtime.hpp"
#include "System/Str.hpp"

extern const u32 lbl_7FDD4954[];    // OBJaWing
extern const u32 lbl_7FDBF684[], lbl_7FDD4854[];    // the glow and the flames: the player's craft's and its own
extern const u32 lbl_7FDBF61C[], lbl_7FDD47BC[];

enum { kDrawMirrored = kDrawMode3 | kDrawLowDetail | kDrawNoShadow | 2 };     // a guess
enum { kShotsAtOnce = 1 };             // the B-wing has three

static const u32 kEngineBones[2][2] = {{8, 10}, {0, 0}};

struct NewAWingShip : NewFiring, ShipEngine {
    TABLE(NewAWingShip)
    u8 x2b0_[4];
    NewShipGlow mGlow;
    NewShipFlames mFlames;
    u8 x540_[0xC];

    NewAWingShip() : mGlow(lbl_7FDBF684, lbl_7FDD4854), mFlames(lbl_7FDBF61C, lbl_7FDD47BC) { SET_TABLE(lbl_7FDD4954); }
};
CHECK_SIZEOF(NewAWingShip, sizeof(ObjAWing));

WObject* ObjAWingNew() { return reinterpret_cast<WObject*>(new NewAWingShip); }

bool ObjAWingInit(ObjAWing* ship, const LevelObject* record) {
    ObjAWingSetUp(ship, reinterpret_cast<const AiModelInfo*>(&record->mFlags), record);
    return true;
}

bool ObjAWingInitWingman(ObjAWing* ship, const LevelObject* record) {
    ObjAWingSetUp(ship, reinterpret_cast<const AiModelInfo*>(&record->mFlags), record);
    return true;
}

bool ObjAWingSetUp(ObjAWing* ship, const AiModelInfo* info, const LevelObject* record) {
    AiObjectAddKinds(ship, record, 0, 1, 1, false);
    WObjectAddKind(ship, 8);
    WObjectAddKind(ship, 9);
    WObjectAddKind(ship, 0x22);
    WObjectAddKind(ship, 0x2A);
    WObjectAddKind(ship, RangeKind(info->mFlags));
    WObjectAddKind(ship, 0x35);
    AiFiringInit(ship, "", info->mModel, record, reinterpret_cast<AiGunFire>(ObjAWingFire), 0);
    if (StrCompare(info->mModel, "awing_wm") == 0) ship->mGunSet = 0;
    ship->mGun = 0;
    WObjectAddKind(ship, 0x37);
    ObjAWingGlowStart(&ship->mGlow, ship, ship->mGunSet);
    ObjAWingFlamesStart(&ship->mFlames, ship, ship->mGunSet);
    if (!gGame.mInScene)
        fn_7FD4EFD4(&ship->mEngine, 0xA1, 0xA4, 0x7F, false, 0.0f, 0.0f);
    else
        fn_7FD4EFD4(&ship->mEngine, 0xA3, 0xA5, 0x7F, false, 0.0f, 0.0f);
    ship->mRays = RaysAddObject(ship);
    ship->mPilot = 0;
    ship->mDetailed = 0;
    WObjectAddKind(ship, 0x34);
    ModelSetShadow(ship->mModel, 0, kShadowDetailed | kShadowShared);
    return true;
}

void ObjAWingDestroy(ObjAWing* ship) {
    RaysRemoveObject(ship->mRays);
    if (ship->mDetailed) {
        ModelDelete(ship->mDetailed);
        ModelDelete(ship->mPilot);
    }
    fn_7FC4B07C(&ship->mGlow);
    fn_7FD4F068(&ship->mEngine);
    AiMovingDestroy(ship);
}

void ObjAWingUpdate(ObjAWing* ship) {
    AiFiringUpdate(ship);
    fn_7FD4F0B8(&ship->mEngine, &ship->mPlace, 0x7F);
    fn_7FC3DBE8(&ship->mFlames, reinterpret_cast<Craft*>(ship), false);
    RaysMoveObject(ship, ship->mRays);
}

void ObjAWingDraw(ObjAWing* ship, s32 pass) {
    const ModelHandle own = ship->mModel;
    if (ship->mDetailed) {
        ModelSetX154(ship->mDetailed, ModelX154(own));
        ship->mModel = ship->mDetailed;
    }
    if (ship->mModel) {
        Mtx34 matrix;
        PlacementMatrix(&ship->mPlace, &matrix);
        switch (pass) {
        case 3: ModelDraw(ship->mModel, 0, &matrix, 0x98, 0.0f); break;
        case 1: ship->xdc_ = ModelDraw(ship->mModel, 0, &matrix, 0, 0.0f); break;
        case 2:
            if (ship->xdc_) {
                ship->mModel = own;
                fn_7FC3DACC(&ship->mGlow, &ship->mPlace, pass);
                fn_7FC3DD88(&ship->mFlames, &ship->mPlace, pass);
            }
            break;
        case 0: ModelShadow(ship->mModel, &matrix, ship->xdc_, 1.0f); break;
        case 5: ModelDraw(ship->mModel, 0, &matrix, kDrawMirrored, 0.0f); break;
        }
    }
    ship->mModel = own;
    ObjAWingDrawPilot(ship, pass);
}

static inline s32 PilotBone(const ObjAWing* ship) { return ship->mCalamari ? 0x24 : 0x30; }

void ObjAWingDrawPilot(ObjAWing* ship, s32 pass) {
    if (!ship->mPilot) return;
    Mtx34 matrix;
    PlacementMatrix(&ship->mPlace, &matrix);
    Mtx34 seat;
    const s32 bone = PilotBone(ship);
    ModelBoneUnscaled(&seat, ship->mDetailed, &matrix, bone);
    ModelMoved(ship->mPilot);
    switch (pass) {
    case 3: ModelDraw(ship->mPilot, 0, &seat, 0x98, 0.0f); break;
    case 1: ModelDraw(ship->mPilot, 0, &seat, 0, 0.0f); break;
    case 2: break;
    }
}

void ObjAWingUpdateAsleep(ObjAWing* ship) {
    if (!(ship->mFlags & kObjectSilent)) fn_7FD4F0B8(&ship->mEngine, &ship->mPlace, 0x7F);
    AiObjectUpdate(ship);
    ModelPoseFor(ship, ship->mModel);
    if (ship->mDetailed) {
        ObjAWingPoseDetailed(ship);
        ModelPoseFor(ship, ship->mDetailed);
        ModelMoved(ship->mDetailed);
    }
    fn_7FC3DBE8(&ship->mFlames, reinterpret_cast<Craft*>(ship), true);
    RaysMoveObject(ship, ship->mRays);
}

s32 ObjAWingSceneCue(ObjAWing* ship, u32 r4, u32 cue, u32 value, f32 time) {
    switch (s32(cue)) {
    case 8:
        if (s32(r4) == 0) {
            ship->mFlags |= kObjectSilent;
            fn_7FD4E1B8(&ship->mEngine);
            return 1;
        }
        if (s32(r4) == 2) {
            ship->mFlags &= ~kObjectSilent;
            fn_7FD4E20C(&ship->mEngine);
            return 3;
        }
        break;
    default: return AiFiringSceneCue(ship, r4, cue, value, time);
    }
    return 0;
}

void ObjAWingPoseDetailed(ObjAWing*) {}

bool ObjAWingSetDetailed(ObjAWing* ship, s32, const char* model) {
    ship->mDetailed = ModelNew(model, 0);
    ship->mCalamari = StrFindNoCase(model, "calamari") != nullptr;
    ModelSetCallback(ship->mDetailed, 0, 0, reinterpret_cast<ModelCallback>(ObjAWingDrawCallback));
    ship->mPilot = ModelNew("PilotPlayer", 0);
    ModelPose(ship->mPilot);
    ModelSetShadow(ship->mDetailed, 0, kShadowDetailed | kShadowShared);
    return true;
}

void ObjAWingDrawCallback(ObjAWing* ship, ModelDrawPart* part) { fn_7FD61330(ship, 1, ship->mCalamari, 2, part); }

void ObjAWingFire(ObjAWing* ship, AiGun*) {
    Placement muzzle;
    const s32 bones[2][ObjAWing::kNumGuns] = {{3, 4}, {0, 0}};
    for (int i = 0; i < kShotsAtOnce; i++) {
        ModelBonePlace(&muzzle, ship->mModel, &ship->mPlace, bones[ship->mGunSet][ship->mGun]);
        WingmenAim(&gWingmen, ship, &muzzle);
        const ObjectId owner = GetId(ship);
        WeaponFire(&muzzle, kBoltRed, fn_7FC69078(3), owner, true, ship->mPlace.x3c_);
        if (ship->mGun < ObjAWing::kNumGuns - 1)
            ship->mGun++;
        else
            ship->mGun = 0;
        fn_7FD512F8(0xA6, &muzzle, 0);
    }
}

void ObjAWingGlowStart(ShipGlow* glow, const WObject* ship, u8 kind) {
    glow->mKind = kind;
    fn_7FC76410(reinterpret_cast<EngineGlow*>(glow), 2, ship->mModel);
}

const u32* ObjAWingGlowBones(ShipGlow* glow) { return kEngineBones[glow->mKind]; }

const u32* ObjAWingFlamesBones(ShipFlames* flames) { return kEngineBones[flames->mKind]; }

void ObjAWingFlamesStart(ShipFlames* flames, const WObject* ship, u8 kind) {
    flames->mKind = kind;
    fn_7FC773D0(reinterpret_cast<EngineFlames*>(flames), ship->mPlace.x3c_, 100.0f, 400.0f, ship->mModel, 0.0f);
}

// The compiler's form of destructors: how > 0 frees the memory as well.
ObjAWing* ObjAWingDelete(ObjAWing* ship, s16 how) {
    if (ship) {
        SetTable(ship, 0x80, lbl_7FDD4954);
        CloseFiring(reinterpret_cast<ObjectFront*>(ship));
        if (how > 0) WObjectFree(ship);
    }
    return ship;
}
