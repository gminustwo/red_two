#include "Game/SoundGroups.hpp"

#include "Game/Atmosphere.hpp"
#include "Game/Game.hpp"
#include "Game/Hangar.hpp"
#include "Game/LevelInfo.hpp"
#include "Game/Listener.hpp"
#include "Game/Loading.hpp"
#include "Game/MissionTables.hpp"
#include "Game/Music.hpp"
#include "Game/Packages.hpp"
#include "Game/SampleStream.hpp"
#include "Game/SoundPool.hpp"
#include "Game/Sounds.hpp"
#include "Game/Voice.hpp"
#include "Sdk/OS.hpp"
#include "Sdk/Printf.hpp"
#include "System/Heap.hpp"
#include "System/Resource.hpp"

LoadedSoundGroups gSoundGroups;
SoundSong gSoundSongs[128];
u16 gLevelSoundGroups[34];
Volume gMusicVolume;
Volume gEffectsVolume;
Volume gVoicesVolume;
extern char gSoundStreamName[0x80];

SoundDirectory* gSoundDirectory;
const char* gSoundFile;
SoundStreamFile gSoundStreamFile;
u32 gNumSoundSongs;
s32 gVolumeMode;
u16 gSoundLevel;

void SoundDirectoryLoad(const char* name) {
    gSoundFile = name;
    if (ResourceExists(name, ResourceAnyFile()) != 1) return;
    u32 size;
    u32* const start = (u32*)fn_7FD59D30(name, 0, sizeof(u32), 1, 0, 0, 0);
    LoadingWait();
    size = *start;
    HeapFree(start);
    gSoundDirectory = (SoundDirectory*)fn_7FD59D30(name, 0, size, 1, 0, 0, 0);
    LoadingWait();
    u32 i;
    if (gSoundDirectory->mGroups) {
        gSoundDirectory->mGroups = (SoundGroupList*)(u32(gSoundDirectory->mGroups) + u32(gSoundDirectory));
        SoundGroupList* const list = gSoundDirectory->mGroups;
        for (i = 0; i < list->mCount; i++) {
            list->mGroups[i] = (SoundGroupParts*)(u32(list->mGroups[i]) + u32(gSoundDirectory));
            SoundGroupParts* const parts = list->mGroups[i];
            if (parts->mSongs) parts->mSongs = (SoundSongPart*)(u32(parts->mSongs) + u32(gSoundDirectory));
            if (parts->mNumbers) parts->mNumbers = (u16*)(u32(parts->mNumbers) + u32(gSoundDirectory));
        }
    }
    if (gSoundDirectory->mSets) {
        gSoundDirectory->mSets = (SoundSetList*)(u32(gSoundDirectory->mSets) + u32(gSoundDirectory));
        SoundSetList* const list = gSoundDirectory->mSets;
        for (i = 0; i < list->mCount; i++) {
            list->mSets[i] = (SoundSet*)(u32(list->mSets[i]) + u32(gSoundDirectory));
            SoundSet* const set = list->mSets[i];
            if (set->mGroups) set->mGroups = (u16*)(u32(set->mGroups) + u32(gSoundDirectory));
            if (set->mWanted) set->mWanted = (u16*)(u32(set->mWanted) + u32(gSoundDirectory));
        }
    }
}

void* SoundAlloc(u32 size) { return HeapAlloc(size, 0); }

const SoundStreamFile* SoundFindStream(u16 sound) {
    int i;
    u32 count;
    const SoundStream* stream;
    SoundStreamFile* file;
    for (i = (count = gSoundGroups.mCount) - 1; i >= 0; i--) {
        if (!(stream = gSoundGroups.mGroups[i].mStreams)) continue;
        for (; stream->mSound != kNoSoundGroup; stream++) {
            if (stream->mSound == sound) {
                fn_80051498(gSoundStreamName, "rogue2/dg%05d.vsp", gSoundGroups.mGroups[i].mNumber);
                (file = &gSoundStreamFile)->mFile = gSoundStreamName;
                file->mStream = stream;
                return file;
            }
        }
    }
    return nullptr;
}

char gSoundStreamName[0x80];

