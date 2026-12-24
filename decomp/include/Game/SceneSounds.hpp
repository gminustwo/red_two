#pragma once

#include "Engine/Placement.hpp"
#include "Game/EngineSound.hpp"
#include "Game/WObject.hpp"
#include "types.h"

// The sounds, music and lines of cutscenes. A sound belongs to a track and stays in a list until its cue ends.

struct SceneSound;
struct SceneSoundCue;
struct SceneSoundTable {
    const TypeInfo* mType;
    s32 mOffset;
    SceneSound* (*Delete)(SceneSound*, s16 how);
    s32 (*GetKind)(SceneSound*);                            // +0x0C: a SceneSoundCue::mKind
    void (*Move)(SceneSound*, const Placement*, const SceneSoundCue*);     // +0x10
};

struct SceneSound {
    SceneSound* mNext;
    SceneSound* mPrev;
    s32 mTrack;                     // +0x08: these two find it again
    s32 mBone;
    SceneSoundTable* mTable;        // +0x10
};

// Heard once.
struct SceneSoundOnce : SceneSound {
    u32 mVoice;                     // +0x14
    s32 mKind;                      // +0x18: 0 with a pan of its own, 1 at a place
    Placement mPlace;               // +0x1C: the voice follows this one, which never changes
};
CHECK_SIZEOF(SceneSoundOnce, 0x60);

// It goes on and moves with its object.
struct SceneSoundLoop : SceneSound {
    LoopSound mSound;               // +0x14
};
CHECK_SIZEOF(SceneSoundLoop, 0x7C);

struct SceneSoundList {
    SceneSound* mFirst;
};
extern SceneSoundList* gSceneSounds;                        // null outside of cutscenes

// What the tracks say
struct SceneSoundCue {
    enum { kPan, kPlaced, kLoop };

    u32 mSound;                     // the lower half
    u32 x04_;
    u32 mPan;                       // +0x08
    u32 x0c_[4];
    s32 mKind;                      // +0x1C
};
struct SceneMusicCue {
    u32 mSong;                      // the lower half
    u32 x04_[3];
    u32 mVolume;                    // +0x10: 0 to 127, a guess
    f32 mFade;                      // +0x14: seconds
};
struct SceneLineCue {
    u32 mLine;                      // the lower half
};

SceneSound* SceneSoundDelete(SceneSound* sound, s16 how);
SceneSoundLoop* SceneSoundLoopDelete(SceneSoundLoop* sound, s16 how);
void SceneSoundLoopMove(SceneSoundLoop* sound, const Placement* place, const SceneSoundCue* cue);
SceneSoundOnce* SceneSoundOnceDelete(SceneSoundOnce* sound, s16 how);
void SceneSoundOnceMove(SceneSoundOnce* sound, const Placement* place, const SceneSoundCue* cue);       // nothing
void SceneSoundUnlink(SceneSoundList* list, SceneSound* sound);
SceneSound* SceneSoundFind(SceneSoundList* list, s32 track, s32 bone);
void SceneSoundsStop();
void fn_7FD55810();                                         // SceneSoundsInit
void fn_7FD55848();                                         // SceneSoundsShutdown
// These run a cue: what becomes of the track, like SceneCue.
s32 SceneLineCueRun(const SceneLineCue* cue);
s32 SceneMusicCueRun(s32 how, const SceneMusicCue* cue, f32 time);
s32 SceneSoundCueRun(WObject* object, const Placement* place, s32 how, const SceneSoundCue* cue, u32 model, s32 bone, s32 track,
                     f32 time);
void SceneMusicStop();
s32 SceneSoundOnceGetKind(SceneSoundOnce* sound);
s32 SceneSoundLoopGetKind(SceneSoundLoop* sound);
