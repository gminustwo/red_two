#include "Game/SceneSounds.hpp"

#include "Engine/ModelPackage.hpp"
#include "Game/CraftParts.hpp"
#include "Game/Music.hpp"
#include "Game/Sounds.hpp"
#include "Game/Voice.hpp"
#include "System/Heap.hpp"
#include "System/Memory.hpp"

SceneSoundList* gSceneSounds;

extern const u32 lbl_7FDDDA60[];        // SceneSoundOnce's table, CUTsoundObject
extern const u32 lbl_7FDDDA90[];        // SceneSoundLoop's, CUTcontEmitter
extern const u32 lbl_7FDDDAA4[];        // SceneSound's, CUTeffect

// The three as their constructors see them, see Game/NewObject.hpp.
#ifdef __MWERKS__
#define TABLE(name) virtual ~name();
#define SET_TABLE(table)
struct NewSoundFront {
    u8 x00_[8];
    s32 mTrack;
    s32 mBone;
};
#else
#define TABLE(name) static void* operator new(unsigned long size) noexcept { return MemNew(size); }
#define SET_TABLE(table) mTable = table
struct NewSoundFront {
    u8 x00_[8];
    s32 mTrack;
    s32 mBone;
    const u32* mTable;
};
#endif

struct NewSceneSound : NewSoundFront {
    TABLE(NewSceneSound)
    NewSceneSound() { SET_TABLE(lbl_7FDDDAA4); }
};

struct NewSceneSoundOnce : NewSceneSound {
    TABLE(NewSceneSoundOnce)
    u32 mVoice;
    s32 mKind;
    Placement mPlace;

    NewSceneSoundOnce(s32 track, s32 bone, u16 sound, u8 pan) {
        SET_TABLE(lbl_7FDDDA60);
        mTrack = track;
        mBone = bone;
        mKind = SceneSoundCue::kPan;
        mVoice = fn_7FD5123C(sound, pan);
    }
    NewSceneSoundOnce(s32 track, s32 bone, u16 sound, const Placement* place) {
        SET_TABLE(lbl_7FDDDA60);
        mTrack = track;
        mBone = bone;
        mPlace = *place;
        mKind = SceneSoundCue::kPlaced;
        mVoice = fn_7FD512F8(sound, &mPlace, 0);
    }
};
CHECK_SIZEOF(NewSceneSoundOnce, sizeof(SceneSoundOnce));

struct NewSceneSoundLoop : NewSceneSound {
    TABLE(NewSceneSoundLoop)
    LoopSound mSound;

    NewSceneSoundLoop(s32 track, s32 bone, u16 sound, const Placement* place) {
        SET_TABLE(lbl_7FDDDA90);
        mSound.Init();
        mTrack = track;
        mBone = bone;
        fn_7FD4DFC8(&mSound, sound, 127, false, true);
        fn_7FD4E088(&mSound, place, 127);
    }
};
CHECK_SIZEOF(NewSceneSoundLoop, sizeof(SceneSoundLoop));

static inline void SetTable(SceneSound* sound, const u32* table) { reinterpret_cast<const u32**>(sound)[4] = table; }

SceneSound* SceneSoundDelete(SceneSound* sound, s16 how) {
    if (sound) {
        SetTable(sound, lbl_7FDDDAA4);
        if (how > 0) MemDelete(sound);
    }
    return sound;
}

struct SoundFront {
    u8 x00_[0x10];
    const u32* mTable;
};

static inline void EndSound(SceneSound* sound) {
    if (sound) reinterpret_cast<SoundFront*>(sound)->mTable = lbl_7FDDDAA4;
}

SceneSoundLoop* SceneSoundLoopDelete(SceneSoundLoop* sound, s16 how) {
    if (sound) {
        SetTable(sound, lbl_7FDDDA90);
        fn_7FD4E02C(&sound->mSound);
        EndSound(sound);
        if (how > 0) MemDelete(sound);
    }
    return sound;
}

void SceneSoundLoopMove(SceneSoundLoop* sound, const Placement* place, const SceneSoundCue*) {
    fn_7FD4E088(&sound->mSound, place, 127);
}

SceneSoundOnce* SceneSoundOnceDelete(SceneSoundOnce* sound, s16 how) {
    if (sound) {
        SetTable(sound, lbl_7FDDDA60);
        sndFXKeyOff(sound->mVoice);
        EndSound(sound);
        if (how > 0) MemDelete(sound);
    }
    return sound;
}

void SceneSoundOnceMove(SceneSoundOnce*, const Placement*, const SceneSoundCue*) {}

