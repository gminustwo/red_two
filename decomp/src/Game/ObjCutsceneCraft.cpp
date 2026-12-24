#include "Game/ObjCutsceneCraft.hpp"

#include "Engine/Math.hpp"
#include "Engine/ModelPackage.hpp"
#include "Engine/Placement.hpp"
#include "Game/AiObjects.hpp"
#include "Game/CraftWeapons.hpp"
#include "Game/EngineGlow.hpp"
#include "Game/Game.hpp"
#include "Game/Level.hpp"
#include "Game/NewObject.hpp"
#include "Game/ObjShips.hpp"
#include "Game/ObjectRegistry.hpp"
#include "Game/RayTests.hpp"
#include "Game/Scene.hpp"
#include "Game/ShotFlash.hpp"
#include "Game/TowCable.hpp"
#include "Sdk/String.hpp"
#include "System/Heap.hpp"
#include "System/Str.hpp"

#ifndef __MWERKS__
void* operator new(unsigned long size) { return MemNew(size); }
#endif

extern const u32 lbl_7FDE2054[];    // OBJcutsceneCraft

enum { kLevelParty = 22 };

struct CutsceneEngine : EngineSound {
    CutsceneEngine() { Init(); }
};

// The engine is a member; as a base it gets the order in which the game sets everything up.
struct NewCutsceneCraft : NewObject, CutsceneEngine {
    TABLE(NewCutsceneCraft)
    u8 x1b4_[0x44];

    NewCutsceneCraft() { SET_TABLE(lbl_7FDE2054); }
};
CHECK_SIZEOF(NewCutsceneCraft, sizeof(ObjCutsceneCraft));

ObjCutsceneCraft* ObjCutsceneCraftNew() { return reinterpret_cast<ObjCutsceneCraft*>(new NewCutsceneCraft); }

// The compiler's form of destructors: how > 0 frees the memory as well.
ObjCutsceneCraft* ObjCutsceneCraftDelete(ObjCutsceneCraft* craft, s16 how) {
    if (craft) {
        SetTable(craft, 0x80, lbl_7FDE2054);
        WObjectDelete(craft, 0);
        if (how > 0) WObjectFree(craft);
    }
    return craft;
}

static const s32 kGunBones[2] = {0, 0};

bool ObjCutsceneCraftFire(ObjCutsceneCraft* craft, s32 gun) {
    switch (craft->mShip) {
    case 12:
        switch (gun) {
        case 0: {
            Placement muzzle;
            const ObjectId owner = GetId(craft);
            f32 width = 0.22f;
            f32 length = 25.0f;
            f32 speed = 600.0f;
            f32 flashLength = 2.25f;
            f32 flashSize;
            f32 speedUp = 6000.0f;
            f32 from = 50.0f;
            flashSize = 0.187f;
            width /= 2.0f;
            length /= 2.0f;
            s32 bone;
            u8 i, n;
            for (n = i = 0; i < 2; n++, i++) {
                bone = kGunBones[n];
                ModelBonePlace(&muzzle, craft->mModel, &craft->mPlace, bone);
                MuzzleFlash(owner, bone, 4, flashSize, flashLength, 0.26f * -flashLength);
                BoltFire(&muzzle, 4, 0, owner, true, width, length, speed, craft->mPlace.x3c_, 0.0f, speedUp, from);
                fn_7FD512F8(0x56, &muzzle, 0);
                ShotFlashAdd(3, &muzzle.mPos, 0xFF, 0.5f, 5.0f);
            }
            break;
        }
        }
        return true;
    }
    return false;
}

void ObjCutsceneCraftUpdate(ObjCutsceneCraft*) {}

void ObjCutsceneCraftUpdateAsleep(ObjCutsceneCraft* craft) {
    if (craft->mShip == 10) PlacementRotateAxis(&craft->mPlace, kAxisX, 90.0f);
    ModelPoseFor(craft, craft->mModel);
    RaysMoveObject(craft, craft->mRays);
    if (craft->mDetailed) {
        ObjCutsceneCraftPoseDetailed(craft);
        ModelPoseFor(craft, craft->mDetailed);
        ModelMoved(craft->mDetailed);
    }
    if (craft->mFlames[0]) fn_7FC3DBE8(craft->mFlames[0], reinterpret_cast<Craft*>(craft), true);
    if (craft->mFlames[1]) fn_7FC3DBE8(craft->mFlames[1], reinterpret_cast<Craft*>(craft), true);
    fn_7FD4F0B8(&craft->mEngine, &craft->mPlace, 0x7F);
}

