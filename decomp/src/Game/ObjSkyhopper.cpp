#ifndef __MWERKS__
#define AI_CALLED [[clang::noinline]]   // the game calls the constructor of AI here
#endif

#include "Game/ObjSkyhopper.hpp"

#include "Engine/ModelPackage.hpp"
#include "Engine/Placement.hpp"
#include "Game/Ai.hpp"
#include "Game/AiObjects.hpp"
#include "Game/Bolts.hpp"
#include "Game/CraftWeapons.hpp"
#include "Game/NewObject.hpp"
#include "Game/ObjectRegistry.hpp"
#include "Game/RayTests.hpp"
#include "Game/Sounds.hpp"
#include "System/Str.hpp"

extern const u32 lbl_7FDBF3C0[];    // the tables of virtual functions: FXCraftPlasma,
extern const u32 lbl_7FDBF3FC[];    // and PLAYERcraftGlowFX
extern const u32 lbl_7FDCF9CC[];    // OBJskyhopper
extern const u32 lbl_7FDC4954[], lbl_7FDCF8C8[];    // the glow and the flames: the player's craft's and its own
extern const u32 lbl_7FDC48E8[], lbl_7FDCF828[];

extern const u32 kSkyhopperEngineBones[2];

static inline u8 GetGunSet(const ObjSkyhopper* hopper) { return hopper->mGunSet; }

struct NewSkyhopper : NewFiring, ShipEngine {
    TABLE(NewSkyhopper)
    u8 x2b0_[4];
    NewShipGlow mGlow;
    NewShipFlames mFlames;

    NewSkyhopper() : mGlow(lbl_7FDC4954, lbl_7FDCF8C8), mFlames(lbl_7FDC48E8, lbl_7FDCF828) { SET_TABLE(lbl_7FDCF9CC); }
};
CHECK_SIZEOF(NewSkyhopper, sizeof(ObjSkyhopper));

WObject* ObjSkyhopperNew() { return reinterpret_cast<WObject*>(new NewSkyhopper); }

bool ObjSkyhopperInit(ObjSkyhopper* hopper, const AiModelInfo* info, const LevelObject* record) {
    AiObjectAddKinds(hopper, record, 0, 1, 1, false);
    WObjectAddKind(hopper, 8);
    WObjectAddKind(hopper, 9);
    WObjectAddKind(hopper, 0x22);
    WObjectAddKind(hopper, 0x2A);
    WObjectAddKind(hopper, RangeKind(info->mFlags));
    AiFiringInit(hopper, "", info->mModel, record, reinterpret_cast<AiGunFire>(ObjSkyhopperFire), 0);
    if (StrCompare(info->mModel, "skyhopper_wm") == 0) hopper->mGunSet = 0;
    hopper->mGun = 0;
    WObjectAddKind(hopper, 0x37);
    ObjSkyhopperGlowStart(&hopper->mGlow, hopper, hopper->mGunSet);
    ObjSkyhopperFlamesStart(&hopper->mFlames, hopper, hopper->mGunSet);
    if (!gGame.mInScene)
        fn_7FD4EFD4(&hopper->mEngine, 0xD1, 0xD4, 0x7F, false, 0.0f, 0.0f);
    else
        fn_7FD4EFD4(&hopper->mEngine, 0xD3, 0xD5, 0x7F, false, 0.0f, 0.0f);
    hopper->mRays = RaysAddObject(hopper);
    WObjectAddKind(hopper, 0x34);
    ModelSetShadow(hopper->mModel, 0, kShadowDetailed | kShadowShared);
    return true;
}

void ObjSkyhopperDestroy(ObjSkyhopper* hopper) {
    RaysRemoveObject(hopper->mRays);
    fn_7FC5B758(&hopper->mGlow);
    fn_7FD4F068(&hopper->mEngine);
    AiMovingDestroy(hopper);
}

void ShipFlamesNew(ShipFlames* flames) { flames->mTable = lbl_7FDBF3C0; }

void ShipGlowNew(ShipGlow* glow) {
    glow->mTable = lbl_7FDBF40C;
    glow->mTable = lbl_7FDBF3FC;
    glow->x250_ = true;
}

