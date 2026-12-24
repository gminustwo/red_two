#pragma once

#include "Sdk/TrkState.hpp"

// The debugger's part of the program ("Metrowerks Target Resident Kernel"), 0x80048DC8 up to 0x8004C400. A computer sends it
// requests, it answers; when the program stops, it sends a message of its own. All that is sent goes through three buffers.

enum { kTrkNoBuffer = -1 };

// What the functions return: 0 or one of these
enum {
    kTrkQueueFull = 0x100,
    kTrkNoneFree = 0x300,           // of the buffers
    kTrkFull = 0x301,
    kTrkEnd = 0x302,                // read past the end of a message
    kTrkUnknownRequest = 0x500,
    kTrkBadRange = 0x700,
    kTrkBadRegister = 0x701,
    kTrkFaulted = 0x702,            // an exception while the debugger did it
    kTrkUnsupported = 0x703,
    kTrkNoAnswer = 0x800
};

// The first byte of a message; up to 0x7F they are requests from the other side
enum {
    kTrkReply = 0x80,
    kTrkStopped = 0x90,             // the program did
    kTrkWriteFile = 0xD0,
    kTrkReadFile = 0xD1,
    kTrkNotUnderstood = 0xFF
};

// The second byte of a reply
enum {
    kTrkOk = 0,
    kTrkReplyError = 1,
    kTrkReplyBadSize = 2,
    kTrkReplyFailed = 3,
    kTrkReplyTooLong = 6,
    kTrkReplyUnknown = 0x10,
    kTrkReplyBadParameter = 0x11,
    kTrkReplyUnsupported = 0x12,
    kTrkReplyBadRange = 0x13,
    kTrkReplyBadRegister = 0x14,
    kTrkReplyFaulted = 0x15,
    kTrkReplyNotStopped = 0x16
};

enum { kTrkBuffers = 3, kTrkBufferSize = 0x880, kTrkMaxData = 0x800 };

struct TrkBuffer {
    u32 mLock;
    s32 mUsed;
    u32 mLength;                    // +0x08
    u32 mPosition;
    u8 mData[kTrkBufferSize];       // +0x10
};
CHECK_SIZEOF(TrkBuffer, 0x890);

// TrkEvent::mKind
enum { kTrkNothing, kTrkQuit, kTrkRequest, kTrkBreakpoint, kTrkExceptionStop, kTrkSupport };

extern s32 gTrkBigEndian;           // whether this processor is
extern volatile u8* gTrkInputPending;           // set by the driver

// TrkLoop
void TrkMainLoop();                 // until a request ends it

// TrkEvents
s32 TrkInitEvents();
s32 TrkGetEvent(TrkEvent* event);   // whether there was one
s32 TrkPostEvent(TrkEvent* event);
void TrkMakeEvent(TrkEvent* event, u8 kind);
void TrkFreeEvent(TrkEvent* event);         // gives its buffer back

// TrkInit
s32 TrkInit();
s32 TrkTerminate();
void TrkGreet();

// TrkMessages
s32 TrkSend(TrkBuffer* buffer);
void TrkSetUsed(TrkBuffer* buffer, s32 used);
s32 TrkInitBuffers();
s32 TrkTakeBuffer(s32* id, TrkBuffer** buffer);
TrkBuffer* TrkGetBuffer(s32 id);
void TrkFreeBuffer(s32 id);
void TrkClear(TrkBuffer* buffer, u8 keepData);
s32 TrkSeek(TrkBuffer* buffer, u32 position);
s32 TrkAppend(TrkBuffer* buffer, const void* data, u32 size);
s32 TrkRead(TrkBuffer* buffer, void* data, u32 size);
s32 TrkAppendU16(TrkBuffer* buffer, u16 value);
s32 TrkAppendU32(TrkBuffer* buffer, u32 value);
s32 TrkAppendU64(TrkBuffer* buffer, u64 value);
s32 TrkAppendU8s(TrkBuffer* buffer, const u8* data, s32 count);
s32 TrkAppendU32s(TrkBuffer* buffer, const u32* data, s32 count);
s32 TrkReadU8(TrkBuffer* buffer, u8* out);
s32 TrkReadU16(TrkBuffer* buffer, u16* out);
s32 TrkReadU32(TrkBuffer* buffer, u32* out);
s32 TrkReadU64(TrkBuffer* buffer, u64* out);
s32 TrkReadU8s(TrkBuffer* buffer, u8* out, s32 count);
s32 TrkReadU32s(TrkBuffer* buffer, u32* out, s32 count);

