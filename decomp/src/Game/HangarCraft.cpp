#include "Game/HangarCraft.hpp"

#include "Engine/ModelPackage.hpp"
#include "Engine/Placement.hpp"
#include "Game/AiObjects.hpp"
#include "Game/AreaTrigger.hpp"
#include "Game/EngineGlow.hpp"
#include "Game/Game.hpp"
#include "Game/Hangar.hpp"
#include "Game/Level.hpp"
#include "Game/LevelPlace.hpp"
#include "Game/NewObject.hpp"
#include "Game/ObjHangar.hpp"
#include "Game/ObjShips.hpp"
#include "Game/ObjectRegistry.hpp"
#include "Game/RayTests.hpp"
#include "System/Heap.hpp"
#include "System/Str.hpp"

#ifndef __MWERKS__
void* operator new(unsigned long size) { return MemNew(size); }
#endif

// The first half of the game's file OBJhangarCraft; the second is HangarCraftSway.cpp.

ObjectId gHangarOfCraft = kNoObject;
ObjectId gPilotOfCraft = kNoObject;

extern const u32 lbl_7FDDF514[];    // OBJhangarCraft

// The tables of the glows and flames: the player's craft's and the hangar's, which only takes other bones
extern const u32 lbl_7FDC7C84[], lbl_7FDE006C[], lbl_7FDC7CC0[], lbl_7FDDFFF4[], lbl_7FDC7C18[], lbl_7FDDFF64[];
extern const u32 lbl_7FDC87BC[], lbl_7FDDFEEC[], lbl_7FDC8754[], lbl_7FDDFE7C[];
extern const u32 lbl_7FDBF684[], lbl_7FDDFE04[], lbl_7FDBF61C[], lbl_7FDDFD94[];
extern const u32 lbl_7FDC016C[], lbl_7FDDFD1C[], lbl_7FDC0104[], lbl_7FDDFCAC[];
extern const u32 lbl_7FDC15B4[], lbl_7FDDFC34[], lbl_7FDC154C[], lbl_7FDDFBC4[];
extern const u32 lbl_7FDC0B50[], lbl_7FDDFB4C[], lbl_7FDC0AE4[], lbl_7FDDFAD4[];
extern const u32 lbl_7FDC542C[], lbl_7FDDFA5C[], lbl_7FDC53F0[], lbl_7FDDF9EC[];
extern const u32 lbl_7FDC5384[], lbl_7FDDF974[], lbl_7FDC5344[], lbl_7FDDF8FC[];
extern const u32 lbl_7FDC4954[], lbl_7FDDF87C[], lbl_7FDC48E8[], lbl_7FDDF804[];
extern const u32 lbl_7FDC3E60[], lbl_7FDDF784[], lbl_7FDC3DF4[], lbl_7FDDF70C[];
extern const u32 lbl_7FDC26B0[], lbl_7FDDF694[], lbl_7FDC2648[], lbl_7FDDF5F8[];

#define ENGINE_PART(name, base, first, second)          \
    struct name : base {                                \
        name() {                                        \
            mTable = first;                             \
            mTable = second;                            \
        }                                               \
    }
// These have a second list of bones for the model with the other pilot.
#define ENGINE_PART_OF_KIND(name, base, first, second)  \
    struct name : base {                                \
        u8 mKind;                                       \
        name(u8 kind) {                                 \
            mTable = first;                             \
            mTable = second;                            \
            mKind = kind;                               \
        }                                               \
    }
