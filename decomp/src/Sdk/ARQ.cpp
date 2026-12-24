#include "Sdk/Audio.hpp"

ARQRequest* gArqHigh;
ARQRequest* gArqHighLast;
ARQRequest* gArqLow;
ARQRequest* gArqLowLast;
ARQRequest* gArqHighRuns;
ARQRequest* gArqLowRuns;
ARQCallback gArqHighCallback;
ARQCallback gArqLowCallback;
u32 gArqChunk;                      // bytes copied at once for a request of low priority
BOOL gArqInitialized;

// The type says which of the two addresses is the main memory's
#define COPY(request, bytes)                                                                        \
    if ((request)->mType == ARQRequest::kToSoundMemory) {                                           \
        ARStartDMA((request)->mType, (request)->mSource, (request)->mDest, bytes);                  \
    } else {                                                                                        \
        ARStartDMA((request)->mType, (request)->mDest, (request)->mSource, bytes);                  \
    }

void ARQServeLow() {
    if (gArqLowRuns == nullptr && gArqLow != nullptr) {
        gArqLowRuns = gArqLow;
        gArqLow = gArqLow->mNext;
    }
    if (gArqLowRuns != nullptr) {
        if (gArqLowRuns->mLength <= gArqChunk) {
            COPY(gArqLowRuns, gArqLowRuns->mLength);
            gArqLowCallback = gArqLowRuns->mCallback;
        } else {
            COPY(gArqLowRuns, gArqChunk);
        }
        gArqLowRuns->mLength -= gArqChunk;
        gArqLowRuns->mSource += gArqChunk;
        gArqLowRuns->mDest += gArqChunk;
    }
}

static void ServeHigh() {
    if (gArqHigh != nullptr) {
        COPY(gArqHigh, gArqHigh->mLength);
        gArqHighCallback = gArqHigh->mCallback;
        gArqHighRuns = gArqHigh;
        gArqHigh = gArqHigh->mNext;
    }
}

void ARQNoCallback(ARQRequest* request) {}

void ARQInterrupt() {
    if (gArqHighCallback != nullptr) {
        gArqHighCallback(gArqHighRuns);
        gArqHighRuns = nullptr;
        gArqHighCallback = nullptr;
    } else if (gArqLowCallback != nullptr) {
        gArqLowCallback(gArqLowRuns);
        gArqLowRuns = nullptr;
        gArqLowCallback = nullptr;
    }
    ServeHigh();
    if (gArqHighRuns == nullptr) ARQServeLow();
}

void ARQInit() {
    if (gArqInitialized == true) return;
    gArqHigh = gArqLow = nullptr;
    gArqChunk = 0x1000;
    ARRegisterDMACallback(ARQInterrupt);
    gArqHighRuns = nullptr;
    gArqLowRuns = nullptr;
    gArqHighCallback = nullptr;
    gArqLowCallback = nullptr;
    gArqInitialized = true;
}

void ARQPostRequest(ARQRequest* request, u32 owner, u32 type, u32 priority, u32 source, u32 dest, u32 length,
                    ARQCallback callback) {
    request->mNext = nullptr;
    request->mOwner = owner;
    request->mType = type;
    request->mSource = source;
    request->mDest = dest;
    request->mLength = length;
    if (callback != nullptr) {
        request->mCallback = callback;
    } else {
        request->mCallback = ARQNoCallback;
    }

    const BOOL enabled = OSDisableInterrupts();
    switch (s32(priority)) {
    case ARQRequest::kLow:
        if (gArqLow != nullptr) {
            gArqLowLast->mNext = request;
        } else {
            gArqLow = request;
        }
        gArqLowLast = request;
        break;
    case ARQRequest::kHigh:
        if (gArqHigh != nullptr) {
            gArqHighLast->mNext = request;
        } else {
            gArqHigh = request;
        }
        gArqHighLast = request;
        break;
    }
    if (gArqHighRuns == nullptr && gArqLowRuns == nullptr) {
        ServeHigh();
        if (gArqHighRuns == nullptr) ARQServeLow();
    }
    OSRestoreInterrupts(enabled);
}
