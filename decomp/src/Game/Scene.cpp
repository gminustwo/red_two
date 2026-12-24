#include "Game/Scene.hpp"

#include "Engine/ModelPackage.hpp"
#include "Engine/Placement.hpp"
#include "Engine/Video.hpp"
#include "Game/Atmosphere.hpp"
#include "Game/Game.hpp"
#include "Game/Level.hpp"
#include "Game/Music.hpp"
#include "Game/Packages.hpp"
#include "Game/Progress.hpp"
#include "Game/RayTests.hpp"
#include "Game/SceneCues.hpp"
#include "Game/SceneSounds.hpp"
#include "Game/Script.hpp"
#include "Game/SoundGroups.hpp"
#include "Game/Sounds.hpp"
#include "Game/Voice.hpp"
#include "Sdk/Printf.hpp"
#include "System/Heap.hpp"
#include "System/Memory.hpp"

Scene gScene;

extern f32 lbl_800951F0;
extern u8 lbl_800962EF;             // the front end's screen; 5 is the demo
static inline u8 FrontEndScreen() { return lbl_800962EF; }



// Files

static inline LevelObject* GetObject(u32 number) {
    if (u16(number) == 0 || u16(number) == 0xFFFF || u8(number >> 16)) return nullptr;
    return gLevel.mData->mObjects[u16(number) - 1];
}

static inline void RunScript(u32 script) {
    if (script) ScriptRun(reinterpret_cast<u8*>(gScene.mList) + script, true, nullptr, nullptr);
}

static inline void RunSceneScript(s32 number, bool before) {
    if (before) {
        if (gScene.mScripts[number].mBefore)
            ScriptRun(reinterpret_cast<u8*>(gScene.mList) + gScene.mScripts[number].mBefore, true, nullptr, nullptr);
    } else {
        if (gScene.mScripts[number].mAfter)
            ScriptRun(reinterpret_cast<u8*>(gScene.mList) + gScene.mScripts[number].mAfter, true, nullptr, nullptr);
    }
}

static inline void Stop() {
    if (gScene.mActive) {
        gScene.mActive = false;
        VideoWait(false);
        SceneEnd();
        SceneRunScript(gScene.mNumber, false);
    }
    fn_7FD56F2C(gGame.mMission, gGame.mMissionPart, gScene.mNumber);
}

// SceneBegin once more, with SceneStop's code in it
static inline void StopAndBegin(s32 number, SceneDone done) {
    if (gScene.mActive) Stop();
    VideoWait(false);
    RunScript(gScene.mScripts[number].mBefore);
    if (!done) done = SceneFinished;
    gGame.mInScene = true;
    gGame.mScene = number;
    SceneStart(number, done);
}

// Forgets which scenes the pilot has seen.
void fn_7FD52824() { MemClear(gProgress.mPilots[gProgress.mPilot].x50_, 200); }

u8 fn_7FD52860() { return gScene.x58_; }

bool SceneInit() {
    MemClear(&gScene, sizeof(gScene));
    gScene.mTrack = -1;
    gScene.mNext = -1;
    const u32 number = LevelNextOfKind(SceneList::kKind, 0);
    if (number != 0xFFFF) {
        gScene.mList = reinterpret_cast<SceneList*>(GetObject(number));
        gScene.mScripts = gScene.mList->mScenes;
        // the game counts the scenes that have a name and does nothing with the number
        int i, count;
        for (i = 0, count = 0; i < SceneList::kNumScenes; i++) {
            gScene.mScripts[i].mName += u32(gScene.mList);
            if (*gScene.mScripts[i].mName) count++;
        }
        (void)count;
    }
    return true;
}

void SceneClose() { MemClear(&gScene, sizeof(gScene)); }

void SceneStart(s32 number, SceneDone done) {
    u32 size;
    char anim[64];
    char model[64];
    char data[64];
    s32 blocked[7];
    char file[256];
    gScene.mPauseTime = 0.0f;
    gScene.x100_ = false;
    gScene.x101_ = false;
    if (gGame.mMission == 1 && gGame.mMissionPart == 0 && number == 0 && FrontEndScreen() != 5) {
        gScene.x101_ = true;
        VolumeFade(1.0f, 0.0f, 1.0f, 0.0f);
        AtmospherePause();
    }
    if (gGame.mMission == 22) lbl_800951F0 = 1.0f;
    if (!CommentaryRuns()) {
        VoiceClearQueue();
        VoiceStopAll();
    }

    // only the scenes' own lines from here on
    s32 i, count;
    for (i = count = 0; i < 7; i++)
        if (i != 3 && i != 6) blocked[count++] = i;
    VoiceBlockCategories(blocked, count);
    fn_7FD55810();

    fn_80051498(model, "cut%02d%d%02d", gGame.mMission, gGame.mMissionPart, number);
    fn_80051498(anim, "%s_an", model);
    fn_80051498(data, "csData%02d", number);
    gScene.mPackage[0] = 0;
    void* cues;
    for (;;) {
        cues = fn_7FD5A93C(data, &size);
        if (cues) break;
        fn_80051498(file, "l%02d/%02dc%02d", gGame.mMission, gGame.mMissionPart + 1, number);
        fn_80051498(gScene.mPackage, "l%02d.%02dc%02d", gGame.mMission, gGame.mMissionPart + 1, number);
        fn_7FD5A0B4(file, gScene.mPackage, 1, nullptr);
    }
    void* motion = fn_7FD5A93C(anim, &size);
    gScene.mSkipped = false;
    gScene.mNumber = number;
    gScene.mWarnTime = 0.0f;
    fn_7FD53B68(model, static_cast<u32*>(motion), static_cast<SceneData*>(cues), done);
    gScene.mActive = true;
}

