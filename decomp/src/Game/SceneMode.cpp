#include "Engine/LevelRenderer.hpp"
#include "Engine/ModelPackage.hpp"
#include "Engine/Placement.hpp"
#include "Engine/Renderer.hpp"
#include "Engine/Video.hpp"
#include "Game/Controls.hpp"
#include "Game/CraftCamera.hpp"
#include "Game/FrontEnd.hpp"
#include "Game/Game.hpp"
#include "Game/Hud.hpp"
#include "Game/Level.hpp"
#include "Game/LevelKinds.hpp"
#include "Game/MissionTables.hpp"
#include "Game/ObjCutsceneCraft.hpp"
#include "Game/ObjCutsceneGeneric.hpp"
#include "Game/ObjCutsceneVideo.hpp"
#include "Game/ObjectRegistry.hpp"
#include "Game/Progress.hpp"
#include "Game/RockField.hpp"
#include "Game/Scene.hpp"
#include "Game/TargetingScreen.hpp"
#include "Game/VolFog.hpp"
#include "Game/Wingmen.hpp"
#include "System/Memory.hpp"

// What the rest of the game does while a cutscene has the screen, which scenes may be skipped, and the objects that only
// scenes have.

struct SceneMode {
    bool mTargeting;                // what was on before: the targeting screen
    bool mWide;                     // the picture for wide televisions
    bool mOn;
    bool mHud;
} gSceneMode;

extern f32 lbl_80092E00;                // degrees

enum { kLevelParty = 22 };

static inline f32 BlendTime(const CraftCamera* camera) { return camera->mBlendTime; }
static inline void SetAspectOf(const CameraView* view) { CameraSetAspect(view->mAspect); }

static inline void KeepView(CraftCamera* camera) {
    if (camera->IsActive(0)) {
        camera->x000_ = *camera->GetView(0);
        if (BlendTime(camera) != 0.0f) {
            camera->x000_.mPlace = camera->GetNow()->mPlace;
            CameraDropView(camera, 1);
        }
        CameraDropView(camera, 0);
    } else {
        camera->x000_ = *camera->GetNow();
    }
    camera->x380_ = true;
}

static inline void PutViewBack(CraftCamera* camera) {
    if (camera->x380_) {
        CameraSetView(camera, &camera->x000_, 0.0f, false, kPosBetween, kTurnBetween);
        camera->x380_ = false;
    }
}

static inline void SetAiming(Craft* craft, bool on) {
    bool* const aiming = &craft->x708_;
    *aiming = on;
}
static inline void SetAiming(bool on) { SetAiming(gCraftManager.GetCraft(), on); }

void fn_7FD56AD8() {
    if (!gGame.mInScene && !gSceneMode.mOn) {
        fn_7FD33EB0(lbl_80096200);
        fn_7FD3429C(lbl_80096200, 7);
        WingmenSetPaused(&gWingmen, true);
        CraftSetPaused(&gCraftManager, true);

        KeepView(GetCraftCamera());

        switch (gGame.mMission) {
            case 18:
            case 19:
            case 20:
            case 21: break;
            default:
                if ((gSceneMode.mTargeting = fn_7FCD84A4(true))) {
                    fn_7FCD8304(false, false);
                    SetAiming(false);
                }
                gSceneMode.mHud = lbl_7FDF6310.mShown > 0.0f;
                if (gGame.mMission != kLevelParty) {
                    if (!(gSceneMode.mWide = VideoIsWide())) VideoSetWide(true);
                    fn_7FCCDAAC(&lbl_7FDF6310, false);
                    CameraSetAspect(2.1f);
                    CameraSetFovY(lbl_80092E00);
                } else {
                    gSceneMode.mWide = true;
                    fn_7FCCDAAC(&lbl_7FDF6310, false);
                    CameraSetAspect(1.3333334f);
                    CameraSetFovY(lbl_80092E00);
                }
                break;
        }
        gSceneMode.mOn = true;
    }
}

