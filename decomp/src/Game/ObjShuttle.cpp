#ifndef __MWERKS__
#define AI_CALLED [[clang::noinline]]   // the game calls the constructor of AI here
#endif

#include "Game/ObjShuttle.hpp"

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
#include "System/Runtime.hpp"
#include "System/Str.hpp"

extern const u32 lbl_7FDD14CC[];    // OBJimperialShuttle, and behind it its lights
enum { kLightsTable = 41 };
extern const u32 lbl_7FDC3AAC[], lbl_7FDD15D0[];        // the lights' base classes
extern const u32 lbl_7FDC3E60[], lbl_7FDD131C[];        // the glow and the flames: the player's craft's and its own
extern const u32 lbl_7FDC3DF4[], lbl_7FDD1278[];

extern const GlowGroup kShuttleLights[1];
extern const u32 kShuttleLightBones[1][8];
extern const u32 kShuttleEngineBones[2][6];
extern const u32 kShuttleFlameBones[2][2];

enum { kDrawMirrored = kDrawMode3 | kDrawLowDetail | kDrawNoShadow | 2 };     // a guess

// The object is a member here, for the reason that Shuttle.cpp gives.
// The table is set before the glow's constructor runs.
struct NewShuttleGuns {
    u8 mGun, mGunSet;

    NewShuttleGuns(void* shuttle) {
        SetTable(shuttle, 0x80, lbl_7FDD14CC);
        SetTable(shuttle, 0x354, lbl_7FDD14CC + kLightsTable);
    }
};
struct NewShuttleShip {
    NewWinged mShip;
    ShipEngine mEngine;
    NewShuttleLights mLights;
    NewShuttleGuns mGuns;
    NewShipGlow mGlow;
    NewShipFlames mFlames;
    u8 x5e8_[0x10];

    NewShuttleShip() : mGuns(this), mGlow(lbl_7FDC3E60, lbl_7FDD131C), mFlames(lbl_7FDC3DF4, lbl_7FDD1278) {}
    static void* operator new(unsigned long size)              // only declared, as in Craft
#ifdef __MWERKS__
        ;
#else
        noexcept { return WObjectNew(size); }
#endif
};
CHECK_SIZEOF(NewShuttleShip, sizeof(ObjShuttle));

WObject* ObjShuttleNew() { return reinterpret_cast<WObject*>(new NewShuttleShip); }

bool ObjShuttleInit(ObjShuttle* shuttle, const LevelObject* record) {
    AiObjectAddKinds(shuttle, record, 0, 0, 2, false);
    WObjectAddKind(shuttle, 8);
    WObjectAddKind(shuttle, 9);
    WObjectAddKind(shuttle, 0x33);
    WObjectAddKind(shuttle, 0x35);
    WObjectAddKind(shuttle, 0x22);
    WObjectAddKind(shuttle, 0x37);
    WObjectAddKind(shuttle, 0x29);
    AiWingedInit(shuttle, "", record->mModel, record, reinterpret_cast<AiGunFire>(ObjShuttleFire),
                 reinterpret_cast<const AiModelInfo*>(&record->mFlags), 0x1C);
    if (StrCompareNoCase(record->mModel, "imperialshuttle_wm") == 0) shuttle->mGunSet = 0;
    shuttle->mGun = 0;
    ObjShuttleGlowStart(&shuttle->mGlow, shuttle, shuttle->mGunSet);
    ObjShuttleFlamesStart(&shuttle->mFlames, shuttle, shuttle->mGunSet);
    if (gGame.mInScene)
        fn_7FD4EFD4(&shuttle->mEngine, 0xC8, 0xCB, 0x7F, false, 0.0f, 0.0f);
    else
        fn_7FD4EFD4(&shuttle->mEngine, 0xCA, 0xCC, 0x7F, false, 0.0f, 0.0f);
    GlowLightsOpen(&shuttle->mLights);
    shuttle->mRays = RaysAddObject(shuttle);
    shuttle->mDetailed = 0;
    WObjectAddKind(shuttle, 0x34);
    ModelSetShadow(shuttle->mModel, 0, kShadowDetailed | kShadowShared);
    ModelSetReflects(shuttle->mModel);
    return true;
}