ENGINE_PART_OF_KIND(XWingInnerGlow, NewCraftGlow, lbl_7FDC7C84, lbl_7FDE006C);
ENGINE_PART_OF_KIND(XWingGlow, NewCraftGlow, lbl_7FDC7CC0, lbl_7FDDFFF4);
ENGINE_PART_OF_KIND(XWingFlames, NewFlames, lbl_7FDC7C18, lbl_7FDDFF64);
ENGINE_PART(YWingGlow, NewCraftGlow, lbl_7FDC87BC, lbl_7FDDFEEC);
ENGINE_PART(YWingFlames, NewFlames, lbl_7FDC8754, lbl_7FDDFE7C);
ENGINE_PART_OF_KIND(AWingGlow, NewCraftGlow, lbl_7FDBF684, lbl_7FDDFE04);
ENGINE_PART_OF_KIND(AWingFlames, NewFlames, lbl_7FDBF61C, lbl_7FDDFD94);
ENGINE_PART_OF_KIND(BWingGlow, NewCraftGlow, lbl_7FDC016C, lbl_7FDDFD1C);
ENGINE_PART_OF_KIND(BWingFlames, NewFlames, lbl_7FDC0104, lbl_7FDDFCAC);
ENGINE_PART(FalconGlow, NewCraftGlow, lbl_7FDC15B4, lbl_7FDDFC34);
ENGINE_PART(FalconFlames, NewFlames, lbl_7FDC154C, lbl_7FDDFBC4);
ENGINE_PART(CloudCarGlow, NewCraftGlow, lbl_7FDC0B50, lbl_7FDDFB4C);
ENGINE_PART(CloudCarFlames, NewFlames, lbl_7FDC0AE4, lbl_7FDDFAD4);
ENGINE_PART(SlaveGlow, NewCraftGlow, lbl_7FDC542C, lbl_7FDDFA5C);
ENGINE_PART(SlaveWideGlow, NewCraftGlow, lbl_7FDC53F0, lbl_7FDDF9EC);
ENGINE_PART(SlaveFlames, NewFlames, lbl_7FDC5384, lbl_7FDDF974);
ENGINE_PART(SlaveWideFlames, NewFlames, lbl_7FDC5344, lbl_7FDDF8FC);
ENGINE_PART(SkyhopperGlow, NewCraftGlow, lbl_7FDC4954, lbl_7FDDF87C);
ENGINE_PART(SkyhopperFlames, NewFlames, lbl_7FDC48E8, lbl_7FDDF804);
ENGINE_PART(ShuttleGlow, NewCraftGlow, lbl_7FDC3E60, lbl_7FDDF784);
ENGINE_PART(ShuttleFlames, NewFlames, lbl_7FDC3DF4, lbl_7FDDF70C);
ENGINE_PART(NsfGlow, NewCraftGlow, lbl_7FDC26B0, lbl_7FDDF694);
ENGINE_PART(NsfFlames, NewFlames, lbl_7FDC2648, lbl_7FDDF5F8);
CHECK_SIZEOF(XWingGlow, sizeof(ShipGlow));
CHECK_SIZEOF(XWingFlames, sizeof(ShipFlames));

#define NEW_GLOW(what) reinterpret_cast<CraftGlow*>(new what)
#define NEW_FLAMES(what) reinterpret_cast<CraftFlames*>(new what)

