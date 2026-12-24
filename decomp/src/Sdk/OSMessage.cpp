#include "Sdk/OS.hpp"

void OSInitMessageQueue(OSMessageQueue* queue, OSMessage* messages, s32 capacity) {
    OSInitThreadQueue(&queue->mSenders);
    OSInitThreadQueue(&queue->mReceivers);
    queue->mMessages = messages;
    queue->mCapacity = capacity;
    queue->mFirst = 0;
    queue->mUsed = 0;
}

BOOL OSSendMessage(OSMessageQueue* queue, OSMessage message, s32 block) {
    BOOL wait;
    const BOOL enabled = OSDisableInterrupts();
    wait = block & 1;
    while (queue->mCapacity <= queue->mUsed) {
        if (!wait) {
            OSRestoreInterrupts(enabled);
            return false;
        }
        OSSleepThread(&queue->mSenders);
    }
    const s32 last = (queue->mFirst + queue->mUsed) % queue->mCapacity;
    queue->mMessages[last] = message;
    queue->mUsed++;
    OSWakeupThread(&queue->mReceivers);
    OSRestoreInterrupts(enabled);
    return true;
}

BOOL OSReceiveMessage(OSMessageQueue* queue, OSMessage* message, s32 block) {
    BOOL wait;
    const BOOL enabled = OSDisableInterrupts();
    wait = block & 1;
    while (queue->mUsed == 0) {
        if (!wait) {
            OSRestoreInterrupts(enabled);
            return false;
        }
        OSSleepThread(&queue->mReceivers);
    }
    if (message) *message = queue->mMessages[queue->mFirst];
    queue->mFirst = (queue->mFirst + 1) % queue->mCapacity;
    queue->mUsed--;
    OSWakeupThread(&queue->mSenders);
    OSRestoreInterrupts(enabled);
    return true;
}

BOOL OSJamMessage(OSMessageQueue* queue, OSMessage message, s32 block) {
    BOOL wait;
    const BOOL enabled = OSDisableInterrupts();
    wait = block & 1;
    while (queue->mCapacity <= queue->mUsed) {
        if (!wait) {
            OSRestoreInterrupts(enabled);
            return false;
        }
        OSSleepThread(&queue->mSenders);
    }
    queue->mFirst = (queue->mFirst + queue->mCapacity - 1) % queue->mCapacity;
    queue->mMessages[queue->mFirst] = message;
    queue->mUsed++;
    OSWakeupThread(&queue->mReceivers);
    OSRestoreInterrupts(enabled);
    return true;
}
