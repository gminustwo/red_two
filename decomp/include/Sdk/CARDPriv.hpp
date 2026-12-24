#pragma once

#include "Sdk/Audio.hpp"
#include "Sdk/CARD.hpp"
#include "Sdk/OS.hpp"

// Inside the memory card library only

typedef void (*CARDCallback)(s32 slot, s32 result);

enum { kCardSlots = 2, kCardFiles = 127, kCardBlockSize = 0x2000, kCardSystemBlocks = 5 };
enum { kCardUnlocked = 1 };                 // the bus is free again; a result only inside the library
enum { kCardSegment = 0x200, kCardPage = 0x80 };    // bytes of one read and of one write

// The card's five system blocks, all copied into the work area: what it is, the directory twice and the map of blocks twice.
struct CARDIdBlock {
    u8 mSerial[32];         // the unlocked card's number under a cover made from the time, the time at +0x0C, settings
    u16 mDevice;            // +0x20
    u16 mSize;              // megabits
    u16 mEncoding;          // +0x24
    u8 x26_[0x1D6];
    u16 mSum;               // +0x1FC
    u16 mSumOfInverse;
};
CHECK_SIZEOF(CARDIdBlock, 0x200);

struct CARDDirEntry {
    u8 mGameName[4];        // 0xFF in the first: no file
    u8 mCompany[2];
    u8 x06_;
    u8 mBannerFormat;
    u8 mFileName[32];       // +0x08
    u32 mTime;              // +0x28
    u32 mIconAt;
    u16 mIconFormat;        // +0x30
    u16 mIconSpeed;
    u8 mPermission;         // +0x34: 4 for a file that all games may read
    u8 mCopies;             // +0x35
    u16 mStartBlock;
    u16 mBlocks;            // +0x38
    u8 x3a_[2];
    u32 mCommentAt;         // +0x3C
};
CHECK_OFFSETOF(CARDDirEntry, mStartBlock, 0x36);
CHECK_SIZEOF(CARDDirEntry, 0x40);

struct CARDDirEnd {         // in the place of a 128th file
    u8 x00_[0x3A];
    s16 mVersion;           // +0x3A: the copy with the higher one is newer
    u16 mSum;
    u16 mSumOfInverse;
};
CHECK_SIZEOF(CARDDirEnd, 0x40);

// The map of blocks: 16 bits for each, the number of the file's next block, 0xFFFF for its last. The system blocks' hold:
enum { kFatSum, kFatSumOfInverse, kFatVersion, kFatFree, kFatLast };
enum { kFatEmpty = 0, kFatEnd = 0xFFFF };

struct CARDControl {
    BOOL mMounted;
    s32 mResult;            // +0x04: kCardBusy while something is done
    u16 mSize;              // megabits
    s32 mSectorSize;        // +0x0C
    u16 mBlocks;            // +0x10
    s32 mLatency;           // +0x14: bytes to send before a read answers
    u8 mId[12];             // +0x18
    s32 mStep;              // +0x24: of mounting or formatting
    u32 mScramble;          // +0x28: state of the cover over what the card says before it is unlocked
    u32 x2c_;
    DSPTask mTask;          // +0x30: the sound processor works out the answer to the card
    u8* mWorkArea;          // +0x80: five blocks
    CARDDirEntry* mDir;     // the good copies
    u16* mFat;              // +0x88
    OSThreadQueue mWaiting; // +0x8C
    u8 mCommand[9];         // +0x94
    s32 mCommandLength;     // +0xA0
    u32 mDmaType;
    s32 mRetries;           // +0xA8
    s32 mRepeat;            // +0xAC: segments or pages left
    u32 mAddress;           // +0xB0: on the card
    u8* mBuffer;
    s32 mTransferred;       // +0xB8
    u16 mFreeEntry;         // +0xBC
    u16 mStartBlock;
    CARDFileInfo* mFile;    // +0xC0
    CARDCallback mOnDetach; // +0xC4: the game's
    CARDCallback mOnTransfer;       // +0xC8
    CARDCallback mOnExi;    // +0xCC: the card is done with erasing or writing
    CARDCallback mOnApi;    // +0xD0
    CARDCallback mOnBlocks; // +0xD4: all of a CARDReadBlocks or CARDWriteBlocks
    CARDCallback mOnErase;  // +0xD8
    CARDCallback mOnUnlock; // +0xDC: the bus is free
    OSAlarm mAlarm;         // +0xE0: the card takes too long
};
CHECK_OFFSETOF(CARDControl, mTask, 0x30);
CHECK_OFFSETOF(CARDControl, mCommand, 0x94);
CHECK_OFFSETOF(CARDControl, mFile, 0xC0);
CHECK_OFFSETOF(CARDControl, mAlarm, 0xE0);
CHECK_SIZEOF(CARDControl, 0x108);
extern CARDControl gCards[kCardSlots];

