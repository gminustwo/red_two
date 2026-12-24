#include "Game/Scene.hpp"

#include "Engine/Camera.hpp"
#include "Engine/LevelRenderer.hpp"
#include "Engine/Math.hpp"
#include "Engine/ModelPackage.hpp"
#include "Engine/Placement.hpp"
#include "Engine/Renderer.hpp"
#include "Engine/Vec.hpp"
#include "Game/CraftCamera.hpp"
#include "Game/Game.hpp"
#include "Game/Level.hpp"
#include "Game/Listener.hpp"
#include "Game/Music.hpp"
#include "Game/ObjCutsceneCraft.hpp"
#include "Game/ObjectRegistry.hpp"
#include "Game/Packages.hpp"
#include "Game/SceneCues.hpp"
#include "Game/SoundGroups.hpp"
#include "Sdk/Printf.hpp"
#include "System/Heap.hpp"
#include "System/Memory.hpp"

#ifdef __MWERKS__
Scene gScene;                                                   // Scene.cpp's: in the game the two are one file
#endif

// The first class that stands in for the player's ship in a scene without a copy for it: the others by number, up to -1.
const s8 kShipOrder[kNumShips][kNumShips + 1] = {
    {1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, -1, 0},
    {0, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, -1, 0},
    {0, 1, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, -1, 0},
    {0, 1, 2, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, -1, 0},
    {0, 1, 2, 3, 5, 6, 7, 8, 9, 10, 11, 12, 13, -1, 0},
    {0, 1, 2, 3, 4, 6, 7, 8, 9, 10, 11, 12, 13, -1, 0},
    {0, 1, 2, 3, 4, 5, 7, 8, 9, 10, 11, 12, 13, -1, 0},
    {0, 1, 2, 3, 4, 5, 6, 8, 9, 10, 11, 12, 13, -1, 0},
    {0, 1, 2, 3, 4, 5, 6, 7, 9, 10, 11, 12, 13, -1, 0},
    {0, 1, 2, 3, 4, 5, 6, 7, 8, 10, 11, 12, 13, -1, 0},
    {0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 11, 12, 13, -1, 0},
    {0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 12, 13, -1, 0},
    {0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 13, -1, 0},
    {0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, -1, 0},
};

struct ShipFiles {
    const char* mFile;              // "plCraft/<this>_ha"; null: the ship has no detailed model
    const char* mPackage;
    const char* mModel;
};

const ShipFiles kShipFiles[kNumShips] = {
    {"xwing", "hangar_xwing", "xwing_hangar"},
    {"ywing", "hangar_ywing", "ywing_hangar_calamari"},
    {"awing", "hangar_awing", "awing_hangar"},
    {"bwing", "hangar_bwing", "bwing_hangar"},
    {"snowspeeder", "hangar_snowspeeder", "snowspeeder_hangar_calamari"},
    {"falcon", "hangar_falcon", "millenniumfalcon_hangar"},
    {"tie", "hangar_tie", "TIEStandard_Hangar"},
    {"vader", "hangar_vader", "TIEVader_Hangar"},
    {nullptr, nullptr, nullptr},
    {"nsf", "hangar_nsf", "NabooStarFighter_hangar"},
    {"slave", "hangar_slave", "Slave1_hangar"},
    {nullptr, nullptr, nullptr},
    {nullptr, nullptr, nullptr},
    {"shuttle", "hangar_shuttle", "ImperialShuttle_hangar"},
};
const ShipFiles kPilotFiles = {"plCraft/pilot_ha", "hangar_pilot", "PilotPlayer"};    // mFile is the whole name

static inline const SceneData* Data() { return gScene.mData; }

static inline const SceneActorData* NextOf(const SceneActorData* actor) {
    return reinterpret_cast<const SceneActorData*>(reinterpret_cast<const u8*>(actor) + actor->mSize);
}

static inline bool IsBone(const SceneActorData* actor, s32 bone) { return actor->mBone == bone; }

static inline void WantShip(s32 copy) { gScene.mShipsWanted[copy] = true; }