void fn_7FD56D00() {
    if (gSceneMode.mOn && !gGame.mInScene) {
        gSceneMode.mOn = false;
        RocksRestore();
        fn_7FD3429C(lbl_80096200, fn_7FC07D90());
        fn_7FD33ED0(lbl_80096200);
        LevelSetSuns(0, nullptr, nullptr, nullptr, nullptr);
        LevelSetAmbient(nullptr);
        WingmenSetPaused(&gWingmen, false);

        PutViewBack(GetCraftCamera());
        CraftSetPaused(&gCraftManager, false);

        switch (gGame.mMission) {
            case 18:
            case 19:
            case 20:
            case 21: break;
            default:
                if (!gSceneMode.mWide) VideoSetWide(false);
                SetAspectOf(GetCraftCamera()->GetView());
                fn_7FCCDAAC(&lbl_7FDF6310, gSceneMode.mHud);
                if (gSceneMode.mTargeting) {
                    SetAiming(true);
                    fn_7FCD812C(false);
                }
                break;
        }
    }
}

static inline bool HasBit(const u8* bits, s32 number) { return (bits[number / 8] & 1 << number % 8) != 0; }

static inline bool SetBit(u8* bits, s32 number) {
    const s32 bit = 1 << number % 8;
    const s32 at = number / 8;
    const bool was = (bits[at] & bit) != 0;
    bits[at] |= bit;
    return was;
}

static inline s32 MissionBits(s32 mission) { return mission * 80; }
static inline s32 PartBits(s32 part) { return part * 20; }
static inline s32 SceneBit(s32 mission, s32 part, s32 number) { return PartBits(part) + MissionBits(mission) + number; }

bool SceneSeen(bool mark, s32 mission, s32 part, s32 number) {
    if (mission >= 18 && mission <= 21) return true;
    if (mission > 21) mission -= 4;
    u8* const bits = gProgress.mPilots[gProgress.mPilot].x50_;
    const s32 bit = SceneBit(mission, part, number);
    if (!mark) return HasBit(bits, bit);
    return SetBit(bits, bit);
}

static inline bool Mark(s32 mission, s32 part, s32 number) {
    if (mission >= 18 && mission <= 21) return true;
    if (mission > 21) mission -= 4;
    u8* const bits = gProgress.mPilots[gProgress.mPilot].x50_;
    return SetBit(bits, SceneBit(mission, part, number));
}

void fn_7FD56F2C(s32 mission, s32 part, s32 number) {
    if (lbl_800962EF == 5) return;
    if (!Mark(mission, part, number)) gProgress.mDirty = 1;
}

bool SceneSkipAllowed(s32 mission, s32 part, s32 number, f32 time, f32 left) {
    if (lbl_800962EF == 5) {
        if (ControlsPressed(0x100)) return true;
        return false;
    }
    switch (mission) {
        case 13:
        case 23: break;
        default:
            if (!SceneSeen(false, mission, part, number)) return false;
            break;
    }
    if (ControlsPressed(0x100)) {
        switch (mission) {
            case 13:
            case 14:
            case 22:
            case 23: return true;
        }
        if (time > 2.0f && left > 1.0f) return true;
    }
    return false;
}

ObjectId SceneMakeShip(const SceneActorData* actor, const Mtx34* place) {
    ObjectId id;
    LevelObject* record;
    switch (actor->mCopy) {
        case kShipXWing: record = gLevel.mData->x64_[kObjXWing]; break;
        case kShipYWing: record = gLevel.mData->x64_[kObjYWing]; break;
        case kShipAWing: record = gLevel.mData->x64_[kObjAWing]; break;
        case kShipBWing: record = gLevel.mData->x64_[kObjBWing]; break;
        case kShipSnowspeeder: record = gLevel.mData->x64_[kObjSnowSpeeder]; break;
        case kShipSkyhopper: record = gLevel.mData->x64_[kObjSkyhopper]; break;
        case kShipFalcon: record = gLevel.mData->x64_[kObjFalcon]; break;
        case kShipCloudCar: record = gLevel.mData->x64_[kObjCloudCar]; break;
        default:
            id = kNoObject;
            record = nullptr;
            break;
    }
    if (record) {
        id = LevelObjectSpawn(record);
        WObject* const object = ObjectById(id);
        if (object)
            PlacementFromMatrix(&object->mPlace, place);
        else
            id = kNoObject;
    }
    return id;
}

