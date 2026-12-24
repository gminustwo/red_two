#include "Engine/AnimHandler.hpp"
#include "Engine/LevelRenderer.hpp"
#include "Engine/Video.hpp"
#include "Game/Asteroids.hpp"
#include "Game/CameraView.hpp"
#include "Game/Decorations.hpp"
#include "Game/RayTests.hpp"
#include "Game/SoundGroups.hpp"
#include "Game/Sounds.hpp"
#include "Game/Tunnel.hpp"
#include "Sdk/GX.hpp"
#include "Sdk/OS.hpp"

#include "Game/GameSetup.hpp"

#include "Engine/HeightTerrain.hpp"
#include "Engine/ModelPackage.hpp"
#include "Engine/Placement.hpp"
#include "Engine/TileQueue.hpp"
#include "Engine/TileTerrain.hpp"
#include "Game/AiShared.hpp"
#include "Game/Bolts.hpp"
#include "Game/Controls.hpp"
#include "Game/Craft.hpp"
#include "Game/CraftCamera.hpp"
#include "Game/CraftUpgrades.hpp"
#include "Game/Effects.hpp"
#include "Game/GameModes.hpp"
#include "Game/Hud.hpp"
#include "Game/Level.hpp"
#include "Game/Loading.hpp"
#include "Game/MissionTables.hpp"
#include "Game/ObjectRegistry.hpp"
#include "Game/Packages.hpp"
#include "Game/PauseMenu.hpp"
#include "Game/RockField.hpp"
#include "Game/Rumble.hpp"
#include "Game/Scene.hpp"
#include "Game/Script.hpp"
#include "Game/Sky.hpp"
#include "Game/Stats.hpp"
#include "Game/Sun.hpp"
#include "Game/Voice.hpp"
#include "Game/Weapons.hpp"
#include "Game/Wingmen.hpp"
#include "Game/WorldDummy.hpp"
#include "Sdk/Printf.hpp"
#include "System/Heap.hpp"
#include "System/Memory.hpp"
#include "System/Pad.hpp"
#include "System/Random.hpp"
#include "System/Log.hpp"
#include "System/Reset.hpp"
#include "System/System.hpp"
#include "System/Ticks.hpp"

enum {
    kLevelTitle = 22
};

// Only that it is not more than 8 bytes is known
struct Object80095E30 {
    u8 x00_[8];
};

extern u32 gSharedBytesFree;
extern f32 lbl_80095D7C;            // the time step of the frame before



// The steps of a frame

void fn_7FC0232C() {}

void fn_7FC02330() {}

void GameModeOpen(s32 mode) {
    gGame.mMode = mode;
    RandomSeed(OSGetTime());
    FrameTicksInit();
    ControlsInit();
    s32 objects;
    switch (gGame.mMission) {
    case kLevelTitle:
        objects = 1000;
        break;
    default:
        objects = 512;
        break;
    }
    ObjectsOpen(objects, objects * 10);
    RaysInit();
    u8 r4 = fn_7FC0824C();
    ModelsInit(fn_7FC08198(), r4);
    AnimsInit();
    RumbleInit(&gRumble);
}

void GameModeClose() {
    RumbleClose(&gRumble);
    AnimsClose();
    PackageDropAll();
    ModelsShutdown();
    ObjectsClose();
    RaysShutdown();
    fn_7FC07C08();
    FrameTicksClose();
}

void fn_7FC02408() {
    fn_7FC0840C();
    fn_7FCC9560();
    PlacementReset(&gGame.x1d4_);
}

void TimersUpdate() {
    u64 running = gTimersRunning;
    s32 number = 0;
    while (running != 0) {
        if (running & 1) {
            if ((gTimers[number] -= gGame.mDelta) <= 0.0f) {
                u64 bit = u64(1) << number;
                gTimersDone |= bit;
                gTimersRunning &= ~bit;
            }
        }
        number++;
        running >>= 1;
    }
}

void StartScriptsRun() {
    StartScripts* start = reinterpret_cast<StartScripts*>(LevelObjectByName("player_StartPosition"));
    if (start->mFirst) ScriptRun(reinterpret_cast<u8*>(start) + start->mFirst, false, start, start);
    if (start->mPerFrame[0]) fn_7FC96AB8(reinterpret_cast<u8*>(start) + start->mPerFrame[0], 0, nullptr);
    if (start->mPerFrame[1]) fn_7FC96AB8(reinterpret_cast<u8*>(start) + start->mPerFrame[1], 0, nullptr);
    if (start->mPerFrame[2]) fn_7FC96AB8(reinterpret_cast<u8*>(start) + start->mPerFrame[2], 0, nullptr);
}

