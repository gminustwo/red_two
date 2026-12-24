#ifndef __MWERKS__
#define AI_CALLED [[clang::noinline]]   // the game calls the constructor of AI here
#endif

#include "Game/ObjYWing.hpp"

#include "Engine/Math.hpp"
#include "Engine/ModelPackage.hpp"
#include "Engine/Placement.hpp"
#include "Game/Ai.hpp"
#include "Game/AiObjects.hpp"
#include "Game/Bolts.hpp"
#include "Game/Bomb.hpp"
#include "Game/Game.hpp"
#include "Game/NewObject.hpp"
#include "Game/ObjectRegistry.hpp"
#include "Game/RayTests.hpp"
#include "Game/Wingmen.hpp"
#include "System/Str.hpp"

extern const u32 lbl_7FDD2B38[];                                    // OBJyWing
extern const u32 lbl_7FDC87BC[], lbl_7FDD2A34[];    // the glow and the flames: the player's craft's and its own
extern const u32 lbl_7FDC8754[], lbl_7FDD299C[];

enum { kDrawMirrored = kDrawMode3 | kDrawLowDetail | kDrawNoShadow | 2 };     // a guess
enum { kShotsAtOnce = 1 };             // the B-wing has three

static const u32 kEngineBones[2][2] = {{9, 10}, {0, 0}};

struct NewYWingShip : NewFiring, ShipEngine {
    TABLE(NewYWingShip)
    u8 x2b0_[0xC0];
    NewShipGlow mGlow;
    NewShipFlames mFlames;
    u8 x5fc_[0xC];

    NewYWingShip() : mGlow(lbl_7FDC87BC, lbl_7FDD2A34), mFlames(lbl_7FDC8754, lbl_7FDD299C) { SET_TABLE(lbl_7FDD2B38); }
};
CHECK_SIZEOF(NewYWingShip, sizeof(ObjYWing));

WObject* ObjYWingNew() {
    NewYWingShip* const ship = new NewYWingShip;
    return reinterpret_cast<WObject*>(ship);
}

bool ObjYWingInit(ObjYWing* ship, const LevelObject* record) {
    ObjYWingSetUp(ship, reinterpret_cast<const AiModelInfo*>(&record->mFlags), record);
    return true;
}

bool ObjYWingSetUp(ObjYWing* ship, const AiModelInfo* info, const LevelObject* record) {
    AiObjectAddKinds(ship, record, 0, 1, 1, false);
    WObjectAddKind(ship, 8);
    WObjectAddKind(ship, 9);
    WObjectAddKind(ship, 0x33);
    WObjectAddKind(ship, 0x22);
    WObjectAddKind(ship, 0x37);
    WObjectAddKind(ship, 0x2A);
    AiFiringInit(ship, "", info->mModel, record, reinterpret_cast<AiGunFire>(ObjYWingFire), 0);
    ship->mIonSide = 0;
    AiGunInit(&ship->mIonGun, ship, 4, record, 1);
    ship->mIonGun.mFire = reinterpret_cast<AiGunFire>(ObjYWingFireIon);
    AiObjectAddGun(ship, &ship->mIonGun);
    if (StrCompare(info->mModel, "ywing_wm") == 0) ship->mGunSet = 0;
    ship->mGunSide = 0;
    ObjYWingGlowStart(&ship->mGlow, ship, ship->mGunSet);
    ObjYWingFlamesStart(&ship->mFlames, ship, ship->mGunSet);
    if (!gGame.mInScene)
        fn_7FD4EFD4(&ship->mEngine, 0xB5, 0xB8, 0x7F, false, 0.0f, 0.0f);
    else
        fn_7FD4EFD4(&ship->mEngine, 0xB7, 0xB9, 0x7F, false, 0.0f, 0.0f);
    ship->mRays = RaysAddObject(ship);
    ship->mPilot = 0;
    ship->mDetailed = 0;
    WObjectAddKind(ship, 0x34);
    ModelSetShadow(ship->mModel, 0, kShadowDetailed | kShadowShared);
    ship->mBombs = ObjYWing::kMostBombs;
    ship->mBombWait = 0.0f;
    ship->mBombTime = 0.0f;
    return true;
}

void ObjYWingDestroy(ObjYWing* ship) {
    RaysRemoveObject(ship->mRays);
    if (ship->mDetailed) {
        ModelDelete(ship->mDetailed);
        ModelDelete(ship->mPilot);
    }
    fn_7FC66BE8(&ship->mGlow);
    fn_7FD4F068(&ship->mEngine);
    AiMovingDestroy(ship);
}

void ObjYWingUpdate(ObjYWing* ship) {
    AiFiringUpdate(ship);
    fn_7FD4F0B8(&ship->mEngine, &ship->mPlace, 0x7F);
    fn_7FC3DBE8(&ship->mFlames, reinterpret_cast<Craft*>(ship), false);
    RaysMoveObject(ship, ship->mRays);
    if (ship->mBombs != ObjYWing::kMostBombs) {
        ship->mBombTime += gObjectDelta;
        if (ship->mBombTime > 5.0f) {
            ship->mBombTime = 0.0f;
            ship->mBombs++;
        }
    }
    if (0.0f != ship->mBombWait) {
        ship->mBombWait -= gObjectDelta;
        if (ship->mBombWait < 0.0f) ship->mBombWait = 0.0f;
    }
}

void ObjYWingDraw(ObjYWing* ship, s32 pass) {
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
        case 0: ModelShadow(ship->mModel, &matrix, ship->xdc_, 1.0f); break;
        }
    }
    ship->mModel = own;
    ObjYWingDrawPilot(ship, pass);
}