static inline bool SongLoaded(u16 group, u16 song) {
    for (u32 i = 0; i < gNumSoundSongs; i++) {
        if (group == gSoundSongs[i].mGroup && song == gSoundSongs[i].mSong) return true;
    }
    return false;
}

static inline void* ReadPart(const SoundPart* part) {
    return fn_7FD59D30(gSoundFile, part->mStart, part->mSize, 1, kHeapPaged, 0, 0);
}

static inline void LoadSong(const SoundSongPart* part, s32 forLevel) {
    gSoundSongs[gNumSoundSongs].mGroup = part->mGroup;
    gSoundSongs[gNumSoundSongs].mSong = part->mSong;
    gSoundSongs[gNumSoundSongs].mForLevel = forLevel;
    gSoundSongs[gNumSoundSongs].mData = ReadPart(part);
    gNumSoundSongs++;
}

void SoundLoadSongs(const SoundSet* set, s32 forLevel) {
    for (s32 i = 0; set->mGroups[i] != kNoSoundGroup; i++) {
        u32 k;
        const SoundGroupParts* const parts = gSoundDirectory->mGroups->mGroups[set->mGroups[i]];
        const SoundSongPart* const songs = parts->mSongs;
        if (parts->mNumSongs == 0) continue;
        for (s32 j = 0; set->mWanted[j] != kNoSoundGroup; j++) {
            for (k = 0; k < parts->mNumSongs; k++) {
                if (songs[k].mGroup == set->mWanted[j] && !SongLoaded(songs[k].mGroup, songs[k].mSong))
                    LoadSong(&songs[k], forLevel);
            }
        }
    }
}

// Loads the groups of a set, as far as they are in the lists; without lists in the set's own.
static inline void LoadGroups(const SoundSet* set, u16* const* wanted, s32 numLists) {
    if (wanted == nullptr) wanted = &set->mWanted;
    for (s32 i = 0; set->mGroups[i] != kNoSoundGroup; i++) {
        const SoundGroupParts* const parts = gSoundDirectory->mGroups->mGroups[set->mGroups[i]];
        s32 count = 0;
        s32 list, j, k;
        for (list = 0; list < numLists; list++) {
            for (j = 0; wanted[list][j] != kNoSoundGroup; j++) {
                for (k = 0; parts->mNumbers[k] != kNoSoundGroup; k++) {
                    if (parts->mNumbers[k] == wanted[list][j]) {
                        count++;
                        break;
                    }
                }
            }
        }
        u16* const numbers = (u16*)HeapAlloc((count + 1) * sizeof(u16), kHeapPaged);
        count = 0;
        for (list = 0; list < numLists; list++) {
            for (j = 0; wanted[list][j] != kNoSoundGroup; j++) {
                for (k = 0; parts->mNumbers[k] != kNoSoundGroup; k++) {
                    if (parts->mNumbers[k] == wanted[list][j]) {
                        numbers[count++] = wanted[list][j];
                        break;
                    }
                }
            }
        }
        numbers[count] = kNoSoundGroup;
        gSoundGroups.mGroups[gSoundGroups.mCount].mNumbers = numbers;
        gSoundGroups.mGroups[gSoundGroups.mCount].mNumber = set->mGroups[i];
        gSoundGroups.mGroups[gSoundGroups.mCount].mProject = ReadPart(&parts->mProject);
        gSoundGroups.mGroups[gSoundGroups.mCount].mPool = ReadPart(&parts->mPool);
        gSoundGroups.mGroups[gSoundGroups.mCount].mDirectory = ReadPart(&parts->mDirectory);
        if (parts->mStreams.mSize) {
            gSoundGroups.mGroups[gSoundGroups.mCount].mStreams = (SoundStream*)ReadPart(&parts->mStreams);
        } else {
            gSoundGroups.mGroups[gSoundGroups.mCount].mStreams = nullptr;
        }
        fn_7FD59D30(gSoundFile, parts->mSamples.mStart, parts->mSamples.mSize, 0, 0, SoundSamplesLoaded,
                    u32(&gSoundGroups.mGroups[gSoundGroups.mCount]));
        gSoundGroups.mCount++;
    }
}