void fn_7FD53898() {
    for (s32 i = 0; i < gScene.mCues.mCount; i++) {
        if (gScene.mTracks[i].mDone) continue;
        for (s32 j = 0; j < gScene.mTracks[i].mCount; j++) {
            switch (gScene.mTracks[i].mStates[j]) {
                case SceneTrack::kStarted:
                case SceneTrack::kRuns: {
                    SceneTrackView view;
                    if (gScene.mTracks[i].mObject != 0xFFFFFFFF) {
                        WObject* const object = ObjectById(gScene.mTracks[i].mObject);
                        if (object) {
                            SceneTrackGet(&view, &gScene.mCues, i);
                            SceneCue(object, 2, 0.0f, view.x00_, reinterpret_cast<u32>(view.mBase), view.x02_, i);
                        }
                    } else {
                        SceneTrackGet(&view, &gScene.mCues, i);
                        SceneCue(nullptr, 2, 0.0f, view.x00_, reinterpret_cast<u32>(view.mBase), view.x02_, i);
                    }
                    gScene.mTracks[i].mStates[j] = SceneTrack::kOver;
                    break;
                }
            }
        }
        gScene.mTracks[i].mDone = true;
    }
}

void fn_7FD539E8(s32 pass, s32, Camera*) {
    if (!gScene.mActive) return;
    switch (pass) {
        case 1: {
            Mtx34 place;
            fn_7FC8FC80(&place);
            ModelDraw(gScene.mModel, 0, &place, 0x10000, 0.0f);
            break;
        }
    }
}

bool fn_7FD53A4C() {
    bool cut = false;
    if (gScene.mData->mNumCameras) {
        if (gScene.mData->mCameraValue == SceneData::kNoValue) {
            gScene.mCameraKey = gScene.mCameras[0].mKey;
            gScene.mCamera = gScene.mCameras[0].mCamera;
        } else {
            const s32 key = ModelAnimWord(gScene.mModel, gScene.mData->mCameraValue, 0);
            for (u32 i = 0; i < gScene.mData->mNumCameras; i++) {
                if (key == gScene.mCameras[i].mKey) {
                    if (key != gScene.mCameraKey) {
                        ListenerCut();
                        cut = true;
                    }
                    gScene.mCameraKey = key;
                    gScene.mCamera = gScene.mCameras[i].mCamera;
                    return cut;
                }
            }
            if (gScene.mCameraKey == -1) {
                gScene.mCameraKey = gScene.mCameras[0].mKey;
                gScene.mCamera = gScene.mCameras[0].mCamera;
            }
        }
    }
    return false;
}

// A scene without an animation ends five seconds after its last cue.
static inline void MeasureCues() {
    gScene.mRange.mAnim = nullptr;
    f32 last = gScene.mRange.mStart = 0.0f;
    for (s32 i = 0; i < gScene.mCues.mCount; i++) {
        SceneTrackView view;
        SceneTrackGet(&view, &gScene.mCues, i);
        const SceneTime* times = reinterpret_cast<SceneTime*>(view.mData);
        for (s32 j = 0; j < s32(view.mCount); j++)
            if (times[j].mEnd > last) last = times[j].mEnd;
    }
    gScene.mRange.mEnd = last + 5.0f;
}

