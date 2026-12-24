#include "Engine/AnimHandler.hpp"

#include "System/Crc32.hpp"
#include "System/Heap.hpp"
#include "System/Str.hpp"

AnimSets* sAnimSets;                // the last one made; nothing reads it

AnimSets* AnimSetsNew() {
    AnimSets* sets = static_cast<AnimSets*>(HeapAlloc(sizeof(AnimSets), 0x104));
    if (sets) sAnimSets = sets;
    return sets;
}

static inline bool AnySet(const AnimSets* sets) {
    for (s32 i = 0; i < AnimSets::kMax; i++) {
        if (sets->mSets[i]) return true;
    }
    return false;
}

void AnimSetsDelete(AnimSets* sets) {
    if (AnySet(sets)) {
        // Perhaps a warning, taken out of the finished game.
    }
    HeapFree(sets);
}

s32 AnimSetsAdd(AnimSets* sets, const char* name, s32 max) {
    const u32 crc = Crc32(0xFFFFFFFF, name, StrLength(name)) ^ 0xFFFFFFFF;
    s32 i;
    for (s32 n = 0; n < AnimSets::kMax; n++) {
        if (sets->mSets[n] && crc == sets->mSets[n]->mCrc) return -1;
    }
    for (i = 0; i < AnimSets::kMax; i++) {
        if (!sets->mSets[i]) break;
    }
    sets->mSets[i] = static_cast<AnimSet*>(HeapAlloc(max * sizeof(AnimSetEntry) + sizeof(AnimSet), 0x104));
    sets->mSets[i]->mEntries = reinterpret_cast<AnimSetEntry*>(sets->mSets[i] + 1);
    sets->mSets[i]->mCrc = crc;
    sets->mSets[i]->mMax = max;
    sets->mSets[i]->mCount = 0;
    return i;
}

bool AnimSetsRemove(AnimSets* sets, s32 set) {
    if (sets->mSets[set]->mCount == 0) {
        HeapFree(sets->mSets[set]);
        sets->mSets[set] = nullptr;
        return true;
    }
    return false;
}

s32 AnimSetsClear(AnimSets* sets, s32 set) {
    s32 i, count;
    for (i = count = 0; i < sets->mSets[set]->mMax; i++) {
        if (sets->mSets[set]->mEntries[i].mSize) {
            sets->mSets[set]->mCount--;
            count++;
        }
    }
    return count;
}

static inline s32 TakePlace(AnimSet* set) {
    if (set->mCount < set->mMax) {
        s16* next = &set->mNext;
        const AnimSetEntry* entries = set->mEntries;
        s32 i = *next;
        while (entries[i].mSize) i = (i + 1) % set->mMax;
        *next = (i + 1) % set->mMax;
        set->mCount++;
        return i;
    }
    return -1;
}

static inline AnimSetEntry* Entry(AnimSet* set, s32 i) { return &set->mEntries[i]; }

AnimId AnimSetsAddFile(AnimSets* sets, s32 set, const AnimFile* file, u32 size) {
    if (!size) size = HeapSizeOf(file);
    const s32 i = TakePlace(sets->mSets[set]);
    AnimSetEntry* entry = Entry(sets->mSets[set], i);
    entry->mSize = size;
    entry->mFile = file;
    return set << 16 | i;
}

const AnimFile* AnimSetsFind(AnimSets* sets, AnimId id) { return sets->mSets[id >> 16]->mEntries[id & 0xFFFF].mFile; }