// Drops what LoadGroups loaded. The sets go in the opposite order.
static inline void UnloadGroups(const SoundSet* set, u16* const* wanted, s32 numLists) {
    s32 list;
    s32 j;
    s32 i;
    const SoundGroupParts* parts;
    s32 k;
    if (wanted == nullptr) wanted = &set->mWanted;
    if (set->mGroups[0] == kNoSoundGroup) return;
    i = 0;
    while (set->mGroups[i] != kNoSoundGroup) i++;
    for (i--; i >= 0; i--) {
        parts = gSoundDirectory->mGroups->mGroups[set->mGroups[i]];
        gSoundGroups.mCount--;
        for (list = numLists - 1; list >= 0; list--) {
            if (wanted[list][0] == kNoSoundGroup) continue;
            j = 0;
            while (wanted[list][j] != kNoSoundGroup) j++;
            for (j--; j >= 0; j--) {
                for (k = 0; parts->mNumbers[k] != kNoSoundGroup; k++) {
                    if (parts->mNumbers[k] == wanted[list][j]) {
                        sndPopGroup();
                        break;
                    }
                }
            }
        }
        if (gSoundGroups.mGroups[gSoundGroups.mCount].mStreams) HeapFree(gSoundGroups.mGroups[gSoundGroups.mCount].mStreams);
        HeapFree(gSoundGroups.mGroups[gSoundGroups.mCount].mDirectory);
        HeapFree(gSoundGroups.mGroups[gSoundGroups.mCount].mPool);
        HeapFree(gSoundGroups.mGroups[gSoundGroups.mCount].mProject);
    }
}

static inline void UnloadSongs() {
    for (u32 i = 0; i < gNumSoundSongs;) {
        if (gSoundSongs[i].mForLevel == true) {
            HeapFree(gSoundSongs[i].mData);
            for (u32 j = i + 1; j < gNumSoundSongs; j++) gSoundSongs[j - 1] = gSoundSongs[j];
            gNumSoundSongs--;
        } else {
            i++;
        }
    }
}

// The set for each level
static u16 kLevelSoundSets[26] = {8,  9,  10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20,
                                  21, 22, 23, 24, 25, 5,  4,  3,  6,  26, 27, 7,  kNoSoundGroup};

// MusyX's groups for each class of craft
static u16 kCraftSoundGroups[kNumCraftClasses][2] = {
    {1, 2},   {9, 10},  {11, 12}, {21, 23}, {24, 25}, {20, 22}, {41, 40}, {43, 40},
    {35, 8},  {34, 28}, {42, 46}, {49, 50}, {47, 48}, {44, 45}, {56, 57},
};

// and for each craft that can stand in a hangar
static const u16 kHangarSoundGroups[14] = {2, 22, 12, 10, 25, 40, 8, 28, 23, 45, 48, kNoSoundGroup, 46, 50};

static SoundReverb gReverb = {{0}, false, 0.67f, 1.0f, 2.0f, 0.2f, 0.04f, 1.0f};

static SoundHooks gGameSoundHooks = {SoundAlloc, HeapFree};

void SoundInit(s32 step) {
    if (step == 0 || step < 0) {
        sndSetHooks(&gGameSoundHooks);
        sndInit(56, 40, 32, 1, 3, 0x9FC000);
        sndOutputMode(kOutputSurround);
        sndAuxCallbackPrepareReverbHI(&gReverb);
        sndSetAuxProcessingCallbacks(0, (SoundAuxCallback)sndAuxCallbackReverbHI, &gReverb, 0xFF, 0, nullptr, nullptr, 0xFF, 0);
        sndSetITDDefault(0, true, true);
        VolumeInit();
        SoundTableSet();
        ListenerInit();
        sndVolume(0x7F, 0, kAllVolumeGroups);
        gSoundGroups.mCount = 0;
        SampleStreamInit();
        SoundDirectoryLoad("audio/data");
        SoundPoolInit();
        gNumSoundSongs = 0;
        gCommentary = false;
        gSoundLevel = kNoSoundGroup;
        gMusicOff = false;
    }
    if (step == 1 || step < 0) {
        VoiceInit();
        LoadGroups(gSoundDirectory->mSets->mSets[SoundSetList::kAlways], nullptr, 1);
        SoundLoadSongs(gSoundDirectory->mSets->mSets[SoundSetList::kAlways], false);
        MusicInit();
    }
}

