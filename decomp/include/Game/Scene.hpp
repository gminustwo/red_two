#pragma once

#include "Engine/ModelPackage.hpp"
#include "Game/WObject.hpp"
#include "types.h"

// The cutscenes of a mission, played in the game's engine.

typedef s32 (*SceneDone)();

// What the level says about one scene.
struct SceneScripts {
    const char* mName;              // an offset until SceneInit; empty for no scene
    u32 mBefore;                    // +0x04: distance from the list to the script run first, 0 for none
    u32 mAfter;                     // +0x08
};

// A level object of kind 0xA6.
struct SceneList {
    enum { kKind = 0xA6, kNumScenes = 20 };

    u8 x00_[0x50];
    SceneScripts mScenes[kNumScenes];
};
CHECK_OFFSETOF(SceneList, mScenes, 0x50);

// The ships whose detailed models ("plCraft/xwing_ha") a scene may use.
enum SceneShip {
    kShipXWing,
    kShipYWing,
    kShipAWing,
    kShipBWing,
    kShipSnowspeeder,
    kShipFalcon,
    kShipTie,
    kShipVader,
    kShipCloudCar,
    kShipNsf,
    kShipSlave,
    kShipRudi,
    kShipSkyhopper,
    kShipShuttle,
    kNumShips
};

// What a scene's file says, "csData": distances count from its start.
struct SceneActorData {
    u16 mSize;                      // of this record
    u16 mBone;                      // +0x02: of the scene's model, which moves the object
    u16 mNumValues;                 // +0x04
    s16 mAnim;                      // +0x06: for the object, -1 for none; the LevelKind of one that the scene makes
    s16 mObject;                    // +0x08: the level object's number; 0: nobody; below 0: the scene makes the object
    s8 mShip;                       // +0x0A: a SceneShip whose detailed model it takes; the first of the player's kind, or one
                                    // for it, becomes the player's craft; -1 for none
    s8 mCopy;                       // +0x0B: the same for an object that the scene makes, -1 for none
    char mName[0x20];               // +0x0C: of the model for an object that the scene makes
    struct {
        u16 mFrom;                  // an animated value of the scene's model
        u16 mTo;                    // the object's model takes it here
    } mValues[1];                   // +0x2C: mNumValues of them
};
CHECK_OFFSETOF(SceneActorData, mValues, 0x2C);

struct SceneCameraData {
    s32 mKey;                       // the value that picks it
    s32 mCamera;                    // of the scene's model
};

struct SceneData {
    enum { kNoValue = -1 };

    u32 mNumActors;
    u32 mActors;                    // +0x04: SceneActorData
    u32 mNumCameras;
    u32 mCameras;                   // +0x0C: SceneCameraData
    u32 mCameraValue;               // +0x10: which animated value says the camera; kNoValue: always the first
    u32 mNumLights;
    u32 mLights;                    // +0x18: their numbers in the scene's model
};

// When a cue is active, in frames.
struct SceneTime {
    f32 mStart;
    f32 mEnd;
};

// One track: cues for one object, or for the scene itself.
struct SceneTrack {
    enum { kWaits = -1, kStarted = 1, kRuns = 2, kOver = 3 };       // mStates; guesses, but for the last

    ObjectId mObject;               // -1 for the scene
    u16 mBone;                      // +0x04: 0xFFFF for none
    s16 mCount;                     // +0x06
    bool mDone;                     // +0x08: nothing is left to do
    s8 mShip;                       // +0x09: SceneActorData's
    SceneTime* mTimes;              // +0x0C
    s32* mStates;                   // +0x10: of each cue
};
CHECK_SIZEOF(SceneTrack, 0x14);

struct SceneActor {
    enum { kFound = 1, kMissing = 2, kMade = 3 };

    ObjectId mObject;
    s32 mState;
    bool mStandsIn;                 // +0x08: for a ship of another kind: the scene's values aren't for its model
    bool mDetailed;                 // +0x09: it has its detailed model
};
CHECK_SIZEOF(SceneActor, 0xC);

// How a scene's end is told: skipped; soon: it isn't over yet, but in `left` seconds.
typedef void (*SceneEvent)(s32 skipped, s32 soon, f32 left);

