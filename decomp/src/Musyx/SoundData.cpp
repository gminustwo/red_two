#include "Musyx/SoundData.hpp"

#include "Musyx/Hardware.hpp"
#include "Musyx/Service.hpp"

enum { kMostDirectories = 128, kMostCurves = 2048, kMostKeymaps = 256, kMostLayers = 256, kMostMacros = 2048,
       kMacroPages = 512, kMostSoundGroups = 128 };
enum { kSampleListEnd = 0xFFFF };

struct DataDirectory {
    SampleEntry* mEntries;
    u32 mSamples;
    u16 mCount;
};
CHECK_SIZEOF(DataDirectory, 12);

struct DataEntry {                  // of a macro, a keymap, a curve
    void* mData;
    u16 mId;
    u16 mRefs;
};
CHECK_SIZEOF(DataEntry, 8);

struct DataLayerEntry {
    void* mData;
    u16 mId;
    u16 mCount;
    u16 mRefs;
};
CHECK_SIZEOF(DataLayerEntry, 12);

struct MacroPage {                  // the macros of 64 numbers
    u16 mCount;
    u16 mFirst;
};

struct SoundTable {                 // the sounds of one group
    u16 mId;
    u16 mCount;
    FXEntry* mSounds;
};
CHECK_SIZEOF(SoundTable, 8);

// In the order of the game's memory; the game's compiler needs them defined here, the test runs have to find the game's.
#ifdef __MWERKS__
#define OWN static
#else
#define OWN extern
#endif

OWN DataDirectory sDirectories[kMostDirectories];
OWN DataEntry sCurves[kMostCurves];
OWN DataEntry sKeymaps[kMostKeymaps];
OWN DataLayerEntry sLayers[kMostLayers];
OWN MacroPage sMacroPages[kMacroPages];
OWN DataEntry sMacros[kMostMacros];
OWN SoundTable sSoundGroups[kMostSoundGroups];
OWN u16 sDirectoryCount;
OWN u16 sCurveCount;
OWN u16 sKeymapCount;
OWN u16 sLayerCount;
OWN u16 sMacroCount;
OWN u16 sSoundGroupCount;

bool DataAddKeymap(u16 id, void* data) {
    fn_80026DD8();
    s32 i;
    for (i = 0; i < sKeymapCount && sKeymaps[i].mId < id; i++) {}
    if (i < sKeymapCount) {
        if (id != sKeymaps[i].mId) {
            if (sKeymapCount < kMostKeymaps) {
                for (s32 j = sKeymapCount - 1; j >= i; j--) sKeymaps[j + 1] = sKeymaps[j];
                sKeymapCount++;
            } else {
                fn_80026DA0();
                return false;
            }
        } else {
            sKeymaps[i].mRefs++;
            fn_80026DA0();
            return false;
        }
    } else if (sKeymapCount < kMostKeymaps) {
        sKeymapCount++;
    } else {
        fn_80026DA0();
        return false;
    }
    sKeymaps[i].mId = id;
    sKeymaps[i].mData = data;
    sKeymaps[i].mRefs = 1;
    fn_80026DA0();
    return true;
}

bool DataRemoveKeymap(u16 id) {
    fn_80026DD8();
    s32 i;
    for (i = 0; i < sKeymapCount && id != sKeymaps[i].mId; i++) {}
    if (i != sKeymapCount && --sKeymaps[i].mRefs == 0) {
        for (s32 j = i + 1; j < sKeymapCount; j++) sKeymaps[j - 1] = sKeymaps[j];
        sKeymapCount--;
        fn_80026DA0();
        return true;
    }
    fn_80026DA0();
    return false;
}

bool DataAddLayer(u16 id, void* data, u16 count) {
    fn_80026DD8();
    s32 i;
    for (i = 0; i < sLayerCount && sLayers[i].mId < id; i++) {}
    if (i < sLayerCount) {
        if (id != sLayers[i].mId) {
            if (sLayerCount < kMostLayers) {
                for (s32 j = sLayerCount - 1; j >= i; j--) sLayers[j + 1] = sLayers[j];
                sLayerCount++;
            } else {
                fn_80026DA0();
                return false;
            }
        } else {
            sLayers[i].mRefs++;
            fn_80026DA0();
            return false;
        }
    } else if (sLayerCount < kMostLayers) {
        sLayerCount++;
    } else {
        fn_80026DA0();
        return false;
    }
    sLayers[i].mId = id;
    sLayers[i].mData = data;
    sLayers[i].mCount = count;
    sLayers[i].mRefs = 1;
    fn_80026DA0();
    return true;
}

