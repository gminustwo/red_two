#include "Musyx/Groups.hpp"

#include "Musyx/Emitters.hpp"
#include "Musyx/Hardware.hpp"
#include "Musyx/Seq.hpp"
#include "Musyx/SoundData.hpp"
#include "Musyx/Synth.hpp"
#include "Musyx/Voices.hpp"

// Everything in the project's data that has a number starts with the offset of the next one.
static inline u32 NextOf(const void* item) { return *static_cast<const u32*>(item); }

LoadedGroup gGroups[kMostGroups];
s16 gGroupCount;

void GroupAddItems(u16* list, void* pool, u8 kind, u32 remove) {
    while (*list != kListEnd) {
        if (*list & kListRange) {
            u16 id = *list & kListNumber;
            while (id <= list[1]) {
                GroupItem(id, pool, kind, remove);
                id++;
            }
            list += 2;
        } else {
            GroupItem(*list++, pool, kind, remove);
        }
    }
}

void GroupRemoveItems(u16* list, void* pool, u8 kind, u32 remove) {
    if (*list == kListEnd) return;
    s16 id;
    u16* at = list;
    while (*at != kListEnd) at++;
    at--;
    while (at >= list) {
        if (at != list) {
            if (at[-1] & kListRange) {
                id = *at;
                while (id >= s16(at[-1] & kListNumber)) {
                    GroupItem(id, pool, kind, remove);
                    id--;
                }
                at -= 2;
            } else {
                GroupItem(*at, pool, kind, remove);
                at--;
            }
        } else {
            GroupItem(*at, pool, kind, remove);
            at--;
        }
    }
}

bool sndPushGroup(void* project, u16 group, void* samples, void* directory, void* pool) {
    if (gSndActive && gGroupCount < kMostGroups) {
        GroupData* data = static_cast<GroupData*>(project);
        while (NextOf(data) != GroupData::kEnd) {
            if (data->mId == group) {
                gGroups[gGroupCount].mData = data;
                gGroups[gGroupCount].mProject = static_cast<u8*>(project);
                gGroups[gGroupCount].mSamples = directory;
                u16* list = reinterpret_cast<u16*>(static_cast<u8*>(project) + data->mSamples);
                const u32 address = u32(samples);
                if (DataAddDirectory(static_cast<SampleEntry*>(directory), fn_80025FB4(reinterpret_cast<void*>(address))))
                    GroupAddItems(list, directory, kItemSample, 0);
                GroupAddItems(reinterpret_cast<u16*>(static_cast<u8*>(project) + data->mMacros), pool, kItemMacro, 0);
                GroupAddItems(reinterpret_cast<u16*>(static_cast<u8*>(project) + data->mTables), pool, kItemTable, 0);
                GroupAddItems(reinterpret_cast<u16*>(static_cast<u8*>(project) + data->mKeymaps), pool, kItemKeymap, 0);
                GroupAddItems(reinterpret_cast<u16*>(static_cast<u8*>(project) + data->mLayers), pool, kItemLayer, 0);
                if (data->mType == GroupData::kSounds) {
                    SoundList* sounds = reinterpret_cast<SoundList*>(static_cast<u8*>(project) + data->mContents);
                    DataAddSounds(group, reinterpret_cast<FXEntry*>(sounds->mSounds), sounds->mCount);
                }
                fn_80026150();
                gGroupCount++;
                return true;
            }
            data = reinterpret_cast<GroupData*>(u32(project) + data->mNext);
        }
    }
    return false;
}

bool sndPopGroup() {
    GroupData* data;
    void* directory;
    u8* project;
    data = gGroups[--gGroupCount].mData;
    project = gGroups[gGroupCount].mProject;
    directory = gGroups[gGroupCount].mSamples;
    fn_80026DD8();
    if (data->mType == GroupData::kSounds) {
        SoundList* sounds = reinterpret_cast<SoundList*>(project + data->mContents);
        fn_800222DC(sounds->mSounds, sounds->mCount);
    } else {
        SeqStopGroup(data->mId);
    }
    SynthVoicesKillMacros(reinterpret_cast<u16*>(project + data->mMacros));
    fn_80026DA0();
    GroupRemoveItems(reinterpret_cast<u16*>(project + data->mSamples), nullptr, kItemSample, 1);
    DataRemoveDirectory(static_cast<SampleEntry*>(directory));
    GroupAddItems(reinterpret_cast<u16*>(project + data->mMacros), nullptr, kItemMacro, 1);
    GroupAddItems(reinterpret_cast<u16*>(project + data->mTables), nullptr, kItemTable, 1);
    GroupAddItems(reinterpret_cast<u16*>(project + data->mKeymaps), nullptr, kItemKeymap, 1);
    GroupAddItems(reinterpret_cast<u16*>(project + data->mLayers), nullptr, kItemLayer, 1);
    if (data->mType == GroupData::kSounds) DataRemoveSounds(data->mId);
    return true;
}

SeqId GroupPlaySong(u16 group, u16 song, void* data, SeqPlayPara* para, bool fromLibrary, u8 studio) {
    for (int i = 0; i < gGroupCount; i++) {
        if (group == gGroups[i].mData->GetId()) {
            GroupData* const its = gGroups[i].mData;
            if (its->mType == GroupData::kSongs) {
                u8* const project = gGroups[i].mProject;
                SongPage* pages = reinterpret_cast<SongPage*>(project + its->mContents);
                SongPage* drumPages = reinterpret_cast<SongPage*>(project + its->mDrumPages);
                MidiSetup* setup = reinterpret_cast<MidiSetup*>(project + its->mMidiSetups);
                while (setup->mSong != kListEnd) {
                    if (setup->mSong == song) {
                        SeqId id;
                        if (fromLibrary) {
                            id = SeqStart(pages, drumPages, setup, static_cast<SongData*>(data), para, studio, group);
                        } else {
                            fn_80026DD8();
                            id = SeqStart(pages, drumPages, setup, static_cast<SongData*>(data), para, studio, group);
                            fn_80026DA0();
                        }
                        return id;
                    }
                    setup++;
                }
                return kNoSeq;
            }
            return kNoSeq;
        }
    }
    return kNoSeq;
}

SeqId sndSeqPlayEx(u16 group, u16 song, void* data, SeqPlayPara* para, u8 studio) {
    return GroupPlaySong(group, song, data, para, false, studio);
}