void fn_7FD53B68(const char* model, u32* anim, SceneData* data, SceneDone done) {
    gScene.mData = data;
    if (gScene.mStartDone)
        gScene.mDone = reinterpret_cast<SceneEvent>(gScene.mStartDone);
    else
        gScene.mDone = reinterpret_cast<SceneEvent>(done);
    gScene.mStartDone = nullptr;
    gScene.mOver = false;
    gScene.xcc_ = false;
    gScene.mSkipping = false;
    gScene.mPaused = false;
    gScene.x58_ = false;
    gScene.mModel = ModelNew(model, 0);

    if (gScene.mData->mNumActors) {
        gScene.mActors = static_cast<SceneActor*>(HeapAlloc(gScene.mData->mNumActors * sizeof(SceneActor), 0));
        for (u32 i = 0; i < gScene.mData->mNumActors; i++) {
            gScene.mActors[i].mStandsIn = false;
            gScene.mActors[i].mDetailed = false;
        }
    } else {
        gScene.mActors = nullptr;
    }

    if (!ModelAnimValues(reinterpret_cast<AnimValues*>(&gScene.mCues), gScene.mModel) || gScene.mCues.mCount == 0) {
        gScene.mCues.mCount = 0;
        gScene.mTracks = nullptr;
    } else {
        s32 i;
        f32 start = 10000.0f;
        SceneTime* first = nullptr;
        gScene.mTracks = static_cast<SceneTrack*>(HeapAlloc(gScene.mCues.mCount * sizeof(SceneTrack), 0));
        for (i = 0; i < gScene.mCues.mCount; i++) {
            SceneTrackView view;
            SceneTrackGet(&view, &gScene.mCues, i);
            if (view.x00_ == 14 || view.x00_ == 15) gScene.x58_ = true;
            gScene.mTracks[i].mObject = 0xFFFFFFFF;
            gScene.mTracks[i].mShip = -1;
            gScene.mTracks[i].mStates = static_cast<s32*>(HeapAlloc(view.mCount * sizeof(s32), 0));
            for (s32 j = 0; j < s32(view.mCount); j++) gScene.mTracks[i].mStates[j] = SceneTrack::kWaits;
            gScene.mTracks[i].mCount = view.mCount;
            gScene.mTracks[i].mDone = false;
            gScene.mTracks[i].mTimes = reinterpret_cast<SceneTime*>(view.mData);
            gScene.mTracks[i].mBone = 0xFFFF;
            // the first line spoken
            if (view.x00_ == 0xFFFE && *reinterpret_cast<u32*>(view.mBase) >> 30 == 1) {
                if (gScene.mTracks[i].mTimes->mStart < start) {
                    start = gScene.mTracks[i].mTimes->mStart;
                    first = gScene.mTracks[i].mTimes;
                }
            }
        }
        if (start > 0.0f && start < 12.0f) first->mStart = 0.0f;
    }

    if (anim) {
        anim = reinterpret_cast<u32*>(reinterpret_cast<u8*>(anim) + *anim);
        ModelPrepareAnim(gScene.mModel, reinterpret_cast<ModelAnim*>(anim), &gScene.mRange);
        ModelStartAnim(gScene.mModel, &gScene.mRange, 0);
        ModelSetAnimTime(gScene.mModel, gScene.mRange.mStart, 0);
    } else {
        MeasureCues();
    }

    ModelPose(gScene.mModel);
    gScene.mFrame = gScene.mRange.mStart;
    gScene.mSeconds = 0.0f;
    gScene.mCamera = -1;
    gScene.mCameraKey = -1;
    u8* const cameras = reinterpret_cast<u8*>(gScene.mData) + gScene.mData->mCameras;
    gScene.mCameras = reinterpret_cast<SceneCameraData*>(cameras);
    fn_7FD53A4C();
    if (gScene.mCamera != -1) {
        ModelCameraPose pose;
        ModelCamera(gScene.mModel, gScene.mCamera, &pose);
        CameraPut(&pose.mPlace, pose.x30_, pose.x40_);
    }
    CameraGet(&gGame.mCamera);
    fn_7FD33CCC(lbl_80096200, &gGame.mCamera.mWorld, &gGame.mCamera.mPlace.mPos);
    gScene.mCameraBefore = gGame.mCamera.mView;
    if (!gScene.x5c_) LevelUpdate();
    SceneTextClear();
    fn_7FD54DF4();
}