static inline s32 TrkAppendU8(TrkBuffer* buffer, u8 value) {
    if (buffer->mPosition >= kTrkBufferSize) return kTrkFull;
    buffer->mData[buffer->mPosition++] = value;
    buffer->mLength++;
    return 0;
}

// TrkSerial
s32 TrkReceive();                   // the buffer with a message that came in, or kTrkNoBuffer
void TrkPollInput();                // passes on a request if one came in
void TrkPostRequest(s32 buffer);
s32 TrkInitSerial();
s32 TrkEndSerial();
void TrkInitBoard();

// TrkDispatch
s32 TrkInitDispatch();
s32 TrkDispatch(TrkBuffer* buffer); // answers a request

// TrkHandlers
void TrkStartReply(TrkBuffer* buffer, u8 kind, u8 result);
s32 TrkSendReply(TrkBuffer* buffer);        // tries three times
s32 TrkReply(TrkBuffer* buffer, u8 kind, u8 result);

// TrkFiles
s32 TrkAccessFile(u32 file, void* data, u32* size, u8* result, s32 answered, s32 read);    // a file of the other side
s32 TrkAsk(TrkBuffer* buffer, s32* reply, u32 minLength, s32 retries, s32 limited);

// TrkNotify
s32 TrkInitLock(void* lock);        // nothing else runs, so these do nothing
s32 TrkLock(void* lock);
s32 TrkUnlock(void* lock);
s32 TrkNotify(u8 kind);             // tells the other side that the program has stopped

// TrkCache
void TrkFlushCache(void* address, u32 size);        // changed instructions: to memory, out of the instruction cache

// TrkAccess: `read` 1 to look at something of the program, 0 to change it
s32 TrkGetMsr();
void TrkSetMsr(s32 msr);
s32 TrkCheckMemory(u8* start, u32 size, u8 write);
void TrkCopyMemory(void* to, const void* from, s32 size, u32 msrTo, u32 msrFrom);
s32 TrkAccessMemory(void* data, u32 address, u32* size, s32 option, s32 read);
s32 TrkReadInstruction(u32* out, u32 address);
s32 TrkAccessRegisters(u32 first, u32 last, TrkBuffer* buffer, u32* size, s32 read);
s32 TrkAccessFloats(u32 first, u32 last, TrkBuffer* buffer, u32* size, s32 read);
s32 TrkAccessSpecial(u32 first, u32 last, TrkBuffer* buffer, u32* size, s32 read);
s32 TrkAccessPaired(u32 first, u32 last, TrkBuffer* buffer, u32* size, s32 read);
struct TrkVersions {
    u8 mKernelMajor, mKernelMinor;
    u8 mProtocolMajor, mProtocolMinor;
};
struct TrkCpuType {
    u8 mMajor, mMinor;
    u8 mBigEndian;
    u8 mSizes[4];                   // of the registers of each kind
};
s32 TrkGetVersions(TrkVersions* out);
s32 TrkGetSupportMask(u8 out[32]);  // a bit for each request
s32 TrkGetCpuType(TrkCpuType* out);
void TrkInterrupt();                // where every vector goes on: r2 the old address, r3 the vector, r4 the old state
void TrkException();                // the same, once it is clear that the program stops
void TrkStopped();                  // the program has: puts the event for it in the queue
void TrkRunProgram();
s32 TrkOnStopped(TrkEvent* event);
