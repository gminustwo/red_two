#ifndef __MWERKS__
#define AI_CALLED [[clang::noinline]]   // the game calls the constructor of AI here
#endif

#include "Game/ObjXWing.hpp"

#include "Engine/Math.hpp"
#include "Engine/ModelPackage.hpp"
#include "Engine/Placement.hpp"
#include "Game/Ai.hpp"
#include "Game/AiObjects.hpp"
#include "Game/Bolts.hpp"
#include "Game/CraftWeapons.hpp"
#include "Game/Game.hpp"
#include "Game/Level.hpp"
#include "Game/NewObject.hpp"
#include "Game/ObjectRegistry.hpp"
#include "Game/RayTests.hpp"
#include "Game/Sounds.hpp"
#include "Game/VolFog.hpp"
#include "Game/Wingmen.hpp"
#include "System/Runtime.hpp"
#include "System/Str.hpp"

extern const u32 lbl_7FDD2804[];    // OBJxWing
extern const u32 lbl_7FDC7CC0[], lbl_7FDD26A4[];    // the glow and the flames: the player's craft's and its own
extern const u32 lbl_7FDC7C18[], lbl_7FDD260C[];

enum { kDrawMirrored = kDrawMode3 | kDrawLowDetail | kDrawNoShadow | 2 };     // a guess

static const u32 kEngineBones[2][4] = {{4, 7, 11, 14}, {0, 0, 0, 0}};

struct NewXWingShip : NewWinged, ShipEngine {
    TABLE(NewXWingShip)
    u8 x2c8_[4];
    NewShipGlow mGlow;
    NewShipFlames mFlames;
    u8 x558_[0x14];

    NewXWingShip() : mGlow(lbl_7FDC7CC0, lbl_7FDD26A4), mFlames(lbl_7FDC7C18, lbl_7FDD260C) { SET_TABLE(lbl_7FDD2804); }
};
CHECK_SIZEOF(NewXWingShip, sizeof(ObjXWing));

WObject* ObjXWingNew() { return reinterpret_cast<WObject*>(new NewXWingShip); }

bool ObjXWingInit(ObjXWing* ship, const LevelObject* record) {
    ObjXWingSetUp(ship, reinterpret_cast<const AiModelInfo*>(&record->mFlags), record);
    return true;
}

bool ObjXWingInitWingman(ObjXWing* ship, const LevelObject* record) {
    ObjXWingSetUp(ship, reinterpret_cast<const AiModelInfo*>(&record->mFlags), record);
    return true;
}

bool ObjXWingSetUp(ObjXWing* ship, const AiModelInfo* info, const LevelObject* record) {
    AiObjectAddKinds(ship, record, 0, 1, 1, false);
    WObjectAddKind(ship, 8);
    WObjectAddKind(ship, 9);
    WObjectAddKind(ship, 0x33);
    WObjectAddKind(ship, 0x35);
    WObjectAddKind(ship, 0x22);
    WObjectAddKind(ship, 0x37);
    WObjectAddKind(ship, 0x2A);
    AiWingedInit(ship, "", info->mModel, record, reinterpret_cast<AiGunFire>(ObjXWingFire), info, 4);
    if (StrCompare(info->mModel, "xwing_wm") == 0) ship->mGunSet = 0;
    ship->mGun = 0;
    ObjXWingGlowStart(&ship->mGlow, ship, ship->mGunSet);
    ObjXWingFlamesStart(&ship->mFlames, ship, ship->mGunSet);
    if (!gGame.mInScene)
        fn_7FD4EFD4(&ship->mEngine, 0x99, 0x9C, 0x7F, true, 0.0f, 0.0f);
    else
        fn_7FD4EFD4(&ship->mEngine, 0x9B, 0x9D, 0x7F, true, 0.0f, 0.0f);
    ship->mRays = RaysAddObject(ship);
    ship->mPilot = 0;
    ship->mDetailed = 0;
    ship->mCalamari = false;
    WObjectAddKind(ship, 0x34);
    ModelSetShadow(ship->mModel, 0, kShadowDetailed | kShadowShared);
    ModelSetReflects(ship->mModel);
    return true;
}

void ObjXWingDestroy(ObjXWing* ship) {
    RaysRemoveObject(ship->mRays);
    if (ship->mDetailed) {
        ModelDelete(ship->mDetailed);
        ModelDelete(ship->mPilot);
        fn_7FC99A08(reinterpret_cast<u32*>(ship->mDetailedPose), 1);
    }
    fn_7FC653DC(&ship->mGlow);
    fn_7FD4F068(&ship->mEngine);
    AiWingedDestroy(ship);
}

// The bone of the gun whose turn it is.
static inline s32 Bone(const s32* bones, const ObjXWing* ship) { return bones[ship->mGun]; }

void ObjXWingUpdate(ObjXWing* ship) {
    AiWingedUpdate(ship);
    fn_7FD4F0B8(&ship->mEngine, &ship->mPlace, 0x7F);
    fn_7FC3DBE8(&ship->mFlames, reinterpret_cast<Craft*>(ship), false);
    RaysMoveObject(ship, ship->mRays);
}