void fn_7FD53FA8(f32 dt) {
    const f32 rate = 1.0f / dt;
    const SceneActorData* actor =
        reinterpret_cast<const SceneActorData*>(reinterpret_cast<const u8*>(gScene.mData) + gScene.mData->mActors);
    for (u32 i = 0; i < gScene.mData->mNumActors;
         i++, actor = reinterpret_cast<const SceneActorData*>(reinterpret_cast<const u8*>(actor) + actor->mSize)) {
        if (gScene.mActors[i].mObject == 0xFFFFFFFF) continue;
        WObject* const object = ObjectById(gScene.mActors[i].mObject);
        if (object) {
            if (object->mFlags & 0x400000) continue;
            const Vec3 before = object->mPlace.mPos;
            if (gGame.mMission == 0x16) {
                PlacementFromMatrix(&object->mPlace, ModelBoneInModel(gScene.mModel, actor->mBone, nullptr));
                object->mPlace.mScale = object->mPlace.x3c_;
            } else {
                PlacementFromScaledMatrix(&object->mPlace, ModelBoneInModel(gScene.mModel, actor->mBone, nullptr));
            }
            if (dt > 0.0f) {
                VecScaledDiff(&object->mPlace.x30_, &object->mPlace.mPos, &before, rate);
                if ((object->mPlace.x3c_ = fn_7FC90A9C(&object->mPlace.x30_)) >= 2500.0f) {               // it was put somewhere else
                    VecZero(&object->mPlace.x30_);
                    object->mPlace.x3c_ = 0.0f;
                }
            } else {
                VecZero(&object->mPlace.x30_);
                object->mPlace.x3c_ = fn_7FC90A9C(&object->mPlace.x30_);
            }
            if (!gScene.mActors[i].mStandsIn && actor->mNumValues && ModelExists(object->mModel)) {
                for (s32 j = 0; j < actor->mNumValues; j++)
                    ModelSetAnimFloat(object->mModel, actor->mValues[j].mTo, 0,
                                      ModelAnimFloat(gScene.mModel, actor->mValues[j].mFrom, 0));
                ModelSetAnimTime(object->mModel, 0.0f, 0);
            }
        } else {
            gScene.mActors[i].mObject = 0xFFFFFFFF;
        }
    }
}

s32 fn_7FD541FC(f32 dt, Camera*) {
    if (gScene.mPaused) {
        fn_7FD553B4();
        SceneTextUpdate(dt);
        return 0;
    }
    if (!gScene.mActive || gScene.mOver) return -1;
    gScene.mSeconds += dt;
    if ((gScene.mFrame += 24.0f * dt) < gScene.mRange.mEnd) {
        ModelSetAnimTime(gScene.mModel, gScene.mFrame, 0);
        ModelPose(gScene.mModel);
        const bool cut = fn_7FD53A4C();
        if (gScene.mCamera != -1) {
            // one second of the credits' scene, a guess, keeps the camera as it was
            if (gGame.mMission != 0x16 || !(gScene.mFrame >= 258.0f) || !(gScene.mFrame <= 295.0f)) {
                ModelCameraPose pose;
                ModelCamera(gScene.mModel, gScene.mCamera, &pose);
                CameraPut(&pose.mPlace, pose.x30_, pose.x40_);
                CameraGet(&gGame.mCamera);
            }
            fn_7FD33CCC(lbl_80096200, &gGame.mCamera.mWorld, &gGame.mCamera.mPlace.mPos);
            if (!cut) {
                Vec3 speed, before, now;             // the blur is told how fast the camera moves
                fn_7FC90F54(&before, 3, &gScene.mCameraBefore);
                fn_7FC90F54(&now, 3, &gGame.mCamera.mView);
                VecScaledDiff(&speed, &now, &before, 1.0f / dt);
                const f32 length = fn_7FC90A9C(&speed);
                if (!fn_7FC8F9C0(length) && length < 2500.0f) {
                    CameraView* const view = CameraNowForChange();
                    view->mPlace.x30_ = speed;
                    view->mPlace.x3c_ = length;
                }
            }
        }
        gScene.mCameraBefore = gGame.mCamera.mView;
        if (cut && !gScene.x5c_) {
            LevelNearAll();
            LevelUpdate();
        }
        fn_7FD53FA8(dt);
        if (gScene.mData->mNumLights) fn_7FD545A0();

        dt = (gScene.mRange.mEnd - gScene.mFrame) / 24.0f;     // from here on: the seconds left
        if (SceneSkipAllowed(gGame.mMission, gGame.mMissionPart, gScene.mNumber, gScene.mSeconds, dt) && !gScene.mSkipped) {
            gScene.mSkipped = true;
            if (0.0f != gScene.mWarnTime) {
                gScene.mDone(false, true, dt);
                gScene.mWarnTime = -1.0f;
            } else {
                gScene.mOver = true;
                gScene.xcc_ = true;
                gScene.mDone(true, false, 0.0f);
            }
        }
        if (dt < gScene.mWarnTime) {
            gScene.mDone(false, true, dt);
            gScene.mWarnTime = -1.0f;
        }
    } else {
        gScene.mDone(false, false, 0.0f);
        gScene.mOver = true;
    }
    return -1;
}

