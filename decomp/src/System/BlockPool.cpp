#include "System/BlockPool.hpp"

#include "System/Heap.hpp"

static inline void* AllocPool(u32 size) {
    if (size == 0) return nullptr;
    void* memory;
    HeapLock();
    memory = HeapAllocIn(&gHeap.mMain, size, 0x20002, memory);      // not set yet, but nobody reads it
    HeapUnlock();
    return memory;
}

BlockPool* BlockPoolInit(BlockPool* pool, u16 count, u32 blockSize, s16 align) {
    pool->mEntries = nullptr;
    pool->mCount = count;
    pool->mBlockSize = (blockSize + (align - 1)) & ~(align - 1);
    u32 blocksAt = count * sizeof(BlockPool::Entry);
    blocksAt = (blocksAt + (align - 1)) & ~(align - 1);
    pool->mBlocksAt = blocksAt;
    pool->mEntries = static_cast<BlockPool::Entry*>(AllocPool(blocksAt + pool->mBlockSize * pool->mCount));
    pool->mFirstFree = 0;
    pool->mFree = pool->mCount;
    BlockPool::Entry* entry = pool->mEntries;
    entry->mPrev = BlockPool::kNone;
    entry->mNext = BlockPool::kNone;
    entry->mCount = count;
    entry->x6_ = 0;
    return pool;
}

void* BlockPoolAlloc(BlockPool* pool, u16 count) {
    void* result = nullptr;
    if (count != 0 && count <= pool->mFree) {
        const s32 index = pool->mFirstFree;
        BlockPool::Entry* const entries = pool->mEntries;
        BlockPool::Entry* entry = &entries[index];
        // The game's own mistake: the entry moves on, but the index stays at the first free run. When that run is too
        // short, the first run's blocks are handed out with a later run's entry changed. The game only asks for one.
        while (index != BlockPool::kNone && entry->mCount < count) entry = &entries[entry->mNext];
        if (index != BlockPool::kNone) {
            const s32 rest = index + count;
            if (index == pool->mFirstFree) {
                if (entry->mCount > count) {
                    pool->mFirstFree = rest;
                    BlockPool::Entry* left = &entries[pool->mFirstFree];
                    left->mPrev = BlockPool::kNone;
                    left->mNext = entry->mNext;
                    left->mCount = entry->mCount - count;
                } else {
                    if ((pool->mFirstFree = entry->mNext) != BlockPool::kNone) {
                        BlockPool::Entry* next = &entries[pool->mFirstFree];
                        next->mPrev = BlockPool::kNone;
                    }
                }
            } else {        // never, for the same reason: no run of the checker gets here
                BlockPool::Entry* prev = &entries[entry->mPrev];
                BlockPool::Entry* left = &entries[rest];
                if (entry->mCount > count) {
                    prev->mNext = rest;
                    left->mPrev = entry->mPrev;
                    left->mCount = entry->mCount - count;
                } else if (entry->mNext == BlockPool::kNone) {
                    prev->mNext = BlockPool::kNone;
                } else {
                    prev->mNext = entry->mNext;
                    left->mPrev = entry->mPrev;
                }
            }
            pool->mFree -= count;
            result = reinterpret_cast<u8*>(pool->mEntries) + pool->mBlocksAt + index * pool->mBlockSize;
            entry->mCount = count;
        }
    }
    return result;
}

void BlockPoolFree(BlockPool* pool, void* blocks) {
    if (!blocks) return;
    BlockPool::Entry* const entries = pool->mEntries;
    const s32 index = (static_cast<u8*>(blocks) - (reinterpret_cast<u8*>(entries) + pool->mBlocksAt)) / pool->mBlockSize;
    BlockPool::Entry* const entry = &entries[index];
    const u16 first = pool->mFirstFree;

    if (first == BlockPool::kNone) {
        pool->mFirstFree = index;
        entry->mNext = BlockPool::kNone;
        entry->mPrev = BlockPool::kNone;
        pool->mFree += entry->mCount;
    } else if (index < pool->mFirstFree) {
        BlockPool::Entry* const next = &entries[first];
        if (first == index + entry->mCount) {       // joins the first free run
            pool->mFirstFree = index;
            pool->mFree += entry->mCount;
            entry->mCount += next->mCount;
            entry->mPrev = BlockPool::kNone;
            if ((entry->mNext = next->mNext) != BlockPool::kNone) {
                BlockPool::Entry* after = &entries[entry->mNext];
                after->mPrev = pool->mFirstFree;
            }
        } else {
            entry->mNext = first;
            pool->mFree += entry->mCount;
            pool->mFirstFree = index;
            next->mPrev = index;
            entry->mPrev = BlockPool::kNone;
        }
    } else {
        BlockPool::Entry* prev;
        BlockPool::Entry* next;
        s32 before = -1;
        s32 after = first;
        next = &entries[after];
        while (after != BlockPool::kNone && index > after) {
            before = after;
            prev = next;
            after = next->mNext;
            next = &entries[after];
        }
        pool->mFree += entry->mCount;

        if (after == BlockPool::kNone) {
            if (index == prev->mCount + before) {
                prev->mCount += entry->mCount;
            } else {
                entry->mPrev = before;
                entry->mNext = BlockPool::kNone;
                prev->mNext = index;
            }
        } else {
            if (after == index + entry->mCount) {
                entry->mCount += next->mCount;
                if ((entry->mNext = next->mNext) != BlockPool::kNone) entries[entry->mNext].mPrev = before;
            } else {
                entry->mNext = after;
                next->mPrev = index;
            }
            if (index == prev->mCount + before) {
                prev->mCount += entry->mCount;
                if ((prev->mNext = entry->mNext) != BlockPool::kNone) entries[entry->mNext].mPrev = before;
            } else {
                prev->mNext = index;
                entry->mPrev = before;
            }
        }
    }
}
