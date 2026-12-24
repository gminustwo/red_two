#pragma once

#include "types.h"

// Hands out numbers below a fixed count. The numbers in use form a list, the oldest first; the free ones another, taken
// from its first end and given back at its last. One link per number is in the same memory, behind this header.
struct IndexList {
    enum { kNone = 0xFFFF };

    struct Link {
        u16 mPrev;
        u16 mNext;
    };

    Link* mLinks;
    u16 mFirst;             // +0x4: in use
    u16 mLast;              // +0x6
    u16 mFirstFree;         // +0x8
    u16 mLastFree;          // +0xA
    u16 mFree;              // +0xC
    u16 mCount;             // +0xE
};
CHECK_SIZEOF(IndexList, 0x10);

IndexList* IndexListNew(s32 count);
void IndexListDelete(IndexList* list);
u16 IndexListTake(IndexList* list);                     // kNone when all are in use
void IndexListGive(IndexList* list, u16 index);
u16 IndexListFirst(const IndexList* list);
u16 IndexListNext(const IndexList* list, u16 index);
