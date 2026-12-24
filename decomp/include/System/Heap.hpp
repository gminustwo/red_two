#pragma once

#include "Sdk/OS.hpp"
#include "types.h"

// One of the two heaps: main memory, and the paged memory at 0x7F000000 that VM keeps in audio memory.
struct Heap {
    u8* mStart;
    u8* mEnd;
    u32 x08_;               // always 0
    u32 mSize;
    u32 x10_;               // these two start as mSize and are never read here
    u32 x14_;
    s32 mOSHeap;            // -1: this heap isn't there
};
CHECK_SIZEOF(Heap, 0x1C);

enum {
    kHeapPaged = 0x8,       // try the paged heap first
    kHeapClear = 0x100,     // fill with zeros
    kHeapQuiet = 0x40000,   // the caller copes when there is no memory: don't complain
};

// The 32 bytes in front of what HeapAlloc returns: the SDK's cell, then the game's own notes.
struct HeapBlock {
    HeapBlock* mPrev;
    HeapBlock* mNext;
    s32 mCellSize;
    u32 x0c_;
    u32 mSize;              // as asked for
    u32 mFlags;
    Heap* mHeap;
    u32 x1c_;
};
CHECK_SIZEOF(HeapBlock, 0x20);

const u32 kNoOSHeap = 0xFFFFFFFF;

struct HeapState {
    u8* mArenaLo;
    u8* mArenaHi;
    Heap mMain;
    Heap mPaged;
    OSMessageQueue mLock;   // one message: whoever takes it out may use the heaps
    OSMessage mLockMessage;
    s32 mMainOSHeap;
    u32 mPagedOSHeap;       // -1 without a paged heap
    bool mReady;
};
CHECK_OFFSETOF(HeapState, mPaged, 0x24);
CHECK_OFFSETOF(HeapState, mLock, 0x40);
CHECK_OFFSETOF(HeapState, mReady, 0x6C);

extern HeapState gHeap;

typedef void* (*MemNewFn)(u32 size);
extern MemNewFn gMemNew;                    // what the two forms of new call

void* MemNewFirst(u32 size);                // gMemNew until the heaps are ready
void* MemNewDefault(u32 size);
void* MemNew(u32 size);
void MemDelete(void* memory);
void* MemNewArray(u32 size);
void MemDeleteArray(void* memory);

bool HeapInit();
void* HeapAllocFrom(Heap* heap, u32 size, u32 complain);
void* HeapAllocIn(Heap* heap, u32 size, u32 flags, void* unused);   // the lock must be held
void* HeapAlloc(u32 size, u32 flags);
void HeapFree(void* memory);
u32 HeapSizeOf(const void* memory);                         // rounded up to 32
s32 HeapMainFree();                                         // the bytes left in main memory

inline void HeapLock() { OSReceiveMessage(&gHeap.mLock, nullptr, 1); }
inline void HeapUnlock() { OSSendMessage(&gHeap.mLock, nullptr, 0); }
