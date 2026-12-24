#include "Sdk/DVD.hpp"

// The orders that wait for the disc drive

struct DVDQueue {                   // a ring; the front of a DVDCommandBlock
    DVDQueue* mNext;
    DVDQueue* mPrev;
};

enum { kPriorities = 4 };
DVDQueue gDvdQueues[kPriorities];   // the first one goes first

void DVDQueueClear() {
    for (s32 i = 0; i < kPriorities; i++) {
        DVDQueue* const queue = &gDvdQueues[i];
        queue->mNext = queue;
        queue->mPrev = queue;
    }
}

BOOL DVDQueuePush(s32 priority, DVDCommandBlock* block) {
    const BOOL enabled = OSDisableInterrupts();
    DVDQueue* const queue = &gDvdQueues[priority];
    DVDQueue* const entry = reinterpret_cast<DVDQueue*>(block);
    queue->mPrev->mNext = entry;
    entry->mPrev = queue->mPrev;
    entry->mNext = queue;
    queue->mPrev = entry;
    OSRestoreInterrupts(enabled);
    return true;
}

static DVDCommandBlock* PopFrom(s32 priority) {
    BOOL enabled;
    DVDQueue* entry;
    DVDQueue* queue;
    enabled = OSDisableInterrupts();
    queue = &gDvdQueues[priority];
    entry = queue->mNext;
    queue->mNext = entry->mNext;
    entry->mNext->mPrev = queue;
    OSRestoreInterrupts(enabled);
    entry->mNext = nullptr;
    entry->mPrev = nullptr;
    return reinterpret_cast<DVDCommandBlock*>(entry);
}

DVDCommandBlock* DVDQueuePop() {
    BOOL enabled;
    s32 i;
    enabled = OSDisableInterrupts();
    for (i = 0; i < kPriorities; i++) {
        if (gDvdQueues[i].mNext != &gDvdQueues[i]) {
            OSRestoreInterrupts(enabled);
            return PopFrom(i);
        }
    }
    OSRestoreInterrupts(enabled);
    return nullptr;
}

BOOL DVDQueueHasAny() {
    const BOOL enabled = OSDisableInterrupts();
    for (s32 i = 0; i < kPriorities; i++) {
        DVDQueue* const queue = &gDvdQueues[i];
        if (queue->mNext != queue) {
            OSRestoreInterrupts(enabled);
            return true;
        }
    }
    OSRestoreInterrupts(enabled);
    return false;
}

BOOL DVDQueueRemove(DVDCommandBlock* block) {
    const BOOL enabled = OSDisableInterrupts();
    DVDCommandBlock* const prev = block->mPrev;
    DVDCommandBlock* const next = block->mNext;
    if (prev == nullptr || next == nullptr) {
        OSRestoreInterrupts(enabled);
        return false;
    }
    prev->mNext = next;
    next->mPrev = prev;
    OSRestoreInterrupts(enabled);
    return true;
}