void ObjYWingDrawPilot(ObjYWing* ship, s32 pass) {
    if (!ship->mPilot) return;
    Mtx34 matrix;
    PlacementMatrix(&ship->mPlace, &matrix);
    Mtx34 seat;
    ModelBoneUnscaled(&seat, ship->mDetailed, &matrix, 0x15);
    ModelMoved(ship->mPilot);
    switch (pass) {
    case 3: ModelDraw(ship->mPilot, 0, &seat, 0x98, 0.0f); break;
    case 1: ModelDraw(ship->mPilot, 0, &seat, 0, 0.0f); break;
    case 2: break;
    }
}

void ObjYWingUpdateAsleep(ObjYWing* ship) {
    if (!(ship->mFlags & kObjectSilent)) fn_7FD4F0B8(&ship->mEngine, &ship->mPlace, 0x7F);
    AiObjectUpdate(ship);
    ModelPoseFor(ship, ship->mModel);
    if (ship->mDetailed) {
        ObjYWingPoseDetailed(ship);
        ModelPoseFor(ship, ship->mDetailed);
        ModelMoved(ship->mDetailed);
    }
    fn_7FC3DBE8(&ship->mFlames, reinterpret_cast<Craft*>(ship), true);
    RaysMoveObject(ship, ship->mRays);
}

s32 ObjYWingSceneCue(ObjYWing* ship, u32 r4, u32 cue, u32 value, f32 time) {
    switch (s32(cue)) {
    case 0xFFFF:
        switch (s32(0.5f + reinterpret_cast<const f32*>(value)[7])) {
        case 1:
            ship->mGun.mFireAsleep = 1;
            ship->mGun.mFireWait = 0.0f;
            break;
        case 2:
            ship->mIonGun.mFireAsleep = 1;
            ship->mIonGun.mFireWait = 0.0f;
            break;
        }
        return 0;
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

void ObjYWingPoseDetailed(ObjYWing*) {}

bool ObjYWingSetDetailed(ObjYWing* ship, u32, const char* model) {
    ship->mDetailed = ModelNew(model, 0);
    ship->mCalamari = StrFindNoCase(model, "calamari") != nullptr;
    ModelSetCallback(ship->mDetailed, 0, 0, ObjYWingDrawCallback);
    ship->mPilot = ModelNew("PilotPlayer", 0);
    ModelPose(ship->mPilot);
    ModelSetShadow(ship->mDetailed, 0, kShadowDetailed | kShadowShared);
    return true;
}

void ObjYWingDrawCallback(void* ship, ModelDrawPart* part) {
    fn_7FD61330(static_cast<ObjYWing*>(ship), true, static_cast<ObjYWing*>(ship)->mCalamari, 1, part);
}

void ObjYWingFireIon(ObjYWing* ship, AiGun*) {
    if (!(ship->mFlags & kObjectAsleep)) return;
    const s32 bone = ship->mIonSide ? 5 : 4;
    Placement muzzle;
    ModelBonePlace(&muzzle, ship->mModel, &ship->mPlace, bone);
    WeaponFire(&muzzle, kBoltBlue, fn_7FC69078(6), ship->mId, true, ship->mPlace.x3c_);
    fn_7FD512F8(0xBB, &muzzle, 0);
}

void ObjYWingFire(ObjYWing* ship, AiGun*) {
    Placement muzzle;
    const s32 bones[2][2] = {{6, 7}, {0, 0}};
    for (int i = 0; i < kShotsAtOnce; i++) {
        ModelBonePlace(&muzzle, ship->mModel, &ship->mPlace, bones[ship->mGunSet][ship->mGunSide]);
        WingmenAim(&gWingmen, ship, &muzzle);
        const ObjectId owner = GetId(ship);
        WeaponFire(&muzzle, kBoltRed, fn_7FC69078(5), owner, true, ship->mPlace.x3c_);
        if (ship->mGunSide < 1)
            ship->mGunSide++;
        else
            ship->mGunSide = 0;
        fn_7FD512F8(0xBA, &muzzle, 0);
    }
}

void ObjYWingDropBomb(WObject* object) {
    ObjYWing* const ship = static_cast<ObjYWing*>(object);
    if (0.0f == ship->mBombWait && ship->mBombs) {
        Placement place = ship->mPlace;
        BombDrop(&place, kBombYWing, 1.0f, 60.0f, 100, 50.0f, GetId(ship), true, false);
        ship->mBombWait = 0.2f;
        ship->mBombs--;
    }
}

void ObjYWingGlowStart(ShipGlow* glow, const WObject* ship, u8 kind) {
    glow->mKind = kind;
    fn_7FC76410(reinterpret_cast<EngineGlow*>(glow), 5, ship->mModel);
}

const u32* ObjYWingGlowBones(ShipGlow* glow) { return kEngineBones[glow->mKind]; }
const u32* ObjYWingFlamesBones(ShipFlames* flames) { return kEngineBones[flames->mKind]; }

void ObjYWingFlamesStart(ShipFlames* flames, const WObject* ship, u8 kind) {
    flames->mKind = kind;
    fn_7FC773D0(reinterpret_cast<EngineFlames*>(flames), ship->mPlace.x3c_, 100.0f, 400.0f, ship->mModel, 0.0f);
}

// The compiler's form of destructors: how > 0 frees the memory as well.
ObjYWing* ObjYWingDelete(ObjYWing* ship, s16 how) {
    if (ship) {
        SetTable(ship, 0x80, lbl_7FDD2B38);
        CloseFiring(reinterpret_cast<ObjectFront*>(ship));
        if (how > 0) WObjectFree(ship);
    }
    return ship;
}
