#include "Game/GameModes.hpp"

#include "Engine/DebugText.hpp"
#include "Engine/HeightTerrain.hpp"
#include "Engine/HeightWater.hpp"
#include "Engine/LevelRenderer.hpp"
#include "Engine/Math.hpp"
#include "Engine/ModelPackage.hpp"
#include "Engine/MoviePlayer.hpp"
#include "Engine/ScreenFade.hpp"
#include "Engine/TileTerrain.hpp"
#include "Engine/VertexMesh.hpp"
#include "Engine/Video.hpp"
#include "Game/AiShared.hpp"
#include "Game/Asteroids.hpp"
#include "Game/Bolts.hpp"
#include "Game/Bomb.hpp"
#include "Game/Briefing.hpp"
#include "Game/Controls.hpp"
#include "Game/Craft.hpp"
#include "Game/CraftCamera.hpp"
#include "Game/CraftWake.hpp"
#include "Game/CraftWeapons.hpp"
#include "Game/Decorations.hpp"
#include "Game/Demo.hpp"
#include "Game/Effects.hpp"
#include "Game/FrontEnd.hpp"
#include "Game/GameSetup.hpp"
#include "Game/GroundMarks.hpp"
#include "Game/Hangar.hpp"
#include "Game/Hud.hpp"
#include "Game/IonSparks.hpp"
#include "Game/Level.hpp"
#include "Game/LevelInfo.hpp"
#include "Game/LevelLight.hpp"
#include "Game/Loading.hpp"
#include "Game/MemoryCard.hpp"
#include "Game/MissionTables.hpp"
#include "Game/ObjBloke.hpp"
#include "Game/ObjectRegistry.hpp"
#include "Game/Overlay.hpp"
#include "Game/Packages.hpp"
#include "Game/PauseMenu.hpp"
#include "Game/Progress.hpp"
#include "Game/RockField.hpp"
#include "Game/Rumble.hpp"
#include "Game/Scene.hpp"
#include "Game/Script.hpp"
#include "Game/Shockwave.hpp"
#include "Game/Smoke.hpp"
#include "Game/SoundGroups.hpp"
#include "Game/SpeedLines.hpp"
#include "Game/Stats.hpp"
#include "Game/Sun.hpp"
#include "Game/TargetingScreen.hpp"
#include "Game/Text.hpp"
#include "Game/TuneMenu.hpp"
#include "Game/Tunnel.hpp"
#include "Game/Wingmen.hpp"
#include "Sdk/Printf.hpp"
#include "System/Heap.hpp"
#include "System/Log.hpp"
#include "System/Memory.hpp"
#include "System/Resource.hpp"
#include "System/System.hpp"

ResourceAlias gArchiveFiles[8] = {
    {"main", "data.dat"},     {"l00", "lvlPack00.dat"}, {"l01", "lvlPack01.dat"}, {"l02", "lvlPack02.dat"},
    {"l03", "lvlPack03.dat"}, {"l04", "lvlPack04.dat"}, {"l05", "lvlPack05.dat"}, {"l06", "lvlPack06.dat"},
};

Game gGame;
volatile s32 gArchivesLeft;
bool gSceneToFrontEnd;

enum {
    kLevelTitle = 22,
    kLevelBriefing = 24,
    kLevelFrontEnd = 25
};

struct FrontEnd;

extern FrontEnd* lbl_800962E8;
extern u8 lbl_800962EC;             // the level and part before the front end
extern u8 lbl_800962ED;
extern u8 lbl_800962EE;             // lives left
extern u8 lbl_800962EF;             // the front end's screen; 5 is the demo

// Start

// Files

// Parts of the game

// The pause menu

// Updates

// Drawing

// The loops ignore the answer; that the helper gives one is a guess from the size of their stack frames.
static inline bool FilesUpdate() {
    const u8* done = fn_7FD59A84();
    if (*done) return true;
    return false;
}

static inline bool InMode17() {
    const CraftCamera* camera = GetCraftCamera();
    return camera->IsMode(17);
}

static inline s32 LastLevel() { return lbl_800962EC; }
static inline s32 ScreenNow() { return lbl_800962EF; }

