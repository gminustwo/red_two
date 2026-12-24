#include "Engine/LruList.hpp"

#include "System/Heap.hpp"
#include "System/Memory.hpp"

LruList* LruListInit(LruList* list, u32 size) {
    const u32 bytes = size * sizeof(LruNode);
    list->mNodes = static_cast<LruNode*>(HeapAlloc(bytes, 0));
    MemClear(list->mNodes, bytes);
    list->mSize = size;
    LruListReset(list, list->mSize);
    return list;
}

void LruListReset(LruList* list, u32 count) {
    list->mMost = count;
    list->mCount = 0;
    list->mOldest = nullptr;
    list->mNewest = nullptr;
    MemClear(list->mNodes, list->mSize * sizeof(LruNode));
    for (u32 i = 0; i < count; i++) list->mNodes[i].mIndex = i;
}

void LruListAdd(LruList* list, u32 index) {
    list->mCount++;
    LruNode* const node = &list->mNodes[index];
    if (list->mNewest) list->mNewest->mNewer = node;
    if (!list->mOldest) list->mOldest = node;
    node->mOlder = list->mNewest;
    node->mNewer = nullptr;
    list->mNewest = node;
}

void LruListRemove(LruList* list, u32 index) {
    LruNode* const node = &list->mNodes[index];
    if (node == list->mNewest) list->mNewest = node->mOlder;
    if (node == list->mOldest) list->mOldest = node->mNewer;
    if (node->mNewer) node->mNewer->mOlder = node->mOlder;
    if (node->mOlder) node->mOlder->mNewer = node->mNewer;
    list->mCount--;
}

void LruListTouch(LruList* list, u32 index) {
    if (list->mNewest == &list->mNodes[index]) return;
    LruListRemove(list, index);
    LruListAdd(list, index);
}

u32 LruListOldest(const LruList* list) { return list->mOldest->mIndex; }

u32 LruListCount(const LruList* list) { return list->mCount; }