// The scripts' events, numbers and timers
static inline void ScriptsClear() {
    MemClear(lbl_7FDE8294, sizeof(lbl_7FDE8294));
    MemClear(lbl_7FDE82A4, sizeof(lbl_7FDE82A4));
    MemClear(gTimers, sizeof(gTimers));
    gTimersDone = 0;
    gTimersRunning = 0;
}

void LevelLoad() {
    char file[128];
    char package[16];
    fn_7FD5A0B4("staticGame/us", "staticGame_us", 1, nullptr);
    fn_7FD599E0(true);
    EffectsOpen();
    WeaponsLoad();
    BoltsClearSolids();
    CraftInputReset(CraftInputGet());
    CraftDataListFill(&gCraftData, 15);
    CameraCreate();
    SoundLoadLevel();
    NewUpgradesClear();
    fn_80051498(file, "l%02d/%02d", gGame.mMission, 0);
    fn_80051498(package, "l%02d.%02d", gGame.mMission, 0);
    fn_7FD5A0B4(file, package, 3, nullptr);
    fn_7FD5A600();
    CraftManagerInit(&gCraftManager);
    fn_7FD599E0(false);
    LoadingRun();
    fn_7FD599E0(true);
    LogPrintf("--------- shared data loaded %d bytes free ---------\n", HeapMainFree());
    gSharedBytesFree = HeapMainFree();

    fn_80051498(file, "l%02d/%02d", gGame.mMission, gGame.mMissionPart + 1);
    fn_80051498(package, "l%02d.%02d", gGame.mMission, gGame.mMissionPart + 1);
    fn_7FD5A0B4(file, package, 3, nullptr);
    fn_7FD599E0(false);
    LoadingRun();
    LevelDataLoad(gGame.mMission);
    LevelVarsClear();
    EffectObjectsAttach();
    fn_7FCCA824(&lbl_7FDF6310);
    fn_7FC96B78();
    WorldDummyOpen();
    ScriptsClear();
    fn_7FD29870(gGame.mMission, gGame.mMissionPart);
    fn_7FCC9590();
    TerrainLoad();
    HeightTerrainLoad();
    fn_7FC9A8BC();
    fn_7FC9FCB4();
    DecorationsLoad(&gDecorations);
    TunnelLoad();
    CraftFindStart(&gCraftManager);
    StatsReset(&gStats);
    AiLevelOpen(0);
    WingmenEndRetreat(&gWingmen);
    SkyOpen();
    SceneInit();
    fn_7FCD9284();
}

void LevelUnload() {
    char package[16];
    ObjectsDeleteAll();
    BoltsClear();
    SceneClose();
    AiLevelClose();
    TunnelFree();
    RocksDelete();
    AsteroidsFree();
    DecorationsFree(&gDecorations);
    HeightTerrainUnload();
    TerrainTeardown();
    fn_7FCC967C();
    fn_7FCCABD4(&lbl_7FDF6310);
    CraftDataListClear(&gCraftData);
    CraftManagerClose(&gCraftManager);
    fn_7FC4653C(&gStats);
    fn_7FD29CF0();
    LevelDataUnload();
    fn_80051498(package, "l%02d.%02d", gGame.mMission, gGame.mMissionPart + 1);
    fn_7FD5A0F0(package);
    fn_80051498(package, "l%02d.%02d", gGame.mMission, 0);
    fn_7FD5A0F0(package);
    SoundUnload();
    CameraDestroy();
    WeaponsDrop();
    EffectsClose();
    fn_7FD5A0F0("staticGame_us");
}

