#include "System/Heap.hpp"

void* MemNewFirst(u32 size) {
    if (gHeap.mReady) {
        gMemNew = MemNewDefault;
        return gMemNew(size);
    }
    if (HeapInit()) {
        gMemNew = MemNewDefault;
        return gMemNew(size);
    }
    return nullptr;
}

void* MemNewDefault(u32 size) { return HeapAlloc(size, 0x30002); }

void* MemNew(u32 size) { return gMemNew(size); }

void MemDelete(void* memory) {
    if (memory) HeapFree(memory);
}

void* MemNewArray(u32 size) { return gMemNew(size); }

void MemDeleteArray(void* memory) {
    if (memory) HeapFree(memory);
}