void GameMain() {
    MemSet(&gGame, 0, sizeof(gGame));
    gGame.x28c_ = 1.0f;
    gGame.x27c_ = 16;
    gGame.x27e_ = 14;
    OverlayInit();
    ResourceInit(gArchiveFiles, sizeof(gArchiveFiles));
    TextInit();
    VideoInit(2, 640);
    VideoReset(0);
    DebugTextInit(gGame.mWidth, gGame.mHeight);
    DebugTextSetOpaque(0);
    DebugTextSetDistances(1.5f, 0.75f, 400.0f, 3000.0f, 20000.0f);
    fn_7FD29758();
    ControlsInit();

    gArchivesLeft = 8;
    gGame.mArchive = reinterpret_cast<u32>(gsysRegisterResource("main", ArchiveOpened));
    for (int i = 0; i < 7; i++) {
        char name[24];
        fn_80051498(name, "l%02d", i);
        gGame.mLevelArchives[i] = reinterpret_cast<u32>(gsysRegisterResource(name, ArchiveOpened));
    }
    LoadingWaitFor(&gArchivesLeft);

    fn_7FD5978C();
    CardInit();
    SoundInit(0);
    fn_7FD599E0(true);
    LevelInfoLoad();
    TextLoad();
    LicensesStart();
    SoundInit(1);
    ProgressInit(&gProgress);
    fn_7FD5A0B4("movieInfo", "movieInfo", 6, nullptr);
    fn_7FD5A27C("staticGame/us", "staticGame_us", 0);
    fn_7FD5A27C("pauseMenu", "pauseMenu", 0);
    FrontEndBegin();
    OverlayAllowQuestion();
    fn_7FD599E0(false);
    LoadingRun();
    const u32 freeBytes = HeapMainFree();
    LogPrintf("--------- resident setup done %d bytes free ---------\n", freeBytes);

    gGame.mHangarChoice = -1;
    gGame.mHangar = 19;
    gGame.mNextPart = 0;
    gGame.mMissionPart = 0;
    gGame.mMission = kLevelFrontEnd;
    gGame.mNextStep = kStepFrontEnd;
    if (gGame.mMission == kLevelFrontEnd) gGame.mNextStep = kStepFrontEnd;
    gGame.mNextMission = gGame.mMission;
    gGame.mNextStep = kStepScenes;
    gGame.mNextMission = kLevelTitle;
    gGame.mMission = gGame.mNextMission;
    gGame.mNextPart = 0;
    for (;;) {
        LeakCheck(freeBytes);
        switch (gGame.mNextStep) {
        case kStepRestart:
            break;
        case kStepFrontEnd:
        case kStepResults:
            FrontEndRun();
            break;
        case kStepScenes:
            ScenesRun();
            gGame.mNextStep = kStepFrontEnd;
            break;
        case kStepBriefing:
            BriefingRun();
            if (gGame.mNextStep == kStepBack) gGame.mNextStep = kStepFrontEnd;
            break;
        case kStepHangar:
            HangarRun();
            if (gGame.mNextStep == kStepBack) gGame.mNextStep = kStepBriefing;
            break;
        case kStepMission:
            MissionStart();
            if (gGame.mNextStep == kStepBack) gGame.mNextStep = kStepHangar;
            break;
        }
    }
}

void MissionStart() {
    gGame.mMission = gGame.mNextMission;
    gGame.mMissionPart = gGame.mNextPart;
    gGame.x270_ = false;
    gGame.mWon = true;
    gGame.mLostReason = 0;
    gGame.mInScene = false;
    gGame.x21a_ = false;
    gGame.x219_ = false;
    gGame.mSceneOver = false;
    fn_7FC02408();
    GameModeOpen(0);
    fn_7FC0232C();
    LevelLoad();
    VideoDropKept();
    lbl_800962EE = 3;

    for (;;) {
        gGame.x21a_ = false;
        gGame.x219_ = false;
        gGame.mSceneOver = false;
        PlayerCreate(&gCraftManager, MissionId(gGame.mMission));
        FrameClockReset();
        SoundStart();
        if (SceneStartOfMission(SceneDone(SceneIsOver))) {
            SceneLoop();
            LevelReset();
            if (gGame.mMission == kMissionDefence) {
                VideoWait(true);
                gGame.mNextStep = kStepResults;
                break;
            }
            if (FrontEndIsDemo()) {
                if (gSceneToFrontEnd) {
                    gGame.mNextStep = kStepFrontEnd;
                } else {
                    gGame.mNextStep = kStepScenes;
                    gGame.mNextMission = kLevelTitle;
                    gGame.mNextPart = 0;
                }
                break;
            }
        }
        if (gGame.mMission == kMissionRazor || gGame.mMission == kMissionEndor || gGame.mMission == kMissionEscape)
            SpeedLinesStart(&lbl_7FDCA04C);
        FlakSmokeMakeAll();
        for (int i = 0; i < 5; i++) fn_7FCDA51C(i, 1);
        StartScriptsRun();
        MissionLoop();
        VideoWait(true);

        if (!gGame.mWon || gGame.x270_) break;
        if (gGame.mNextStep != kStepRestart && gGame.mNextStep != kStepMission) break;
        if (gGame.mMissionPart + 1 >= fn_7FC084A8()) break;
        if (gGame.mNextStep != kStepRestart &&
            (gGame.mMission == kMissionTatooine || gGame.mMission == kMissionPrefsbelt))
            break;
        if (gGame.mNextStep != kStepRestart && gGame.mMission == kMissionDs2 && gGame.mMissionPart == 1) break;
        gGame.mNextStep = kStepMission;
        gGame.mNextPart = gGame.mMissionPart + 1;
        LevelNextPart();
    }

    DemoDelete();
    LevelUnload();
    fn_7FC02330();
    GameModeClose();
    if (FrontEndIsDemo()) {
        lbl_800962EF = 4;
        SoundOnlyMusic(false);
    }
    if (gGame.mNextStep == kStepRestart) {
        gGame.mNextStep = kStepMission;
        gGame.mNextPart = 0;
        gGame.mHangar = 18;
    } else if (gGame.mNextStep == kStepMission) {
        gGame.mNextStep = kStepResults;
    }
}

