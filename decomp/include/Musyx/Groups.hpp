#pragma once

#include "Musyx/Sound.hpp"

// The groups of songs or sounds that the game has pushed, and what they share.

struct GroupData {                  // the start of one in the project's data; offsets from the project's start
    enum { kSongs = 0, kSounds = 1 };
    enum { kEnd = 0xFFFFFFFF };     // mNext of the last

    u32 mNext;
    u16 mId;
    u16 mType;
    u32 mMacros;                    // +0x08: lists of numbers of what the group uses
    u32 mSamples;
    u32 mTables;                    // +0x10
    u32 mKeymaps;
    u32 mLayers;                    // +0x18
    u32 mContents;                  // +0x1C: the sounds, or the songs' normal pages
    u32 mDrumPages;                 // +0x20
    u32 mMidiSetups;

    u16 GetId() const { return mId; }
};
CHECK_SIZEOF(GroupData, 0x28);

struct SoundList {
    u16 mCount;
    u16 x02_;
    u8 mSounds[4];                  // +0x04: 10 bytes each
};

struct MidiSetup {
    u16 mSong;                      // 0xFFFF: the end
    u16 x02_;
    u8 mChannels[16][5];
};
CHECK_SIZEOF(MidiSetup, 0x54);

struct LoadedGroup {
    GroupData* mData;
    void* mSamples;                 // the directory
    u8* mProject;
};
CHECK_SIZEOF(LoadedGroup, 0xC);

enum { kMostGroups = 128 };
enum { kListEnd = 0xFFFF, kListRange = 0x8000, kListNumber = 0x3FFF };          // in the lists of numbers
enum { kItemMacro, kItemSample, kItemKeymap, kItemLayer, kItemTable };

extern LoadedGroup gGroups[kMostGroups];
extern s16 gGroupCount;

void GroupsInit();                                             // no groups yet
void GroupItem(u16 id, void* pool, u8 kind, u32 remove);        // adds or removes one item
void GroupAddItems(u16* list, void* pool, u8 kind, u32 remove);
void GroupRemoveItems(u16* list, void* pool, u8 kind, u32 remove);      // the last one first
SeqId GroupPlaySong(u16 group, u16 song, void* data, SeqPlayPara* para, bool fromLibrary, u8 studio);
