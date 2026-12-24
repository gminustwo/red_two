#include "Engine/FrameMemory.hpp"

#include "Sdk/OS.hpp"
#include "System/Heap.hpp"
#include "System/Memory.hpp"

FrameMemory* gFrameMemory;

void FrameMemoryInit(u32 size, u32 count) {
    gFrameMemory = static_cast<FrameMemory*>(HeapAlloc(sizeof(FrameMemory), 0));
    MemClear(gFrameMemory, sizeof(FrameMemory));
    gFrameMemory->mCount = count;
    gFrameMemory->mSize = size;
    for (u32 i = 0; i < count; i++) {
        gFrameMemory->mBuffers[i] = static_cast<u8*>(HeapAlloc(size, 0));
        DCInvalidateRange(reinterpret_cast<u32>(gFrameMemory->mBuffers[i]), size);
    }
}

void FrameMemoryClose() {
    for (u32 i = 0; i < gFrameMemory->mCount; i++) HeapFree(gFrameMemory->mBuffers[i]);
    HeapFree(gFrameMemory);
    gFrameMemory = nullptr;
}

void* FrameMemoryTake(u32 size) {
    u8* memory = gFrameMemory->mBuffers[gFrameMemory->mCurrent] + gFrameMemory->mUsed;
    gFrameMemory->mUsed += size;
    if (gFrameMemory->mUsed > gFrameMemory->mSize) return nullptr;
    return memory;
}

void FrameMemoryNext() {
    gFrameMemory->mCurrent = (gFrameMemory->mCurrent + 1) % gFrameMemory->mCount;
    gFrameMemory->mUsed = 0;
}