void HangarRun() {
    const MissionHangar* info = MissionSetHangar();
    if (!info) return;
    gGame.mMission = gGame.mHangar;
    gGame.mMissionPart = 0;
    gGame.x268_ = info->x04_;
    fn_7FC02408();
    GameModeOpen(1);
    fn_7FC0232C();
    LevelLoad();
    VideoDropKept();
    StartScriptsRun();
    int hangar;
    switch (gGame.mMission) {
    case 18:
        hangar = 0;
        break;
    case 19:
        hangar = 1;
        break;
    case 20:
        hangar = 2;
        break;
    case 21:
        hangar = 3;
        break;
    }
    HangarOpen(hangar, info->x04_, info->x08_, 0);
    fn_7FD5A4A0(1);
    FrameClockReset();
    VideoSkipTimes();
    HangarLoop();
    VideoWait(false);
    HangarClose();
    if ((gGame.mHangarChoice = HangarChoice()) == -1)
        gGame.mNextStep = kStepBack;
    else
        gGame.mNextStep = kStepMission;
    LevelUnload();
    fn_7FC02330();
    GameModeClose();
    if (gGame.mNextMission == kMissionDs2) gGame.mNextPart = HangarChoice() == kCraftYWing ? 2 : 0;
}

void ScenesRun() {
    gGame.mMission = gGame.mNextMission;
    gGame.mNextPart = 0;
    gGame.mMissionPart = 0;
    gGame.x270_ = false;
    gGame.mWon = true;
    gGame.mLostReason = 0;
    gGame.mInScene = false;
    gGame.x21a_ = false;
    gGame.x219_ = false;
    gGame.mSceneOver = false;
    fn_7FC02408();
    GameModeOpen(0);
    fn_7FC0232C();
    LevelLoad();
    PlayerCreate(&gCraftManager, MissionId(gGame.mMission));
    FrameClockReset();
    SoundStart();
    if (gGame.mMission == kLevelTitle)
        TitleLoop();
    else if (SceneStartOfMission(SceneDone(SceneIsOver)))
        SceneLoop();
    VideoWait(true);
    LevelUnload();
    fn_7FC02330();
    GameModeClose();
    gGame.mNextStep = kStepFrontEnd;
}

void BriefingRun() {
    gGame.mMission = kLevelBriefing;
    fn_7FC02408();
    GameModeOpen(2);
    fn_7FC0232C();
    SoundLoadLevel();
    fn_7FD5A0B4("briefing", "briefing", 3, nullptr);
    LoadingRun();
    MenuLoad();
    FrameClockReset();
    BriefingOpen();
    VideoDropKept();
    BriefingLoop();
    VideoWait(false);
    BriefingClose();
    MenuUnload();
    fn_7FC02330();
    GameModeClose();
}

void FrontEndRun() {
    lbl_800962EC = gGame.mMission;
    lbl_800962ED = gGame.mMissionPart;
    gGame.mMission = kLevelFrontEnd;
    fn_7FC02408();
    GameModeOpen(3);
    fn_7FC0232C();
    SoundLoadLevel();
    fn_7FD5A0B4("frontend", "feData", 3, nullptr);
    LoadingRun();
    MenuLoad();
    if (gGame.mNextStep != kStepResults || !gGame.mWon || LastLevel() != kMissionDs2) VideoSetHalves();
    gGame.x219_ = false;
    FrontEndNew();
    FrontEndUnusedNew();
    FrontEndLoop();
    VideoWait(false);
    FrontEndUnusedDelete();
    FrontEndDelete(lbl_800962E8);
    MenuUnload();
    fn_7FC02330();
    GameModeClose();
}

// Returns 0 to let the scene go on.
s32 SceneIsOver(f32, bool toFrontEnd, bool quiet) {
    gSceneToFrontEnd = toFrontEnd;
    if (quiet) {
        gGame.mSceneOver = true;
        return 0;
    }
    if (!FrontEndIsDemo() || (gGame.mMission != kMissionDs1 && gGame.mMission != kMissionAsteroids)) {
        gGame.mInScene = false;
        SceneStop();
        fn_7FD56D00();
        gGame.mSceneOver = true;
    } else {
        gGame.x21a_ = true;
        return 0;
    }
    return 1;
}