void ObjXWingDraw(ObjXWing* ship, s32 pass) {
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
        case 1: {
            f32 fade;                   // farther away in these two missions, a guess
            if (gGame.mMission == kMissionYavin || gGame.mMission == kMission16)
                fade = 0.00125f * FClamp(ship->mDistance - 50.0f, 0.0f, 800.0f);
            else
                fade = 0.0f;
            ship->xdc_ = ModelDraw(ship->mModel, 0, &matrix, 0, fade);
            break;
        }
        case 2:
            if (ship->xdc_) {
                ship->mModel = own;
                fn_7FC3DACC(&ship->mGlow, &ship->mPlace, pass);
                fn_7FC3DD88(&ship->mFlames, &ship->mPlace, pass);
            }
            break;
        case 5: ModelDraw(ship->mModel, 0, &matrix, kDrawMirrored, 0.0f); break;
        case 0:
            ModelShadow(ship->mModel, &matrix, ship->xdc_, 1.0f);
            ModelReflect(ship->mModel, &matrix);
            break;
        }
    }
    ship->mModel = own;
    ObjXWingDrawPilot(ship, pass);
}

static inline s32 PilotBone(const ObjXWing* ship) { return ship->mCalamari ? 0x2E : 0x39; }

void ObjXWingDrawPilot(ObjXWing* ship, s32 pass) {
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

void ObjXWingUpdateAsleep(ObjXWing* ship) {
    if (!(ship->mFlags & kObjectSilent)) fn_7FD4F0B8(&ship->mEngine, &ship->mPlace, 0x7F);
    AiObjectUpdate(ship);
    ModelPoseFor(ship, ship->mModel);
    if (ship->mDetailed) {
        ObjXWingPoseDetailed(ship);
        ModelPoseFor(ship, ship->mDetailed);
        ModelMoved(ship->mDetailed);
    }
    fn_7FC3DBE8(&ship->mFlames, reinterpret_cast<Craft*>(ship), true);
    RaysMoveObject(ship, ship->mRays);
}

s32 ObjXWingSceneCue(ObjXWing* ship, u32 r4, u32 cue, u32 value, f32 time) {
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

void ObjXWingPoseDetailed(ObjXWing* ship) {
    if (ship->mModel && ship->mDetailed) {
        ModelSetAnimFloat(ship->mDetailed, 0, 0, ModelAnimFloat(ship->mModel, 4, 0));
        ModelSetAnimTime(ship->mDetailed, 0.0f, 0);
    }
}

bool ObjXWingSetDetailed(ObjXWing* ship, s32, const char* model) {
    ship->mDetailed = ModelNew(model, 0);
    ship->mCalamari = StrFindNoCase(model, "calamari") != nullptr;
    ModelSetCallback(ship->mDetailed, 0, 0, reinterpret_cast<ModelCallback>(ObjXWingDrawCallback));
    ship->mDetailedPose = new BonePose(ship, ship->mDetailed);
    ship->mDetailedAnim = static_cast<const ModelAnim*>(LevelFindAnimation(model, nullptr));
    fn_7FC99A74(reinterpret_cast<u32*>(ship->mDetailedPose), ship->mDetailedAnim);
    ship->mPilot = ModelNew("PilotPlayer", 0);
    ModelPose(ship->mPilot);
    ModelSetShadow(ship->mDetailed, 0, kShadowDetailed | kShadowShared);
    ModelSetReflects(ship->mDetailed);
    return true;
}

void ObjXWingDrawCallback(ObjXWing* ship, ModelDrawPart* part) { fn_7FD61330(ship, 1, ship->mCalamari, 0, part); }

void ObjXWingOpenSound(ObjXWing* ship) { fn_7FD512F8(0x9F, &ship->mPlace, 0); }

void ObjXWingCloseSound(ObjXWing* ship) { fn_7FD512F8(0xA0, &ship->mPlace, 0); }

void ObjXWingFire(ObjXWing* ship, AiGun*) {
    Placement muzzle;
    const s32 bones[2][ObjXWing::kNumGuns] = {{15, 5, 12, 8}, {0, 0, 0, 0}};
    ModelBonePlace(&muzzle, ship->mModel, &ship->mPlace, Bone(bones[ship->mGunSet], ship));
    WingmenAim(&gWingmen, ship, &muzzle);
    WeaponFire(&muzzle, kBoltRed, fn_7FC69078(2), GetId(ship), true, ship->mPlace.x3c_);
    fn_7FD512F8(0x9E, &muzzle, 0);
    if (ship->mGun < ObjXWing::kNumGuns - 1)
        ship->mGun++;
    else
        ship->mGun = 0;
}

void ObjXWingGlowStart(ShipGlow* glow, const WObject* ship, u8 kind) {
    glow->mKind = kind;
    fn_7FC76410(reinterpret_cast<EngineGlow*>(glow), 1, ship->mModel);
}

const u32* ObjXWingGlowBones(ShipGlow* glow) { return kEngineBones[glow->mKind]; }

const u32* ObjXWingFlamesBones(ShipFlames* flames) { return kEngineBones[flames->mKind]; }

void ObjXWingFlamesStart(ShipFlames* flames, const WObject* ship, u8 kind) {
    flames->mKind = kind;
    fn_7FC773D0(reinterpret_cast<EngineFlames*>(flames), ship->mPlace.x3c_, 100.0f, 400.0f, ship->mModel, 0.0f);
}

// The compiler's form of destructors: how > 0 frees the memory as well.
ObjXWing* ObjXWingDelete(ObjXWing* ship, s16 how) {
    if (ship) {
        SetTable(ship, 0x80, lbl_7FDD2804);
        CloseWingedByCall(reinterpret_cast<ObjectFront*>(ship));
        if (how > 0) WObjectFree(ship);
    }
    return ship;
}
