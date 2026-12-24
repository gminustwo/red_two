#pragma once

#include "System/File.hpp"
#include "System/Thread.hpp"
#include "types.h"

// Resource files: archives with directories. "resource.inf" lists them, each under an alias. The names that begin with
// gsys are the game's own, from its messages. Requests with a callback go to a thread, one after another.

// An entry of an archive. A directory's entries follow it, those of its own directories too.
struct ResourceEntry {
    enum { kPacked = 0x40, kDirectory = 0x80 };             // kPacked is a guess: gsysLoadResource refuses those

    u64 mStart;             // from the start of the archive
    u64 mLength;            // +0x08
    u64 mPackedLength;      // +0x10: -1 if it isn't compressed
    u8 mFlags;              // +0x18
    u8 x19_[3];
    u32 mDirBytes;          // +0x1C: of a directory's entries, itself included
    char mName[0x20];       // +0x20

    bool IsDirectory() const { return (mFlags & kDirectory) != 0; }
};
CHECK_SIZEOF(ResourceEntry, 0x40);

// An archive that is registered.
struct ResourceFile {
    File* mFile;
    u32 mFileSize;          // +0x04
    u32 mDirStart;          // +0x08
    u32 mDirBytes;          // +0x0C
    u32 mNumEntries;        // +0x10
    ResourceEntry* mEntries;    // +0x14
    s32 mUsers;             // +0x18: resources that are loaded from here
    bool mUsed;             // +0x1C
    char mPrefix[0x83];     // +0x1D: in front of every name that is looked for; always empty
};
CHECK_SIZEOF(ResourceFile, 0xA0);

inline ResourceFile* ResourceAnyFile() { return reinterpret_cast<ResourceFile*>(0xFFFFFFFF); }   // look in all of them

// What gsysLoadResource returns.
struct Resource {
    ResourceFile* mFile;
    ResourceEntry* mEntry;
    u32 x08_;               // always 0
    void* mData;            // +0x0C: freed with it, but nothing sets it here
};
CHECK_SIZEOF(Resource, 0x10);

// A record of "resource.inf".
struct ResourceAlias {
    char mName[0x18];
    char mPath[0x28];
};
CHECK_SIZEOF(ResourceAlias, 0x40);

typedef void (*ResourceDone)(u32 result);                   // gets what the direct call would have returned

struct ResourceJob {
    enum Kind { kRegister, kUnregister, kLoad, kUnload, kGetData };

    union {
        char mAlias[0x18];
        ResourceFile* mFile;
        struct {
            ResourceFile* mFile;
            u32 mFlags;
            char mName[0x80];
        } mLoad;
        Resource* mResource;
        struct {
            Resource* mResource;
            void* mTo;
            u64 mStart;
            s32 mLength;
        } mGetData;
    };
    s32 mKind;              // +0x88
    ResourceDone mDone;     // +0x8C
    ResourceJob* mThis;     // +0x90: the message is the address of this pointer
    u32 x94_;
};
CHECK_OFFSETOF(ResourceJob, mKind, 0x88);
CHECK_SIZEOF(ResourceJob, 0x98);

struct ResourceState {
    enum { kNumFiles = 16, kNumJobs = 16 };

    ResourceAlias* mAliases;
    char mRoot[0x40];       // +0x004: the directory of the archives
    Thread* mThread;        // +0x044
    s16 mNumAliases;        // +0x048
    ResourceFile mFiles[kNumFiles];     // +0x04C
    ResourceJob mJobs[kNumJobs];        // +0xA50
    s8 mNextJob;            // +0x13D0
    s8 mBusyJobs;           // +0x13D1
    struct BlockPool* mResources;       // +0x13D4: room for 32
    Mutex* mLock;           // +0x13D8
};
CHECK_OFFSETOF(ResourceState, mFiles, 0x4C);
CHECK_OFFSETOF(ResourceState, mJobs, 0xA50);
CHECK_SIZEOF(ResourceState, 0x13E0);

extern ResourceState gResources;

// A walk over the entries of a directory, without those of its directories.
struct ResourceSearch {
    const char* mName;
    bool mIsDirectory;      // +0x04
    ResourceEntry* mDirectory;          // +0x08
    ResourceFile* mFile;    // +0x0C
    s32 mIndex;             // +0x10
    u32 x14_;               // always 0
};
CHECK_SIZEOF(ResourceSearch, 0x18);

// The work itself
ResourceFile* ResourceRegisterNow(const char* alias);
Resource* _gsysLoadResource(const char* name, u32 flags, ResourceFile* file);       // flag 1: "as ROM", not supported
s32 _gsysGetData(Resource* resource, u64 start, s32 length, void* to);              // -> length or 0
void* ResourceThread(void* argument);
ResourceEntry* __gsysFindResource(ResourceFile* file, const char* name, bool quiet);
ResourceEntry* ResourceFindIn(ResourceFile** file, const char* name, bool quiet);   // sets *file if that is "any"

// For the rest of the game. With a callback they return at once: -1, or 1 for unloading.
bool ResourceInit(const ResourceAlias* aliases, u32 size);  // null: reads "resource.inf"
ResourceFile* gsysRegisterResource(const char* alias, ResourceDone done);
u32 ResourceFindLength(const char* name, void (*found)(u64 length, bool packed), bool packed, ResourceFile* file);
u32 gsysGetResourceLength(const Resource* resource, bool packed);
int ResourceExists(const char* name, ResourceFile* file);   // 0: no, 1: a file, 2: a directory
bool ResourceFindFirst(ResourceSearch* search, const char* directory, ResourceFile* file);
bool ResourceFindNext(ResourceSearch* search);
Resource* gsysLoadResource(const char* name, ResourceDone done, u32 flags, ResourceFile* file);
s32 gsysGetData(Resource* resource, u64 start, s32 length, void* to, ResourceDone done);
s32 gsysUnloadResource(Resource* resource, ResourceDone done);
