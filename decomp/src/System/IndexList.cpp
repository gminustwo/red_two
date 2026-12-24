#include "System/IndexList.hpp"

#include "System/Heap.hpp"

IndexList* IndexListNew(s32 count) {
    if (count == 0) return nullptr;
    IndexList* list = static_cast<IndexList*>(HeapAlloc(count * sizeof(IndexList::Link) + sizeof(IndexList), 0));
    if (list) {
        list->mLinks = reinterpret_cast<IndexList::Link*>(list + 1);
        int i;
        for (i = 0; i < count; i++) {
            list->mLinks[i].mPrev = i - 1;
            list->mLinks[i].mNext = i + 1;
        }
        list->mFirstFree = 0;
        list->mLastFree = i - 1;
        list->mFirst = list->mLast = IndexList::kNone;
        list->mLinks[i - 1].mNext = IndexList::kNone;
        list->mFree = count;
        list->mCount = count;
    }
    return list;
}

void IndexListDelete(IndexList* list) { HeapFree(list); }

u16 IndexListTake(IndexList* list) {
    if (list->mFirstFree != IndexList::kNone) {
        const u16 index = list->mFirstFree;
        if ((list->mFirstFree = list->mLinks[index].mNext) != IndexList::kNone) {
            list->mLinks[list->mFirstFree].mPrev = IndexList::kNone;
        } else {
            list->mLastFree = IndexList::kNone;
        }
        if (list->mLast != IndexList::kNone) {
            list->mLinks[index].mNext = IndexList::kNone;
            list->mLinks[index].mPrev = list->mLast;
            list->mLinks[list->mLast].mNext = index;
            list->mLast = index;
        } else {
            list->mLast = index;
            list->mFirst = index;
            list->mLinks[index].mNext = IndexList::kNone;
        }
        list->mFree--;
        return index;
    }
    return IndexList::kNone;
}

void IndexListGive(IndexList* list, u16 index) {
    if (list->mLinks[index].mPrev != IndexList::kNone) {
        list->mLinks[list->mLinks[index].mPrev].mNext = list->mLinks[index].mNext;
    } else if (list->mFirst == index) {
        list->mFirst = list->mLinks[index].mNext;
    }
    if (list->mLinks[index].mNext != IndexList::kNone) {
        list->mLinks[list->mLinks[index].mNext].mPrev = list->mLinks[index].mPrev;
    } else if (list->mLast == index) {
        list->mLast = list->mLinks[index].mPrev;
    }
    if (list->mLastFree != IndexList::kNone) {
        list->mLinks[index].mPrev = list->mLastFree;
        list->mLinks[index].mNext = IndexList::kNone;
        list->mLinks[list->mLastFree].mNext = index;
        list->mLastFree = index;
    } else {
        list->mFirstFree = index;
        list->mLastFree = index;
        list->mLinks[index].mNext = IndexList::kNone;
        list->mLinks[index].mPrev = IndexList::kNone;
    }
    list->mFree++;
}

u16 IndexListFirst(const IndexList* list) { return list->mFirst; }

u16 IndexListNext(const IndexList* list, u16 index) {
    if (index == IndexList::kNone) return IndexList::kNone;
    return list->mLinks[index].mNext;
}