struct CARDDiskId {         // the start of a disc: whose files a game may open
    u8 mGameName[4];
    u8 mCompany[2];
    u8 x06_[0x1A];
};
CHECK_SIZEOF(CARDDiskId, 0x20);
extern CARDDiskId gCardAnyDisk;             // with this one it may open all of them
extern const CARDDiskId* gCardDisk;

// CARDBios
void CARDDefaultCallback(s32 slot, s32 result);             // does nothing
void CARDSyncCallback(s32 slot, s32 result);                // wakes the thread in CARDSync
void CARDPulledOut(s32 slot, OSContext* context);
void CARDExiInterrupt(s32 slot, OSContext* context);
void CARDBusFree(s32 slot, OSContext* context);
s32 CARDReadId(s32 slot, u32* id);
s32 CARDEnableInterrupt(s32 slot, BOOL on);
s32 CARDReadStatus(s32 slot, u8* status);
s32 CARDClearStatus(s32 slot);
s32 CARDReadSegment(s32 slot, CARDCallback done);
s32 CARDWritePage(s32 slot, CARDCallback done);
s32 CARDEraseSector(s32 slot, u32 address, CARDCallback done);
void CARDSetDisk(const CARDDiskId* disk);                   // null for gCardAnyDisk
s32 CARDGetControl(s32 slot, CARDControl** out);            // takes the card for one job; kCardReady if it is free
s32 CARDPutControl(CARDControl* card, s32 result);          // gives it back, returns the result
s32 CARDSync(s32 slot);                                     // waits for the result

// CARDUnlock
s32 CARDUnlock(s32 slot, u8* id);

// CARDRdwr
s32 CARDReadBlocks(s32 slot, u32 address, s32 size, void* to, CARDCallback done);
s32 CARDWriteBlocks(s32 slot, u32 address, s32 size, void* from, CARDCallback done);

// CARDBlock
u16* CARDGetFat(CARDControl* card);
s32 CARDAllocBlocks(s32 slot, u32 count, CARDCallback done);            // the first one: mStartBlock
s32 CARDFreeChain(s32 slot, u16 block, CARDCallback done);
s32 CARDUpdateFat(s32 slot, u16* fat, CARDCallback done);

// CARDDir
CARDDirEntry* CARDGetDir(CARDControl* card);
s32 CARDUpdateDir(s32 slot, CARDCallback done);

// CARDCheck
void CARDCheckSum(void* data, s32 size, u16* sum, u16* sumOfInverse);
s32 CARDVerify(CARDControl* card);
s32 CARDCheckAsync(s32 slot, s32* transferred, CARDCallback done);

// CARDMount
void CARDMountCallback(s32 slot, s32 result);
s32 CARDMountAsync(s32 slot, void* workArea, CARDCallback detached, CARDCallback done);
void CARDDoUnmount(s32 slot, s32 result);

// CARDFormat
s32 CARDFormatAsync(s32 slot, CARDCallback done);

// CARDOpen
BOOL CARDIsNamed(const CARDDirEntry* entry, const char* name);
s32 CARDMayWrite(const CARDDirEntry* entry);                // kCardReady, kCardNoFile or kCardNoPermission
s32 CARDMayRead(const CARDDirEntry* entry);                 // the same, for a file open to all games
s32 CARDFindFile(CARDControl* card, const char* name, s32* number);
BOOL fn_800470B8(const CARDControl* card, s32 number);      // __CARDIsOpened: never

// CARDCreate
s32 CARDCreateAsync(s32 slot, const char* name, u32 size, CARDFileInfo* file, CARDCallback done);

// CARDRead
s32 CARDSeek(CARDFileInfo* file, s32 length, s32 offset, CARDControl** out);        // to a place in the file; takes the card
s32 CARDReadAsync(CARDFileInfo* file, void* to, s32 length, s32 offset, CARDCallback done);

// CARDWrite
s32 CARDWriteAsync(CARDFileInfo* file, const void* from, s32 length, s32 offset, CARDCallback done);

// CARDDelete
s32 CARDDeleteAsync(s32 slot, const char* name, CARDCallback done);

// CARDStat
void CARDFindIcons(const CARDDirEntry* entry, CARDStat* stat);      // where the banner, the icons and the data are in the file
s32 CARDSetStatusAsync(s32 slot, s32 number, const CARDStat* stat, CARDCallback done);
