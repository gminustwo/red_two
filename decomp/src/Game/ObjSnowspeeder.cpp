#ifndef __MWERKS__
#define AI_CALLED [[clang::noinline]]   // the game's compiler expands three levels of constructors and calls the fourth
#endif
#include "Game/ObjSnowspeeder.hpp"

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
#include "Game/Wingmen.hpp"
#include "System/Heap.hpp"
#include "System/Runtime.hpp"

#ifndef __MWERKS__              // operator new is MemNew, which may return null
void* operator new(unsigned long size) { return MemNew(size); }
#endif

extern const u32 lbl_7FDD83D0[];    // OBJsnowSpeeder

enum { kDrawMirrored = kDrawMode3 | kDrawLowDetail | kDrawNoShadow | 2 };     // a guess

static inline void Approach(f32* x, f32 to, f32 step) {
    if (*x < to) {
        *x += step;
        if (*x > to) *x = to;
    } else if (*x > to) {
        *x -= step;
        if (*x < to) *x = to;
    }
}

void ObjSnowspeederUpdate(ObjSnowspeeder* ship) {
    AiFiringUpdate(ship);
    fn_7FD4F0B8(&ship->mEngine, &ship->mPlace, 0x7F);
    f32 step = 1.2f * gObjectDelta;
    if (ship->mBrakesTo == -1.0f) step *= 1.6666666f;
    for (int i = 0; i < 2; i++) {
        f32 both = ship->mFlapsTo[i] + ship->mBrakesTo;
        f32 to = both;
        if (both < -1.0f) to = -1.0f;
        Approach(&ship->mFlaps[i], to, step);
        Approach(&ship->mBrakes[i], ship->mBrakesTo, step);
    }
    fn_7FC99AC0(reinterpret_cast<u32*>(ship->mPose), 8, ship->mFlaps[0]);
    fn_7FC99AC0(reinterpret_cast<u32*>(ship->mPose), 0, ship->mFlaps[1]);
    fn_7FC99AC0(reinterpret_cast<u32*>(ship->mPose), 12, ship->mBrakes[0]);
    fn_7FC99AC0(reinterpret_cast<u32*>(ship->mPose), 4, ship->mBrakes[1]);
    fn_7FC99AE8(reinterpret_cast<u32*>(ship->mPose));
    ModelPoseFor(ship, ship->mModel);
    RaysMoveObject(ship, ship->mRays);
}

void ObjSnowspeederDraw(ObjSnowspeeder* ship, s32 pass) {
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
        case 5: ModelDraw(ship->mModel, 0, &matrix, kDrawMirrored, 0.0f); break;
        case 0:
            ModelShadow(ship->mModel, &matrix, ship->xdc_, 1.0f);
            ModelReflect(ship->mModel, &matrix);
            break;
        }
    }
    ship->mModel = own;
    ObjSnowspeederDrawPilots(ship, pass);
}

void ObjSnowspeederDrawPilots(ObjSnowspeeder* ship, s32 pass) {
    if (!ship->mPilots[0]) return;
    Mtx34 matrix;
    PlacementMatrix(&ship->mPlace, &matrix);
    for (int i = 0; i < ObjSnowspeeder::kNumPilots; i++) {
        Mtx34 seat;
        const s32 bone = i == 0 ? 0x2A : 0x2B;
        ModelBoneUnscaled(&seat, ship->mDetailed, &matrix, bone);
        ModelMoved(ship->mPilots[i]);
        switch (pass) {
        case 3: ModelDraw(ship->mPilots[i], 0, &seat, 0x98, 0.0f); break;
        case 1: ModelDraw(ship->mPilots[i], 0, &seat, 0, 0.0f); break;
        case 2: break;
        }
    }
}

