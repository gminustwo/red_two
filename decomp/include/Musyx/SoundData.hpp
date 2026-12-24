#pragma once

#include "Musyx/DspCtrl.hpp"
#include "Musyx/Synth.hpp"
#include "types.h"

// What the pushed groups have brought along, by number: samples, macros, keymaps, layers, curves and sounds. Each of them
// may belong to several groups and counts how many. Macros, keymaps, layers and curves are kept in order for the search.

struct SampleHeader {
    u32 mInfo;                      // the key it was recorded at in the highest byte, its rate below
    u32 mLength;                    // SampleInfo::mFormat in the highest byte, the samples below
    u32 mLoop;                      // where the loop starts
    u32 mLoopLength;
};
CHECK_SIZEOF(SampleHeader, 0x10);

struct SampleEntry {                // of a directory; the last one has the number 0xFFFF
    enum { kElsewhere = 0xFFFF };   // mRefs: another directory has the same sample, that one is used

    u16 mId;
    u16 mRefs;
    u32 mOffset;                    // +0x04: in the group's samples
    u32 mAddress;                   // +0x08: in the sound memory
    SampleHeader mHeader;
    u32 mAdpcm;                     // +0x1C: the coefficients: an offset from the directory, 0: none
};
CHECK_SIZEOF(SampleEntry, 0x20);

struct KeymapEntry {                // one for each of the 128 keys
    u16 mObject;
    s8 mTranspose;                  // +0x02
    u8 mPan;                        // +0x03: 0x80: surround
    s16 mPriority;
    u8 x06_[2];
};
CHECK_SIZEOF(KeymapEntry, 8);

struct LayerEntry {
    u16 mObject;
    u8 mFirstKey;                   // +0x02
    u8 mLastKey;
    s8 mTranspose;                  // +0x04
    u8 mVolume;
    s16 mPriority;                  // +0x06
    u8 mPan;
    u8 x09_[3];
};
CHECK_SIZEOF(LayerEntry, 12);

struct FXEntry {                    // a sound that the game starts by number
    u16 mId;
    u16 mObject;
    u8 mMostVoices;                 // +0x04
    u8 mPriority;
    u8 mVolume;
    u8 mPan;
    u8 mKey;                        // +0x08
    u8 mVolGroup;
};
CHECK_SIZEOF(FXEntry, 10);

// These give true when the item is new; false when it only has one more user, or when there is no room.
bool DataAddKeymap(u16 id, void* data);
bool DataRemoveKeymap(u16 id);                          // true: that was the last user
bool DataAddLayer(u16 id, void* data, u16 count);
bool DataRemoveLayer(u16 id);
bool DataAddCurve(u16 id, void* data);
bool DataRemoveCurve(u16 id);
u32 DataAddDirectory(SampleEntry* entries, u32 samples);   // samples: where they lie, in the sound memory's terms
bool DataRemoveDirectory(SampleEntry* entries);
bool DataAddSample(u16 id);                             // brings it to the sound memory when it is the first use
bool DataRemoveSample(u16 id);
bool DataAddSounds(u16 group, FXEntry* sounds, u16 count);
bool DataRemoveSounds(u16 group);
bool DataAddMacro(u16 id, void* data);
u32 DataRemoveMacro(u16 id);

SynthCommand* DataMacro(u16 id);
s32 DataSample(u16 id, SampleInfo* sample);             // -1: there is none
void* DataCurve(u16 id);
KeymapEntry* DataKeymap(u16 id);
LayerEntry* DataLayer(u16 id, u16* count);
FXEntry* DataSound(u16 id);
void DataInit(u32 start, u32 size);                     // and the sound memory