void ObjCutsceneCraftDraw(ObjCutsceneCraft* craft, s32 pass) {
    const ModelHandle own = craft->mModel;
    if (craft->mDetailed) {
        ModelSetX154(craft->mDetailed, ModelX154(own));
        craft->mModel = craft->mDetailed;
    }
    Mtx34 matrix;
    PlacementMatrix(&craft->mPlace, &matrix);
    switch (pass) {
    case 1: craft->xdc_ = ModelDraw(craft->mModel, 0, &matrix, 0, 0.0f); break;
    case 3: ModelDraw(craft->mModel, 0, &matrix, 0x98, 0.0f); break;
    case 2:
        if (craft->xdc_) {
            craft->mModel = own;
            if (craft->mGlows[0]) fn_7FC3DACC(craft->mGlows[0], &craft->mPlace, pass);
            if (craft->mGlows[1]) fn_7FC3DACC(craft->mGlows[1], &craft->mPlace, pass);
            if (craft->mFlames[0]) fn_7FC3DD88(craft->mFlames[0], &craft->mPlace, pass);
            if (craft->mFlames[1]) fn_7FC3DD88(craft->mFlames[1], &craft->mPlace, pass);
        }
        break;
    }
    craft->mModel = own;
    ObjCutsceneCraftDrawPilots(craft, pass);
}

void ObjCutsceneCraftDrawPilots(ObjCutsceneCraft* craft, s32 pass) {
    Mtx34 matrix;
    PlacementMatrix(&craft->mPlace, &matrix);
    for (s32 i = 0; i < ObjCutsceneCraft::kNumPilots; i++) {
        if (craft->mPilots[i]) {
            Mtx34 seat;
            ModelBoneUnscaled(&seat, craft->mDetailed, &matrix, craft->mPilotBones[i]);
            ModelMoved(craft->mPilots[i]);
            switch (pass) {
            case 3: ModelDraw(craft->mPilots[i], 0, &seat, 0x98, 0.0f); break;
            case 1: ModelDraw(craft->mPilots[i], 0, &seat, 0, 0.0f); break;
            case 2: break;
            }
        }
    }
}

s32 ObjCutsceneCraftDamage(ObjCutsceneCraft*, HitInfo*) { return -1; }

bool ObjCutsceneCraftX44(ObjCutsceneCraft*) { return true; }

static inline s32 Smaller(s32 a, s32 b) { return a > b ? b : a; }

s32 ObjCutsceneCraftSceneCue(ObjCutsceneCraft* craft, u32 r4, u32 cue, u32 value, f32 time) {
    switch (s32(cue)) {
    case 10: {
        gObjectPriority = Smaller(craft->mPriority + 1, 15);
        MiniTowCable* const cable = MiniTowCableNew();
        MiniTowCableTow(cable, craft->mId, kNoObject, -1, -1);
        craft->mCable = cable->mId;
        return 0;
    }
    case 11:
        if (craft->mCable != kNoObject) {
            TowCable* const cable = reinterpret_cast<TowCable*>(ObjectById(craft->mCable));
            if (cable) cable->End(true);
            craft->mCable = kNoObject;
        }
        return 0;
    case 8:
        if (s32(r4) == 0) {
            craft->mFlags |= kObjectSilent;
            return 1;
        }
        if (s32(r4) == 2) {
            craft->mFlags &= ~kObjectSilent;
            return 3;
        }
        return 3;
    case 0xFFFF:
        if (ObjCutsceneCraftFire(craft, s32(reinterpret_cast<const f32*>(value)[7]) - 1)) return 0;
        break;
    }
    return fn_7FD56A6C(craft, r4, cue, value, -1, time);
}

// Which bones of the detailed model turn like which of the plain one's; a pair of -1 ends the list.
struct BonePair {
    s16 mFrom;                      // where the plain model keeps the value
    s16 mTo;
};
extern const BonePair* const lbl_80060ADC[14];      // by the ship, null for none
struct PilotSeats {
    s16 mBones[ObjCutsceneCraft::kNumPilots][2];    // -1 for no pilot; the second one for the calamari's model
};
extern const PilotSeats* const lbl_80060B14[14];

