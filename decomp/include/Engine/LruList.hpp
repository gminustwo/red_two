#pragma once

#include "types.h"

// (0x7FD430EC to 0x7FD43433) Numbers in the order of their last use, to find the one that wasn't used for the longest time.

struct LruNode {
    LruNode* mNewer;
    LruNode* mOlder;
    u32 mIndex;
    u32 x0c_;
};
CHECK_SIZEOF(LruNode, 0x10);
struct LruList {
    u32 mCount;
    u32 mMost;                      // +0x04: so many may be used
    u32 mSize;                      // +0x08
    LruNode* mNewest;               // +0x0C
    LruNode* mOldest;
    LruNode* mNodes;                // +0x14
};
CHECK_SIZEOF(LruList, 0x18);
LruList* LruListInit(LruList* list, u32 size);          // the constructor
void LruListReset(LruList* list, u32 count);            // empties it; so many may be used
void LruListAdd(LruList* list, u32 index);              // puts one in, as the newest
void LruListRemove(LruList* list, u32 index);           // takes one out
void LruListTouch(LruList* list, u32 index);            // makes one the newest
u32 LruListOldest(const LruList* list);                 // the oldest one's index
u32 LruListCount(const LruList* list);                  // how many there are
