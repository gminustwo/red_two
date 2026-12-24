#ifndef __MWERKS__
#define AI_CALLED [[clang::noinline]]   // the game calls the constructor of AI here
#endif

#include "Game/ObjBWing.hpp"
#include "Game/Game.hpp"

#include "Engine/Math.hpp"
#include "Engine/ModelPackage.hpp"
#include "Engine/Placement.hpp"
#include "Game/Ai.hpp"
#include "Game/AiObjects.hpp"
#include "Game/Bolts.hpp"
#include "Game/Level.hpp"
#include "Game/NewObject.hpp"
#include "Game/ObjectRegistry.hpp"
#include "Game/RayTests.hpp"
#include "Game/VolFog.hpp"
#include "Game/Wingmen.hpp"
#include "System/Memory.hpp"
#include "System/Str.hpp"

extern const u32 lbl_7FDD2EC0[];                                    // OBJbWing
extern const u32 lbl_7FDC016C[], lbl_7FDD2D64[];    // the glow and the flames: the player's craft's and its own
extern const u32 lbl_7FDC0104[], lbl_7FDD2CCC[];

enum { kDrawMirrored = kDrawMode3 | kDrawLowDetail | kDrawNoShadow | 2 };     // a guess
enum { kShotsAtOnce = 3 };

static const u32 kEngineBones[2][4] = {{9, 10, 11, 12}, {0, 0, 0, 0}};

struct NewBWingShip : NewWinged, ShipEngine {
    TABLE(NewBWingShip)
    u8 x2c8_[4];
    NewShipGlow mGlow;
    NewShipFlames mFlames;
    u8 x558_[0x14];

    NewBWingShip() : mGlow(lbl_7FDC016C, lbl_7FDD2D64), mFlames(lbl_7FDC0104, lbl_7FDD2CCC) { SET_TABLE(lbl_7FDD2EC0); }
};
CHECK_SIZEOF(NewBWingShip, sizeof(ObjBWing));

WObject* ObjBWingNew() { return reinterpret_cast<WObject*>(new NewBWingShip); }

bool ObjBWingInit(ObjBWing* ship, const LevelObject* record) {
    ObjBWingSetUp(ship, reinterpret_cast<const AiModelInfo*>(&record->mFlags), record);
    return true;
}

bool ObjBWingInitWingman(ObjBWing* ship, const LevelObject* record) {
    ObjBWingSetUp(ship, reinterpret_cast<const AiModelInfo*>(&record->mFlags), record);
    return true;
}

bool ObjBWingSetUp(ObjBWing* ship, const AiModelInfo* info, const LevelObject* record) {
    AiObjectAddKinds(ship, record, 0, 1, 1, false);
    WObjectAddKind(ship, 8);
    WObjectAddKind(ship, 9);
    WObjectAddKind(ship, 0x22);
    WObjectAddKind(ship, 0x2A);
    WObjectAddKind(ship, RangeKind(info->mFlags));
    AiWingedInit(ship, "", info->mModel, record, reinterpret_cast<AiGunFire>(ObjBWingFire), info, 0);
    if (StrCompare(info->mModel, "bwing_wm") == 0) ship->mGunSet = 0;
    AiWingedAddPart(ship, 4);
    fn_7FC99AE8(reinterpret_cast<u32*>(ship->mWingPose));
    ModelPoseFor(ship, ship->mModel);
    WObjectAddKind(ship, 0x37);
    ObjBWingGlowStart(&ship->mGlow, ship, ship->mGunSet);
    ObjBWingFlamesStart(&ship->mFlames, ship, ship->mGunSet);
    if (!gGame.mInScene)
        fn_7FD4EFD4(&ship->mEngine, 0xA7, 0xAA, 0x7F, false, 0.0f, 0.0f);
    else
        fn_7FD4EFD4(&ship->mEngine, 0xA9, 0xAB, 0x7F, false, 0.0f, 0.0f);
    ship->mRays = RaysAddObject(ship);
    ship->mPilot = 0;
    ship->mDetailed = 0;
    WObjectAddKind(ship, 0x34);
    ModelSetShadow(ship->mModel, 0, kShadowDetailed | kShadowShared);
    return true;
}

void ObjBWingDestroy(ObjBWing* ship) {
    fn_7FC99A08(reinterpret_cast<u32*>(ship->mWingPose), 1);
    RaysRemoveObject(ship->mRays);
    if (ship->mDetailed) {
        ModelDelete(ship->mDetailed);
        ModelDelete(ship->mPilot);
        fn_7FC99A08(reinterpret_cast<u32*>(ship->mPose), 1);
    }
    fn_7FC4D898(&ship->mGlow);
    fn_7FD4F068(&ship->mEngine);
    AiMovingDestroy(ship);
}

void ObjBWingUpdate(ObjBWing* ship) {
    AiWingedUpdate(ship);
    fn_7FD4F0B8(&ship->mEngine, &ship->mPlace, 0x7F);
    fn_7FC3DBE8(&ship->mFlames, reinterpret_cast<Craft*>(ship), false);
    RaysMoveObject(ship, ship->mRays);
}