bool ObjCutsceneCraftSetDetailed(ObjCutsceneCraft* craft, s32, const char* model) {
    craft->mCalamari = StrFindNoCase(model, "calamari") != nullptr;
    craft->mDetailed = ModelNew(model, 0);
    ModelSetCallback(craft->mDetailed, 0, 0, reinterpret_cast<ModelCallback>(ObjCutsceneCraftCallback));
    if ((craft->mAnim = static_cast<ModelAnim*>(LevelFindAnimation(model, nullptr))) != nullptr) {
        AnimRange range;
        ModelPrepareAnim(craft->mDetailed, craft->mAnim, &range);
        ModelStartAnim(craft->mDetailed, &range, 0);
    }
    ModelSetAnimTime(craft->mDetailed, 0.0f, 0);
    ModelPoseFor(craft, craft->mDetailed);
    if (const PilotSeats* const seats = lbl_80060B14[craft->mShip]) {
        for (s32 i = 0; i < ObjCutsceneCraft::kNumPilots; i++) {
            const s16 bone = craft->mCalamari ? seats->mBones[i][1] : seats->mBones[i][0];
            if (bone != -1) {
                craft->mPilotBones[i] = bone;
                craft->mPilots[i] = ModelNew("PilotPlayer", 0);
                ModelPose(craft->mPilots[i]);
            }
        }
    }
    return true;
}

void ObjCutsceneCraftPoseDetailed(ObjCutsceneCraft* craft) {
    const BonePair* const pairs = lbl_80060ADC[craft->mShip];
    if (!pairs) return;
    for (s32 i = 0; pairs[i].mFrom != -1; i++)
        ModelSetAnimFloat(craft->mDetailed, pairs[i].mTo, 0, ModelAnimFloat(craft->mModel, pairs[i].mFrom, 0));
    ModelSetAnimTime(craft->mDetailed, 0.0f, 0);
}

void ObjCutsceneCraftCallback(ObjCutsceneCraft* craft, ModelDrawPart* part) { ObjCutsceneCraftDrawPart(craft, part); }

void ObjCutsceneCraftDrawPart(ObjCutsceneCraft* craft, ModelDrawPart* part) {
    fn_7FD61330(craft, 1, craft->mCalamari, craft->mShip, part);
}

// ---- What sets it up and takes it away

// The tables of the glows and flames of the players' craft
extern const u32 lbl_7FDC7C84[], lbl_7FDC7CC0[], lbl_7FDC7C18[], lbl_7FDC87BC[];
extern const u32 lbl_7FDC8754[], lbl_7FDBF684[], lbl_7FDBF61C[], lbl_7FDC016C[];
extern const u32 lbl_7FDC0104[], lbl_7FDC15B4[], lbl_7FDC154C[], lbl_7FDC0B50[];
extern const u32 lbl_7FDC0AE4[], lbl_7FDC542C[], lbl_7FDC53F0[], lbl_7FDC5384[];
extern const u32 lbl_7FDC5344[], lbl_7FDC4954[], lbl_7FDC48E8[], lbl_7FDC3E60[];
extern const u32 lbl_7FDC3DF4[], lbl_7FDC26B0[], lbl_7FDC2648[];

#define ENGINE_PART(name, base, table)      \
    struct name : base {                    \
        name() { mTable = table; }          \
    }