void SoundSamplesLoaded(void* samples, u32 size, u32 user) {
    const SoundGroup* const group = (const SoundGroup*)user;
    for (s32 i = 0; group->mNumbers[i] != kNoSoundGroup; i++) {
        sndPushGroup(group->mProject, group->mNumbers[i], samples, group->mDirectory, group->mPool);
    }
    HeapFree(samples);
}

// What LevelInfoSecond has for the craft
enum {
    kKindCloudCar = 11,
    kKindAWing,
    kKindXWing,
    kKindSnowspeeder,
    kKindYWing,
    kKindTie,
    kKindShuttle,
    kKindBWing,
    kKindFalcon,
    kKindNsf,
    kKindSlave,
    kKindVader,
    kKindRudi
};

void SoundLoadLevel() {
    const u16 number = kLevelSoundSets[gGame.mMission];
    if (number != kNoSoundGroup) {
        const SoundSet* const set = gSoundDirectory->mSets->mSets[number];
        u16* lists[2];
        u16 group, song;
        u32 count = 0;
        if (gGame.mMode == 0 || gGame.mMode == 4) {
            if (gGame.mMode == 0) {
                const s32 own = CraftChoose(&gCraftManager, MissionId(gGame.mMission));
                gLevelSoundGroups[count++] = kCraftSoundGroups[own][0];
                gLevelSoundGroups[count++] = kCraftSoundGroups[own][1];
                for (s32 part = 0; part < fn_7FC084A8(); part++) {
                    for (const s16* craft = LevelInfoSecond(gGame.mMission, part); *craft >= 0; craft++) {
                        s32 type;       // the game has nothing for other numbers
                        switch (*craft) {
                        case kKindCloudCar: type = kCraftCloudCar; break;
                        case kKindAWing: type = kCraftAWing; break;
                        case kKindSnowspeeder: type = kCraftSnowspeeder; break;
                        case kKindXWing: type = kCraftXWing; break;
                        case kKindYWing: type = kCraftYWing; break;
                        case kKindTie: type = kCraftTie; break;
                        case kKindShuttle: type = kCraftShuttle; break;
                        case kKindBWing: type = kCraftBWing; break;
                        case kKindFalcon: type = kCraftFalcon; break;
                        case kKindNsf: type = kCraftNsf; break;
                        case kKindSlave: type = kCraftSlave; break;
                        case kKindVader: type = kCraftVader; break;
                        case kKindRudi: type = kCraftRudi; break;
                        }
                        if (type != own) {
                            gLevelSoundGroups[count++] = kCraftSoundGroups[type][0];
                            gLevelSoundGroups[count++] = kCraftSoundGroups[type][1];
                        }
                    }
                }
            }
            for (s32 part = 0; part < fn_7FC084A8(); part++) {
                const s16* const songs = LevelInfoFirst(gGame.mMission, part);
                for (s32 i = 0; songs[i] >= 0; i++) {
                    MusicSongName(songs[i] - 1, &group, &song);
                    if (SongLoaded(group, song)) continue;
                    for (s32 j = 0; gSoundDirectory->mSets->mSets[SoundSetList::kLevelSongs]->mGroups[j] != kNoSoundGroup; j++) {
                        const SoundGroupParts* const parts =
                            gSoundDirectory->mGroups->mGroups[gSoundDirectory->mSets->mSets[SoundSetList::kLevelSongs]->mGroups[j]];
                        u32 k;
                        const u32 numSongs = parts->mNumSongs;
                        const SoundSongPart* const there = parts->mSongs;
                        for (k = 0; k < numSongs; k++) {
                            if (group == there[k].mGroup && song == there[k].mSong) {
                                LoadSong(&there[k], true);
                                u32 l;
                                for (l = 0; l < count; l++) {
                                    if (group == gLevelSoundGroups[l]) break;
                                }
                                if (l == count) gLevelSoundGroups[count++] = group;
                                break;
                            }
                        }
                        if (k != numSongs) break;
                    }
                }
            }
        } else if (gGame.mMode == 1) {
            s32 hangar;
            switch (gGame.mMission) {
            case 19: hangar = 1; break;
            case 18: hangar = 0; break;
            case 20: hangar = 2; break;
            case 21: hangar = 3; break;
            }
            const u32 craft = CraftMask(hangar, gGame.mNextMission);
            for (u8 i = 0; i < 32; i++) {
                if ((craft & (1 << i)) && kHangarSoundGroups[i] != kNoSoundGroup)
                    gLevelSoundGroups[count++] = kHangarSoundGroups[i];
            }
        }
        gLevelSoundGroups[count] = kNoSoundGroup;
        lists[0] = set->mWanted;
        lists[1] = gLevelSoundGroups;
        SoundLoadSongs(set, true);
        LoadGroups(gSoundDirectory->mSets->mSets[SoundSetList::kLevelCraft], lists, 2);
        LoadGroups(gSoundDirectory->mSets->mSets[SoundSetList::kLevelSongs], lists, 2);
        LoadGroups(set, nullptr, 1);
    }
    gSoundLevel = gGame.mMission;
    gMusicAsked = false;
}