void fn_7FD545A0() {
    ModelLightPose pose;
    const s32* light = reinterpret_cast<const s32*>(reinterpret_cast<const u8*>(gScene.mData) + gScene.mData->mLights);
    s32 numSuns = 0;
    Color color;
    Color sunColors[2];
    Vec3 suns[2];
    color.a = 255;
    for (u32 i = 0; i < gScene.mData->mNumLights; light++, i++) {
        ModelLight(gScene.mModel, *light, &pose);
        color.r = pose.mColor[0];
        color.g = pose.mColor[1];
        color.b = pose.mColor[2];
        switch (pose.mKind) {
            case ModelLightPose::kNone:
            default: LevelSetAmbient(&color); break;
            case ModelLightPose::kDirection:
                if ((color.r || color.g || color.b) && numSuns < 2) {
                    sunColors[numSuns] = color;
                    suns[numSuns] = pose.mDirection.mDir;
                    numSuns++;
                }
                break;
            case ModelLightPose::kPoint:
                if (color.r || color.g || color.b)
                    fn_7FD34238(lbl_80096200, lbl_8009611C, 4, reinterpret_cast<u32*>(&color), &pose.mPoint.mPos, pose.mPoint.mRange);
                break;
            case ModelLightPose::kSpot:
                if (color.r || color.g || color.b)
                    fn_7FD34268(lbl_80096200, lbl_8009611C, 4, reinterpret_cast<GXColor*>(&color), &pose.mSpot.mPos,
                                &pose.mSpot.mDir, pose.mSpot.mRange, pose.mSpot.mAngle);
                break;
        }
    }
    if (numSuns) {
        LevelSetSuns(numSuns, &suns[0], &suns[1], &sunColors[0], &sunColors[1]);
        gScene.mSuns = true;
    } else {
        LevelSetSuns(0, nullptr, nullptr, nullptr, nullptr);
        gScene.mSuns = false;
    }
}