ENGINE_PART(XWingInnerGlow, NewCraftGlow, lbl_7FDC7C84);
ENGINE_PART(XWingGlow, NewCraftGlow, lbl_7FDC7CC0);
ENGINE_PART(XWingFlames, NewFlames, lbl_7FDC7C18);
ENGINE_PART(YWingGlow, NewCraftGlow, lbl_7FDC87BC);
ENGINE_PART(YWingFlames, NewFlames, lbl_7FDC8754);
ENGINE_PART(AWingGlow, NewCraftGlow, lbl_7FDBF684);
ENGINE_PART(AWingFlames, NewFlames, lbl_7FDBF61C);
ENGINE_PART(BWingGlow, NewCraftGlow, lbl_7FDC016C);
ENGINE_PART(BWingFlames, NewFlames, lbl_7FDC0104);
ENGINE_PART(FalconGlow, NewCraftGlow, lbl_7FDC15B4);
ENGINE_PART(FalconFlames, NewFlames, lbl_7FDC154C);
ENGINE_PART(CloudCarGlow, NewCraftGlow, lbl_7FDC0B50);
ENGINE_PART(CloudCarFlames, NewFlames, lbl_7FDC0AE4);
ENGINE_PART(SlaveGlow, NewCraftGlow, lbl_7FDC542C);
ENGINE_PART(SlaveWideGlow, NewCraftGlow, lbl_7FDC53F0);
ENGINE_PART(SlaveFlames, NewFlames, lbl_7FDC5384);
ENGINE_PART(SlaveWideFlames, NewFlames, lbl_7FDC5344);
ENGINE_PART(SkyhopperGlow, NewCraftGlow, lbl_7FDC4954);
ENGINE_PART(SkyhopperFlames, NewFlames, lbl_7FDC48E8);
ENGINE_PART(ShuttleGlow, NewCraftGlow, lbl_7FDC3E60);
ENGINE_PART(ShuttleFlames, NewFlames, lbl_7FDC3DF4);
ENGINE_PART(NsfGlow, NewCraftGlow, lbl_7FDC26B0);
ENGINE_PART(NsfFlames, NewFlames, lbl_7FDC2648);

void ObjCutsceneCraftDestroy(ObjCutsceneCraft* craft) {
    if (craft->mFlames[0]) MemDelete(craft->mFlames[0]);
    if (craft->mFlames[1]) MemDelete(craft->mFlames[1]);
    if (craft->mGlows[0]) {
        fn_7FC3DAAC(craft->mGlows[0]);
        MemDelete(craft->mGlows[0]);
    }
    if (craft->mGlows[1]) {
        fn_7FC3DAAC(craft->mGlows[1]);
        MemDelete(craft->mGlows[1]);
    }
    fn_7FD4F068(&craft->mEngine);
    RaysRemoveObject(craft->mRays);
    ModelDelete(craft->mModel);
    if (craft->mAnim) ModelStopAnim(craft->mDetailed, 0);
    ModelDelete(craft->mDetailed);
    ModelDelete(craft->mPilots[0]);
    ModelDelete(craft->mPilots[1]);
    DeleteObject(craft);
}

struct SceneEngineSound {
    s32 mSound;
    s32 mPassing;                   // 0xFFFF for none
};
extern const SceneEngineSound kSceneEngineSounds[kNumShips] = {
    {0x9B, 0x9D}, {0xB7, 0xB9}, {0xA3, 0xA5}, {0xA9, 0xAB}, {0xB1, 0xB3}, {0xBE, 0xC0}, {0xEB, 0xEF},
    {0x107, 0x10B}, {0xC4, 0xC6}, {0xDF, 0xE1}, {0xD9, 0xDB}, {0xFFFF, 0xFFFF}, {0xD3, 0xD5}, {0xCA, 0xCC},
};

#define NEW_GLOW(what) reinterpret_cast<CraftGlow*>(new what)
#define NEW_FLAMES(what) reinterpret_cast<CraftFlames*>(new what)

