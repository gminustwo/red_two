#pragma once

#include "Musyx/Sound.hpp"
#include "types.h"

// Which sounds are in memory, and how loud everything is. The file "audio/data" has groups of sounds, each of them a
// project of MusyX, and sets of these groups: what is always there, what a level needs, what its craft need.

// A part of the file.
struct SoundPart {
    u32 mStart;
    u32 mSize;
};

struct SoundSongPart : SoundPart {
    u16 mGroup;                     // +0x08: MusyX's
    u16 mSong;
};
CHECK_SIZEOF(SoundSongPart, 0xC);

struct SoundGroupParts {
    SoundPart mProject;
    SoundPart mPool;                // +0x08
    SoundPart mDirectory;           // +0x10: of the samples
    SoundPart mSamples;             // +0x18: only needed until they are in the sound memory
    SoundPart mStreams;             // +0x20: a list of SoundStreams, or nothing
    u32 mNumSongs;                  // +0x28
    SoundSongPart* mSongs;
    u16* mNumbers;                  // +0x30: MusyX's groups in it; kNoSoundGroup ends every such list
};
CHECK_SIZEOF(SoundGroupParts, 0x34);

enum { kNoSoundGroup = 0xFFFF };

struct SoundSet {
    u16* mWanted;                   // MusyX's groups
    u16* mGroups;                   // +0x04: the places in SoundGroupList where they are
};

struct SoundGroupList {
    u32 mCount;
    SoundGroupParts* mGroups[1];    // as many as there are
};

struct SoundSetList {
    enum {
        kAlways,
        kLevelCraft,                // for the craft of a level: the groups that are both here and in its lists
        kLevelSongs,                // the same, for its songs
        kSet28 = 28                 // fn_7FD71A14 has it loaded for a while
    };

    u32 mCount;
    SoundSet* mSets[1];
};

// The start of the file. The pointers are distances from here until it is loaded.
struct SoundDirectory {
    u32 mSize;
    SoundGroupList* mGroups;
    SoundSetList* mSets;            // +0x08
};

// A long sound in a file of its own, "rogue2/dg00000.vsp".
struct SoundStream {
    u16 mSound;                     // kNoSoundGroup ends the list
    u16 x02_;
    u32 mOffset;                    // +0x04: where it begins, bytes
    u32 mLength;                    // +0x08: bytes
};
CHECK_SIZEOF(SoundStream, 0xC);

struct SoundStreamFile {
    const char* mFile;
    const SoundStream* mStream;
};

// What is loaded
struct SoundGroup {
    void* mProject;
    void* mPool;
    void* mDirectory;               // +0x08
    SoundStream* mStreams;          // +0x0C: may be null
    u16 mNumber;                    // +0x10: its place in SoundGroupList
    u32 x14_;
    u16* mNumbers;                  // +0x18: MusyX's groups that were wanted of it
};
CHECK_SIZEOF(SoundGroup, 0x1C);

struct LoadedSoundGroups {
    SoundGroup mGroups[64];
    u8 mCount;                      // +0x700
};
CHECK_SIZEOF(LoadedSoundGroups, 0x704);

struct SoundSong {
    u16 mGroup;
    u16 mSong;
    void* mData;
    s32 mForLevel;                  // +0x08: it goes with the level
};
CHECK_SIZEOF(SoundSong, 0xC);

// A volume, 0 to 1, that moves. An interrupt moves it, and the game says where to.
struct VolumeFader {
    f32 mNow;
    f32 mTo;
    f32 mSpeed;            // in a second
};

// One of the three kinds of sound; they are multiplied.
struct Volume {
    VolumeFader mScene;             // for cutscenes, loading and pauses
    VolumeFader mSpeech;            // +0x0C: lower while someone speaks
    VolumeFader mOption;            // +0x18: the player's own
};
CHECK_SIZEOF(Volume, 0x24);

extern LoadedSoundGroups gSoundGroups;
extern SoundSong gSoundSongs[128];
extern u32 gNumSoundSongs;
extern u16 gLevelSoundGroups[34];   // what the craft of the level need, and its songs' groups
extern Volume gMusicVolume;
extern Volume gEffectsVolume;
extern Volume gVoicesVolume;
extern SoundDirectory* gSoundDirectory;
extern const char* gSoundFile;      // its name
extern SoundStreamFile gSoundStreamFile;
extern s32 gVolumeMode;             // 0: as the player wants it, 1: mOption doesn't count
extern u16 gSoundLevel;             // the level whose sounds are loaded, or kNoSoundGroup

void SoundDirectoryLoad(const char* name);
void* SoundAlloc(u32 size);                                 // for MusyX
const SoundStreamFile* SoundFindStream(u16 sound);          // null if it isn't loaded
void SoundLoadSongs(const SoundSet* set, s32 forLevel);     // those that aren't there
void SoundInit(s32 step);                                   // 0 starts MusyX, 1 loads kAlways; negative: both
void SoundSamplesLoaded(void* samples, u32 size, u32 group);
void SoundLoadLevel();
void SoundStart();                                          // a level or a part of the front end begins
void SoundUnload();                                         // everything ends, and the level's sounds go
void SoundUnloadLevel();
void SoundLoadSet28();
void SoundUnloadSet28();
void SoundStartPart();                                      // the next part of the mission begins
void SoundEndPart();
SeqId SongStart(u16 group, u16 song, SeqPlayPara* para);    // at full volume without para
void SongCrossFade(SeqId* seq, SeqId old, u16 fadeOut, u16 fadeIn, u8 volume, u16 group, u16 song);  // from one to another
void VolumeSetOptions(f32 music, f32 effects, f32 voices);  // negative: as it is
void VolumeFade(f32 music, f32 effects, f32 voices, f32 time);
void VolumeFadeForSpeech(f32 music, f32 effects, f32 time);
void VolumeInit();
void VolumeSetMode(s32 mode);
void SoundSetOutput(s32 output);                            // 0: mono, a guess, 1: Dolby
void VolumeUpdate(f32 dt);
f32 VolumeOfVoices();
void VolumePause(bool pause, bool soft);                    // the pause menu: only its own sounds are heard
void VolumeTestMusic();                                     // a sound as loud as the player has set it
void VolumeTestEffects();
void VolumeTestVoices();
void SoundOnlyMusic(bool on);                               // the volumes stay as they are, without effects and voices