void ObjSkyhopperUpdate(ObjSkyhopper* hopper) {
    AiFiringUpdate(hopper);
    fn_7FD4F0B8(&hopper->mEngine, &hopper->mPlace, 0x7F);
    fn_7FC3DBE8(&hopper->mFlames, reinterpret_cast<Craft*>(hopper), false);
    RaysMoveObject(hopper, hopper->mRays);
}

void ObjSkyhopperDraw(ObjSkyhopper* hopper, s32 pass) {
    if (hopper->mModel) {
        Mtx34 matrix;
        PlacementMatrix(&hopper->mPlace, &matrix);
        switch (pass) {
        case 3: ModelDraw(hopper->mModel, 0, &matrix, 0x98, 0.0f); break;
        case 1: hopper->xdc_ = ModelDraw(hopper->mModel, 0, &matrix, 0, 0.0f); break;
        case 2:
            if (!hopper->xdc_) break;
            fn_7FC3DACC(&hopper->mGlow, &hopper->mPlace, pass);
            fn_7FC3DD88(&hopper->mFlames, &hopper->mPlace, pass);
            break;
        case 0: ModelShadow(hopper->mModel, &matrix, hopper->xdc_, 1.0f); break;
        }
    }
}

void ObjSkyhopperUpdateAsleep(ObjSkyhopper* hopper) {
    if (!(hopper->mFlags & kObjectSilent)) fn_7FD4F0B8(&hopper->mEngine, &hopper->mPlace, 0x7F);
    AiObjectUpdate(hopper);
    ModelPoseFor(hopper, hopper->mModel);
    fn_7FC3DBE8(&hopper->mFlames, reinterpret_cast<Craft*>(hopper), true);
    RaysMoveObject(hopper, hopper->mRays);
}

s32 ObjSkyhopperSceneCue(ObjSkyhopper* hopper, u32 r4, u32 cue, u32 value, f32 time) {
    switch (s32(cue)) {
    case 8:
        if (s32(r4) == 0) {
            hopper->mFlags |= kObjectSilent;
            fn_7FD4E1B8(&hopper->mEngine);
            return 1;
        }
        if (s32(r4) == 2) {
            hopper->mFlags &= ~kObjectSilent;
            fn_7FD4E20C(&hopper->mEngine);
            return 3;
        }
        break;
    default: return AiFiringSceneCue(hopper, r4, cue, value, time);
    }
    return 0;
}

void ObjSkyhopperFire(ObjSkyhopper* hopper, AiGun*) {
    Placement muzzle;
    const s32 bones[2][1] = {{4}, {4}};
    const s32 bone = bones[GetGunSet(hopper)][hopper->mGun];
    ModelBonePlace(&muzzle, hopper->mModel, &hopper->mPlace, bone);
    WeaponFire(&muzzle, 1, fn_7FC69078(3), GetId(hopper), true, hopper->mPlace.x3c_);
    fn_7FD512F8(0xA6, &muzzle, 0);
}

void ObjSkyhopperGlowStart(ShipGlow* glow, const WObject* object, u8 kind) {
    glow->mKind = kind;
    fn_7FC76410(reinterpret_cast<EngineGlow*>(glow), 17, object->mModel);
}

const u32* ObjSkyhopperGlowBones(ShipGlow* glow) { return &kSkyhopperEngineBones[glow->mKind]; }

const u32* ObjSkyhopperFlamesBones(ShipFlames* flames) { return &kSkyhopperEngineBones[flames->mKind]; }

void ObjSkyhopperFlamesStart(ShipFlames* flames, const WObject* object, u8 kind) {
    flames->mKind = kind;
    fn_7FC773D0(reinterpret_cast<EngineFlames*>(flames), object->mPlace.x3c_, 100.0f, 400.0f, object->mModel, 0.0f);
}

// The compiler's form of destructors: how > 0 frees the memory as well.
ObjSkyhopper* ObjSkyhopperDelete(ObjSkyhopper* hopper, s16 how) {
    if (hopper) {
        SetTable(hopper, 0x80, lbl_7FDCF9CC);
        CloseFiring(reinterpret_cast<ObjectFront*>(hopper));
        if (how > 0) WObjectFree(hopper);
    }
    return hopper;
}