bool ObjCutsceneCraftInit(ObjCutsceneCraft* craft, const SceneActorData* actor, ModelHandle sceneModel, s32 ship, const Mtx34* place) {
    WObjectAddKind(craft, 6);
    WObjectAddKind(craft, 9);
    WObjectAddKind(craft, 0x33);
    WObjectAddKind(craft, 0x37);
    WObjectAddKind(craft, 0x35);
    craft->mPilots[1] = 0;
    craft->mPilots[0] = 0;
    craft->mDetailed = 0;
    craft->mPilotBones[1] = -1;
    craft->mPilotBones[0] = -1;
    craft->mAnim = nullptr;
    craft->x1f4_ = true;
    craft->x1f5_ = false;
    craft->mSceneModel = sceneModel;
    craft->mActor = actor;
    PlacementFromMatrix(&craft->mPlace, place);

    char name[64];
    switch (gGame.mMission) {
    case kLevelParty: fn_80053114(name, actor->mName); break;
    default: fn_80053114(name, "plcraft"); break;
    }
    craft->mModel = ModelNew(name, 0);
    if ((craft->mPlainAnim = static_cast<ModelAnim*>(LevelFindAnimation(name, nullptr))) != nullptr) {
        AnimRange range;
        ModelPrepareAnim(craft->mModel, craft->mPlainAnim, &range);
        ModelStartAnim(craft->mModel, &range, 0);
        ModelSetAnimTime(craft->mModel, 0.0f, 0);
    }
    ModelPoseFor(craft, craft->mModel);
    craft->mCable = kNoObject;
    craft->mRays = RaysAddObject(craft);

    const s32 which = ship;         // a copy: the game keeps a place for it on the stack
    craft->mShip = which;
    craft->mGlows[0] = nullptr;
    craft->mGlows[1] = nullptr;
    craft->mFlames[0] = nullptr;
    craft->mFlames[1] = nullptr;
    volatile u32 kinds[2];          // of the glows, for fn_7FC76410. Volatile a guess: it stays on the stack
    switch (craft->mShip) {
    case kShipXWing:
        craft->mGlows[0] = NEW_GLOW(XWingInnerGlow);
        craft->mGlows[1] = NEW_GLOW(XWingGlow);
        craft->mFlames[0] = NEW_FLAMES(XWingFlames);
        kinds[0] = 0;
        kinds[1] = 1;
        break;
    case kShipYWing:
        craft->mGlows[0] = NEW_GLOW(YWingGlow);
        craft->mFlames[0] = NEW_FLAMES(YWingFlames);
        kinds[0] = 5;
        break;
    case kShipAWing:
        craft->mGlows[0] = NEW_GLOW(AWingGlow);
        craft->mFlames[0] = NEW_FLAMES(AWingFlames);
        kinds[0] = 2;
        break;
    case kShipBWing:
        craft->mGlows[0] = NEW_GLOW(BWingGlow);
        craft->mFlames[0] = NEW_FLAMES(BWingFlames);
        kinds[0] = 3;
        break;
    case kShipFalcon:
        craft->mGlows[0] = NEW_GLOW(FalconGlow);
        craft->mFlames[0] = NEW_FLAMES(FalconFlames);
        kinds[0] = 15;
        break;
    case kShipCloudCar:
        craft->mGlows[0] = NEW_GLOW(CloudCarGlow);
        craft->mFlames[0] = NEW_FLAMES(CloudCarFlames);
        kinds[0] = 4;
        break;
    case kShipSlave:
        craft->mGlows[0] = NEW_GLOW(SlaveGlow);
        craft->mGlows[1] = NEW_GLOW(SlaveWideGlow);
        craft->mFlames[0] = NEW_FLAMES(SlaveFlames);
        craft->mFlames[1] = NEW_FLAMES(SlaveWideFlames);
        kinds[0] = 12;
        kinds[1] = 13;
        break;
    case kShipSkyhopper:
        craft->mGlows[0] = NEW_GLOW(SkyhopperGlow);
        craft->mFlames[0] = NEW_FLAMES(SkyhopperFlames);
        kinds[0] = 17;
        break;
    case kShipShuttle:
        craft->mGlows[0] = NEW_GLOW(ShuttleGlow);
        craft->mFlames[0] = NEW_FLAMES(ShuttleFlames);
        kinds[0] = 16;
        break;
    case kShipNsf:
        craft->mGlows[0] = NEW_GLOW(NsfGlow);
        craft->mFlames[0] = NEW_FLAMES(NsfFlames);
        kinds[0] = 14;
        break;
    }
    if (craft->mGlows[0]) fn_7FC3DA7C(craft->mGlows[0], craft->mModel, kinds[0], true);
    if (craft->mGlows[1]) fn_7FC3DA7C(craft->mGlows[1], craft->mModel, kinds[1], true);
    if (craft->mFlames[0])
        fn_7FC773D0(reinterpret_cast<EngineFlames*>(craft->mFlames[0]), craft->mPlace.x3c_, 0.0f, 400.0f, craft->mModel,
                    craft->mShip == kShipNsf ? 0.3f : 0.0f);
    if (craft->mFlames[1])
        fn_7FC773D0(reinterpret_cast<EngineFlames*>(craft->mFlames[1]), craft->mPlace.x3c_, 0.0f, 400.0f, craft->mModel, 0.0f);

    fn_7FD4EFD4(&craft->mEngine, kSceneEngineSounds[craft->mShip].mSound, kSceneEngineSounds[craft->mShip].mPassing, 0x7F, true, 0.0f, 400.0f);
    return true;
}