void fn_7FD547AC() {
    switch (gCraftManager.mCraft->mClass) {
        case kCraftXWing: gScene.mPlayerShip = kShipXWing; break;
        case kCraftYWing: gScene.mPlayerShip = kShipYWing; break;
        case kCraftAWing: gScene.mPlayerShip = kShipAWing; break;
        case kCraftBWing: gScene.mPlayerShip = kShipBWing; break;
        case kCraftSnowspeeder: gScene.mPlayerShip = kShipSnowspeeder; break;
        case kCraftFalcon: gScene.mPlayerShip = kShipFalcon; break;
        case kCraftTie: gScene.mPlayerShip = kShipTie; break;
        case kCraftVader: gScene.mPlayerShip = kShipVader; break;
        case kCraftCloudCar: gScene.mPlayerShip = kShipCloudCar; break;
        case kCraftSkyhopper: gScene.mPlayerShip = kShipSkyhopper; break;
        case kCraftShuttle: gScene.mPlayerShip = kShipShuttle; break;
        case kCraftSlave: gScene.mPlayerShip = kShipSlave; break;
        case kCraftNsf: gScene.mPlayerShip = kShipNsf; break;
        case kCraftRudi: gScene.mPlayerShip = kShipRudi; break;
        case kCraftFalconGun:
        default: break;
    }

    // The scene has a place for each kind of ship, or at least for one that can lend its own
    const SceneActorData* actor =
        reinterpret_cast<const SceneActorData*>(reinterpret_cast<const u8*>(gScene.mData) + gScene.mData->mActors);
    u32 i;
    s32 ship = gScene.mPlayerShip;
    for (i = 0; i < Data()->mNumActors; i++) {
        if (actor->mShip == ship) break;
        actor = reinterpret_cast<const SceneActorData*>(reinterpret_cast<const u8*>(actor) + actor->mSize);
    }
    if (i == Data()->mNumActors) {
        s32 j = 0;
        const s8* const order = kShipOrder[ship];
        for (; order[j] != -1; j++) {
            actor = reinterpret_cast<const SceneActorData*>(reinterpret_cast<const u8*>(gScene.mData) + gScene.mData->mActors);
            for (i = 0; i < Data()->mNumActors; i++) {
                if (actor->mShip == order[j]) {
                    ship = order[j];
                    break;
                }
                actor = reinterpret_cast<const SceneActorData*>(reinterpret_cast<const u8*>(actor) + actor->mSize);
            }
            if (i != Data()->mNumActors) break;
        }
    }

    gObjectPriority = 15;
    ObjCutsceneCraft* const craft = ObjCutsceneCraftNew();
    const Mtx34* const place = ModelBoneInModel(gScene.mModel, actor->mBone, nullptr);
    ObjCutsceneCraftInit(craft, actor, gScene.mModel, gScene.mPlayerShip, place);
    WObjectSetAsleep(craft, true);
    craft->mTable->x44_(craft, true, true, actor->mAnim, -1);
    gScene.mActors[i].mObject = craft->mId;
    gScene.mActors[i].mState = SceneActor::kMade;
    if (ship != gScene.mPlayerShip) gScene.mActors[i].mStandsIn = true;
    for (s32 j = 0; j < gScene.mCues.mCount; j++) {
        SceneTrack* const track = &gScene.mTracks[j];
        if (actor->mBone == track->mBone) {
            if (gScene.mPlayerShip == track->mShip)
                track->mObject = gScene.mActors[i].mObject;
            else
                track->mDone = true;
        } else if (track->mShip != -1) {
            track->mDone = true;                                // cues for the other ships
        }
    }
}

void fn_7FD54AB0() {
    u32 packed;
    char file[0x80];
    s32 i;
    const SceneActorData* actor;
    MemClear(gScene.mShipsLoaded, sizeof(gScene.mShipsLoaded));
    u32 keep;
    if (gScene.x58_)
        keep = 3000 * 1024;
    else
        keep = 800 * 1024;
    u32 free = HeapMainFree();
    if (free < keep) return;

    bool any = false;
    if (gScene.mPlayerShip != -1 && kShipFiles[gScene.mPlayerShip].mFile && fn_7FD5A6D8(kShipFiles[gScene.mPlayerShip].mPackage, nullptr, &packed) == true && free - packed > keep) {
        void* const memory = HeapAlloc(packed, 0x40000);        // only to see whether it fits
        if (memory) {
            HeapFree(memory);
            fn_80051498(file, "plCraft/%s_ha", kShipFiles[gScene.mPlayerShip].mFile);
            fn_7FD5A0B4(file, kShipFiles[gScene.mPlayerShip].mPackage, kPackageUse, nullptr);
            gScene.mShipsLoaded[gScene.mPlayerShip] = true;
            free = HeapMainFree();
            any = true;
        }
    }
    for (i = 0; i < kNumShips; i++) {
        if (gScene.mShipsWanted[i] && !gScene.mShipsLoaded[i] && kShipFiles[i].mFile && fn_7FD5A6D8(kShipFiles[i].mPackage, nullptr, &packed) == true && free - packed > keep) {
            void* const memory = HeapAlloc(packed, 0x40000);        // only to see whether it fits
            if (memory) {
                HeapFree(memory);
                fn_80051498(file, "plCraft/%s_ha", kShipFiles[i].mFile);
                fn_7FD5A0B4(file, kShipFiles[i].mPackage, kPackageUse, nullptr);
                gScene.mShipsLoaded[i] = true;
                free = HeapMainFree();
                any = true;
            }
        }
    }
    if (any) fn_7FD5A0B4(kPilotFiles.mFile, kPilotFiles.mPackage, kPackageUse, nullptr);

    actor = reinterpret_cast<const SceneActorData*>(reinterpret_cast<const u8*>(gScene.mData) + gScene.mData->mActors);
    for (i = 0; i < gScene.mData->mNumActors; i++) {
        if (actor->mShip >= 0) {
            if (gScene.mShipsLoaded[gScene.mPlayerShip] && gScene.mActors[i].mObject != 0xFFFFFFFF) {
                WObject* const object = ObjectById(gScene.mActors[i].mObject);
                if (object)
                    gScene.mActors[i].mDetailed = object->mTable->x4c_(object, true, kShipFiles[gScene.mPlayerShip].mModel);
            }
        } else if (actor->mCopy >= 0) {
            if (gScene.mShipsLoaded[actor->mCopy] && gScene.mActors[i].mObject != 0xFFFFFFFF) {
                WObject* const object = ObjectById(gScene.mActors[i].mObject);
                if (object) gScene.mActors[i].mDetailed = object->mTable->x4c_(object, true, kShipFiles[actor->mCopy].mModel);
            }
        }
        actor = reinterpret_cast<const SceneActorData*>(reinterpret_cast<const u8*>(actor) + actor->mSize);
    }
}