void SoundStart() {
    if (!gMusicAsked) MusicStop(300);
    VolumeSetMode(0);
    sndSetMaxVoices(32, 32);
    if (!gCommentary) {
        VolumeFadeForSpeech(1.0f, 1.0f, 0.0f);
    } else {
        VolumeFadeForSpeech(0.4f, 0.4f, 0.3f);
    }
    VolumeFade(1.0f, 1.0f, 1.0f, 0.0f);
    if (gGame.mMode == 0 || gGame.mMode == 4) AtmosphereInit();
    CommentaryStart();
}

void SoundUnload() {
    VolumeFade(1.0f, 0.0f, 0.0f, 0.3f);
    gCommentary = false;
    AtmosphereEnd();
    VoiceShutdown();
    SoundPoolStopAll();
    SoundUnloadLevel();
}

void SoundUnloadLevel() {
    if (gGame.mMode == 0) MusicStopAll();
    if (gSoundLevel == kNoSoundGroup) return;
    const u16 number = kLevelSoundSets[gSoundLevel];
    if (number != kNoSoundGroup) {
        const SoundSet* const set = gSoundDirectory->mSets->mSets[number];
        UnloadGroups(set, nullptr, 1);
        u16* lists[2];
        lists[0] = set->mWanted;
        lists[1] = gLevelSoundGroups;
        UnloadGroups(gSoundDirectory->mSets->mSets[SoundSetList::kLevelSongs], lists, 2);
        UnloadGroups(gSoundDirectory->mSets->mSets[SoundSetList::kLevelCraft], lists, 2);
    }
    UnloadSongs();
    gSoundLevel = kNoSoundGroup;
}

void SoundLoadSet28() {
    const SoundSet* const set = gSoundDirectory->mSets->mSets[SoundSetList::kSet28];
    SoundLoadSongs(set, true);
    LoadGroups(set, nullptr, 1);
}

void SoundUnloadSet28() {
    const SoundSet* const set = gSoundDirectory->mSets->mSets[SoundSetList::kSet28];
    UnloadGroups(set, nullptr, 1);
    UnloadSongs();
}

void SoundStartPart() {
    if (!gCommentary) VolumeFadeForSpeech(1.0f, 1.0f, 0.0f);
    VolumeFade(1.0f, 1.0f, 1.0f, 0.0f);
    AtmosphereInit();
}

void SoundEndPart() {
    MusicStopAll();
    VolumeFade(1.0f, 0.0f, 0.0f, 0.3f);
    AtmosphereEnd();
    if (!gCommentary) VoiceShutdown();
    SoundPoolStopAll();
}

static inline void* SongData(u16 group, u16 song) {
    for (u32 i = 0; i < gNumSoundSongs; i++) {
        if (group == gSoundSongs[i].mGroup && song == gSoundSongs[i].mSong) return gSoundSongs[i].mData;
    }
    return nullptr;
}

SeqId SongStart(u16 group, u16 song, SeqPlayPara* para) {
    void* data;
    if ((data = SongData(group, song))) {
        SeqPlayPara loud;
        if (!para) {
            loud.mFlags = SeqPlayPara::kVolume;
            loud.mVolume = 0x7F;
            loud.mTime = 0;
            loud.mNumFaded = 0;
            para = &loud;
        }
        return sndSeqPlayEx(group, song, data, para, 0);
    }
    return kNoSeq;
}