void HangarCraftMakeEngines(ObjHangarCraft* craft) {
    volatile u32 kinds[2];          // of the glows, for fn_7FC76410. Volatile a guess: it stays on the stack
    switch (craft->mCraft) {
    case kHangarXWing:
        craft->mGlows[0] = NEW_GLOW(XWingInnerGlow(craft->mCalamari));
        craft->mGlows[1] = NEW_GLOW(XWingGlow(craft->mCalamari));
        craft->mFlames[0] = NEW_FLAMES(XWingFlames(craft->mCalamari));
        kinds[0] = 0;
        kinds[1] = 1;
        break;
    case kHangarYWing:
        craft->mGlows[0] = NEW_GLOW(YWingGlow);
        craft->mFlames[0] = NEW_FLAMES(YWingFlames);
        kinds[0] = 5;
        break;
    case kHangarAWing:
        craft->mGlows[0] = NEW_GLOW(AWingGlow(craft->mCalamari));
        craft->mFlames[0] = NEW_FLAMES(AWingFlames(craft->mCalamari));
        kinds[0] = 2;
        break;
    case kHangarBWing:
        craft->mGlows[0] = NEW_GLOW(BWingGlow(craft->mCalamari));
        craft->mFlames[0] = NEW_FLAMES(BWingFlames(craft->mCalamari));
        kinds[0] = 3;
        break;
    case kHangarFalcon:
        craft->mGlows[0] = NEW_GLOW(FalconGlow);
        craft->mFlames[0] = NEW_FLAMES(FalconFlames);
        kinds[0] = 15;
        break;
    case kHangarCloudCar:
        craft->mGlows[0] = NEW_GLOW(CloudCarGlow);
        craft->mFlames[0] = NEW_FLAMES(CloudCarFlames);
        kinds[0] = 4;
        break;
    case kHangarSlave:
        craft->mGlows[0] = NEW_GLOW(SlaveGlow);
        craft->mGlows[1] = NEW_GLOW(SlaveWideGlow);
        craft->mFlames[0] = NEW_FLAMES(SlaveFlames);
        craft->mFlames[1] = NEW_FLAMES(SlaveWideFlames);
        kinds[0] = 12;
        kinds[1] = 13;
        break;
    case kHangarSkyhopper:
        craft->mGlows[0] = NEW_GLOW(SkyhopperGlow);
        craft->mFlames[0] = NEW_FLAMES(SkyhopperFlames);
        kinds[0] = 17;
        break;
    case kHangarShuttle:
        craft->mGlows[0] = NEW_GLOW(ShuttleGlow);
        craft->mFlames[0] = NEW_FLAMES(ShuttleFlames);
        kinds[0] = 16;
        break;
    case kHangarNsf:
        craft->mGlows[0] = NEW_GLOW(NsfGlow);
        craft->mFlames[0] = NEW_FLAMES(NsfFlames);
        kinds[0] = 14;
        break;
    }
    if (craft->mGlows[0]) fn_7FC3DA7C(craft->mGlows[0], craft->mModel, kinds[0], true);
    if (craft->mGlows[1]) fn_7FC3DA7C(craft->mGlows[1], craft->mModel, kinds[1], true);
    if (craft->mFlames[0])
        fn_7FC773D0(reinterpret_cast<EngineFlames*>(craft->mFlames[0]), craft->mPlace.x3c_, 0.0f, 400.0f, craft->mModel,
                    craft->mCraft == kHangarNsf ? 0.3f : 0.0f);
    if (craft->mFlames[1])
        fn_7FC773D0(reinterpret_cast<EngineFlames*>(craft->mFlames[1]), craft->mPlace.x3c_, 0.0f, 400.0f, craft->mModel, 0.0f);
}

struct HangarEngine : EngineSound {
    HangarEngine() { Init(); }
};

// The engine is a member; as a base it gets the order in which the game sets everything up.
struct NewHangarCraft : NewObject, HangarEngine {
    TABLE(NewHangarCraft)
    u8 x1b4_[0x314];
    void* mParts[4];                // +0x4C8: the glows and the flames

    NewHangarCraft() {
        SET_TABLE(lbl_7FDDF514);
        mParts[0] = nullptr;
        mParts[1] = nullptr;
        mParts[2] = nullptr;
        mParts[3] = nullptr;
    }
};
CHECK_SIZEOF(NewHangarCraft, sizeof(ObjHangarCraft));

static inline void Drop(WObject* object) {
    WObject* const it = object;
    if (it) it->mTable->Delete(it, 1);
}

WObject* HangarCraftNew() {
    NewHangarCraft* const craft = new NewHangarCraft;
    return reinterpret_cast<WObject*>(craft);
}

void HangarCraftDestroy(ObjHangarCraft* craft) {
    fn_7FD4F068(&craft->mEngine);
    ModelDelete(craft->mPilots[0]);
    ModelDelete(craft->mPilots[1]);
    if (craft->mOffered) {
        fn_7FC99A08(reinterpret_cast<u32*>(craft->mPose), 1);
        RaysRemoveObject(craft->mRays);
        ModelDelete(craft->mModel);
        gPilotOfCraft = kNoObject;
        gHangarOfCraft = kNoObject;
    }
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
    Drop(craft);
}

