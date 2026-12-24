#include "Musyx/Aram.hpp"

#include "Sdk/Audio.hpp"
#include "Sdk/OS.hpp"

struct SoundCopy {
    ARQRequest mRequest;
    SoundMemoryCallback mCallback;
    u32 mUser;
};
CHECK_SIZEOF(SoundCopy, 0x28);

struct StreamBuffer {
    StreamBuffer* mNext;
    u32 mAddress;
    u32 mBytes;                         // +0x08
    u32 mRoom;
};
CHECK_SIZEOF(StreamBuffer, 0x10);

enum { kMostCopies = 16, kMostStreamBuffers = 64, kOwner = 0x2A, kZeroBytes = 0x500, kNoBuffer = 0xFF };

// In the order of the game's memory; the game's compiler needs them defined here, the test runs have to find the game's.
#ifdef __MWERKS__
#define OWN static
#else
#define OWN extern
#endif

OWN SoundCopy sCopies[kMostCopies];
OWN StreamBuffer sStreamBuffers[kMostStreamBuffers];

OWN u32 sEnd;                           // of the memory that is the sound system's
OWN u32 sSamplesEnd;
OWN u32 sStreamsStart;
OWN volatile u8 sNextCopy;
OWN volatile u8 sCopiesLeft;
OWN StreamBuffer* sUsed;
OWN StreamBuffer* sFree;                // have a place in the memory already
OWN StreamBuffer* sIdle;

void SoundCopyDone(ARQRequest* request) {
    for (u32 i = 0; i < kMostCopies; i++) {
        if (request == &sCopies[i].mRequest && sCopies[i].mCallback) sCopies[i].mCallback(sCopies[i].mUser);
    }
    sCopiesLeft--;
}

void fn_8002625C(u32 source, u32 dest, u32 bytes, u32 highPriority, SoundMemoryCallback callback, u32 user) {
    while (sCopiesLeft >= kMostCopies) {}
    const BOOL enabled = OSDisableInterrupts();
    sCopies[sNextCopy].mRequest.mOwner = kOwner;
    sCopies[sNextCopy].mRequest.mType = ARQRequest::kToSoundMemory;
    sCopies[sNextCopy].mRequest.mPriority = highPriority ? ARQRequest::kHigh : ARQRequest::kLow;
    sCopies[sNextCopy].mRequest.mSource = source;
    sCopies[sNextCopy].mRequest.mDest = dest;
    sCopies[sNextCopy].mRequest.mLength = bytes;
    sCopies[sNextCopy].mRequest.mCallback = SoundCopyDone;
    sCopies[sNextCopy].mCallback = callback;
    sCopies[sNextCopy].mUser = user;
    ARQPostRequest(&sCopies[sNextCopy].mRequest, sCopies[sNextCopy].mRequest.mOwner, sCopies[sNextCopy].mRequest.mType,
                   sCopies[sNextCopy].mRequest.mPriority, sCopies[sNextCopy].mRequest.mSource,
                   sCopies[sNextCopy].mRequest.mDest, sCopies[sNextCopy].mRequest.mLength,
                   sCopies[sNextCopy].mRequest.mCallback);
    sCopiesLeft++;
    sNextCopy = (sNextCopy + 1) % kMostCopies;
    OSRestoreInterrupts(enabled);
}

void fn_800263F4() {
    while (sCopiesLeft != 0) {}
}

void fn_80026404(u32 bytes) {
    u16* zeros;
    const u32 start = ARGetBaseAddress();
    zeros = static_cast<u16*>(fn_80026E50(kZeroBytes));
    for (u32 i = 0; i < kZeroBytes / 2; i++) zeros[i] = 0;
    DCFlushRange(zeros, kZeroBytes);
    sCopiesLeft = 0;
    sNextCopy = 0;
    fn_8002625C(reinterpret_cast<u32>(zeros), start, kZeroBytes, 0, nullptr, 0);
    while (sCopiesLeft != 0) {}
    fn_80026E78(zeros);
    sEnd = start + bytes;
    if (sEnd > ARGetSize()) sEnd = ARGetSize();
    sSamplesEnd = start + kZeroBytes;
    fn_800266B8();
}

