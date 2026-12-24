#include "Sdk/Trk.hpp"
#include "Sdk/TrkVectors.hpp"

enum { kEvents = 2, kFirstId = 0x100 };

struct TrkEventQueue {
    u32 mLock;
    s32 mCount;
    s32 mFirst;                     // +0x08
    TrkEvent mEvents[kEvents];
    u32 mNextId;                    // +0x24
};
CHECK_SIZEOF(TrkEventQueue, 0x28);
extern TrkEventQueue gTrkEvents;

s32 TrkInitEvents() {
    TrkInitLock(&gTrkEvents);
    TrkLock(&gTrkEvents);
    gTrkEvents.mCount = 0;
    gTrkEvents.mFirst = 0;
    gTrkEvents.mNextId = kFirstId;
    TrkUnlock(&gTrkEvents);
    return 0;
}

void TrkCopyEvent(TrkEvent* to, const TrkEvent* from) { fn_80003320(to, from, sizeof(TrkEvent)); }

s32 TrkGetEvent(TrkEvent* event) {
    s32 found = 0;
    TrkLock(&gTrkEvents);
    if (gTrkEvents.mCount > 0) {
        TrkCopyEvent(event, &gTrkEvents.mEvents[gTrkEvents.mFirst]);
        gTrkEvents.mCount--;
        gTrkEvents.mFirst++;
        if (gTrkEvents.mFirst == kEvents) gTrkEvents.mFirst = 0;
        found = 1;
    }
    TrkUnlock(&gTrkEvents);
    return found;
}

s32 TrkPostEvent(TrkEvent* event) {
    s32 error = 0;
    TrkLock(&gTrkEvents);
    if (gTrkEvents.mCount == kEvents) {
        error = kTrkQueueFull;
    } else {
        const s32 at = (gTrkEvents.mFirst + gTrkEvents.mCount) % kEvents;
        TrkCopyEvent(&gTrkEvents.mEvents[at], event);
        gTrkEvents.mEvents[at].mId = gTrkEvents.mNextId;
        gTrkEvents.mNextId++;
        if (gTrkEvents.mNextId < kFirstId) gTrkEvents.mNextId = kFirstId;
        gTrkEvents.mCount++;
    }
    TrkUnlock(&gTrkEvents);
    return error;
}

void TrkMakeEvent(TrkEvent* event, u8 kind) {
    event->mKind = kind;
    event->mId = 0;
    event->mBuffer = kTrkNoBuffer;
}

void TrkFreeEvent(TrkEvent* event) { TrkFreeBuffer(event->mBuffer); }
