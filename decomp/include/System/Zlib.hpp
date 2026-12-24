#pragma once

#include "types.h"

// What the game uses of zlib 1.1.3, which starts at 0x7FD5B84C (System/Inflate.cpp and its neighbors; the license is in
// ZlibInflate.hpp). The names of the functions are the library's.

struct ZStream {                    // z_stream
    const u8* mIn;
    u32 mInLeft;                    // +0x04
    u32 mInTotal;
    u8* mOut;                       // +0x0C
    u32 mOutLeft;                   // +0x10
    u32 mOutTotal;
    const char* mMessage;           // +0x18: what went wrong, or null
    void* mState;
    void* (*mAlloc)(void* user, u32 count, u32 size);       // +0x20
    void (*mFree)(void* user, void* memory);
    void* mUser;                    // +0x28: handed to those two
    s32 mDataType;
    u32 mCheck;                     // +0x30: the adler32 of what is unpacked
    u32 mReserved;
};
CHECK_OFFSETOF(ZStream, mAlloc, 0x20);
CHECK_SIZEOF(ZStream, 0x38);

const s32 kZSyncFlush = 2;

u32 adler32(u32 sum, const void* data, u32 size);                       // its start value for no data
s32 inflateEnd(ZStream* stream);
s32 inflateInit_(ZStream* stream, const char* version, s32 size);
s32 inflate(ZStream* stream, s32 flush);                                // 0, 1 at the end, or an error below 0