u32 fn_80026618() { return ARGetBaseAddress(); }

u32 fn_80026638(u32 samples, u32 bytes) {
    bytes = (bytes + 31) & ~31;
    DCFlushRange(reinterpret_cast<void*>(samples), bytes);
    fn_8002625C(samples, sSamplesEnd, bytes, 0, nullptr, 0);
    const u32 address = sSamplesEnd;
    sSamplesEnd += bytes;
    return address;
}

void fn_800266A0(u32 samples, u32 bytes) { sSamplesEnd -= (bytes + 31) & ~31; }

void fn_800266B8() {
    u32 i;
    sUsed = nullptr;
    sFree = nullptr;
    sIdle = sStreamBuffers;
    for (i = 1; i < kMostStreamBuffers; i++) sStreamBuffers[i - 1].mNext = &sStreamBuffers[i];
    sStreamBuffers[i - 1].mNext = nullptr;
    sStreamsStart = sEnd;
}

u8 fn_80026780(u32 bytes) {
    bytes = (bytes + 31) & ~31;
    StreamBuffer* b;
    StreamBuffer* prev;
    StreamBuffer* found = nullptr;
    u32 least;
    prev = nullptr;
    least = 0xFFFFFFFF;
    for (b = sFree; b; b = b->mNext) {
        if (b->mRoom == bytes) {
            found = b;
            break;
        }
        if (b->mRoom > bytes && least > b->mRoom) {
            found = b;
            least = b->mRoom;
        }
        prev = b;
    }
    if (!found) {
        if (sIdle && sStreamsStart - bytes >= sSamplesEnd) {
            found = sIdle;
            sIdle = found->mNext;
            found->mRoom = bytes;
            found->mBytes = bytes;
            sStreamsStart -= bytes;
            found->mAddress = sStreamsStart;
            found->mNext = sUsed;
            sUsed = found;
        }
    } else {
        // Unless it fits exactly, prev is the list's last one and not the one before: found then stays among the free ones,
        // the list goes on from it into the used ones, and the free ones behind it are lost. A mistake of the game.
        if (prev) prev->mNext = found->mNext;
        else sFree = found->mNext;
        found->mBytes = bytes;
        found->mNext = sUsed;
        sUsed = found;
    }
    if (!found) return kNoBuffer;
    return found - sStreamBuffers;
}

u32 fn_8002688C(u8 buffer, u32* bytes) {
    if (bytes) *bytes = sStreamBuffers[buffer].mBytes;
    return sStreamBuffers[buffer].mAddress;
}

static inline StreamBuffer* NextOf(const StreamBuffer* buffer) { return buffer->mNext; }

void fn_800268C4(u8 buffer) {
    StreamBuffer* released = &sStreamBuffers[buffer];
    StreamBuffer* prev = nullptr;
    StreamBuffer* next;
    StreamBuffer* b;
    for (b = sUsed; b; b = NextOf(b)) {
        if (b == released) {
            if (prev) prev->mNext = NextOf(released);
            else sUsed = NextOf(released);
            break;
        }
        prev = b;
    }
    if (released->mAddress == sStreamsStart) {
        released->mNext = sIdle;
        sIdle = released;
        u32 lowest = 0xFFFFFFFF;
        for (b = sUsed; b; b = NextOf(b)) {
            if (b->mAddress <= lowest) lowest = b->mAddress;
        }
        for (b = sFree; b; b = next) {
            next = NextOf(b);
            if (b->mAddress < lowest) {
                sFree = next;
                b->mNext = sIdle;
                sIdle = b;
            }
        }
        sStreamsStart = lowest != 0xFFFFFFFF ? lowest : sEnd;
    } else {
        released->mNext = sFree;
        sFree = released;
    }
}