void SongCrossFade(SeqId* seq, SeqId old, u16 fadeOut, u16 fadeIn, u8 volume, u16 group, u16 song) {
    SeqCrossFade fade;
    if ((fade.mData = SongData(group, song))) {
        fade.mOld = old;
        fade.mOldTime = fadeOut;
        fade.mNewTime = fadeIn;
        fade.mVolume = volume;
        fade.mGroup = group;
        fade.mSong = song;
        fade.mStudio = 0;
        fade.mFlags = 0;
        sndSeqCrossFade(&fade, seq);
    } else {
        sndSeqVolume(0, fadeOut, old, kSeqVolumeStop);
        *seq = kNoSeq;
    }
}

static inline f32 Now(const VolumeFader* fader) { return fader->mNow; }

static inline void SetFader(VolumeFader* fader, f32 to, f32 time) {
    const BOOL interrupts = OSDisableInterrupts();
    fader->mTo = to;
    if (0.0f == time) {
        fader->mNow = fader->mTo;
    } else {
        fader->mSpeed = (fader->mTo - fader->mNow) / time;
    }
    OSRestoreInterrupts(interrupts);
}

static inline void MoveFader(VolumeFader* fader, f32 dt) {
    const BOOL interrupts = OSDisableInterrupts();
    if (fader->mNow != fader->mTo) {
        fader->mNow += fader->mSpeed * dt;
        if (fader->mSpeed < 0.0f) {
            if (fader->mNow < fader->mTo) fader->mNow = fader->mTo;
        } else {
            if (fader->mNow > fader->mTo) fader->mNow = fader->mTo;
        }
    }
    OSRestoreInterrupts(interrupts);
}

void VolumeSetOptions(f32 music, f32 effects, f32 voices) {
    if (gMusicOff) return;
    if (music >= 0.0f) SetFader(&gMusicVolume.mOption, music, 0.0f);
    if (effects >= 0.0f) SetFader(&gEffectsVolume.mOption, effects, 0.0f);
    if (voices >= 0.0f) SetFader(&gVoicesVolume.mOption, voices, 0.0f);
}

void VolumeFade(f32 music, f32 effects, f32 voices, f32 time) {
    if (gMusicOff) return;
    SetFader(&gMusicVolume.mScene, music, time);
    SetFader(&gEffectsVolume.mScene, effects, time);
    SetFader(&gVoicesVolume.mScene, voices, time);
}

void VolumeFadeForSpeech(f32 music, f32 effects, f32 time) {
    if (gMusicOff) return;
    SetFader(&gMusicVolume.mSpeech, music, time);
    SetFader(&gEffectsVolume.mSpeech, effects, time);
}

void VolumeInit() {
    SetFader(&gMusicVolume.mScene, 1.0f, 0.0f);
    SetFader(&gMusicVolume.mSpeech, 1.0f, 0.0f);
    SetFader(&gMusicVolume.mOption, 115.0f / 127.0f, 0.0f);
    SetFader(&gEffectsVolume.mScene, 1.0f, 0.0f);
    SetFader(&gEffectsVolume.mSpeech, 1.0f, 0.0f);
    SetFader(&gEffectsVolume.mOption, 103.0f / 127.0f, 0.0f);
    SetFader(&gVoicesVolume.mScene, 1.0f, 0.0f);
    SetFader(&gVoicesVolume.mSpeech, 1.0f, 0.0f);
    SetFader(&gVoicesVolume.mOption, 100.0f / 127.0f, 0.0f);
    gVolumeMode = 0;
    VolumeUpdate(0.0f);
}

void VolumeSetMode(s32 mode) {
    gVolumeMode = mode;
    VolumeUpdate(0.0f);
}

void SoundSetOutput(s32 output) {
    static const s32 kModes[2] = {kOutputMono, kOutputSurround};
    sndOutputMode(kModes[output]);
}