bool DataRemoveLayer(u16 id) {
    fn_80026DD8();
    s32 i;
    for (i = 0; i < sLayerCount && id != sLayers[i].mId; i++) {}
    if (i != sLayerCount && --sLayers[i].mRefs == 0) {
        for (s32 j = i + 1; j < sLayerCount; j++) sLayers[j - 1] = sLayers[j];
        sLayerCount--;
        fn_80026DA0();
        return true;
    }
    fn_80026DA0();
    return false;
}

bool DataAddCurve(u16 id, void* data) {
    fn_80026DD8();
    s32 i;
    for (i = 0; i < sCurveCount && sCurves[i].mId < id; i++) {}
    if (i < sCurveCount) {
        if (id != sCurves[i].mId) {
            if (sCurveCount < kMostCurves) {
                for (s32 j = sCurveCount - 1; j >= i; j--) sCurves[j + 1] = sCurves[j];
                sCurveCount++;
            } else {
                fn_80026DA0();
                return false;
            }
        } else {
            fn_80026DA0();
            sCurves[i].mRefs++;
            return false;
        }
    } else if (sCurveCount < kMostCurves) {
        sCurveCount++;
    } else {
        fn_80026DA0();
        return false;
    }
    sCurves[i].mId = id;
    sCurves[i].mData = data;
    sCurves[i].mRefs = 1;
    fn_80026DA0();
    return true;
}

bool DataRemoveCurve(u16 id) {
    fn_80026DD8();
    s32 i;
    for (i = 0; i < sCurveCount && id != sCurves[i].mId; i++) {}
    if (i != sCurveCount && --sCurves[i].mRefs == 0) {
        for (s32 j = i + 1; j < sCurveCount; j++) sCurves[j - 1] = sCurves[j];
        sCurveCount--;
        fn_80026DA0();
        return true;
    }
    fn_80026DA0();
    return false;
}

u32 DataAddDirectory(SampleEntry* entries, u32 samples) {
    s32 i;
    for (i = 0; i < sDirectoryCount && sDirectories[i].mEntries != entries; i++) {}
    if (i == sDirectoryCount) {
        if (sDirectoryCount < kMostDirectories) {
            u16 count = 0;
            for (SampleEntry* entry = entries; entry->mId != kSampleListEnd; entry++) count++;
            fn_80026DD8();
            for (u16 j = 0; j < count; j++) {
                for (i = 0; i < sDirectoryCount; i++) {
                    u16 k;
                    for (k = 0; k < sDirectories[i].mCount; k++) {
                        if (entries[j].mId == sDirectories[i].mEntries[k].mId) goto elsewhere;
                    }
                }
            elsewhere:
                if (i != sDirectoryCount) entries[j].mRefs = SampleEntry::kElsewhere;
                else entries[j].mRefs = 0;
            }
            sDirectories[sDirectoryCount].mEntries = entries;
            sDirectories[sDirectoryCount].mCount = count;
            sDirectories[sDirectoryCount].mSamples = samples;
            sDirectoryCount++;
            fn_80026DA0();
            return true;
        }
        return false;
    }
    return true;
}

bool DataRemoveDirectory(SampleEntry* entries) {
    s32 i;
    for (i = 0; i < sDirectoryCount && sDirectories[i].mEntries != entries; i++) {}
    if (i != sDirectoryCount) {
        fn_80026DD8();
        SampleEntry* entry;
        for (entry = entries; entry->mId != kSampleListEnd; entry++) {
            if (entry->mRefs != SampleEntry::kElsewhere && entry->mRefs != 0) break;
        }
        if (entry->mId == kSampleListEnd) {
            // another directory's entry takes the place of one that was used for both
            for (entry = entries; entry->mId != kSampleListEnd; entry++) {
                if (entry->mRefs != SampleEntry::kElsewhere) {
                    for (s32 j = 0; j < sDirectoryCount; j++) {
                        if (sDirectories[j].mEntries != entries) {
                            s32 k;
                            for (k = 0; k < sDirectories[j].mCount; k++) {
                                if (entry->mId == sDirectories[j].mEntries[k].mId &&
                                    sDirectories[j].mEntries[k].mRefs == SampleEntry::kElsewhere) {
                                    sDirectories[j].mEntries[k].mRefs = 0;
                                    break;
                                }
                            }
                            if (k != sDirectories[j].mCount) break;
                        }
                    }
                }
            }
            for (entry = entries; entry->mId != kSampleListEnd; entry++) entry->mRefs = 0;
            for (s32 j = i + 1; j < sDirectoryCount; j++) sDirectories[j - 1] = sDirectories[j];
            sDirectoryCount--;
            fn_80026DA0();
            return true;
        }
        fn_80026DA0();
    }
    return false;
}

