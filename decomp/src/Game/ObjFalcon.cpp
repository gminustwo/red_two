#ifndef __MWERKS__
#define AI_CALLED [[clang::noinline]]   // the game calls the constructor of AI here
#endif

#include "Game/ObjFalcon.hpp"
#include "Game/Game.hpp"

#include "Engine/Math.hpp"
#include "Engine/ModelPackage.hpp"
#include "Engine/Placement.hpp"
#include "Game/Ai.hpp"
#include "Game/AiObjects.hpp"
#include "Game/Bolts.hpp"
#include "Game/NewObject.hpp"
#include "Game/ObjectRegistry.hpp"
#include "Game/RayTests.hpp"
#include "System/Str.hpp"

extern const u32 lbl_7FDD3208[];                                    // OBJfalcon
extern const u32 lbl_7FDC15B4[], lbl_7FDD3108[];    // the glow and the flames: the player's craft's and its own
extern const u32 lbl_7FDC154C[], lbl_7FDD3070[];

enum { kDrawMirrored = kDrawMode3 | kDrawLowDetail | kDrawNoShadow | 2 };     // a guess

static const u32 kEngineBones[2][11] = {{35, 36, 37, 38, 39, 40, 42, 43, 44, 45, 46},
                                          {7, 8, 9, 10, 11, 12, 14, 15, 16, 17, 18}};

struct NewFalconShip : NewFiring, ShipEngine {
    TABLE(NewFalconShip)
    u8 x2b0_[4];
    NewShipGlow mGlow;
    NewShipFlames mFlames;
    u8 x540_[0xC];

    NewFalconShip() : mGlow(lbl_7FDC15B4, lbl_7FDD3108), mFlames(lbl_7FDC154C, lbl_7FDD3070) { SET_TABLE(lbl_7FDD3208); }
};
CHECK_SIZEOF(NewFalconShip, sizeof(ObjFalcon));

WObject* ObjFalconNew() {
    NewFalconShip* const ship = new NewFalconShip;
    return reinterpret_cast<WObject*>(ship);
}

bool ObjFalconSetUp(ObjFalcon* ship, const AiModelInfo* info, const LevelObject* record) {
    AiObjectAddKinds(ship, record, 0, 1, 1, false);
    WObjectAddKind(ship, 8);
    WObjectAddKind(ship, 9);
    WObjectAddKind(ship, 0x22);
    WObjectAddKind(ship, 0x2A);
    WObjectAddKind(ship, RangeKind(info->mFlags));
    AiFiringInit(ship, "", info->mModel, record, reinterpret_cast<AiGunFire>(ObjFalconFire), 0);
    if (StrCompare(info->mModel, "millenniumfalcon_wm") == 0)
        ship->mGunSet = 0;
    else if (StrCompareNoCase(info->mModel, "millenniumfalcon_hangar") == 0)
        ship->mGunSet = 1;
    ship->mGun = 0;
    WObjectAddKind(ship, 0x37);
    ObjFalconGlowStart(&ship->mGlow, ship, ship->mGunSet);
    ObjFalconFlamesStart(&ship->mFlames, ship, ship->mGunSet);
    ModelSetShadow(ship->mModel, 0, kShadowDetailed | kShadowShared);
    WObjectAddKind(ship, 0x34);
    if (!gGame.mInScene)
        fn_7FD4EFD4(&ship->mEngine, 0xBC, 0xBF, 0x7F, false, 0.0f, 0.0f);
    else
        fn_7FD4EFD4(&ship->mEngine, 0xBE, 0xC0, 0x7F, false, 0.0f, 0.0f);
    ship->mRays = RaysAddObject(ship);
    ship->mPilot = 0;
    ship->mDetailed = 0;
    return true;
}

void ObjFalconDestroy(ObjFalcon* ship) {
    RaysRemoveObject(ship->mRays);
    if (ship->mDetailed) {
        ModelDelete(ship->mDetailed);
        ModelDelete(ship->mPilot);
    }
    fn_7FC514A4(&ship->mGlow);
    fn_7FD4F068(&ship->mEngine);
    AiMovingDestroy(ship);
}

void ObjFalconUpdate(ObjFalcon* ship) {
    AiFiringUpdate(ship);
    fn_7FD4F0B8(&ship->mEngine, &ship->mPlace, 0x7F);
    fn_7FC3DBE8(&ship->mFlames, reinterpret_cast<Craft*>(ship), false);
    RaysMoveObject(ship, ship->mRays);
}

