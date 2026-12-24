#pragma once

#include "types.h"

// The C library's files. Only three exist, the console's: 0 is read, 1 and 2 are written, all through the debugger's cable.
struct CFile;
typedef int (*CFileCall)(u32 handle, u8* data, u32* count, void (*idle)());     // 0 when it worked, else a trouble

enum FileKind { kKindClosed, kKindDisk, kKindConsole, kKindMemory };

struct CFile {
    u32 mHandle;
    u32 mOpenMode : 2;
    u32 mAccess : 3;
    u32 mBuffering : 2;
    u32 mKind : 3;                  // FileKind
    u32 mOrientation : 2;           // 1: bytes, 2: wide characters, once one of them was used
    u32 mBinary : 1;
    u32 : 19;
    u8 mState : 3;                  // 0: the buffer is not in use, 1: for writing
    u8 : 5;
    u8 x09_;                        // the end was reached?
    u8 mError;
    u8 x0B_;
    u8 x0C_[8];
    u32 mPlace;                     // in the file: where the next buffer goes
    u8* mBuffer;
    u32 mBufferSize;
    u8* mAt;                        // in the buffer
    u32 mLeft;                      // bytes from there: free ones when writing
    u32 mPlaceMask;                 // the bits of mPlace that lie in one buffer
    u8 x2C_[4];
    u32 mBufferPlace;               // where in the file the buffer starts
    CFileCall mPosition;            // +0x34: a guess, the console has none
    CFileCall mRead;                // +0x38
    CFileCall mWrite;
    int (*mClose)(u32 handle);
    void (*mIdle)();
};
CHECK_OFFSETOF(CFile, mError, 0xA);
CHECK_OFFSETOF(CFile, mPlace, 0x14);
CHECK_OFFSETOF(CFile, mBufferPlace, 0x30);
CHECK_OFFSETOF(CFile, mRead, 0x38);
CHECK_SIZEOF(CFile, 0x48);

extern CFile gStdFiles[3];             // 80067608

u32 fn_80050D54(const void* data, u32 size, u32 count, CFile* file);    // fwrite
int fn_80050C28(CFile* file, u32* written);                             // writes out what the buffer holds
void fn_80050CF4(CFile* file);                                          // an empty buffer
void fn_80051494();                                                     // does nothing: wide characters aren't written
int fn_80053368(CFile* file, int mode);                                 // fwide

// The console's own calls, in the table of files
int ConsoleRead(u32 handle, u8* data, u32* count, void (*idle)());
int ConsoleWrite(u32 handle, u8* data, u32* count, void (*idle)());
int ConsoleClose(u32 handle);
