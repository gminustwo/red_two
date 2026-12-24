#ifndef __MWERKS__
#define AI_CALLED [[clang::noinline]]   // the game calls the constructor of AI here
#endif

#include "Game/ObjCloudCar.hpp"
#include "Game/Game.hpp"

#include "Engine/Math.hpp"
#include "Engine/ModelPackage.hpp"
#include "Engine/Placement.hpp"
#include "Game/Ai.hpp"
#include "Game/AiObjects.hpp"
#include "Game/Level.hpp"
#include "Game/NewObject.hpp"
#include "Game/ObjectRegistry.hpp"
#include "Game/RayTests.hpp"
#include "Game/Sounds.hpp"
#include "System/Runtime.hpp"
#include "System/Str.hpp"

extern const u32 lbl_7FDD533C[];    // OBJcloudCar
extern const u32 lbl_7FDC0B50[], lbl_7FDD523C[];    // the glow and the flames: the player's craft's and its own
extern const u32 lbl_7FDC0AE4[], lbl_7FDD51A0[];

enum { kDrawMirrored = kDrawMode3 | kDrawLowDetail | kDrawNoShadow | 2 };     // a guess

static const u32 kEngineBones[2][2] = {{2, 3}, {0, 0}};

struct NewCloudCarShip : NewFiring, ShipEngine {
    TABLE(NewCloudCarShip)
    u8 x2b0_[4];
    NewShipGlow mGlow;
    NewShipFlames mFlames;

    NewCloudCarShip() : mGlow(lbl_7FDC0B50, lbl_7FDD523C), mFlames(lbl_7FDC0AE4, lbl_7FDD51A0) { SET_TABLE(lbl_7FDD533C); }
};
CHECK_SIZEOF(NewCloudCarShip, sizeof(ObjCloudCar));

WObject* ObjCloudCarNew() { return reinterpret_cast<WObject*>(new NewCloudCarShip); }

bool ObjCloudCarInit(ObjCloudCar* ship, const LevelObject* record) {
    ObjCloudCarSetUp(ship, reinterpret_cast<const AiModelInfo*>(&record->mFlags), record);
    return true;
}

bool ObjCloudCarSetUp(ObjCloudCar* ship, const AiModelInfo* info, const LevelObject* record) {
    AiObjectAddKinds(ship, record, 0, 2, 3, false);
    WObjectAddKind(ship, 8);
    WObjectAddKind(ship, 9);
    WObjectAddKind(ship, 0x22);
    WObjectAddKind(ship, 0x2A);
    WObjectAddKind(ship, RangeKind(info->mFlags));
    WObjectAddKind(ship, 0x35);
    AiFiringInit(ship, "", info->mModel, record, reinterpret_cast<AiGunFire>(ObjCloudCarFire), 0);
    if (StrCompare(info->mModel, "cloudcar_wm") == 0) ship->mGunSet = 0;
    ship->mGun = 0;
    WObjectAddKind(ship, 0x37);
    ObjCloudCarGlowStart(&ship->mGlow, ship, ship->mGunSet);
    ObjCloudCarFlamesStart(&ship->mFlames, ship, ship->mGunSet);
    if (!gGame.mInScene)
        fn_7FD4EFD4(&ship->mEngine, 0xC2, 0xC5, 0x7F, false, 0.0f, 0.0f);
    else
        fn_7FD4EFD4(&ship->mEngine, 0xC4, 0xC6, 0x7F, false, 0.0f, 0.0f);
    ship->mRays = RaysAddObject(ship);
    WObjectAddKind(ship, 0x34);
    ModelSetShadow(ship->mModel, 0, kShadowDetailed | kShadowShared);
    return true;
}

void ObjCloudCarDestroy(ObjCloudCar* ship) {
    RaysRemoveObject(ship->mRays);
    fn_7FC4F340(&ship->mGlow);
    fn_7FD4F068(&ship->mEngine);
    AiMovingDestroy(ship);
}

void ObjCloudCarUpdate(ObjCloudCar* ship) {
    AiFiringUpdate(ship);
    fn_7FD4F0B8(&ship->mEngine, &ship->mPlace, 0x7F);
    fn_7FC3DBE8(&ship->mFlames, reinterpret_cast<Craft*>(ship), false);
    RaysMoveObject(ship, ship->mRays);
}

void ObjCloudCarDraw(ObjCloudCar* ship, s32 pass) {
    if (ship->mModel) {
        Mtx34 matrix;
        PlacementMatrix(&ship->mPlace, &matrix);
        switch (pass) {
        case 3: ModelDraw(ship->mModel, 0, &matrix, 0x98, 0.0f); break;
        case 1: ship->xdc_ = ModelDraw(ship->mModel, 0, &matrix, 0, 0.0f); break;
        case 2:
            if (ship->xdc_) {
                fn_7FC3DACC(&ship->mGlow, &ship->mPlace, pass);
                fn_7FC3DD88(&ship->mFlames, &ship->mPlace, pass);
            }
            break;
        case 0: ModelShadow(ship->mModel, &matrix, ship->xdc_, 1.0f); break;
        case 5: ModelDraw(ship->mModel, 0, &matrix, kDrawMirrored, 0.0f); break;
        }
    }
}

void ObjCloudCarUpdateAsleep(ObjCloudCar* ship) {
    if (!(ship->mFlags & kObjectSilent)) fn_7FD4F0B8(&ship->mEngine, &ship->mPlace, 0x7F);
    AiObjectUpdate(ship);
    ModelPoseFor(ship, ship->mModel);
    fn_7FC3DBE8(&ship->mFlames, reinterpret_cast<Craft*>(ship), true);
    RaysMoveObject(ship, ship->mRays);
}

s32 ObjCloudCarSceneCue(ObjCloudCar* ship, u32 r4, u32 cue, u32 value, f32 time) {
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

void ObjCloudCarFire(ObjCloudCar*, AiGun*) {}

void ObjCloudCarGlowStart(ShipGlow* glow, const WObject* ship, u8 kind) {
    glow->mKind = kind;
    fn_7FC76410(reinterpret_cast<EngineGlow*>(glow), 4, ship->mModel);
}

const u32* ObjCloudCarGlowBones(ShipGlow* glow) { return kEngineBones[glow->mKind]; }

const u32* ObjCloudCarFlamesBones(ShipFlames* flames) { return kEngineBones[flames->mKind]; }

void ObjCloudCarFlamesStart(ShipFlames* flames, const WObject* ship, u8 kind) {
    flames->mKind = kind;
    fn_7FC773D0(reinterpret_cast<EngineFlames*>(flames), ship->mPlace.x3c_, 100.0f, 400.0f, ship->mModel, 0.0f);
}

// The compiler's form of destructors: how > 0 frees the memory as well.
ObjCloudCar* ObjCloudCarDelete(ObjCloudCar* ship, s16 how) {
    if (ship) {
        SetTable(ship, 0x80, lbl_7FDD533C);
        CloseFiring(reinterpret_cast<ObjectFront*>(ship));
        if (how > 0) WObjectFree(ship);
    }
    return ship;
}