void ObjBWingWingsOpened(ObjBWing* ship) { fn_7FD512F8(0xAD, &ship->mPlace, 0); }
void ObjBWingWingsClosed(ObjBWing* ship) { fn_7FD512F8(0xAE, &ship->mPlace, 0); }

void ObjBWingDraw(ObjBWing* ship, s32 pass) {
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
    ObjBWingDrawPilot(ship, pass);
}

static inline s32 PilotBone(const ObjBWing* ship) { return ship->mCalamari ? 0x1E : 0x24; }

void ObjBWingDrawPilot(ObjBWing* ship, s32 pass) {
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

void ObjBWingUpdateAsleep(ObjBWing* ship) {
    if (!(ship->mFlags & kObjectSilent)) fn_7FD4F0B8(&ship->mEngine, &ship->mPlace, 0x7F);
    AiObjectUpdate(ship);
    ModelPoseFor(ship, ship->mModel);
    if (ship->mDetailed) {
        ObjBWingPoseDetailed(ship);
        ModelPoseFor(ship, ship->mDetailed);
        ModelMoved(ship->mDetailed);
    }
    fn_7FC3DBE8(&ship->mFlames, reinterpret_cast<Craft*>(ship), true);
    RaysMoveObject(ship, ship->mRays);
}

s32 ObjBWingSceneCue(ObjBWing* ship, u32 r4, u32 cue, u32 value, f32 time) {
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

void ObjBWingPoseDetailed(ObjBWing* ship) {
    if (ship->mModel && ship->mDetailed) {
        ModelSetAnimFloat(ship->mDetailed, 0, 0, ModelAnimFloat(ship->mModel, 0, 0));
        ModelSetAnimFloat(ship->mDetailed, 4, 0, ModelAnimFloat(ship->mModel, 4, 0));
        ModelSetAnimTime(ship->mDetailed, 0.0f, 0);
    }
}

bool ObjBWingSetDetailed(ObjBWing* ship, u32, const char* model) {
    ship->mDetailed = ModelNew(model, 0);
    ship->mCalamari = StrFindNoCase(model, "calamari") != nullptr;
    ModelSetCallback(ship->mDetailed, 0, 0, ObjBWingDrawCallback);
    ship->mPose = new BonePose(ship, ship->mDetailed);
    ship->mAnim = static_cast<const ModelAnim*>(LevelFindAnimation(model, nullptr));
    fn_7FC99A74(reinterpret_cast<u32*>(ship->mPose), ship->mAnim);
    ship->mPilot = ModelNew("PilotPlayer", 0);
    ModelPose(ship->mPilot);
    ModelSetShadow(ship->mDetailed, 0, kShadowDetailed | kShadowShared);
    return true;
}

void ObjBWingDrawCallback(void* ship, ModelDrawPart* part) {
    fn_7FD61330(static_cast<ObjBWing*>(ship), true, static_cast<ObjBWing*>(ship)->mCalamari, 3, part);
}

void ObjBWingFire(ObjBWing* ship, AiGun*) {
    Placement muzzle;
    const s32 bones[2][kShotsAtOnce] = {{5, 7, 14}, {0, 0, 0}};
    for (int i = 0; i < kShotsAtOnce; i++) {
        ModelBonePlace(&muzzle, ship->mModel, &ship->mPlace, bones[ship->mGunSet][i]);
        WingmenAim(&gWingmen, ship, &muzzle);
        WeaponFire(&muzzle, kBoltRed, fn_7FC69078(4), GetId(ship), true, ship->mPlace.x3c_);
        fn_7FD512F8(0xAC, &muzzle, 0);
    }
}

void ObjBWingGlowStart(ShipGlow* glow, const WObject* ship, u8 kind) {
    glow->mKind = kind;
    fn_7FC76410(reinterpret_cast<EngineGlow*>(glow), 3, ship->mModel);
}

const u32* ObjBWingGlowBones(ShipGlow* glow) { return kEngineBones[glow->mKind]; }
const u32* ObjBWingFlamesBones(ShipFlames* flames) { return kEngineBones[flames->mKind]; }

void ObjBWingFlamesStart(ShipFlames* flames, const WObject* ship, u8 kind) {
    flames->mKind = kind;
    fn_7FC773D0(reinterpret_cast<EngineFlames*>(flames), ship->mPlace.x3c_, 100.0f, 400.0f, ship->mModel, 0.0f);
}

// The compiler's form of destructors: how > 0 frees the memory as well.
ObjBWing* ObjBWingDelete(ObjBWing* ship, s16 how) {
    if (ship) {
        SetTable(ship, 0x80, lbl_7FDD2EC0);
        CloseWingedByCall(reinterpret_cast<ObjectFront*>(ship));
        if (how > 0) WObjectFree(ship);
    }
    return ship;
}