void ObjShuttleDestroy(ObjShuttle* shuttle) {
    RaysRemoveObject(shuttle->mRays);
    if (shuttle->mDetailed) {
        ModelDelete(shuttle->mDetailed);
        fn_7FC99A08(reinterpret_cast<u32*>(shuttle->mDetailedPose), 1);
    }
    fn_7FC59D98(&shuttle->mGlow);
    GlowLightsClose(&shuttle->mLights);
    fn_7FD4F068(&shuttle->mEngine);
    AiWingedDestroy(shuttle);
}

const GlowGroup* ObjShuttleLightGroups(GlowLights*, u32* count) {
    *count = 1;
    return kShuttleLights;
}

const u32* ObjShuttleLightBones(GlowLights*, u32 group) { return kShuttleLightBones[group]; }

void ObjShuttleUpdate(ObjShuttle* shuttle) {
    AiWingedUpdate(shuttle);
    fn_7FD4F0B8(&shuttle->mEngine, &shuttle->mPlace, 0x7F);
    GlowLightsUpdate(&shuttle->mLights, shuttle);
    fn_7FC3DBE8(&shuttle->mFlames, reinterpret_cast<Craft*>(shuttle), false);
    RaysMoveObject(shuttle, shuttle->mRays);
}

void ObjShuttleDraw(ObjShuttle* shuttle, s32 pass) {
    const u32 model = shuttle->mModel;
    if (shuttle->mDetailed) {
        ModelSetX154(shuttle->mDetailed, ModelX154(model));
        shuttle->mModel = shuttle->mDetailed;
    }
    if (shuttle->mModel) {
        Mtx34 matrix;
        PlacementMatrix(&shuttle->mPlace, &matrix);
        switch (pass) {
        case 3: ModelDraw(shuttle->mModel, 0, &matrix, 0x98, 0.0f); break;
        case 1: shuttle->xdc_ = ModelDraw(shuttle->mModel, 0, &matrix, 0, 0.0f); break;
        case 2:
            if (!shuttle->xdc_) break;
            shuttle->mModel = model;
            fn_7FC3DACC(&shuttle->mGlow, &shuttle->mPlace, pass);
            fn_7FC3DD88(&shuttle->mFlames, &shuttle->mPlace, pass);
            break;
        case 5: ModelDraw(shuttle->mModel, 0, &matrix, kDrawMirrored, 0.0f); break;
        case 0:
            ModelShadow(shuttle->mModel, &matrix, shuttle->xdc_, 1.0f);
            ModelReflect(shuttle->mModel, &matrix);
            break;
        }
    }
    shuttle->mModel = model;
}

void ObjShuttleUpdateAsleep(ObjShuttle* shuttle) {
    fn_7FD4F0B8(&shuttle->mEngine, &shuttle->mPlace, 0x7F);
    ModelPoseFor(shuttle, shuttle->mModel);
    if (shuttle->mDetailed) {
        ObjShuttlePoseDetailed(shuttle);
        ModelPoseFor(shuttle, shuttle->mDetailed);
        ModelMoved(shuttle->mDetailed);
    }
    GlowLightsUpdate(&shuttle->mLights, shuttle);
    fn_7FC3DBE8(&shuttle->mFlames, reinterpret_cast<Craft*>(shuttle), true);
    RaysMoveObject(shuttle, shuttle->mRays);
}

#define COPY_FLOAT(offset) ModelSetAnimFloat(shuttle->mDetailed, offset, 0, ModelAnimFloat(shuttle->mModel, offset, 0))