void ObjSnowspeederUpdateAsleep(ObjSnowspeeder* ship) {
    if (!(ship->mFlags & kObjectSilent)) fn_7FD4F0B8(&ship->mEngine, &ship->mPlace, 0x7F);
    AiObjectUpdate(ship);
    ModelPoseFor(ship, ship->mModel);
    if (ship->mDetailed) {
        ObjSnowspeederPoseDetailed(ship);
        ModelPoseFor(ship, ship->mDetailed);
        ModelMoved(ship->mDetailed);
    }
    RaysMoveObject(ship, ship->mRays);
}

s32 ObjSnowspeederSceneCue(ObjSnowspeeder* ship, u32 r4, u32 cue, u32 value, f32 time) {
    switch (s32(cue)) {
    case 10:
    case 11: return 0;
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

void ObjSnowspeederPoseDetailed(ObjSnowspeeder* ship) {
    if (ship->mModel && ship->mDetailed) {
        ModelSetAnimFloat(ship->mDetailed, 0, 0, ModelAnimFloat(ship->mModel, 0, 0));
        ModelSetAnimFloat(ship->mDetailed, 4, 0, ModelAnimFloat(ship->mModel, 4, 0));
        ModelSetAnimFloat(ship->mDetailed, 8, 0, ModelAnimFloat(ship->mModel, 8, 0));
        ModelSetAnimFloat(ship->mDetailed, 12, 0, ModelAnimFloat(ship->mModel, 12, 0));
        ModelSetAnimFloat(ship->mDetailed, 16, 0, ModelAnimFloat(ship->mModel, 16, 0));
        ModelSetAnimFloat(ship->mDetailed, 20, 0, ModelAnimFloat(ship->mModel, 20, 0));
        ModelSetAnimTime(ship->mDetailed, 0.0f, 0);
    }
}

bool ObjSnowspeederSetDetailed(ObjSnowspeeder* ship, s32, const char* model) {
    ship->mDetailed = ModelNew(model, 0);
    ship->mDetailedPose = new BonePose(ship, ship->mDetailed);
    ship->mDetailedAnim = static_cast<const ModelAnim*>(LevelFindAnimation(model, nullptr));
    fn_7FC99A74(reinterpret_cast<u32*>(ship->mDetailedPose), ship->mDetailedAnim);
    ship->mPilots[0] = ModelNew("PilotPlayer", 0);
    ship->mPilots[1] = ModelNew("PilotPlayer", 0);
    ModelPose(ship->mPilots[0]);
    ModelPose(ship->mPilots[1]);
    ModelSetShadow(ship->mDetailed, 0, kShadowDetailed | kShadowShared);
    return true;
}

void ObjSnowspeederFire(ObjSnowspeeder* ship, AiGun*) {
    Placement muzzle;
    const s32 bones[ObjSnowspeeder::kNumGuns] = {8, 9};
    for (int i = 0; i < ObjSnowspeeder::kShotsAtOnce; i++) {
        ModelBonePlace(&muzzle, ship->mModel, &ship->mPlace, bones[ship->mGun]);
        WingmenAim(&gWingmen, ship, &muzzle);
        const ObjectId owner = GetId(ship);
        WeaponFire(&muzzle, kBoltPinkyRed, fn_7FC69078(3), owner, true, ship->mPlace.x3c_);
        if (ship->mGun < ObjSnowspeeder::kNumGuns - 1)
            ship->mGun++;
        else
            ship->mGun = 0;
        fn_7FD512F8(0xB4, &muzzle, 0);
    }
}

void ObjSnowspeederTurning(ObjSnowspeeder* ship, f32 turn) {
    s32 side;
    if (turn > 0.0f) {
        turn = -turn;
        side = 0;
    } else {
        side = 1;
    }
    ship->mFlapsTo[side ^ 1] = 0.0f;
    turn = 30.0f * turn;
    if (turn < -1.0f) turn = -1.0f;
    ship->mFlapsTo[side] = turn;
}

void ObjSnowspeederFaster(ObjSnowspeeder* ship, f32 faster) {
    if (faster < -3.0f || ship->mPlace.x3c_ < 60.0f) {
        ship->mBrakesTo = -1.0f;
    } else if (faster >= 0.0f) {
        ship->mBrakesTo = 0.0f;
    } else {
        faster = 0.5f * faster;
        if (faster < -0.5f) faster = -0.5f;
        ship->mBrakesTo = faster;
    }
}

// The compiler's form of destructors: how > 0 frees the memory as well.
ObjSnowspeeder* ObjSnowspeederDelete(ObjSnowspeeder* ship, s16 how) {
    if (ship) {
        SetTable(ship, 0x80, lbl_7FDD83D0);
        CloseFiring(reinterpret_cast<ObjectFront*>(ship));
        if (how > 0) WObjectFree(ship);
    }
    return ship;
}

// ---- What makes it and takes it away

struct NewSpeederEngine : EngineSound {
    NewSpeederEngine() { Init(); }
};
struct NewSnowspeeder : NewFiring, NewSpeederEngine {       // a base class: it comes before the table
    TABLE(NewSnowspeeder)
    u8 x2b0_[0x4C];

    NewSnowspeeder() { SET_TABLE(lbl_7FDD83D0); }
};
CHECK_SIZEOF(NewSnowspeeder, sizeof(ObjSnowspeeder));

WObject* ObjSnowspeederNew() {
    NewSnowspeeder* const ship = new NewSnowspeeder;
    return reinterpret_cast<WObject*>(ship);
}

bool ObjSnowspeederInit(ObjSnowspeeder* ship, const AiModelInfo* info, const LevelObject* record) {
    ship->mFlaps[0] = 0.0f;
    ship->mFlaps[1] = 0.0f;
    ship->mBrakes[0] = 0.0f;
    ship->mBrakes[1] = 0.0f;
    ship->mFlapsTo[0] = 0.0f;
    ship->mFlapsTo[1] = 0.0f;
    ship->mBrakesTo = 0.0f;
    AiHoverInit(&ship->mHover);
    AiObjectAddKinds(ship, record, 0, 1, 1, 0);
    WObjectAddKind(ship, 8);
    WObjectAddKind(ship, 9);
    WObjectAddKind(ship, 0x22);
    WObjectAddKind(ship, 0x2A);
    WObjectAddKind(ship, RangeKind(info->mFlags));
    AiFiringInit(ship, "", info->mModel, record, reinterpret_cast<AiGunFire>(ObjSnowspeederFire), 0);
    ship->mPose = new BonePose(ship, ship->mModel);
    ship->mAnim = static_cast<const ModelAnim*>(LevelFindAnimation(info->mModel, nullptr));
    fn_7FC99A74(reinterpret_cast<u32*>(ship->mPose), ship->mAnim);
    ship->mCable = kNoObject;
    ship->mGun = 0;
    if (!gGame.mInScene)
        fn_7FD4EFD4(&ship->mEngine, 0xAF, 0xB2, 0x7F, false, 0.0f, 0.0f);
    else
        fn_7FD4EFD4(&ship->mEngine, 0xB1, 0xB3, 0x7F, false, 0.0f, 0.0f);
    ship->mRays = RaysAddObject(ship);
    ship->mPilots[1] = 0;
    ship->mPilots[0] = 0;
    ship->mDetailed = 0;
    WObjectAddKind(ship, 0x34);
    ModelSetShadow(ship->mModel, 0, kShadowDetailed | kShadowShared);
    return true;
}

void ObjSnowspeederDestroy(ObjSnowspeeder* ship) {
    RaysRemoveObject(ship->mRays);
    if (ship->mDetailed) {
        ModelDelete(ship->mPilots[0]);
        ModelDelete(ship->mPilots[1]);
        ModelDelete(ship->mDetailed);
        fn_7FC99A08(reinterpret_cast<u32*>(ship->mDetailedPose), 1);
    }
    if (ship->mCable) ObjectDeleteById(ship->mCable);
    fn_7FD4F068(&ship->mEngine);
    fn_7FC99A08(reinterpret_cast<u32*>(ship->mPose), 1);
    AiMovingDestroy(ship);
}