void MissionLoop() {
    bool leaving = false;
    f32 fade = 0.0f;
    bool scene = false;
    gGame.x21a_ = false;
    gGame.x219_ = false;
    gGame.mSceneOver = false;
    gGame.mHalted = false;
    OverlaySetMode(0);
    LevelUpdate();
    if (FrontEndIsDemo()) DemoBegin();
    SceneBeginNext(SceneDone(SceneIsOver));

    while (!gGame.x219_) {
        Camera* camera = &gGame.mCamera;
        FrameBegin();
        OverlayUpdate();
        FrameInput();
        FilesUpdate();
        if (fn_7FCD93D0()) {
            fn_7FC022C8(gGame.mDelta, true);
            if (!fn_7FCD9888(gGame.mDelta)) {
                TuneMenuUpdate(gGame.mDelta);
                Rumble* rumble = &gRumble;
                for (u32 pad = 0; pad < 4; pad++) RumbleStop(rumble, pad);
                rumble->mPaused = true;
                FrameSound(gGame.mDelta);
                FrameCamera();
                ShadowPoolUpdate();
                ReflectionPoolUpdate();
                FrameDraw();
                fn_7FCDA190();
                ModelsFlush();
                VideoBetweenHalves();
                fn_7FCDA190();
                ModelsFlush();
                FrameEnd(true);
            }
            continue;
        }

        fn_7FCBCC68(camera);
        fn_7FCC15DC(camera);
        CraftInputUpdate(CraftInputGet(), gGame.mDelta);
        RumbleUpdate(&gRumble, gGame.mDelta);
        fn_7FC022C8(gGame.mDelta, true);
        if (!gGame.mHalted && !gGame.x1ce_) {
            fn_7FD541FC(gGame.mDelta, camera);
            SceneTracksUpdate(gGame.mDelta, camera);
            ObjectsPurge();
            ObjectsSetCamera(camera);
            AiLevelUpdate(gGame.mDelta);
            ObjectsUpdate(0, gGame.mDelta);
            TimersUpdate();
            fn_7FCC9490();
            fn_7FCC6C98();
            fn_7FCCB1FC(&lbl_7FDF6310, gGame.mDelta);
            ScriptRunPerFrame();
            LevelUpdate();
            LevelLightsUpdate(gGame.mDelta);
            if (!gGame.x1c8_) {
                CraftManagerUpdate(&gCraftManager, gGame.mDelta);
                ObjectsUpdate(2, gGame.mDelta);
            }
            ObjectsUpdate(6, gGame.mDelta);
            ObjectsUpdate(47, gGame.mDelta);
            ObjectsUpdate(8, gGame.mDelta);
            ObjectsUpdate(36, gGame.mDelta);
            ObjectsUpdate(10, gGame.mDelta);
            ObjectsUpdate(22, gGame.mDelta);
            ObjectsUpdate(21, gGame.mDelta);
            ObjectsUpdate(3, gGame.mDelta);
            ObjectsUpdate(54, gGame.mDelta);
            fn_7FC9BD04(gGame.mDelta);
            AsteroidsUpdate(gGame.mDelta);
            DecorationsUpdate(&gDecorations, gGame.mDelta);
            EffectsUpdate(gGame.mDelta);
            ObjectsUpdate(7, gGame.mDelta);
            WingmenUpdate(&gWingmen);
            StatsTick(&gStats, gGame.mDelta);
        } else {
            ObjectsPurge();
            ObjectsSetCamera(camera);
            fn_7FCC6C98();
        }
        if (gGame.x1c8_ || !gGame.x1ce_) {
            CameraFrame(gGame.mDelta);
            if (!gGame.x1c8_) CraftLoadForView(&gCraftManager);
        }
        BoltsUpdate(gGame.mHalted || gGame.x1ce_ ? 0.0f : gGame.mDelta);
        ObjectsUpdateNew(gGame.mDelta);
        FrameSound(gObjectDelta);
        DemoTick();

        if (!leaving && gGame.x21a_) {
            leaving = true;
            fade = 0.0f;
            if (!InMode17() && ScreenNow() != 0x21) {
                scene = fn_7FD53234(SceneDone(SceneIsOver));
                if (scene) {
                    gGame.mSceneOver = false;
                    fn_7FD52FC4(1.0f);
                }
            }
            if (!fn_7FD52860() || InMode17()) {
                if (gGame.x270_ || !gGame.mWon || gGame.mMissionPart + 1 >= fn_7FC084A8())
                    fn_7FD5A4A0(0);
                else if (gGame.mWon)
                    fn_7FD5A4A0(4);
            }
        } else if (leaving && !gGame.x219_ && !InMode17() &&
                   (!scene || (scene && gGame.mSceneOver))) {
            fade += 2.0f * gGame.mDelta;
            if (fade >= 1.0f) {
                fade = 1.0f;
                fn_7FD30A38();
                if (fn_7FD30AC0()) gGame.x219_ = true;
            }
        }

        BlokePicturesClear();
        FrameCamera();
        if (gCraftManager.GetCraft() && !gGame.x1c8_) gCraftManager.GetCraft()->x110_();
        ObjectsDraw(52, 0);
        EffectsDrawShadows(camera);
        ShadowPoolUpdate();
        ReflectionPoolUpdate();
        if (fn_7FCD84E0()) {
            TargetingLookAtBomb(camera);
            ObjectsDraw(49, 5);
            TargetingPass(0);
            ObjectsDraw(50, 5);
            TargetingPass(1);
            ObjectsDraw(51, 5);
            ObjectsDraw(21, 5);
            BombsDraw(1);
            ModelsFlush();
            EffectsDraw(camera);
            ModelsFlush();
            TargetingPass(2);
        }
        FrameDraw();
        if (fn_7FCD8550()) {
            ObjectsDraw(49, 1);
            TargetingPass(0);
            ObjectsDraw(50, 1);
            TargetingPass(1);
            TerrainDraw(camera);
            fn_7FCC163C(camera);
            TunnelDraw(camera);
            MarksDraw(gGame.mDelta);
            ObjectsDraw(51, 1);
            ObjectsDraw(58, 4);
            BlokePicturesDraw();
            ObjectsDraw(3, 1);
            ObjectsDraw(21, 1);
            fn_7FD539E8(1, 1, camera);
        } else {
            TerrainDraw(camera);
            fn_7FCC163C(camera);
            TunnelDraw(camera);
            MarksDraw(gGame.mDelta);
            ObjectsDraw(49, 1);
            ObjectsDraw(50, 1);
            ObjectsDraw(51, 1);
            ObjectsDraw(58, 4);
            BlokePicturesDraw();
            ObjectsDraw(21, 1);
            fn_7FD539E8(1, 1, camera);
            ObjectsDraw(3, 1);
        }
        RocksDraw(camera);
        AsteroidsDraw(camera);
        fn_7FCBCDF8();
        fn_7FCC1704(camera);
        DecorationsDraw(&gDecorations, camera);
        ModelsFlush();
        ShockwavesDraw();
        IonBeamsDraw();
        SmokeDraw(&gGame.mCamera);
        fn_7FC863D8();
        BombsDraw(2);
        ObjectsDraw(55, 2);
        fn_7FD326E0();
        ObjectsDraw(1, 1);
        ObjectsDraw(2, 1);
        ObjectsDraw(56, 2);
        ModelsFlush();
        ObjectsDraw(54, 1);
        MissionFogOff();
        BombsDraw(1);
        BoltsDraw();
        MissionFogOn(1.0f);
        EffectsDraw(camera);
        ModelsFlush();
        if (!gGame.x1c8_) PlayerReticleDraw();
        fn_7FCCB418(&lbl_7FDF6310);
        EffectsDarken();
        if (leaving) ScreenDarken(s32(255.0f * (1.0f - fade)));
        FrameEnd(true);
    }

    SceneIsOver(0.0f, false, false);
    StartScripts* start = reinterpret_cast<StartScripts*>(gCraftManager.mStart);
    if (start && start->mLast) ScriptRun(reinterpret_cast<void*>(start->mLast + u32(start)), true, start, start);
    OverlaySetMode(3);
}