bool DataAddSample(u16 id) {
    SampleEntry* found = nullptr;
    u32 i;
    for (i = 0; i < sDirectoryCount; i++) {
        for (SampleEntry* entry = sDirectories[i].mEntries; entry->mId != kSampleListEnd; entry++) {
            if (entry->mId == id && entry->mRefs != SampleEntry::kElsewhere) {
                found = entry;
                goto done;
            }
        }
    }
done:
    if (found->mRefs == 0) {
        found->mAddress = found->mOffset + sDirectories[i].mSamples;
        SampleHeader* header = &found->mHeader;
        fn_80026038(&header, &found->mAddress);
    }
    found->mRefs++;
    return true;
}

bool DataRemoveSample(u16 id) {
    for (u32 i = 0; i < sDirectoryCount; i++) {
        for (SampleEntry* entry = sDirectories[i].mEntries; entry->mId != kSampleListEnd; entry++) {
            if (entry->mId == id && entry->mRefs != SampleEntry::kElsewhere) {
                entry->mRefs--;
                if (entry->mRefs == 0) fn_800260CC(&entry->mHeader, entry->mAddress);
                return true;
            }
        }
    }
    return false;
}

bool DataAddSounds(u16 group, FXEntry* fx, u16 count) {
    s32 i;
    for (i = 0; i < sSoundGroupCount && group != sSoundGroups[i].mId; i++) {}
    if (i == sSoundGroupCount && sSoundGroupCount < kMostSoundGroups) {
        fn_80026DD8();
        sSoundGroups[sSoundGroupCount].mId = group;
        sSoundGroups[sSoundGroupCount].mCount = count;
        sSoundGroups[sSoundGroupCount].mSounds = fx;
        for (i = 0; i < count; i++, fx++) fx->mVolGroup = kFaderSounds;
        sSoundGroupCount++;
        fn_80026DA0();
        return true;
    }
    return false;
}

bool DataRemoveSounds(u16 group) {
    s32 i;
    for (i = 0; i < sSoundGroupCount && group != sSoundGroups[i].mId; i++) {}
    if (i != sSoundGroupCount) {
        fn_80026DD8();
        for (s32 j = i + 1; j < sSoundGroupCount; j++) sSoundGroups[j - 1] = sSoundGroups[j];
        sSoundGroupCount--;
        fn_80026DA0();
        return true;
    }
    return false;
}

bool DataAddMacro(u16 id, void* data) {
    fn_80026DD8();
    const s32 page = id >> 6;
    s32 at, first, i;
    if (sMacroPages[page].mCount == 0) {
        at = first = sMacroPages[page].mFirst = sMacroCount;
    } else {
        first = sMacroPages[page].mFirst;
        for (i = 0; i < sMacroPages[page].mCount && sMacros[first + i].mId < id; i++) {}
        if (i < sMacroPages[page].mCount) {
            at = first + i;
            if (id == sMacros[at].mId) {
                sMacros[at].mRefs++;
                fn_80026DA0();
                return false;
            }
        } else {
            at = first + i;
        }
    }
    if (sMacroCount < kMostMacros) {
        for (i = 0; i < kMacroPages; i++) {
            if (sMacroPages[i].mFirst > first) sMacroPages[i].mFirst++;
        }
        for (i = sMacroCount - 1; i >= at; i--) sMacros[i + 1] = sMacros[i];
        sMacros[at].mId = id;
        sMacros[at].mData = data;
        sMacros[at].mRefs = 1;
        sMacroPages[page].mCount++;
        sMacroCount++;
        fn_80026DA0();
        return true;
    }
    fn_80026DA0();
    return false;
}

u32 DataRemoveMacro(u16 id) {
    fn_80026DD8();
    const s32 page = id >> 6;
    if (sMacroPages[page].mCount != 0) {
        const s32 first = sMacroPages[page].mFirst;
        s32 i;
        for (i = 0; i < sMacroPages[page].mCount && id != sMacros[first + i].mId; i++) {}
        if (i < sMacroPages[page].mCount) {
            const s32 at = first + i;
            if (--sMacros[at].mRefs == 0) {
                for (i = at + 1; i < sMacroCount; i++) sMacros[i - 1] = sMacros[i];
                for (i = 0; i < kMacroPages; i++) {
                    if (sMacroPages[i].mFirst > first) sMacroPages[i].mFirst--;
                }
                sMacroPages[page].mCount--;
                sMacroCount--;
            }
        }
    }
    fn_80026DA0();
    return 0;
}

static s32 CompareMacros(const void* a, const void* b) {
    return static_cast<const DataEntry*>(a)->mId - static_cast<const DataEntry*>(b)->mId;
}