void VolumeUpdate(f32 dt) {
    MoveFader(&gMusicVolume.mScene, dt);
    MoveFader(&gMusicVolume.mSpeech, dt);
    MoveFader(&gMusicVolume.mOption, dt);
    MoveFader(&gEffectsVolume.mScene, dt);
    MoveFader(&gEffectsVolume.mSpeech, dt);
    MoveFader(&gEffectsVolume.mOption, dt);
    MoveFader(&gVoicesVolume.mScene, dt);
    MoveFader(&gVoicesVolume.mOption, dt);
    // The louder the voices are, the more they count.
    const f32 music = 1.0f + VolumeOfVoices() * (Now(&gMusicVolume.mSpeech) - 1.0f);
    const f32 effects = 1.0f + VolumeOfVoices() * (Now(&gEffectsVolume.mSpeech) - 1.0f);
    if (gVolumeMode == 0) {
        sndPauseVolume(u8(music * (127.0f * Now(&gMusicVolume.mOption) * Now(&gMusicVolume.mScene))), 0,
                       kUserMusicGroups);
        sndPauseVolume(u8(effects * (127.0f * Now(&gEffectsVolume.mOption) * Now(&gEffectsVolume.mScene))),
                       0, kUserSoundGroups);
    } else {
        sndPauseVolume(u8(music * (115.0f * Now(&gMusicVolume.mScene))), 0, kUserMusicGroups);
        sndPauseVolume(u8(effects * (103.0f * Now(&gEffectsVolume.mScene))), 0, kUserSoundGroups);
    }
}

f32 VolumeOfVoices() {
    if (gVolumeMode == 0) return gVoicesVolume.mOption.mNow * gVoicesVolume.mScene.mNow;
    return 100.0f / 127.0f * gVoicesVolume.mScene.mNow;
}

// The sounds of the pause menu, by their numbers in gSoundTable, and the volume groups they get while it is open
enum { kSoundTestMusic = 489, kSoundTestEffects, kSoundTestVoices };

static const s32 kPauseSounds[] = {485, 481, 482, 484, 483, 481, kSoundTestMusic, kSoundTestEffects, kSoundTestVoices,
                                   kNoSoundGroup};
static const u8 kPauseVolumeGroups[] = {0, 0, 0, 0, 0, 0, 1, 1, 1};

void VolumePause(bool pause, bool soft) {
    s32 i;
    if (pause) {
        VolumeFade(1.0f, 0.0f, gCommentary ? 1.0f : 0.0f, 0.3f);
        sndVolume(0x67, 0, 0);
        sndVolume(0x7F, 0, 1);
        for (i = 0; kPauseSounds[i] != kNoSoundGroup; i++) {
            if (gSoundTable[kPauseSounds[i]].mSound != kNoSoundGroup)
                sndAssignVolGroup2FXID(gSoundTable[kPauseSounds[i]].mSound, kPauseVolumeGroups[i]);
        }
    } else {
        VolumeFade(1.0f, 1.0f, 1.0f, soft ? 0.3f : 0.0f);
        sndVolume(0, soft ? 300 : 0, 0);
        sndVolume(0, soft ? 300 : 0, 1);
        for (i = 0; kPauseSounds[i] != kNoSoundGroup; i++) {
            if (gSoundTable[kPauseSounds[i]].mSound != kNoSoundGroup)
                sndAssignVolGroup2FXID(gSoundTable[kPauseSounds[i]].mSound, kUserSoundGroups);
        }
    }
}

static inline void TestVolume(s32 sound, const Volume* volume) {
    sndFXStartEx(gSoundTable[sound].mSound, u8(gSoundTable[sound].mVolume * Now(&volume->mOption)), 0x40, 0);
}

void VolumeTestMusic() { TestVolume(kSoundTestMusic, &gMusicVolume); }

void VolumeTestEffects() { TestVolume(kSoundTestEffects, &gEffectsVolume); }

void VolumeTestVoices() { TestVolume(kSoundTestVoices, &gVoicesVolume); }

void SoundOnlyMusic(bool on) {
    if (!gMusicOff && on) {
        VolumeFade(1.0f, 0.0f, 0.0f, 0.0f);
        gMusicOff = true;
    } else if (gMusicOff && !on) {
        gMusicOff = false;
        VolumeFade(1.0f, 1.0f, 1.0f, 0.0f);
    }
}