void SceneLoop() {
    bool leaving = false;
    f32 fade = 0.0f;
    gGame.x21a_ = false;
    gGame.x219_ = false;
    gGame.mSceneOver = false;
    gGame.mHalted = false;
    OverlaySetMode(0);

    while (!gGame.x219_) {
        Camera* camera = &gGame.mCamera;
        FrameBegin();
        OverlayUpdate();
        FrameInput();
        fn_7FCBCC68(camera);
        fn_7FCC15DC(camera);
        fn_7FC022C8(gGame.mDelta, true);
        if (!gGame.mHalted && !gGame.x1ce_) {
            fn_7FD541FC(gGame.mDelta, camera);
            SceneTracksUpdate(gGame.mDelta, camera);
            ObjectsPurge();
            ObjectsSetCamera(camera);
            ObjectsUpdate(0, gGame.mDelta);
            TimersUpdate();
            fn_7FCC9490();
            ScriptRunPerFrame();
            if (!gGame.x1c8_) {
                CraftManagerUpdate(&gCraftManager, gGame.mDelta);
                ObjectsUpdate(2, gGame.mDelta);
            }
            ObjectsUpdate(6, gGame.mDelta);
            ObjectsUpdate(8, gGame.mDelta);
            ObjectsUpdate(36, gGame.mDelta);
            ObjectsUpdate(10, gGame.mDelta);
            ObjectsUpdate(22, gGame.mDelta);
            ObjectsUpdate(21, gGame.mDelta);
            ObjectsUpdate(3, gGame.mDelta);
            ObjectsUpdate(54, gGame.mDelta);
            fn_7FC9BD04(gGame.mDelta);
            AsteroidsUpdate(gGame.mDelta);
            DecorationsUpdate(&gDecorations, gGame.mDelta);
            EffectsUpdate(gGame.mDelta);
            ObjectsUpdate(7, gGame.mDelta);
        } else {
            ObjectsPurge();
            ObjectsSetCamera(camera);
        }
        if (gGame.x1c8_ || !gGame.x1ce_) {
            CameraFrame(gGame.mDelta);
            if (!gGame.x1c8_) CraftLoadForView(&gCraftManager);
        }
        BoltsUpdate(gGame.mHalted || gGame.x1ce_ ? 0.0f : gGame.mDelta);
        ObjectsUpdateNew(gGame.mDelta);
        FrameSound(gObjectDelta);

        if (FrontEndIsDemo()) {
            if (!leaving && gGame.x21a_) {
                fade = 0.0f;
                leaving = true;
            } else if (leaving && !gGame.x219_) {
                fade += 2.0f * gGame.mDelta;
                if (fade >= 1.0f) {
                    fade = 1.0f;
                    gGame.mInScene = false;
                    SceneStop();
                    fn_7FD56D00();
                    gGame.mSceneOver = true;
                }
            }
        }
        if (gGame.mSceneOver) {
            fn_7FD30A38();
            if (fn_7FD30AC0()) gGame.x219_ = true;
            if (gGame.mMission == kMissionDefence) fade = 1.0f;
        }

        BlokePicturesClear();
        FrameCamera();
        if (gCraftManager.GetCraft() && !gGame.x1c8_) gCraftManager.GetCraft()->x110_();
        ObjectsDraw(52, 0);
        EffectsDrawShadows(camera);
        ShadowPoolUpdate();
        ReflectionPoolUpdate();
        FrameDraw();
        ObjectsDraw(49, 1);
        ObjectsDraw(50, 1);
        ObjectsDraw(51, 1);
        ObjectsDraw(58, 4);
        BlokePicturesDraw();
        ObjectsDraw(21, 1);
        fn_7FD539E8(1, 1, camera);
        ObjectsDraw(3, 1);
        ModelsFlush();
        ShockwavesDraw();
        IonBeamsDraw();
        SmokeDraw(&gGame.mCamera);
        fn_7FC863D8();
        BombsDraw(2);
        ObjectsDraw(55, 2);
        fn_7FD326E0();
        ObjectsDraw(1, 1);
        ObjectsDraw(2, 1);
        ObjectsDraw(56, 2);
        ModelsFlush();
        ObjectsDraw(54, 1);
        MissionFogOff();
        BoltsDraw();
        BombsDraw(1);
        MissionFogOn(1.0f);
        EffectsDraw(camera);
        ModelsFlush();
        EffectsDarken();
        if (leaving || (gGame.mSceneOver && gGame.mMission == kMissionDefence))
            ScreenDarken(s32(255.0f * (1.0f - fade)));
        FrameEnd(false);
    }
    gGame.x21a_ = false;
    gGame.x219_ = false;
    gGame.mSceneOver = false;
    OverlaySetMode(3);
}