void ObjFalconDraw(ObjFalcon* ship, s32 pass) {
    const ModelHandle own = ship->mModel;
    if (ship->mDetailed) {
        ModelSetX154(ship->mDetailed, ModelX154(own));
        ship->mModel = ship->mDetailed;
    }
    Mtx34 matrix;
    PlacementMatrix(&ship->mPlace, &matrix);
    switch (pass) {
    case 1: ship->xdc_ = ModelDraw(ship->mModel, 0, &matrix, 0, 0.0f); break;
    case 0: ModelShadow(ship->mModel, &matrix, ship->xdc_, 1.0f); break;
    case 2:
        if (ship->xdc_) {
            ship->mModel = own;
            fn_7FC3DACC(&ship->mGlow, &ship->mPlace, pass);
            fn_7FC3DD88(&ship->mFlames, &ship->mPlace, pass);
        }
        break;
    case 5: ModelDraw(ship->mModel, 0, &matrix, kDrawMirrored, 0.0f); break;
    }
    ship->mModel = own;
    ObjFalconDrawPilot(ship, pass);
}

void ObjFalconDrawPilot(ObjFalcon* ship, s32 pass) {
    if (!ship->mPilot) return;
    Mtx34 matrix;
    PlacementMatrix(&ship->mPlace, &matrix);
    Mtx34 seat;
    ModelBoneUnscaled(&seat, ship->mDetailed, &matrix, 0x38);
    ModelMoved(ship->mPilot);
    switch (pass) {
    case 3: ModelDraw(ship->mPilot, 0, &seat, 0x98, 0.0f); break;
    case 1: ModelDraw(ship->mPilot, 0, &seat, 0, 0.0f); break;
    case 2: break;
    }
}

void ObjFalconUpdateAsleep(ObjFalcon* ship) {
    if (!(ship->mFlags & kObjectSilent)) fn_7FD4F0B8(&ship->mEngine, &ship->mPlace, 0x7F);
    AiObjectUpdate(ship);
    ModelPoseFor(ship, ship->mModel);
    if (ship->mDetailed) {
        ObjFalconPoseDetailed(ship);
        ModelPoseFor(ship, ship->mDetailed);
        ModelMoved(ship->mDetailed);
    }
    fn_7FC3DBE8(&ship->mFlames, reinterpret_cast<Craft*>(ship), true);
    RaysMoveObject(ship, ship->mRays);
}

s32 ObjFalconSceneCue(ObjFalcon* ship, u32 r4, u32 cue, u32 value, f32 time) {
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

void ObjFalconPoseDetailed(ObjFalcon*) {}

bool ObjFalconSetDetailed(ObjFalcon* ship, u32, const char* model) {
    ship->mDetailed = ModelNew(model, 0);
    ship->mCalamari = false;
    ModelSetCallback(ship->mDetailed, 0, 0, ObjFalconDrawCallback);
    ship->mPilot = ModelNew("PilotPlayer", 0);
    ModelPose(ship->mPilot);
    ModelSetShadow(ship->mDetailed, 0, kShadowDetailed | kShadowShared);
    return true;
}

void ObjFalconDrawCallback(void* ship, ModelDrawPart* part) {
    fn_7FD61330(static_cast<ObjFalcon*>(ship), true, static_cast<ObjFalcon*>(ship)->mCalamari, 5, part);
}

void ObjFalconFire(ObjFalcon* ship, AiGun*) {
    Placement muzzle;
    const s32 bones[2][16] = {{16, 17, 18, 19, 20, 21, 22, 23, 6, 7, 8, 9, 10, 11, 12, 13},
                              {32, 33, 34, 35, 36, 37, 38, 39, 22, 23, 24, 25, 26, 27, 28, 29}};
    ModelBonePlace(&muzzle, ship->mModel, &ship->mPlace, bones[ship->mGunSet][ship->mGun]);
    const ObjectId owner = GetId(ship);
    WeaponFire(&muzzle, kBoltRed, fn_7FC69078(3), owner, true, ship->mPlace.x3c_);
    if (ship->mGun < 15)
        ship->mGun++;
    else
        ship->mGun = 0;
    fn_7FD512F8(0xC1, &muzzle, 0);
}

void ObjFalconGlowStart(ShipGlow* glow, const WObject* ship, u8 kind) {
    glow->mKind = kind;
    fn_7FC76410(reinterpret_cast<EngineGlow*>(glow), 15, ship->mModel);
}

const u32* ObjFalconGlowBones(ShipGlow* glow) { return kEngineBones[glow->mKind]; }
const u32* ObjFalconFlamesBones(ShipFlames* flames) { return kEngineBones[flames->mKind]; }

void ObjFalconFlamesStart(ShipFlames* flames, const WObject* ship, u8 kind) {
    flames->mKind = kind;
    fn_7FC773D0(reinterpret_cast<EngineFlames*>(flames), ship->mPlace.x3c_, 100.0f, 400.0f, ship->mModel, 0.0f);
}

// The compiler's form of destructors: how > 0 frees the memory as well.
ObjFalcon* ObjFalconDelete(ObjFalcon* ship, s16 how) {
    if (ship) {
        SetTable(ship, 0x80, lbl_7FDD3208);
        CloseFiring(reinterpret_cast<ObjectFront*>(ship));
        if (how > 0) WObjectFree(ship);
    }
    return ship;
}
