#pragma once

#include "types.h"

// Runs of blocks of one size in a single piece of memory. An entry per block comes first, then the blocks. The free
// runs form a list in order of address; only the entry of a run's first block counts.
struct BlockPool {
    enum { kNone = 0xFFFF };

    struct Entry {
        u16 mNext;
        u16 mPrev;
        u16 mCount;         // blocks in this run
        u16 x6_;
    };

    Entry* mEntries;        // the start of the memory
    s32 mBlockSize;
    s32 mBlocksAt;          // where the blocks start in the memory
    u16 mCount;
    u16 mFirstFree;
    u16 mFree;
};
CHECK_SIZEOF(BlockPool, 0x14);
CHECK_SIZEOF(BlockPool::Entry, 8);

BlockPool* BlockPoolInit(BlockPool* pool, u16 count, u32 blockSize, s16 align);     // most likely a constructor
void* BlockPoolAlloc(BlockPool* pool, u16 count);
void BlockPoolFree(BlockPool* pool, void* blocks);
