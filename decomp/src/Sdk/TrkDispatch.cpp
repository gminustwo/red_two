#include "Sdk/Trk.hpp"

enum { kRequests = 32 };

u32 gTrkRequests;
extern s32 (*gTrkOnRequest[kRequests])(TrkBuffer* buffer);          // src/Sdk/TrkHandlers.cpp has the functions

s32 TrkInitDispatch() {
    gTrkRequests = kRequests;
    return 0;
}

s32 TrkDispatch(TrkBuffer* buffer) {
    s32 error = kTrkUnknownRequest;
    u8 kind;
    TrkSeek(buffer, 0);
    TrkReadU8(buffer, &kind);
    if (kind < gTrkRequests) error = gTrkOnRequest[kind](buffer);
    return error;
}
