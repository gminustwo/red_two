#pragma once

#include "Sdk/DVD.hpp"
#include "System/Thread.hpp"
#include "types.h"

// Files on the disc with C-like calls.
struct File {
    DVDFileInfo mDvd;
    s32 mOffset;            // +0x3C: where the next read starts
    bool mUsed;             // +0x40
};
CHECK_SIZEOF(File, 0x44);

struct FileState {
    enum { kNumFiles = 16, kBufferSize = 0x8000 };

    File mFiles[kNumFiles];
    u8 mFree;               // +0x440: files left
    bool mReady;            // +0x441
    Mutex* mDone;           // +0x444: given back when a read is over
    u8* mBuffer;            // +0x448: for reads the disc can't do in place
    volatile s32 mStatus;   // +0x44C: 0 when the last read went well, else the SDK's drive status
    s32 mResult;            // +0x450: what the SDK told FileReadDone: bytes, or -1 for an error
};
CHECK_OFFSETOF(FileState, mFree, 0x440);
CHECK_SIZEOF(FileState, 0x454);

extern FileState gFiles;

enum { kSeekSet, kSeekCurrent, kSeekEnd };

s32 FileErrorKind(s32 status);                              // drive status -> what to tell the player, 0 for nothing
u32 FileInit();
File* FileOpen(const char* name, const char* mode);         // the mode is ignored
void FileClose(File* file);
s32 FileSize(File* file);
BOOL FileSeek(File* file, s32 offset, s32 from);             // kSeekEnd counts backwards; stays inside the file
void FileReadDone(s32 result, DVDFileInfo* file);
u32 FileReadAligned(void* to, u32 size, File* file);        // `to`, the offset and the size suit the disc; -> size or 0
u32 FileRead(void* to, u32 size, u32 count, File* file);    // -> count or 0
