#include "Sdk/OSThread.hpp"

void OSUnlockAllMutex(OSThread* thread) {
    while (thread->mHeld.mFirst != nullptr) {
        OSMutex* mutex = thread->mHeld.mFirst;
        OSMutex* next = mutex->mNext;
        if (next == nullptr) thread->mHeld.mLast = nullptr;
        else next->mPrev = nullptr;
        thread->mHeld.mFirst = next;
        mutex->mCount = 0;
        mutex->mOwner = nullptr;
        OSWakeupThread(&mutex->mWaiting);
    }
}