void SceneEnd() {
    if (gScene.x101_) AtmosphereResume();
    if (gGame.mMission == 23 || gGame.mMission == 14) {
        AtmosphereResume();
        VolumeFade(1.0f, 1.0f, 1.0f, 0.5f);
    }
    if (gScene.x5c_) RaysShowGrounds();
    gScene.x5c_ = false;
    gScene.mSuns = false;
    gScene.mWarnTime = 0.0f;
    fn_7FD53898();
    fn_7FD55848();
    MusicStopScene(300);
    if (gScene.xcc_ && !CommentaryRuns()) {
        VoiceUnqueueCategory(3);
        VoiceStopCategory(3);
    }
    VoiceBlockCategories(nullptr, 0);
    fn_7FD55234();
    fn_7FD55DA8();
    ModelStopAnim(gScene.mModel, false);
    ModelDelete(gScene.mModel);
    gScene.mModel = 0;
    for (s32 i = 0; i < gScene.mCues.mCount; i++) HeapFree(gScene.mTracks[i].mStates);
    HeapFree(gScene.mTracks);
    HeapFree(gScene.mActors);
    gScene.mTracks = nullptr;
    gScene.mActors = nullptr;
    if (gScene.mPackage[0]) fn_7FD5A0F0(gScene.mPackage);
}

// What a scene calls at its end if it was started without a function of its own.
s32 SceneFinished() {
    gGame.mInScene = false;
    SceneStop();
    fn_7FD56D00();
    return 1;
}

void SceneRunScript(s32 number, bool before) { RunSceneScript(number, before); }

bool SceneExists(s32 number) {
    if (gScene.mScripts && gScene.mScripts[number].mName && *gScene.mScripts[number].mName) return true;
    return false;
}

void SceneBegin(s32 number, SceneDone done) {
    if (gScene.mActive) SceneStop();
    VideoWait(false);
    RunScript(gScene.mScripts[number].mBefore);
    if (!done) done = SceneFinished;
    gGame.mInScene = true;
    gGame.mScene = number;
    SceneStart(number, done);
}

void fn_7FD52FC4(f32 value) { gScene.mWarnTime = value; }

void SceneStop() {
    if (gScene.mActive) {
        gScene.mActive = false;
        VideoWait(false);
        SceneEnd();
        RunSceneScript(gScene.mNumber, false);
    }
    fn_7FD56F2C(gGame.mMission, gGame.mMissionPart, gScene.mNumber);
}

// Runs the script of the player's start, which may begin a scene. Returns whether it did.
bool SceneStartOfMission(SceneDone done) {
    gScene.mStartDone = done;
    LevelObject* start = LevelObjectByName("player_StartPosition");
    if (start->mSceneScript) {
        gScene.x5c_ = true;
        ScriptRun(reinterpret_cast<u8*>(start) + start->mSceneScript, false, start, start);
    }
    gScene.mStartDone = nullptr;
    if (!gScene.mActive)
        gScene.x5c_ = false;
    else
        RaysHideGrounds();
    return gScene.mActive;
}

bool SceneBeginNext(SceneDone done) {
    if (gScene.mNext != -1) {
        fn_7FD56AD8();
        StopAndBegin(gScene.mNext, done);
        gScene.mNext = -1;
        return true;
    }
    return false;
}

// the same again
bool fn_7FD53234(SceneDone done) {
    if (gScene.mNext != -1) {
        fn_7FD56AD8();
        StopAndBegin(gScene.mNext, done);
        gScene.mNext = -1;
        return true;
    }
    return false;
}

void SceneSetNext(s32 number) { gScene.mNext = number; }

// Does one action of a track, on an object or, without one, at a bone of the scene's model (from 1; 0 for the origin).
s32 SceneCue(WObject* object, u32 r4, f32 time, u32 cue, u32 value, s32 bone, s32 track) {
    gScene.mTrack = track;
    s32 result;
    if (object) {
        if (!(object->mFlags & 0x400000)) {
            if (fn_7FD56AA8(object, r4, cue, value, bone, time))
                result = fn_7FD56A6C(object, r4, cue, value, bone, time);
            else
                result = object->mTable->SceneCue(object, r4, cue, value, time);
        } else {
            return 3;
        }
    } else {
        Placement place;
        if (bone != 0)
            PlacementFromMatrix(&place, ModelBoneInModel(gScene.mModel, bone - 1, nullptr));
        else
            PlacementReset(&place);
        result = fn_7FD56A28(&place, r4, cue, value, bone, time);
    }
    gScene.mTrack = -1;
    return result;
}