// The player's state.
struct Scene {
    SceneList* mList;
    SceneScripts* mScripts;
    Mtx34 mCameraBefore;            // +0x008: the camera's place in the last frame
    s32 mPlayerShip;                // +0x038: a SceneShip, or -1
    bool mShipsWanted[kNumShips];   // +0x03C: detailed models that the scene could use
    bool mShipsLoaded[kNumShips];   // +0x04A: and those there was room for
    bool x58_;                      // it has cues of kind 14 or 15: more memory has to stay free
    bool mActive;                   // +0x059
    bool mPaused;                   // +0x05A: the start button stopped it
    bool mSkipping;                 // +0x05B: the player asked for the end
    bool x5c_;                      // the start of the mission is a scene: RaysHideGrounds was called, RaysShowGrounds undoes it
    bool mSuns;                     // +0x05D: it set suns of its own
    char mPackage[0x42];            // +0x05E: the file read for the scene, "" when its data was there already
    s32 mNumber;                    // +0x0A0
    SceneTrack* mTracks;            // +0x0A4
    SceneActor* mActors;            // +0x0A8
    SceneData* mData;               // +0x0AC
    SceneTrackTable mCues;          // +0x0B0
    bool mOver;                     // +0x0BC
    s32 mCameraKey;                 // +0x0C0
    s32 mCamera;                    // +0x0C4: which of the model's it looks through, -1 for none
    SceneCameraData* mCameras;      // +0x0C8
    bool xcc_;                      // the lines of category 3 end with the scene
    u32 mModel;                     // +0x0D0: handle of the model whose bones move the objects
    AnimRange mRange;               // +0x0D4
    f32 mFrame;                     // +0x0E0
    f32 mSeconds;                   // +0x0E4: since it began
    f32 mWarnTime;                  // +0x0E8: so many seconds before its end mDone is called for the first time; -1: it was
    SceneEvent mDone;               // +0x0EC
    SceneDone mStartDone;           // +0x0F0: what the scene at the mission's start calls at its end
    s32 mNext;                      // +0x0F4: to be started by the main loop, -1 for none
    s32 mTrack;                     // +0x0F8: the track SceneCue works for, or -1
    f32 mPauseTime;                 // +0x0FC: seconds
    bool x100_;                     // the hint for skipping was said, a guess
    bool x101_;                     // the first scene of the game: fades sounds out
    bool mSkipped;                  // +0x102
};
CHECK_OFFSETOF(Scene, mPaused, 0x5A);
CHECK_OFFSETOF(Scene, mCues, 0xB0);
CHECK_OFFSETOF(Scene, mFrame, 0xE0);
CHECK_OFFSETOF(Scene, mPackage, 0x5E);
CHECK_OFFSETOF(Scene, mModel, 0xD0);
CHECK_OFFSETOF(Scene, mNext, 0xF4);
CHECK_SIZEOF(Scene, 0x104);

extern Scene gScene;

void fn_7FD52824();
u8 fn_7FD52860();
bool SceneInit();
void SceneClose();
void SceneStart(s32 number, SceneDone done);
void SceneEnd();
s32 SceneFinished();
void SceneRunScript(s32 number, bool before);
bool SceneExists(s32 number);
void SceneBegin(s32 number, SceneDone done);
void fn_7FD52FC4(f32 value);
void SceneStop();
bool SceneStartOfMission(SceneDone done);
bool SceneBeginNext(SceneDone done);
bool fn_7FD53234(SceneDone done);
void SceneSetNext(s32 number);
s32 SceneCue(WObject* object, u32 r4, f32 time, u32 cue, u32 value, s32 bone, s32 track);

s32 fn_7FD56A6C(WObject* object, u32 r4, u32 cue, u32 value, s32 bone, f32 time);

// Its cues, Game/SceneTracks.cpp
s32 SceneGetTrack();                                        // the one SceneCue works for, or -1
u32 SceneGetModel();
void SceneTracksUpdate(f32 dt, Camera* camera);             // starts, runs and ends them; without a camera always

// The rest of the player, Game/ScenePlayer.cpp
void fn_7FD53898();                                         // runs what is left of its cues: the scene was skipped
void fn_7FD539E8(s32 pass, s32 r4, Camera* camera);
bool fn_7FD53A4C();                                         // picks the camera; true if it is another one
void fn_7FD53B68(const char* model, u32* anim, SceneData* data, SceneDone done);
void fn_7FD53FA8(f32 dt);                                   // moves the objects
s32 fn_7FD541FC(f32 dt, Camera* camera);                    // the update
void fn_7FD545A0();                                         // its lights
void fn_7FD547AC();                                         // makes the player's craft for the scene
void fn_7FD54AB0();                                         // loads detailed models while there is room
void fn_7FD54DF4();                                         // finds or makes all objects
void fn_7FD55234();                                         // gives them back
void fn_7FD55390(s32 kind);                                 // pauses it: 0 for the opening's text, 1 for the credits; not used
bool fn_7FD553A4();                                         // whether it was skipped
void fn_7FD553B4();                                         // the update while it is paused

// Game/SceneMode.cpp
struct ObjCutsceneCraft;
void fn_7FD56AD8();                                         // SceneModeBegin: the game gets ready for a scene
void fn_7FD56D00();                                         // SceneModeEnd: and goes on after it
bool SceneSeen(bool mark, s32 mission, s32 part, s32 number);       // by this pilot; mark: from now on it was
void fn_7FD56F2C(s32 mission, s32 part, s32 number);        // SceneMarkSeen
bool SceneSkipAllowed(s32 mission, s32 part, s32 number, f32 time, f32 left);     // whether the player asks for it and may
ObjectId SceneMakeShip(const SceneActorData* actor, const Mtx34* place);        // one that the level could have
ObjectId SceneMakeFog(const SceneActorData* actor, const Mtx34* place);
ObjectId SceneMakeObject(const SceneActorData* actor, u32 model, const Mtx34* place);   // the object for an actor