void TitleLoop() {
    bool leaving = false;
    bool scene = false;
    f32 fade = 0.0f;
    f32 shown = 0.0f;
    gGame.x21a_ = false;
    gGame.x219_ = false;
    gGame.mSceneOver = false;
    gGame.mHalted = false;
    VideoSetHalves();
    StartScriptsRun();
    OverlaySetMode(0);
    LevelUpdate();

    while (!gGame.x219_) {
        Camera* camera = &gGame.mCamera;
        FrameBegin();
        OverlayUpdate();
        FrameInput();
        FilesUpdate();
        fn_7FCBCC68(camera);
        fn_7FCC15DC(camera);
        CraftInputUpdate(CraftInputGet(), gGame.mDelta);
        RumbleUpdate(&gRumble, gGame.mDelta);
        fn_7FC022C8(gGame.mDelta, true);
        if (!gGame.mHalted && !gGame.x1ce_) {
            fn_7FD541FC(gGame.mDelta, camera);
            SceneTracksUpdate(gGame.mDelta, camera);
            ObjectsPurge();
            ObjectsSetCamera(camera);
            AiLevelUpdate(gGame.mDelta);
            ObjectsUpdate(0, gGame.mDelta);
            TimersUpdate();
            fn_7FCC9490();
            fn_7FCC6C98();
            ScriptRunPerFrame();
            LevelUpdate();
            LevelLightsUpdate(gGame.mDelta);
            if (!gGame.x1c8_) {
                CraftManagerUpdate(&gCraftManager, gGame.mDelta);
                ObjectsUpdate(2, gGame.mDelta);
            }
            ObjectsUpdate(6, gGame.mDelta);
            ObjectsUpdate(47, gGame.mDelta);
            ObjectsUpdate(8, gGame.mDelta);
            ObjectsUpdate(36, gGame.mDelta);
            ObjectsUpdate(10, gGame.mDelta);
            ObjectsUpdate(22, gGame.mDelta);
            ObjectsUpdate(21, gGame.mDelta);
            ObjectsUpdate(3, gGame.mDelta);
            ObjectsUpdate(54, gGame.mDelta);
            fn_7FC9BD04(gGame.mDelta);
            AsteroidsUpdate(gGame.mDelta);
            DecorationsUpdate(&gDecorations, gGame.mDelta);
            EffectsUpdate(gGame.mDelta);
            ObjectsUpdate(7, gGame.mDelta);
            WingmenUpdate(&gWingmen);
            if (shown < 1.0f) {
                shown += 3.0f * gGame.mDelta;
                if (shown > 1.0f) shown = 1.0f;
            }
        } else {
            ObjectsPurge();
            ObjectsSetCamera(camera);
        }
        if (gGame.x1c8_ || !gGame.x1ce_) {
            CameraFrame(gGame.mDelta);
            if (!gGame.x1c8_) CraftLoadForView(&gCraftManager);
        }
        BoltsUpdate(gGame.mHalted || gGame.x1ce_ ? 0.0f : gGame.mDelta);
        ObjectsUpdateNew(gGame.mDelta);
        FrameSound(gObjectDelta);

        if (!leaving && gGame.x21a_) {
            fade = 0.0f;
            leaving = true;
            scene = fn_7FD53234(SceneDone(SceneIsOver));
            if (scene) {
                gGame.mSceneOver = false;
                fn_7FD52FC4(2.0f);
            }
            if (!fn_7FD52860()) {
                if (gGame.x270_ || !gGame.mWon || gGame.mMissionPart + 1 >= fn_7FC084A8())
                    fn_7FD5A4A0(0);
                else if (gGame.mWon)
                    fn_7FD5A4A0(4);
            }
        } else if (leaving && !gGame.x219_ && (!scene || (scene && gGame.mSceneOver))) {
            fade += 2.0f * gGame.mDelta;
            if (fade >= 1.0f) {
                fade = 1.0f;
                fn_7FD30A38();
                if (fn_7FD30AC0()) gGame.x219_ = true;
            }
        }

        BlokePicturesClear();
        FrameCamera();
        if (gCraftManager.GetCraft() && !gGame.x1c8_) gCraftManager.GetCraft()->x110_();
        ObjectsDraw(52, 0);
        EffectsDrawShadows(camera);
        ShadowPoolUpdate();
        ReflectionPoolUpdate();
        FrameDraw();
        for (int pass = 0; pass < 2; pass++) {
            TerrainDraw(camera);
            ObjectsDraw(49, 1);
            ObjectsDraw(50, 1);
            ObjectsDraw(51, 1);
            ObjectsDraw(58, 4);
            BlokePicturesDraw();
            fn_7FD539E8(1, 1, camera);
            ObjectsDraw(3, 1);
            fn_7FCBCDF8();
            ModelsFlush();
            ShockwavesDraw();
            IonBeamsDraw();
            SmokeDraw(&gGame.mCamera);
            fn_7FC863D8();
            BombsDraw(2);
            ObjectsDraw(55, 2);
            fn_7FD326E0();
            ObjectsDraw(56, 2);
            MissionFogOff();
            BoltsDraw();
            BombsDraw(1);
            MissionFogOn(1.0f);
            ModelsFlush();
            EffectsDraw(camera);
            ModelsFlush();
            EffectsDarken();
            if (leaving) ScreenDarken(s32(255.0f * (shown * (1.0f - fade))));
            if (pass == 0) VideoBetweenHalves();
        }
        FrameEnd(true);
    }
    SceneIsOver(0.0f, false, false);
    gGame.x21a_ = false;
    gGame.x219_ = false;
    gGame.mSceneOver = false;
    OverlaySetMode(3);
}