SynthCommand* DataMacro(u16 id) {
    static s32 sFirst;
    static s32 sPage;
    static DataEntry sKey;
    static DataEntry* sFound;
    sPage = id >> 6;
    if (sMacroPages[sPage].mCount != 0) {
        sFirst = sMacroPages[sPage].mFirst;
        sKey.mId = id;
        if ((sFound = static_cast<DataEntry*>(
            fn_80025134(&sKey, &sMacros[sFirst], sMacroPages[sPage].mCount, sizeof(DataEntry), CompareMacros))) != nullptr) {
        return static_cast<SynthCommand*>(sFound->mData);
    }
    }
    return nullptr;
}

static s32 CompareSamples(const void* a, const void* b) {
    return static_cast<const SampleEntry*>(a)->mId - static_cast<const SampleEntry*>(b)->mId;
}

s32 DataSample(u16 id, SampleInfo* sample) {
    static SampleEntry sKey;
    static SampleEntry* sFound;
    static SampleHeader* sHeader;
    sKey.mId = id;
    for (s32 i = 0; i < sDirectoryCount; i++) {
        if ((sFound = static_cast<SampleEntry*>(
            fn_80025134(&sKey, sDirectories[i].mEntries, sDirectories[i].mCount, sizeof(SampleEntry), CompareSamples))) != nullptr &&
            sFound->mRefs != SampleEntry::kElsewhere) {
            sHeader = &sFound->mHeader;
            sample->mInfo = sHeader->mInfo;
            sample->mAddress = sFound->mAddress;
            sample->mOffset = 0;
            sample->mLoop = sHeader->mLoop;
            sample->mLength = sHeader->mLength & 0xFFFFFF;
            sample->mLoopLength = sHeader->mLoopLength;
            sample->mFormat = sHeader->mLength >> 24;
            if (sFound->mAdpcm) {
                sample->mAdpcm = reinterpret_cast<AdpcmInfo*>(sFound->mAdpcm + u32(sDirectories[i].mEntries));
            }
            return 0;
        }
    }
    return -1;
}

static s32 CompareEntries(const void* a, const void* b) {
    return static_cast<const DataEntry*>(a)->mId - static_cast<const DataEntry*>(b)->mId;
}

void* DataCurve(u16 id) {
    static DataEntry sKey;
    static DataEntry* sFound;
    sKey.mId = id;
    if ((sFound = static_cast<DataEntry*>(fn_80025134(&sKey, sCurves, sCurveCount, sizeof(DataEntry), CompareEntries))) != nullptr) {
        return sFound->mData;
    }
    return nullptr;
}

KeymapEntry* DataKeymap(u16 id) {
    static DataEntry sKey;
    static DataEntry* sFound;
    sKey.mId = id;
    if ((sFound = static_cast<DataEntry*>(fn_80025134(&sKey, sKeymaps, sKeymapCount, sizeof(DataEntry), CompareEntries))) != nullptr) {
        return static_cast<KeymapEntry*>(sFound->mData);
    }
    return nullptr;
}

static s32 CompareLayers(const void* a, const void* b) {
    return static_cast<const DataLayerEntry*>(a)->mId - static_cast<const DataLayerEntry*>(b)->mId;
}

LayerEntry* DataLayer(u16 id, u16* count) {
    static DataLayerEntry sKey;
    static DataLayerEntry* sFound;
    sKey.mId = id;
    if ((sFound = static_cast<DataLayerEntry*>(fn_80025134(&sKey, sLayers, sLayerCount, sizeof(DataLayerEntry), CompareLayers))) != nullptr) {
        *count = sFound->mCount;
        return static_cast<LayerEntry*>(sFound->mData);
    }
    return nullptr;
}

static s32 CompareSounds(const void* a, const void* b) {
    return static_cast<const FXEntry*>(a)->mId - static_cast<const FXEntry*>(b)->mId;
}

FXEntry* DataSound(u16 id) {
    static FXEntry sKey;
    sKey.mId = id;
    for (s32 i = 0; i < sSoundGroupCount; i++) {
        FXEntry* fx = static_cast<FXEntry*>(
            fn_80025134(&sKey, sSoundGroups[i].mSounds, sSoundGroups[i].mCount, sizeof(FXEntry), CompareSounds));
        if (fx) return fx;
    }
    return nullptr;
}

void DataInit(u32 start, u32 size) {
    sDirectoryCount = 0;
    sCurveCount = 0;
    sKeymapCount = 0;
    sLayerCount = 0;
    sSoundGroupCount = 0;
    sMacroCount = 0;
    for (long i = 0; i < kMacroPages; i++) {
        sMacroPages[i].mCount = 0;
        sMacroPages[i].mFirst = 0;
    }
    fn_80026014(start, size);
}