void LevelNextPart() {
    char file[128];
    char package[16];
    fn_7FC45568(&gCraftManager);
    ObjectsDeleteAll();
    BoltsClear();
    EffectsClear();
    SceneClose();
    TunnelFree();
    RocksDelete();
    AsteroidsFree();
    DecorationsFree(&gDecorations);
    HeightTerrainUnload();
    TerrainTeardown();
    TilesForgetMaterials();
    fn_7FCC967C();
    fn_7FCCABD4(&lbl_7FDF6310);
    SoundEndPart();
    CraftManagerReset(&gCraftManager);
    fn_7FD29CF0();
    LevelDataUnload();
    fn_80051498(package, "l%02d.%02d", gGame.mMission, gGame.mMissionPart + 1);
    fn_7FD5A0F0(package);
    AiLevelClose();
    LogPrintf("--------- unique data unloaded %d bytes free ---------\n", HeapMainFree());
    if (gSharedBytesFree != HeapMainFree()) {
        LogPrintf("--------- memory leak detected - dumping memory map ---------\n");
        fn_800074F8(nullptr, 3);
        LogPrintf("--------- memory leak detected - dumping memory map ---------\n");
    }

    gGame.mMissionPart = gGame.mNextPart;
    fn_7FCCA824(&lbl_7FDF6310);
    fn_7FC96B78();
    ScriptsClear();
    WorldDummyOpen();
    BoltsClearSolids();
    fn_80051498(file, "l%02d/%02d", gGame.mMission, gGame.mMissionPart + 1);
    fn_80051498(package, "l%02d.%02d", gGame.mMission, gGame.mMissionPart + 1);
    fn_7FD5A0B4(file, package, 3, nullptr);
    LoadingRun();
    LevelDataLoad(gGame.mMission);
    EffectObjectsAttach();
    fn_7FD29870(gGame.mMission, gGame.mMissionPart);
    fn_7FCC9590();
    TerrainLoad();
    HeightTerrainLoad();
    fn_7FC9A8BC();
    fn_7FC9FCB4();
    DecorationsFree(&gDecorations);
    TunnelLoad();
    EffectsResetWake();
    CraftFindStart(&gCraftManager);
    fn_7FC46540(&gStats);
    AiLevelOpen(0);
    SkyOpen();
    SceneInit();
    gGame.x1c8_ = false;
    gGame.x1c9_ = false;
    gGame.x1ca_ = false;
    gGame.x1ce_ = false;
    gGame.x1d0_ = false;
    gGame.x1d2_ = false;
    gGame.x1cc_ = false;
    VideoReset(0);
    SoundStartPart();
}

void LevelReset() {
    CraftDrop(&gCraftManager);
    EffectsClear();
    ObjectsDeleteAll();
    BoltsClear();
    WorldDummyOpen();
    fn_7FC9B38C();
    PlayerCreate(&gCraftManager, MissionId(gGame.mMission));
    SkyOpen();
}

void MenuLoad() {
    fn_7FD5A0B4("staticGame/us", "staticGame_us", 1, nullptr);
    EffectsOpen();
    WeaponsLoad();
    BoltsClearSolids();
    fn_7FD29870(gGame.mMission, gGame.mMissionPart);
    CameraCreate();
}

void MenuUnload() {
    ObjectsDeleteAll();
    SoundUnload();
    fn_7FD29CF0();
    CameraDestroy();
    WeaponsDrop();
    EffectsClose();
    fn_7FD5A0F0("staticGame_us");
}

void FrameClockReset() {
    FrameTicksReset();
    gGame.mTime = 0.0f;
    gGame.mFrame = 10;
    gGame.x28c_ = 1.0f;
    gGame.x1cf_ = false;
    lbl_80095D7C = 1.0f / 59.94f;
}

void FrameBegin() {
    FrameTicksNext();
    gGame.mDelta = GameFrameDelta();
    ResetUpdate();
}

void FrameInput() {
    PadUpdate();
    ControlsTick(gGame.mDelta);
    CameraGet(&gGame.mCamera);
    fn_7FD29D28(&gGame.mCamera.mWorld, &gGame.mCamera.mPlace.mPos);
}

void FrameSound(f32 dt) {
    VoiceUpdate();
    SoundsUpdate(dt);
}

void FrameCamera() {
    fn_7FC153C0();
    CameraGet(&gGame.mCamera);
    VideoWaitForRoom();
    VideoBeginFrame();
    fn_7FD29D58(&gGame.mCamera.mWorld, &gGame.mCamera.mPlace.mPos);
    ModelsSetCamera(&gGame.mCamera);
    ObjectsSetCamera(&gGame.mCamera);
    MissionFogOff();
    ModelsFrameBegin();
}

void FrameDraw() {
    fn_80032D4C();
    VideoBeginPicture(true);
    MissionFogOn(1.0f);
}

void FrameEnd(bool pauseMenu) {
    ModelsFrameEnd();
    if (pauseMenu) fn_7FCDA380();
    VideoEndFrame();
    gGame.mTime += gGame.mDelta;
    lbl_80095D7C = gGame.mDelta;
    gGame.mFrame++;
}