static inline void GiveTrack(s32 track, const WObject* object, const SceneActorData* actor) {
    if (object) gScene.mTracks[track].mObject = object->mId;
    gScene.mTracks[track].mShip = actor->mShip;
    gScene.mTracks[track].mBone = actor->mBone;
}

void fn_7FD54DF4() {
    bool player = false;
    gScene.mPlayerShip = -1;
    MemClear(gScene.mShipsWanted, sizeof(gScene.mShipsWanted));
    const u8* const first = reinterpret_cast<const u8*>(gScene.mData) + gScene.mData->mActors;
    const SceneActorData* actor = reinterpret_cast<const SceneActorData*>(first);
    for (u32 i = 0; i < Data()->mNumActors; i++, actor = NextOf(actor)) {
        WObject* object = nullptr;
        if (actor->mObject >= 0) {
            if (actor->mObject == 0 && actor->mAnim == -1) {
                gScene.mActors[i].mObject = 0xFFFFFFFF;
                gScene.mActors[i].mState = SceneActor::kMissing;
                continue;
            }
            LevelInstance* next;
            ObjectId id;
            LevelObject* const record = gLevel.mData->mSpawns[actor->mObject - 1];
            id = LevelObjectFirst(record, &next);
            if (id != 0xFFFFFFFF) {
                object = ObjectById(id);
                if (object) {
                    const s16 paused = object->mPaused;
                    if (paused == 0) {
                        gScene.mActors[i].mObject = id;
                        gScene.mActors[i].mState = SceneActor::kFound;
                        WObjectSetAsleep(object, true);
                        object->mTable->x44_(object, true, true, record->mKind, record->mNumber);
                    } else {
                        gScene.mActors[i].mObject = 0xFFFFFFFF;
                        gScene.mActors[i].mState = SceneActor::kMissing;
                    }
                } else {
                    gScene.mActors[i].mObject = 0xFFFFFFFF;
                    gScene.mActors[i].mState = SceneActor::kMissing;
                }
            } else {
                gScene.mActors[i].mObject = 0xFFFFFFFF;
                gScene.mActors[i].mState = SceneActor::kMissing;
            }
        } else if (actor->mShip < 0) {
            const Mtx34* const place = ModelBoneInModel(gScene.mModel, actor->mBone, nullptr);
            if (actor->mCopy >= 0) WantShip(actor->mCopy);
            gScene.mActors[i].mState = SceneActor::kMade;
            gScene.mActors[i].mObject = SceneMakeObject(actor, gScene.mModel, place);
            object = ObjectById(gScene.mActors[i].mObject);
            if (object) {
                WObjectSetAsleep(object, true);
                object->mTable->x44_(object, true, true, actor->mAnim, -1);
            }
        } else {
            gScene.mActors[i].mState = SceneActor::kMade;
            object = nullptr;
            player = true;
            gScene.mActors[i].mObject = 0xFFFFFFFF;
        }

        for (s32 j = 0; j < gScene.mCues.mCount; j++) {
            SceneTrackView view;
            SceneTrackGet(&view, &gScene.mCues, j);
            if (view.x02_ - 1 == actor->mBone) {
                GiveTrack(j, object, actor);
            } else {
                u16 bones[32];
                const s32 count = ModelBoneList(bones, 32, gScene.mModel, view.x02_);
                for (s32 k = 0; k < count && bones[k]; k++) {
                    if (IsBone(actor, bones[k] - 1)) {
                        GiveTrack(j, object, actor);
                        break;
                    }
                }
            }
        }
    }

    gScene.mTrack = -1;
    if (player) fn_7FD547AC();
    fn_7FD54AB0();

    // nobody else is seen
    ObjectWalk walk;
    for (WObject* object = ObjectWalkFirst(&walk); object; object = ObjectWalkNext(&walk)) {
        const ObjectId id = object->mId;
        const u32 count = gScene.mData->mNumActors;
        u32 i;
        for (i = 0; i < count; i++)
            if (id == gScene.mActors[i].mObject) break;
        if (i == count) object->mTable->x44_(object, true, false, -1, -1);
    }
    SceneTracksUpdate(0.0f, nullptr);
}

