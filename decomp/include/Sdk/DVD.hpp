#pragma once

#include "Sdk/OS.hpp"
#include "types.h"

struct DVDFileInfo;
typedef void (*DVDCallback)(s32 result, DVDFileInfo* file);

// The SDK's open file, as far as the game looks into it.
struct DVDFileInfo {
    u8 x00_[0xC];
    s32 mStatus;                    // +0x0C: 0 when the last read is done
    u8 x10_[0x1C];
    u32 mUserData;                  // +0x2C: free for the game; the voices keep the id of the line being read
    u32 mStart;                     // +0x30
    u32 mLength;                    // +0x34
    DVDCallback mCallback;          // +0x38
};
CHECK_SIZEOF(DVDFileInfo, 0x3C);

// What the first 32 bytes of a disc say about it
struct DVDDiskID {
    u8 mGame[4];
    u8 mCompany[2];
    u8 mNumber;                     // +0x06: of the disc
    u8 mVersion;
    u8 mStreaming;                  // +0x08: whether it plays sound straight from the disc
    u8 mStreamBuffer;
    u8 x0a_[0x16];
};
CHECK_SIZEOF(DVDDiskID, 0x20);

// One order for the drive
struct DVDCommandBlock;
typedef void (*DVDCommandCallback)(s32 result, DVDCommandBlock* block);
struct DVDCommandBlock {
    DVDCommandBlock* mNext;         // in the queue of its priority
    DVDCommandBlock* mPrev;
    u32 mCommand;                   // +0x08
    s32 mStatus;                    // +0x0C: 0 when it is done, 1 while it runs, 2 to 11 and -1 are troubles
    u32 mOffset;                    // +0x10
    u32 mLength;
    void* mTo;                      // +0x18
    u32 mPartLength;                // +0x1C: of what the drive does now
    u32 mDoneLength;                // +0x20
    DVDDiskID* mDisk;
    DVDCommandCallback mDone;       // +0x28
    u32 mUserData;
};
CHECK_SIZEOF(DVDCommandBlock, 0x30);

// Orders for the drive: src/Sdk/DVD.cpp (DVDInit: Sdk/OS.hpp). The ones that take a callback return at once.
BOOL fn_8003ACB0(DVDCommandBlock* block, void* to, s32 size, u32 offset, DVDCommandCallback done, s32 priority);    // DVDReadAbsAsyncPrio
BOOL fn_8003AD8C(DVDCommandBlock* block, void* to, s32 size, s32 offset, DVDCommandCallback done);  // for the loader of games
BOOL fn_8003AE5C(DVDCommandBlock* block, DVDDiskID* id, DVDCommandCallback done);       // DVDReadDiskID
void fn_8003AF30();                                         // DVDReset
s32 fn_8003AFC0();                                          // DVDGetDriveStatus
BOOL fn_8003B06C(DVDCommandBlock* block, DVDCommandCallback done);      // DVDCancelAsync
s32 fn_8003B2DC(DVDCommandBlock* block);                    // DVDCancel: waits
DVDDiskID* fn_8003B3AC();                                   // DVDGetCurrentDiskID
BOOL fn_8003B3B4();                                         // whether there is a disc, or none needed
void fn_8003B498(DVDCommandCallback done);                  // gets the drive ready for a restart

// The waiting orders: src/Sdk/DVDQueue.cpp
void DVDQueueClear();
BOOL DVDQueuePush(s32 priority, DVDCommandBlock* block);
DVDCommandBlock* DVDQueuePop();                             // null if none waits
BOOL DVDQueueHasAny();
BOOL DVDQueueRemove(DVDCommandBlock* block);

void DVDStoreError(u32 error);                              // src/Sdk/DVDError.cpp
void DVDLoadFileTable();                                    // src/Sdk/DVDLoader.cpp

// Files by name: src/Sdk/DVDFs.cpp
BOOL fn_80038E10(const char* name, DVDFileInfo* file);      // DVDOpen
BOOL fn_80038ED8(DVDFileInfo* file);                        // DVDClose
s32 fn_8003AF74(DVDFileInfo* file);                         // DVDGetFileInfoStatus: 0 when done
void DVDFsInit();
s32 DVDConvertPathToEntrynum(const char* path);             // -1 if there is no such file
u32 DVDEntryToPath(u32 entry, char* path, u32 size);
BOOL DVDGetCurrentDir(char* path, u32 size);
void DVDFileReadDone(s32 result, DVDCommandBlock* block);
BOOL DVDReadAsyncPrio(DVDFileInfo* file, void* to, s32 size, s32 offset, DVDCallback done, s32 priority);