// The compiler's form of the destructor: how > 0 frees the memory as well.
ObjHangarCraft* HangarCraftDelete(ObjHangarCraft* craft, s16 how) {
    if (craft) {
        SetTable(craft, 0x80, lbl_7FDDF514);
        WObjectDelete(craft, 0);
        if (how > 0) WObjectFree(craft);
    }
    return craft;
}

// The engines' sounds in the hangars, and in other levels
static const u32 kHangarEngineSounds[2][kNumHangarCraft] = {
    {0x9A, 0xB6, 0xA2, 0xA8, 0xB0, 0xBD, 0xEE, 0x10A, 0xC3, 0xDE, 0xD8, 0xFFFF, 0xD2, 0xC9},
    {0x99, 0xB5, 0xA1, 0xA7, 0xAF, 0xBC, 0xEB, 0x107, 0xC2, 0xDD, 0xD7, 0xFFFF, 0xD1, 0xC8}};

static inline bool IsOffered(const ObjHangarCraft* craft) {
    const u32 offered = HangarOffered();
    bool there = (offered & 1 << craft->mCraft) != 0;
    if (craft->mRecord->mHides && (offered & 1 << craft->mRecord->mHiddenBy)) there = false;
    return there;
}

static inline bool IsUsable(const ObjHangarCraft* craft) {
    bool usable = (1 << craft->mCraft & HangarUsable()) != 0;
    if (craft->mRecord->mLocked) usable = false;
    return usable;
}

bool HangarCraftInit(ObjHangarCraft* craft, LevelObject* record) {
    craft->mCraft = reinterpret_cast<const LevelHangarCraft*>(record)->mCraft;
    craft->mRecord = reinterpret_cast<const LevelHangarCraft*>(record);
    craft->mPlayerNear = false;
    craft->mLeaves = false;
    craft->mSways = false;
    craft->mPilots[1] = 0;
    craft->mPilots[0] = 0;
    craft->mPilotBones[1] = 0;
    craft->mPilotBones[0] = 0;

    if (!(craft->mOffered = IsOffered(craft))) {
        ObjectDelete(craft);
        return false;
    }
    craft->mUsable = IsUsable(craft);

    WObjectAddKind(craft, 5);
    WObjectAddKind(craft, 9);
    WObjectAddKind(craft, 55);
    craft->mModel = ModelNew(record->mModel, 0);
    if ((craft->mAnim = static_cast<const ModelAnim*>(LevelFindAnimation(record->mModel, nullptr))) != nullptr) {
        craft->mPose = new BonePose(craft, craft->mModel);
        fn_7FC99A74(reinterpret_cast<u32*>(craft->mPose), craft->mAnim);
    } else {
        craft->mPose = nullptr;
    }
    craft->mChosen = false;
    craft->mCalamari = false;
    if (StrFindNoCase(record->mModel, "calamari")) craft->mCalamari = true;
    fn_7FC22824(&craft->mPlace, record);
    ModelSetCallback(craft->mModel, 0, 0, reinterpret_cast<ModelCallback>(HangarCraftCallback));
    ModelPoseFor(craft, craft->mModel);

    const s32 count = AreaTriggerCount(reinterpret_cast<const TriggerUser*>(record));
    for (craft->mNumShapes = 0; craft->mNumShapes < count; craft->mNumShapes++) {
        if ((craft->mShapeKinds[craft->mNumShapes] = AreaTriggerKind(reinterpret_cast<const TriggerUser*>(record), craft->mNumShapes)) == -1) break;
        switch (craft->mShapeKinds[craft->mNumShapes]) {
        case 0: AreaTriggerSphere(reinterpret_cast<const TriggerUser*>(record), craft->mNumShapes, reinterpret_cast<Sphere*>(craft->mShapes[craft->mNumShapes])); break;
        case 1: AreaTriggerBox(reinterpret_cast<const TriggerUser*>(record), craft->mNumShapes, reinterpret_cast<Box*>(craft->mShapes[craft->mNumShapes])); break;
        case 2:
            AreaTriggerTurnedBox(reinterpret_cast<const TriggerUser*>(record), craft->mNumShapes, reinterpret_cast<TurnedBox*>(craft->mShapes[craft->mNumShapes]));
            break;
        }
    }
    HangarCraftSwayStart(craft, false);
    craft->mRays = RaysAddObject(craft);
    if (craft->mCraft != kNoHangarCraft) {
        switch (gGame.mMission) {
        case kLevelHangar18:
        case kLevelHangar19:
        case kLevelHangar20:
        case kLevelHangar21:
            fn_7FD4EFD4(&craft->mEngine, kHangarEngineSounds[0][craft->mCraft], 0xFFFF, 0x7F, true, 0.0f, 0.0f);
            break;
        default: fn_7FD4EFD4(&craft->mEngine, kHangarEngineSounds[1][craft->mCraft], 0xFFFF, 0x7F, true, 0.0f, 0.0f); break;
        }
    }
    PlacementMatrix(&craft->mPlace, &craft->mMatrix);
    return true;
}
static inline void UpdateFlames(ObjHangarCraft* craft) {
    if (craft->mFlames[0]) fn_7FC3DBE8(craft->mFlames[0], reinterpret_cast<Craft*>(craft), true);
    if (craft->mFlames[1]) fn_7FC3DBE8(craft->mFlames[1], reinterpret_cast<Craft*>(craft), true);
}