void HangarLoop() {
    bool chosen = false;
    gGame.x219_ = false;
    gGame.mSceneOver = false;
    gGame.mHalted = false;
    OverlaySetMode(0);
    SoundStart();

    while (!chosen && !gGame.x219_) {
        Camera* camera = &gGame.mCamera;
        FrameBegin();
        OverlayUpdate();
        FrameInput();
        FilesUpdate();
        CraftInputUpdate(CraftInputGet(), gGame.mDelta);
        RumbleUpdate(&gRumble, gGame.mDelta);
        fn_7FC022C8(gGame.mDelta, true);
        if (!gGame.mHalted && !gGame.x1ce_) {
            fn_7FD541FC(gGame.mDelta, camera);
            SceneTracksUpdate(gGame.mDelta, camera);
            chosen = HangarUpdate(gGame.mDelta, camera);
            ObjectsPurge();
            ObjectsSetCamera(camera);
            AiLevelUpdate(gGame.mDelta);
            ObjectsUpdate(0, gGame.mDelta);
            ObjectsUpdate(4, gGame.mDelta);
            ObjectsUpdate(5, gGame.mDelta);
            ObjectsUpdate(6, gGame.mDelta);
            TimersUpdate();
            ScriptRunPerFrame();
            LevelUpdate();
            LevelLightsUpdate(gGame.mDelta);
            ObjectsUpdate(8, gGame.mDelta);
            ObjectsUpdate(3, gGame.mDelta);
            EffectsUpdate(gGame.mDelta);
            ObjectsUpdate(7, gGame.mDelta);
            ObjectsUpdateNew(gGame.mDelta);
            WingmenUpdate(&gWingmen);
        } else {
            ObjectsPurge();
            ObjectsSetCamera(camera);
            ObjectsUpdateNew(gGame.mDelta);
        }
        FrameSound(gObjectDelta);
        if (gGame.x1c8_ || !gGame.x1ce_) CameraFrame(gGame.mDelta);

        FrameCamera();
        if (gCraftManager.GetCraft() && !gGame.x1c8_) gCraftManager.GetCraft()->x110_();
        ObjectsDraw(52, 0);
        EffectsDrawShadows(camera);
        ShadowPoolUpdate();
        ReflectionPoolUpdate();
        FrameDraw();
        HangarDraw(camera, true);
        ObjectsDraw(0, 1);
        ObjectsDraw(4, 1);
        ObjectsDraw(5, 1);
        fn_7FD539E8(1, 1, camera);
        ObjectsDraw(6, 1);
        ObjectsDraw(3, 1);
        ModelsFlush();
        ObjectsDraw(55, 2);
        ObjectsDraw(56, 2);
        ModelsFlush();
        SmokeDraw(&gGame.mCamera);
        fn_7FC863D8();
        EffectsDraw(camera);
        ModelsFlush();
        HangarDraw(camera, false);
        FrameEnd(false);
    }
    OverlaySetMode(3);
    gGame.x21a_ = false;
    gGame.x219_ = false;
    gGame.mSceneOver = false;
}