static inline bool FreeShips() {
    s32 i = 0;
    bool any = false;
    for (; i < kNumShips; i++) {
        if (gScene.mShipsLoaded[i]) {
            fn_7FD5A0F0(kShipFiles[i].mPackage);
            any = true;
        }
    }
    return any;
}

void fn_7FD55234() {
    ObjectWalk walk;
    for (WObject* object = ObjectWalkFirst(&walk); object; object = ObjectWalkNext(&walk)) {
        object->mTable->x44_(object, false, false, -1, -1);
        WObjectSetAsleep(object, false);
        if (ModelExists(object->mModel)) {
            ModelSetX154(object->mModel, 0.0f);
            ModelSetFlags(object->mModel, 0, 0x200000);
        }
    }
    for (u32 i = 0; i < gScene.mData->mNumActors; i++) {
        switch (gScene.mActors[i].mState) {
            case SceneActor::kMade: ObjectDeleteById(gScene.mActors[i].mObject); break;
        }
        gScene.mActors[i].mObject = 0xFFFFFFFF;
    }
    if (FreeShips()) fn_7FD5A0F0(kPilotFiles.mPackage);
}

void fn_7FD55390(s32) { gScene.mPaused = true; }

bool fn_7FD553A4() { return gScene.mSkipped; }

void fn_7FD553B4() {
    gScene.mPauseTime += gGame.mDelta;
    bool go;
    if (gScene.mSkipping) {
        if (SceneSkipAllowed(gGame.mMission, gGame.mMissionPart, gScene.mNumber, 10.0f, 10.0f)) {
            go = true;
            gScene.mDone(true, false, 0.0f);
            gScene.mOver = true;
            gScene.mSkipped = true;
        } else if (gScene.mPauseTime > 5.0f) {
            go = true;
        } else {
            return;
        }
    } else {
        if (gGame.mMission == kMissionDs1 && gScene.mPauseTime >= 5.5f && !gScene.x100_) {
            gScene.x100_ = true;
            MusicPlayScene(0x76, 0x71, 0x6E, 0, 0.0f);
        }
        go = SceneTextIsDone();
        if (SceneSkipAllowed(gGame.mMission, gGame.mMissionPart, gScene.mNumber, 10.0f, 10.0f)) {
            SceneTextFade();
            if (gGame.mMission == kMissionDs1) {
                MusicStopScene(0x64);
                MusicPlayScene(0x81, 0x7E, 0x6E, 0x64, 0.0f);
                gScene.mPauseTime = 0.0f;
                gScene.mSkipping = true;
                return;
            }
            gScene.mDone(true, false, 0.0f);
            gScene.mOver = true;
            go = true;
        }
    }
    if (go) {
        gScene.mPaused = false;
        if (gScene.x101_) VolumeFade(1.0f, 1.0f, 1.0f, 0.5f);
    }
}