void SceneSoundUnlink(SceneSoundList* list, SceneSound* sound) {
    if (!sound) return;
    if (sound != list->mFirst) {
        if (sound->mNext) sound->mNext->mPrev = sound->mPrev;
        if (sound->mPrev) sound->mPrev->mNext = sound->mNext;
    } else {
        if (sound->mNext) sound->mNext->mPrev = nullptr;
        list->mFirst = sound->mNext;
    }
}

SceneSound* SceneSoundFind(SceneSoundList* list, s32 track, s32 bone) {
    for (SceneSound* sound = list->mFirst; sound; sound = sound->mNext)
        if (sound->mTrack == track && sound->mBone == bone) return sound;
    return nullptr;
}

static inline void Delete(SceneSound* sound) {
    if (sound) sound->mTable->Delete(sound, 1);
}

static inline void DeleteList(SceneSoundList* list) {
    if (list) {
        while (list->mFirst) {
            SceneSound* const sound = list->mFirst;
            SceneSoundUnlink(list, sound);
            Delete(sound);
        }
        MemDelete(list);
    }
}

void SceneSoundsStop() {
    if (gSceneSounds) {
        DeleteList(gSceneSounds);
        gSceneSounds = nullptr;
    }
}

struct NewSceneSoundList {
    SceneSound* mFirst;

    NewSceneSoundList() : mFirst(nullptr) {}
#ifndef __MWERKS__
    static void* operator new(unsigned long size) noexcept { return MemNew(size); }
#endif
};

void fn_7FD55810() { gSceneSounds = reinterpret_cast<SceneSoundList*>(new NewSceneSoundList); }

void fn_7FD55848() {
    DeleteList(gSceneSounds);
    gSceneSounds = nullptr;
}

s32 SceneLineCueRun(const SceneLineCue* cue) {
    VoiceEnqueue(cue->mLine, 0x40, 3);
    return 0;
}

s32 SceneMusicCueRun(s32, const SceneMusicCue* cue, f32) {
    u16 group, song;
    MusicSongName(cue->mSong, &group, &song);
    MusicPlayScene(group, song, cue->mVolume, 1000.0f * cue->mFade, 0.0f);
    return 0;
}

static inline void Link(SceneSoundList* list, SceneSound* sound) {
    if (!sound) return;
    if (!list->mFirst) {
        list->mFirst = sound;
        sound->mPrev = nullptr;
        sound->mNext = nullptr;
    } else {
        list->mFirst->mPrev = sound;
        sound->mNext = list->mFirst;
        sound->mPrev = nullptr;
        list->mFirst = sound;
    }
}

s32 SceneSoundCueRun(WObject* object, const Placement* given, s32 how, const SceneSoundCue* cue, u32 model, s32 bone, s32 track, f32) {
    if (!gSceneSounds) return 4;
    Placement own;
    u16 number;
    const Placement* place;
    if (object) {
        place = &object->mPlace;
    } else if (given) {
        place = given;
    } else {
        if (bone > 0)
            PlacementFromMatrix(&own, ModelBoneInModel(model, bone - 1, nullptr));
        else
            PlacementReset(&own);
        place = &own;
    }
    switch (how) {
        case 0: {
            number = cue->mSound;
            switch (cue->mKind) {
                case SceneSoundCue::kPan: {
                    NewSceneSoundOnce* const made = new NewSceneSoundOnce(track, bone, number, u8(cue->mPan));
                    Link(gSceneSounds, reinterpret_cast<SceneSound*>(made));
                    return 0;
                }
                case SceneSoundCue::kPlaced: {
                    NewSceneSoundOnce* const made = new NewSceneSoundOnce(track, bone, number, place);
                    Link(gSceneSounds, reinterpret_cast<SceneSound*>(made));
                    return 0;
                }
                case SceneSoundCue::kLoop: {
                    NewSceneSoundLoop* const made = new NewSceneSoundLoop(track, bone, number, place);
                    Link(gSceneSounds, reinterpret_cast<SceneSound*>(made));
                    return 2;
                }
            }
            break;
        }
        case 1: {
            SceneSound* const sound = SceneSoundFind(gSceneSounds, track, bone);
            if (sound) sound->mTable->Move(sound, place, cue);
            return 2;
        }
        case 2: {
            SceneSoundList* const list = gSceneSounds;
            SceneSound* const sound = SceneSoundFind(list, track, bone);
            if (sound) {
                SceneSoundUnlink(list, sound);
                Delete(sound);
            }
            return 3;
        }
    }
    return 0;
}

void SceneMusicStop() { MusicStopAll(); }

s32 SceneSoundOnceGetKind(SceneSoundOnce* sound) { return sound->mKind; }

s32 SceneSoundLoopGetKind(SceneSoundLoop*) { return SceneSoundCue::kLoop; }
