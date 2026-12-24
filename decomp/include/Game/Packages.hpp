#pragma once

#include "types.h"

// How the game reads its files. A package is a compressed file with a directory at its end. A thread reads what is asked
// for and unpacks it; the main loop then hands its models and pictures to the renderer. It is dropped as a whole. A
// package can also be read ahead into audio memory, still packed.
//
// Better names, once nobody works on the units that use them: fn_7FD5978C PackagesInit, fn_7FD599E0 PackagesHoldCalls,
// fn_7FD59A84 PackagesUpdate, fn_7FD59D30 FileRead, fn_7FD59D94 PackageLoadTo, fn_7FD5A0B4 PackageLoad, fn_7FD5A0F0
// PackageUnload, fn_7FD5A1EC PackageLoaded, fn_7FD5A27C PackageReadAhead, fn_7FD5A414 PackageDropAhead, fn_7FD5A458
// PackageAheadState, fn_7FD5A4A0 PackageReadNext, fn_7FD5A6D8 PackageGetSize, fn_7FD5A8A4 FindResource, fn_7FD5A93C
// FindResourceAnywhere.

struct ImageHash;

typedef void (*FileLoaded)(void* data, u32 size, u32 user);

// A record of the file "resDir".
struct PackageInfo {
    char mName[0x20];
    u32 mSize;                      // +0x20: unpacked
    u32 mPacked;
    u32 mChecksum;                  // +0x28: an adler32 of the unpacked bytes
};
CHECK_SIZEOF(PackageInfo, 0x2C);

// An entry of a package's directory. Those of a directory follow it; an entry without a name is the last one.
struct PackageEntry {
    enum { kDirectory = 0x80 };

    char mName[0x20];
    u32 mPlace;                     // +0x20: from the package's start
    u32 mSize;
    u32 mFlags;                     // +0x28
    u32 mCount;                     // +0x2C: how many entries further the next one of the same directory is; at most 1: no more
};
CHECK_SIZEOF(PackageEntry, 0x30);

// Something that has to be dropped with the package.
struct PackageItem {
    enum { kModel, kImages };

    s32 mKind;
    union {
        char mModel[0x20];
        u32 mImages;                // an image bank
    };
};
struct Package {
    enum { kMostItems = 64 };

    Package* mNext;
    PackageEntry* mEntries;         // +0x04
    const PackageInfo* mInfo;       // +0x08
    u8* mData;                      // +0x0C
    bool mBorrowed;                 // +0x10: the memory is the caller's
    bool mReading;                  // +0x11
    s32 mCount;                     // +0x14
    char mName[0x20];               // +0x18
    PackageItem mItems[kMostItems]; // +0x38
};
CHECK_SIZEOF(Package, 0x938);

// A package read ahead.
struct PackageAhead {
    enum { kMost = 16 };

    const PackageInfo* mInfo;       // null for a free place
    u8* mData;
    u32 x08_;
    s32 x0c_;
    bool mReading;                  // +0x10
};
CHECK_SIZEOF(PackageAhead, 0x14);

enum PackageFlags {
    kPackageUse = 1,                // hand its models and pictures to the renderer
    kPackageLater = 2,              // don't wait for it
    kPackagePaged = 4,              // may be in paged memory
    kPackageKeepImages = 8          // leave its pictures as they are, see PackageSwapImage
};

// A message to the thread, which sends it back when it is done.
struct PackageJob {
    enum { kPackage, kFile, kReadAhead };

    s32 mKind;
    bool mSilent;                   // +0x04: don't send it back
    bool mKeep;                     // don't free it
    u8 x06_[2];
    char mName[0x80];               // +0x08
    union {
        struct {
            Package* mPackage;
            u32 mFlags;             // PackageFlags
            void (*mLoaded)();
        } mPackage;
        struct {
            u32 mStart;
            u32 mSize;
            void* mData;            // +0x90: null: the thread makes room
            u32 mHeapFlags;
            FileLoaded mLoaded;     // +0x98: called on the thread
            u32 mUser;
        } mFile;
    };
};
CHECK_OFFSETOF(PackageJob, mFile, 0x88);
CHECK_SIZEOF(PackageJob, 0xA0);

// What the thread reads while it has nothing else to do: the packed file that is likely to be wanted next.
struct PackageChunk {
    enum { kSize = 0x20000 };

    PackageChunk* mNext;
    u32 mSize;
    u8 mData[kSize];
};

struct PackageProgress {
    u8 mDone;                       // nothing is left to do
    u32 mBytes;                     // +0x04: still to be read
    u32 mJobs;
    u32 mAhead;                     // +0x0C: bytes in PackageChunks
    f32 mMegabytes;                 // +0x10: mBytes, in units of 2 MB
};
CHECK_SIZEOF(PackageProgress, 0x14);

// For fn_7FD5A4A0: what comes next
enum PackageNext {
    kNextFrontEnd,
    kNextBriefing,
    kNextHangar,
    kNextMission,
    kNextPart
};

void fn_7FD5978C();
bool fn_7FD599E0(bool lock);                                // while it is held, the thread calls nobody back
const u8* fn_7FD59A84();                                    // reads on; the result: whether everything is there
// The data, there once it is loaded; null without alloc, then the thread makes the room. size 0 for all of it
void* fn_7FD59D30(const char* name, u32 start, u32 size, u8 alloc, u32 heapFlags, FileLoaded loaded, u32 user);
void fn_7FD59D94(void* buffer, const char* file, const char* package, u32 flags, void (*loaded)());     // buffer, loaded may be null
void fn_7FD5A0B4(const char* file, const char* package, u32 flags, void (*loaded)());
void fn_7FD5A0F0(const char* package);                      // drops it
bool fn_7FD5A1EC(const char* package);                      // whether it was asked for
bool fn_7FD5A27C(const char* file, const char* package, s32 r5);        // starts reading into ARAM
void fn_7FD5A414(const char* package);                      // drops it from there
s32 fn_7FD5A458(const char* package);                       // 0 not asked for, -1 being read, 1 there
void fn_7FD5A4A0(s32 what);                                 // reads ahead what comes next, a PackageNext
void fn_7FD5A600();                                         // stops that
bool fn_7FD5A6D8(const char* package, u32* packed, u32* size);          // how large it is; both may be null
void* fn_7FD5A8A4(const char* resource, u32* size);         // finds it in what is loaded; size may be null
void* fn_7FD5A93C(const char* resource, u32* size);         // the same, in any directory

void PackageSwapImage(const ImageHash* image, u8* pixels);
void PackagesPrint();                                       // not in this version of the game
void* PackageRead(void* to, const char* name, u32 start, u32 size, u8 alloc, u32 heapFlags, FileLoaded loaded, u32 user);
void PackageAheadLoaded(u8* data, u32 size, PackageAhead* ahead);
PackageAhead* PackageFindAhead(const char* package);
PackageEntry* PackageFindEntry(PackageEntry* entry, const char* path, u8 deep);
void PackageAddImages(Package* package, PackageEntry* entry, const char* directory);
void PackageAddModels(Package* package, PackageEntry* entry, const char* directory);
void PackageDropChunks();
bool PackageTakeChunks(u8* to, u32* size, const char* name);
bool PackageReadChunk();
void PackageReadPackage(PackageJob* job);
void PackageReadFile(PackageJob* job);
void* PackageThread();                      // started as a thread, but it takes nothing
void* InflateAlloc(void* user, u32 count, u32 size);
void InflateFree(void* user, void* memory);