struct SceneFogRecord : LevelObject {
    u8 x80_[8];
    s32 mColor[4];                  // +0x88

    f32& Radius(int axis) { return *reinterpret_cast<f32*>(&x28_[4 * axis]); }
};
CHECK_SIZEOF(SceneFogRecord, 0x98);

ObjectId SceneMakeFog(const SceneActorData* actor, const Mtx34* m) {
    SceneFogRecord record;
    MemCopy(&record, gLevel.mData->x64_[actor->mAnim], sizeof(record));
    record.mModel = actor->mName;
    Placement place;
    PlacementFromMatrix(&place, m);
    PlacementAngles(&place, &record.mAngles);
    record.mPos = place.mPos;
    record.Radius(0) = 2400.0f;
    record.Radius(1) = 550.0f;
    record.Radius(2) = 700.0f;
    record.mColor[0] = 244;
    record.mColor[1] = 181;
    record.mColor[2] = 129;
    record.mColor[3] = 155;
    gObjectPriority = 15;
    VolFog* const fog = VolFogNew();
    VolFogInit(fog, &record);
    return fog->mId;
}

static inline LevelObject* GetObject(u32 number) {
    if (u16(number) == 0 || u16(number) == 0xFFFF || u8(number >> 16)) return nullptr;
    return gLevel.mData->mObjects[u16(number) - 1];
}

ObjectId SceneMakeObject(const SceneActorData* actor, u32 model, const Mtx34* place) {
    ObjectId id;
    switch (actor->mAnim) {
        case kObj07:
            if (gGame.mMission == kLevelParty) {
                gObjectPriority = 15;
                ObjCutsceneCraft* const craft = ObjCutsceneCraftNew();
                ObjCutsceneCraftInit(craft, actor, model, -1, ModelBoneInModel(model, actor->mBone, nullptr));
                WObjectSetAsleep(craft, true);
                craft->mTable->x44_(craft, true, true, actor->mAnim, -1);
                id = craft->mId;
            }
            break;
        case kObjXWing2:
        case 0x78:
        case 0x79:
        case 0x7A:
        case 0x7B:
        case 0x7C: id = SceneMakeShip(actor, place); break;
        case kObjVolFog: id = SceneMakeFog(actor, place); break;
        case kObjStarDestroyer:
            MemCopy(gLevel.mData->x64_[actor->mAnim], GetObject(LevelNextOfKind(kObjStarDestroyer, 0)), 0xF4);
            // and on
        default: {
            id = LevelObjectSpawn(gLevel.mData->x64_[actor->mAnim]);
            WObject* const object = ObjectById(id);
            if (object) {
                PlacementFromMatrix(&object->mPlace, place);
                switch (actor->mAnim) {
                    case kObjCutsceneGenericObj:
                        ObjCutsceneGenericSetModel(reinterpret_cast<ObjCutsceneModel*>(object), actor->mName);
                        break;
                    case kObjCutsceneVideoObj:
                        ObjCutsceneVideoSetModel(reinterpret_cast<ObjCutsceneVideo*>(object), actor->mName);
                        break;
                    case kObjCutsceneLogoObj:
                        ObjCutsceneLogoSetModel(reinterpret_cast<ObjCutsceneLogo*>(object), actor->mName);
                        break;
                }
            } else {
                id = kNoObject;
            }
            break;
        }
    }
    return id;
}