void ObjShuttlePoseDetailed(ObjShuttle* shuttle) {
    if (shuttle->mModel && shuttle->mDetailed) {
        COPY_FLOAT(0x2C);
        COPY_FLOAT(0x28);
        COPY_FLOAT(0x1C);
        COPY_FLOAT(0x24);
        COPY_FLOAT(0x20);
        COPY_FLOAT(0x34);
        COPY_FLOAT(0x30);
        ModelSetAnimTime(shuttle->mDetailed, 0.0f, 0);
    }
}

bool ObjShuttleSetDetailed(ObjShuttle* shuttle, s32, const char* model) {
    shuttle->mDetailed = ModelNew(model, 0);
    shuttle->mCalamari = false;
    ModelSetCallback(shuttle->mDetailed, 0, 0, reinterpret_cast<ModelCallback>(ObjShuttleDrawCallback));
    shuttle->mDetailedPose = new BonePose(shuttle, shuttle->mDetailed);
    shuttle->mDetailedAnim = static_cast<const ModelAnim*>(LevelFindAnimation(model, nullptr));
    fn_7FC99A74(reinterpret_cast<u32*>(shuttle->mDetailedPose), shuttle->mDetailedAnim);
    ModelSetShadow(shuttle->mDetailed, 0, kShadowDetailed | kShadowShared);
    ModelSetReflects(shuttle->mDetailed);
    return true;
}

void ObjShuttleDrawCallback(ObjShuttle* shuttle, ModelDrawPart* part) { fn_7FD61330(shuttle, 1, shuttle->mCalamari, 13, part); }

void ObjShuttleOpenSound(ObjShuttle* shuttle) { fn_7FD512F8(0xCE, &shuttle->mPlace, 0); }

void ObjShuttleCloseSound(ObjShuttle* shuttle) { fn_7FD512F8(0xCF, &shuttle->mPlace, 0); }

void ObjShuttleFire(ObjShuttle* shuttle, AiGun*) {
    Placement muzzle;
    const s32 bones[2][ObjShuttle::kNumGuns] = {{10, 9, 12, 13}, {0, 0, 0, 0}};
    ModelBonePlace(&muzzle, shuttle->mModel, &shuttle->mPlace, bones[shuttle->mGunSet][shuttle->mGun]);
    WeaponFire(&muzzle, 0, fn_7FC69078(8), GetId(shuttle), true, shuttle->mPlace.x3c_);
    fn_7FD512F8(0xCD, &muzzle, 0);
    if (shuttle->mGun < ObjShuttle::kNumGuns - 1)
        shuttle->mGun++;
    else
        shuttle->mGun = 0;
}

void ObjShuttleGlowStart(ShipGlow* glow, const WObject* object, u8 kind) {
    glow->mKind = kind;
    fn_7FC76410(reinterpret_cast<EngineGlow*>(glow), 16, object->mModel);
}

const u32* ObjShuttleGlowBones(ShipGlow* glow) { return kShuttleEngineBones[glow->mKind]; }

const u32* ObjShuttleFlamesBones(ShipFlames* flames) { return kShuttleFlameBones[flames->mKind]; }

void ObjShuttleFlamesStart(ShipFlames* flames, const WObject* object, u8 kind) {
    flames->mKind = kind;
    fn_7FC773D0(reinterpret_cast<EngineFlames*>(flames), object->mPlace.x3c_, 100.0f, 400.0f, object->mModel, 0.0f);
}

// The compiler's form of destructors: how > 0 frees the memory as well.
ObjShuttle* ObjShuttleDelete(ObjShuttle* shuttle, s16 how) {
    if (shuttle) {
        SetTable(shuttle, 0x80, lbl_7FDD14CC);
        SetTable(shuttle, 0x354, lbl_7FDD14CC + kLightsTable);
        CloseWingedByCall(reinterpret_cast<ObjectFront*>(shuttle));
        if (how > 0) WObjectFree(shuttle);
    }
    return shuttle;
}
