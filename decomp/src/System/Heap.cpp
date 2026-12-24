#include "System/Heap.hpp"

#include "System/Memory.hpp"
#include "System/Log.hpp"
#include "System/System.hpp"
#include "System/VM.hpp"

HeapState gHeap;

void* HeapAllocFrom(Heap* heap, u32 size, u32 complain) {
    if (heap == &gHeap.mPaged && VMRoom() < size) return nullptr;
    void* memory = OSAllocFromHeap(heap->mOSHeap, size);
    if (!memory && complain) {
        LogPrintf("*** OUT OF MEMORY (size %d, free %d)! ***\n", size, HeapMainFree());
        fn_800074F8(nullptr, 3);
    }
    return memory;
}

static inline void HeapSetup(Heap* heap, u8* start, u8* end, s32 osHeap) {
    heap->mStart = start;
    heap->mEnd = end;
    heap->x08_ = 0;
    heap->mSize = end - start;
    heap->x10_ = heap->x14_ = heap->mSize;
    heap->mOSHeap = osHeap;
}

bool HeapInit() {
    if (!gHeap.mReady) {
        SysMemory config;
        if (SysGetConfig(kSysMemory, &config, sizeof(config)) == sizeof(config)) {
            OSInitMessageQueue(&gHeap.mLock, &gHeap.mLockMessage, 1);
            HeapUnlock();
            VMSetup(config.x08_, config.mAramBase, config.mAramSize, config.mFrameBytes);

            // on a development unit with 48 MB, leave no more than a retail one has
            if (OSGetPhysicalMemSize() > 0x1800000) {
                s32 taken = 0x3000000 - (u32(OSGetArenaHi()) - 0x80000000);
                if (taken < 0) taken = 0;
                OSSetArenaHi(reinterpret_cast<u8*>(0x1800000 - taken + 0x80000000));
            }

            // fill it with noise, so that nothing relies on it being zero
            gHeap.mArenaLo = OSGetArenaLo();
            gHeap.mArenaHi = OSGetArenaHi();
            OSGetTick();
            u32 noise = 0x785A123F;
            for (u32* p = reinterpret_cast<u32*>(gHeap.mArenaLo); p < reinterpret_cast<u32*>(gHeap.mArenaHi); p++) {
                noise *= 0xA8351D63;
                *p = noise;
            }

            u8 *start, *end;
            VMGetRange(&start, &end);
            if (u32(end - start) > 0x2000) {
                start = OSInitAlloc(start, gHeap.mArenaHi, 2);
                gHeap.mPagedOSHeap = OSCreateHeap(start, end);
            } else {
                gHeap.mArenaLo = OSInitAlloc(gHeap.mArenaLo, gHeap.mArenaHi, 1);
                gHeap.mPagedOSHeap = kNoOSHeap;
            }
            OSSetArenaLo(gHeap.mArenaLo);
            gHeap.mArenaLo = reinterpret_cast<u8*>((u32(gHeap.mArenaLo) + 31) & ~31);
            gHeap.mArenaHi = reinterpret_cast<u8*>(u32(gHeap.mArenaHi) & ~31);
            OSSetCurrentHeap(gHeap.mMainOSHeap = OSCreateHeap(gHeap.mArenaLo, gHeap.mArenaHi));
            OSSetArenaLo(gHeap.mArenaHi);

            HeapSetup(&gHeap.mMain, gHeap.mArenaLo, gHeap.mArenaHi, gHeap.mMainOSHeap);
            if (gHeap.mPagedOSHeap != kNoOSHeap) HeapSetup(&gHeap.mPaged, start, end, gHeap.mPagedOSHeap);
            gHeap.mReady = true;
            return true;
        }
    } else {
        return true;
    }
    return false;
}

void* HeapAllocIn(Heap* heap, u32 size, u32 flags, void*) {
    void* memory;
    const u32 rounded = (size + 31) & ~31;
    memory = HeapAllocFrom(heap, size, flags & kHeapQuiet ? 0 : 1);
    if (!memory) return nullptr;
    if (flags & kHeapClear) MemSet(memory, 0, rounded);
    HeapBlock* block = static_cast<HeapBlock*>(memory) - 1;
    block->mSize = size;
    block->mHeap = heap;
    block->mFlags = flags;
    return memory;
}

void* HeapAlloc(u32 size, u32 flags) {
    if (size == 0) return nullptr;
    HeapLock();
    void* memory;
    if (flags & kHeapPaged && gHeap.mPagedOSHeap != kNoOSHeap) {
        if (!(memory = HeapAllocIn(&gHeap.mPaged, size, flags, nullptr)))
            memory = HeapAllocIn(&gHeap.mMain, size, flags, nullptr);
    } else {
        memory = HeapAllocIn(&gHeap.mMain, size, flags, nullptr);
    }
    HeapUnlock();
    return memory;
}

static inline void OSHeapFree(Heap* heap, void* memory) {
    if (memory) OSFreeToHeap(heap->mOSHeap, memory);
}

static inline void FreeBlock(HeapBlock* block) {
    Heap* heap = block->mHeap;
    const u32 size = (block->mSize + 31) & ~31;
    void* memory = block + 1;
    OSHeapFree(heap, memory);
    if (heap == &gHeap.mPaged) VMDiscardRange(memory, size);
}

void HeapFree(void* memory) {
    if (!memory) return;
    HeapBlock* block = static_cast<HeapBlock*>(memory) - 1;
    HeapLock();
    FreeBlock(block);
    HeapUnlock();
}

u32 HeapSizeOf(const void* memory) { return ((static_cast<const HeapBlock*>(memory) - 1)->mSize + 31) & ~31; }

s32 HeapMainFree() { return OSCheckHeap(gHeap.mMainOSHeap); }