void BriefingLoop() {
    gGame.x219_ = false;
    gGame.mHalted = false;
    OverlaySetMode(0);
    SoundStart();

    while (!gGame.x219_) {
        Camera* camera = &gGame.mCamera;
        FrameBegin();
        OverlayUpdate();
        FrameInput();
        FilesUpdate();
        CraftInputUpdate(CraftInputGet(), gGame.mDelta);
        RumbleUpdate(&gRumble, gGame.mDelta);
        fn_7FC022C8(gGame.mDelta, true);
        if (!gGame.mHalted && !gGame.x1ce_) {
            ObjectsPurge();
            ObjectsSetCamera(camera);
            BriefingUpdate(gGame.mDelta, camera);
            ObjectsUpdate(4, gGame.mDelta);
            ObjectsUpdate(5, gGame.mDelta);
            EffectsUpdate(gGame.mDelta);
            ObjectsUpdate(7, gGame.mDelta);
            ObjectsUpdateNew(gGame.mDelta);
        } else {
            ObjectsPurge();
            ObjectsSetCamera(camera);
            ObjectsUpdateNew(gGame.mDelta);
        }
        FrameSound(gObjectDelta);
        if (gGame.x1c8_ || !gGame.x1ce_) CameraFrame(gGame.mDelta);

        FrameCamera();
        ObjectsDraw(52, 0);
        EffectsDrawShadows(camera);
        ShadowPoolUpdate();
        ReflectionPoolUpdate();
        FrameDraw();
        BriefingDraw(camera, true);
        ObjectsDraw(0, 1);
        ObjectsDraw(4, 1);
        ObjectsDraw(5, 1);
        ModelsFlush();
        ObjectsDraw(55, 2);
        ObjectsDraw(56, 2);
        ModelsFlush();
        SmokeDraw(camera);
        fn_7FC863D8();
        EffectsDraw(camera);
        ModelsFlush();
        ObjectsDraw(5, 2);
        BriefingDraw(camera, false);
        FrameEnd(false);
    }
    OverlaySetMode(3);
}

void FrontEndLoop() {
    gGame.mHalted = false;
    OverlaySetMode(0);
    SoundStart();

    while (!gGame.x219_) {
        FrameBegin();
        OverlayUpdate();
        FrameInput();
        FilesUpdate();
        CraftInputUpdate(CraftInputGet(), gGame.mDelta);
        RumbleUpdate(&gRumble, gGame.mDelta);
        fn_7FC022C8(gGame.mDelta, true);
        if (!gGame.mHalted) FrontEndUpdate(lbl_800962E8);
        ObjectsPurge();
        ObjectsSetCamera(&gGame.mCamera);
        ObjectsUpdate(0, gGame.mDelta);
        ObjectsUpdate(32, gGame.mDelta);
        ObjectsUpdate(34, gGame.mDelta);
        ObjectsUpdateNew(gGame.mDelta);
        FrameSound(gObjectDelta);
        if (gGame.x1c8_ || !gGame.x1ce_) CameraFrame(gGame.mDelta);

        FrameCamera();
        FrameDraw();
        FrontEndDraw(false);
        VideoBetweenHalves();
        FrontEndDraw(true);
        FrameEnd(false);
    }
    OverlaySetMode(3);
}

void FrontEndDraw(s32 second) { FrontEndDrawPages(lbl_800962E8, second); }

void ArchiveOpened(u32 archive) {
    if (gArchivesLeft == 8)
        gGame.mArchive = archive;
    else
        gGame.mLevelArchives[gArchivesLeft] = archive;
    gArchivesLeft--;
}

void fn_7FC022C8(f32, bool) {}

void LeakCheck(u32 freeBefore) {
    if (freeBefore > HeapMainFree()) {
        LogPrintf("--------- memory leak detected - dumping memory map ---------\n");
        fn_800074F8(nullptr, 1);
        LogPrintf("--------- memory leak detected - dumping memory map ---------\n");
    }
}