void HangarCraftUpdate(ObjHangarCraft* craft) {
    const Placement* pilot = ObjectPlace(gPilotOfCraft);
    if (pilot) {                    // whether he stands at it
        ObjHangar* hangar = static_cast<ObjHangar*>(ObjectById(gHangarOfCraft));
        if (hangar) {
            bool inside = false;
            for (s32 i = 0; i < craft->mNumShapes; i++) {
                switch (craft->mShapeKinds[i]) {
                case 0: inside = SphereHasPoint(&pilot->mPos, reinterpret_cast<const ObjectSphere*>(craft->mShapes[i])); break;
                case 1: inside = BoxHasPoint(&pilot->mPos, reinterpret_cast<const ModelCorners*>(craft->mShapes[i])); break;
                case 2: inside = TurnedBoxHasPoint(&pilot->mPos, reinterpret_cast<const Placement*>(craft->mShapes[i])); break;
                }
                if (inside) break;
            }
            if (inside) {
                if (!craft->mPlayerNear) {
                    craft->mPlayerNear = true;
                    HangarSetNear(hangar, craft->mCraft, GetId(craft), !craft->mUsable, craft->mRecord->mScene);
                }
            } else if (craft->mPlayerNear) {
                craft->mPlayerNear = false;
                HangarSetNear(hangar, kNoHangarCraft, kNoObject, !craft->mUsable, craft->mRecord->mScene);
            }
        }
    }
    HangarCraftSway(craft);
    ModelSetAnimTime(craft->mModel, 0.0f, 0);
    ModelPoseFor(craft, craft->mModel);
    craft->mEngine.mPitch = 0.15f;
    fn_7FD4F0B8(&craft->mEngine, &craft->mPlace, 0x7F);
    UpdateFlames(craft);
    RaysMoveObject(craft, craft->mRays);
    PlacementMatrix(&craft->mPlace, &craft->mMatrix);
}

void HangarCraftUpdateAsleep(ObjHangarCraft* craft) {
    HangarCraftSway(craft);
    ModelPoseFor(craft, craft->mModel);
    RaysMoveObject(craft, craft->mRays);
    craft->mEngine.mPitch = 1.0f;
    fn_7FD4F0B8(&craft->mEngine, &craft->mPlace, 0x7F);
    UpdateFlames(craft);
    PlacementMatrix(&craft->mPlace, &craft->mMatrix);
}
