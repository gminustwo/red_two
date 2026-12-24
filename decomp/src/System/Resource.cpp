#include "System/Resource.hpp"

#include "Sdk/Printf.hpp"
#include "System/BlockPool.hpp"
#include "System/Heap.hpp"
#include "System/Memory.hpp"
#include "System/Str.hpp"
#include "System/Log.hpp"
#include "System/System.hpp"

ResourceState gResources;

// Most functions copy the archive or resource they get to a variable first. The game most likely handed them around as
// numbers ("ID" in its messages) and turned those into pointers there.

// The next job, or -1 if all are waiting for the thread.
static inline s8 TakeJob() {
    if (gResources.mBusyJobs < ResourceState::kNumJobs) {
        const s8 job = gResources.mNextJob;
        gResources.mNextJob = (gResources.mNextJob + 1) % ResourceState::kNumJobs;
        gResources.mBusyJobs++;
        return job;
    }
    return -1;
}

static inline ResourceJob** NextJob() {
    void* message = ThreadReceive();
    return static_cast<ResourceJob**>(message);
}

static inline void JobDone() {
    MutexLock(gResources.mLock);
    gResources.mBusyJobs--;
    MutexUnlock(gResources.mLock);
}

static inline BOOL _gsysUnregisterResource(ResourceFile* file) {
    if (file->mUsers == 0) {
        HeapFree(file->mEntries);
        FileClose(file->mFile);
        file->mUsed = false;
        MemSet(file, 0, sizeof(*file));
        file->mFile = nullptr;
        return 1;
    }
    LogPrintf("_gsysUnregisterResource(): Can't unregister, still open resources in this file!\n");
    return 0;
}

static inline void Unload(Resource* handle) {
    Resource* resource = handle;
    if (resource->mData) HeapFree(resource->mData);
    resource->mFile->mUsers--;
    MemSet(resource, 0, sizeof(*resource));
    BlockPoolFree(gResources.mResources, resource);
}

ResourceFile* ResourceRegisterNow(const char* alias) {
    for (int i = 0; i < gResources.mNumAliases; i++) {
        if (StrCompareNoCase(gResources.mAliases[i].mName, alias) == 0) {
            for (int k = 0; k < ResourceState::kNumFiles; k++) {
                ResourceFile* file = &gResources.mFiles[k];
                if (!file->mUsed) {
                    char path[0x40];
                    fn_80051498(path, "%s/%s", gResources.mRoot, gResources.mAliases[i].mPath);
                    file->mPrefix[0] = 0;
                    if ((file->mFile = FileOpen(path, "rb")) != nullptr &&
                        (file->mFileSize = FileSize(file->mFile)) != 0xFFFFFFFF) {
                        u64 start, bytes;
                        if (FileRead(&start, sizeof(start), 1, file->mFile) == 1 &&
                            FileRead(&bytes, sizeof(bytes), 1, file->mFile) == 1) {
                            file->mUsers = 0;
                            file->mDirStart = start;
                            file->mDirBytes = bytes;
                            file->mNumEntries = file->mDirBytes / sizeof(ResourceEntry);
                            if (FileSeek(file->mFile, start, kSeekSet)) {
                                file->mEntries = static_cast<ResourceEntry*>(HeapAlloc(file->mDirBytes, 0x30002));
                                if (file->mDirBytes == FileRead(file->mEntries, 1, file->mDirBytes, file->mFile)) {
                                    file->mUsed = true;
                                    return file;
                                }
                                HeapFree(file->mEntries);
                                FileClose(file->mFile);
                            } else {
                                FileClose(file->mFile);
                            }
                        } else {
                            FileClose(file->mFile);
                        }
                    }
                    break;
                }
            }
            break;
        }
    }
    return nullptr;
}

Resource* _gsysLoadResource(const char* name, u32 flags, ResourceFile* from) {
    ResourceFile* file = from;
    ResourceEntry* entry = ResourceFindIn(&file, name, true);
    if (entry) {
        Resource* resource = static_cast<Resource*>(BlockPoolAlloc(gResources.mResources, 1));
        if (resource) {
            if (!(entry->mFlags & ResourceEntry::kPacked) && !(flags & 1)) {
                resource->mFile = file;
                resource->mFile->mUsers++;
                resource->mEntry = entry;
                resource->x08_ = 0;
                resource->mData = nullptr;
                return resource;
            }
            LogPrintf("_gsysLoadResource(): Load resource 'as ROM' not yet supported!\n");
        } else {
            LogPrintf("_gsysLoadResource: Could not obtain a resource handle. Maximum open?\n");
        }
    } else {
        LogPrintf("_gsysLoadResource(): Specified resource \"%s\" not found in registered resource(s)!\n", name);
    }
    return nullptr;
}

s32 _gsysGetData(Resource* handle, u64 start, s32 length, void* to) {
    Resource* resource = handle;
    const ResourceEntry* entry = resource->mEntry;
    if (entry->mPackedLength == ~0ull) {
        if (start + length <= entry->mLength) {
            File* file = resource->mFile->mFile;
            const s32 at = entry->mStart + start;
            if (FileSeek(file, at, kSeekSet)) {
                const s32 done = FileRead(to, 1, length, resource->mFile->mFile);
                if (done == length) return done;
                LogPrintf("_gsysGetData(): Error reading from resource file!\n");
            } else {
                LogPrintf("_gsysGetData(): Resource seek failed!\n");
            }
        } else {
            LogPrintf("_gsysGetData(): Specified offset+length exceed length of resource!\n");
        }
    } else {
        LogPrintf("_gsysGetData(): Handling of compressed resources not yet implemented!\n");
    }
    return 0;
}

void* ResourceThread(void*) {
    gResources.mThread = ThreadCurrent();
    MutexUnlock(static_cast<Mutex*>(ThreadArgument()));     // tells ResourceInit that the thread runs
    for (;;) {
        ResourceJob** message = NextJob();
        if (!message) continue;
        ResourceJob* job = *message;
        switch (job->mKind) {
        case ResourceJob::kRegister: {
            const u32 result = reinterpret_cast<u32>(ResourceRegisterNow(job->mAlias));
            if ((*message)->mDone) (*message)->mDone(result);
            JobDone();
            break;
        }
        case ResourceJob::kLoad: {
            const u32 result =
                reinterpret_cast<u32>(_gsysLoadResource(job->mLoad.mName, job->mLoad.mFlags, job->mLoad.mFile));
            if ((*message)->mDone) (*message)->mDone(result);
            JobDone();
            break;
        }
        case ResourceJob::kGetData: {
            const u32 result = _gsysGetData(job->mGetData.mResource, job->mGetData.mStart, job->mGetData.mLength,
                                            job->mGetData.mTo);
            if ((*message)->mDone) (*message)->mDone(result);
            JobDone();
            break;
        }
        case ResourceJob::kUnload:
            Unload(job->mResource);
            if ((*message)->mDone) (*message)->mDone(1);
            JobDone();
            break;
        case ResourceJob::kUnregister: {
            const u32 result = _gsysUnregisterResource(job->mFile);
            if ((*message)->mDone) (*message)->mDone(result);
            JobDone();
            break;
        }
        }
    }
}

static inline bool StartThread() {
    Mutex* ready;
    bool started = false;
    ready = MutexCreate(true);
    Thread* thread = ThreadCreate(8, 0x4000, 10, ResourceThread);
    if (thread && ThreadStart(thread, ready)) {
        MutexLock(ready);
        started = true;
    }
    MutexDelete(ready);
    return started;
}

// The pool as `new` makes it: BlockPoolInit is its constructor.
struct NewBlockPool : BlockPool {
#ifdef __MWERKS__
    NewBlockPool(u16 count, u32 blockSize, s16 align);
    static void* operator new(unsigned long size);
#else
    NewBlockPool(u16 count, u32 blockSize, s16 align) { BlockPoolInit(this, count, blockSize, align); }
    static void* operator new(unsigned long size) noexcept { return MemNew(size); }
#endif
};

static inline BlockPool* NewResourcePool() { return new NewBlockPool(32, sizeof(Resource), 4); }

bool ResourceInit(const ResourceAlias* aliases, u32 size) {
    MemSet(&gResources, 0, sizeof(gResources));
    for (long i = 0; i < ResourceState::kNumFiles; i++) gResources.mFiles[i].mFile = nullptr;
    FileInit();

    const char* root;
    char path[0x40];
    SysGetConfig(kSysResources, &root, sizeof(root));
    StrCopy(gResources.mRoot, root);
    gResources.mLock = MutexCreate(true);
    fn_80051498(path, "%s/%s", gResources.mRoot, "resource.inf");
    if (!aliases) {
        File* file = FileOpen(path, "rb");
        if (!file) return false;
        size = FileSize(file);
        gResources.mAliases = static_cast<ResourceAlias*>(HeapAlloc(size, 0x30002));
        FileRead(gResources.mAliases, 1, size, file);
        FileClose(file);
    } else {
        gResources.mAliases = static_cast<ResourceAlias*>(HeapAlloc(size, 0x30002));
        MemCopy(gResources.mAliases, aliases, size);
    }
    gResources.mNumAliases = size / sizeof(ResourceAlias);

    if (!(gResources.mResources = NewResourcePool())) return false;
    if (!StartThread()) return false;
    MutexUnlock(gResources.mLock);
    return true;
}

ResourceFile* gsysRegisterResource(const char* alias, ResourceDone done) {
    if (StrLength(alias) > 0x18) {
        LogPrintf("gsysRegisterResource(): Resource alias name \"%s\" exceeds permissable length!\n", alias);
        return nullptr;
    }
    MutexLock(gResources.mLock);
    if (done) {
        const int index = TakeJob();
        if (index != -1) {
            ResourceJob* job = &gResources.mJobs[index];
            job->mKind = ResourceJob::kRegister;
            StrCopyN(job->mAlias, alias, sizeof(job->mAlias));
            job->mDone = done;
            job->mThis = job;
            ThreadSend(gResources.mThread, &job->mThis, 0);
            MutexUnlock(gResources.mLock);
            return ResourceAnyFile();
        }
        MutexUnlock(gResources.mLock);
        return nullptr;
    }
    ResourceFile* file = ResourceRegisterNow(alias);
    MutexUnlock(gResources.mLock);
    return file;
}

static inline bool IsFile(const ResourceFile* file) {
    for (int i = 0; i < ResourceState::kNumFiles; i++)
        if (&gResources.mFiles[i] == file) return true;
    return false;
}

ResourceEntry* __gsysFindResource(ResourceFile* file, const char* name, bool quiet) {
    if (!IsFile(file)) {
        LogPrintf("__gsysFindResource(): Illegal resource id!\n");
        return nullptr;
    }
    if (!file->mUsed) {
        LogPrintf("__gsysFindResource(): Specified resource is not in use!\n");
        return nullptr;
    }

    const char* rest;
    s32 length;
    ResourceEntry* entry;
    s32 left;
    const char* slash;
    s32 next;
    const char* start;
    char path[0x200];
    char part[0x21];
    StrCopy(path, file->mPrefix);
    StrAppend(path, name);
    StrAppend(path, "/");
    if (path[0] == '/') {
        LogPrintf("__gsysFindResource(): Resource name may not begin with a slash ('/')!\n");
        return nullptr;
    }

    start = path;
    entry = file->mEntries;
    left = file->mNumEntries;
    slash = StrFindChar(start, '/');
    if ((length = slash - start) >= 0x20) {
        LogPrintf("__gsysFindResource(): Resource name exceeds permissable length (\"%s\")!\n", start);
        return nullptr;
    }
    StrCopyN(part, start, length);
    part[length] = 0;
    rest = slash + 1;
    do {
        if (StrCompareNoCaseN(part, entry->mName, sizeof(entry->mName)) != 0) {
            if (entry->mFlags & ResourceEntry::kDirectory) {
                const u32 count = entry->mDirBytes / sizeof(ResourceEntry);
                entry += count;
                left -= count;
            } else {
                entry++;
                left--;
            }
        } else if (entry->mFlags & ResourceEntry::kDirectory) {
            if (*rest == 0) return entry;
            left = entry->mDirBytes / sizeof(ResourceEntry);
            slash = StrFindChar(rest, '/');
            if (!slash) {
                if (!quiet) LogPrintf("__gsysFindResource(): Resource \"%s\" not found!\n", path);
                return nullptr;
            }
            if ((next = slash - rest) >= 0x20) {
                LogPrintf("__gsysFindResource(): Resource name exceeds permissable length (\"%s\")!\n", path);
                return nullptr;
            }
            StrCopyN(part, rest, next);
            part[next] = 0;
            rest = slash + 1;
            entry++;
            left--;
        } else {
            return entry;
        }
    } while (left > 0);
    if (!quiet) LogPrintf("__gsysFindResource(): Resource \"%s\" not found!\n", path);
    return nullptr;
}

ResourceEntry* ResourceFindIn(ResourceFile** file, const char* name, bool quiet) {
    if (*file == ResourceAnyFile()) {
        ResourceFile* one;
        for (u32 i = 0; i < ResourceState::kNumFiles; i++) {
            one = &gResources.mFiles[i];
            if (one->mUsed) {
                ResourceEntry* entry = __gsysFindResource(one, name, quiet);
                if (entry) {
                    *file = one;
                    return entry;
                }
            }
        }
        return nullptr;
    }
    return __gsysFindResource(*file, name, quiet);
}

static inline ResourceEntry* FindAny(const char* name) {
    for (u32 i = 0; i < ResourceState::kNumFiles; i++) {
        ResourceFile* file = &gResources.mFiles[i];
        if (file->mUsed) {
            ResourceEntry* entry = __gsysFindResource(file, name, true);
            if (entry) return entry;
        }
    }
    return nullptr;
}

// The same, and tells the archive.
static inline ResourceEntry* FindAny(const char* name, ResourceFile** found) {
    ResourceFile* file;
    for (u32 i = 0; i < ResourceState::kNumFiles; i++) {
        file = &gResources.mFiles[i];
        if (file->mUsed) {
            ResourceEntry* entry = __gsysFindResource(file, name, true);
            if (entry) {
                *found = file;
                return entry;
            }
        }
    }
    return nullptr;
}

u32 ResourceFindLength(const char* name, void (*found)(u64 length, bool packed), bool packed, ResourceFile* file) {
    u64 length;
    const ResourceEntry* entry;
    if (file == ResourceAnyFile())
        entry = FindAny(name);
    else
        entry = __gsysFindResource(file, name, true);
    if (entry) {
        if (!packed) {
            length = entry->mLength;
        } else if (entry->mPackedLength == ~0ull) {
            length = entry->mLength;
            packed = false;
        } else {
            length = entry->mPackedLength;
        }
    } else {
        length = 0;
    }
    if (found) found(length, packed);
    return length;
}

u32 gsysGetResourceLength(const Resource* resource, bool packed) {
    if (resource) {
        const ResourceEntry* entry = resource->mEntry;
        if (!packed) {
            return entry->mLength;
        } else {
            if (entry->mPackedLength == ~0ull) return entry->mLength;
            return entry->mPackedLength;
        }
    }
    LogPrintf("gsysGetResourceLength(): The specified resource ID is invalid!\n");
    return 0;
}

int ResourceExists(const char* name, ResourceFile* file) {
    const ResourceEntry* entry;
    if (file == ResourceAnyFile())
        entry = FindAny(name);
    else
        entry = __gsysFindResource(file, name, true);
    if (!entry) return 0;
    return entry->mFlags & ResourceEntry::kDirectory ? 2 : 1;
}

bool ResourceFindFirst(ResourceSearch* search, const char* directory, ResourceFile* file) {
    ResourceFile* found = file;
    if (!directory || !search) return false;
    ResourceEntry* entry;
    if (file == ResourceAnyFile())
        entry = FindAny(directory, &found);
    else
        entry = __gsysFindResource(found, directory, true);
    if (entry) {
        search->mDirectory = entry;
        search->mFile = found;
        search->mIndex = 0;
        search->x14_ = 0;
        if (entry->mFlags & ResourceEntry::kDirectory) {
            if (entry->mDirBytes == 0) return false;
            search->mName = entry[1].mName;
            search->mIsDirectory = entry[1].IsDirectory();
            search->mIndex = 1;
        } else {
            search->mIsDirectory = false;
            search->mName = entry->mName;
        }
        return true;
    }
    return false;
}

bool ResourceFindNext(ResourceSearch* search) {
    if (!search) return false;
    ResourceEntry* directory = search->mDirectory;
    if (!(directory->mFlags & ResourceEntry::kDirectory)) return false;
    s32 index = search->mIndex;
    if (directory[index].mFlags & ResourceEntry::kDirectory)
        index += directory[index].mDirBytes / sizeof(ResourceEntry);
    else
        index++;
    if (index < s32(directory->mDirBytes / sizeof(ResourceEntry))) {
        search->mName = directory[index].mName;
        search->mIsDirectory = directory[index].IsDirectory();
        search->mIndex = index;
        return true;
    }
    return false;
}

Resource* gsysLoadResource(const char* name, ResourceDone done, u32 flags, ResourceFile* from) {
    ResourceFile* file = from;
    Resource* resource = nullptr;
    if (StrLength(name) > 0x80) {
        LogPrintf("gsysLoadResource(): Resource name \"%s\" exceeds permissable length!\n", name);
        return reinterpret_cast<Resource*>(-1);
    }
    MutexLock(gResources.mLock);
    if (done) {
        const int index = TakeJob();
        if (index != -1) {
            ResourceJob* job = &gResources.mJobs[index];
            job->mKind = ResourceJob::kLoad;
            StrCopyN(job->mLoad.mName, name, sizeof(job->mLoad.mName));
            job->mLoad.mFlags = flags;
            job->mLoad.mFile = file;
            job->mDone = done;
            job->mThis = job;
            ThreadSend(gResources.mThread, &job->mThis, 0);
            resource = reinterpret_cast<Resource*>(-1);
        } else {
            LogPrintf("gsysLoadResource(): Could not allocate a job!\n");
        }
    } else {
        resource = _gsysLoadResource(name, flags, file);
    }
    MutexUnlock(gResources.mLock);
    return resource;
}

s32 gsysGetData(Resource* resource, u64 start, s32 length, void* to, ResourceDone done) {
    s32 result = 0;
    if (length <= 0 || length > 0x1700000) {
        LogPrintf("gsysGetData(): The length is somewhat illegal, don't you think?\n");
        return 0;
    }
    MutexLock(gResources.mLock);
    if (done) {
        const int index = TakeJob();
        if (index != -1) {
            ResourceJob* job = &gResources.mJobs[index];
            job->mKind = ResourceJob::kGetData;
            job->mGetData.mResource = resource;
            job->mGetData.mStart = start;
            job->mGetData.mLength = length;
            job->mGetData.mTo = to;
            job->mDone = done;
            job->mThis = job;
            ThreadSend(gResources.mThread, &job->mThis, 0);
            result = -1;
        } else {
            LogPrintf("gsysGetData(): Could not allocate a job!\n");
        }
    } else {
        result = _gsysGetData(resource, start, length, to);
    }
    MutexUnlock(gResources.mLock);
    return result;
}

s32 gsysUnloadResource(Resource* handle, ResourceDone done) {
    Resource* resource = handle;
    s32 result = 0;
    MutexLock(gResources.mLock);
    if (done) {
        const int index = TakeJob();
        if (index != -1) {
            ResourceJob* job = &gResources.mJobs[index];
            job->mKind = ResourceJob::kUnload;
            job->mResource = resource;
            job->mDone = done;
            job->mThis = job;
            ThreadSend(gResources.mThread, &job->mThis, 0);
            result = 1;
        } else {
            LogPrintf("gsysUnloadResource(): Could not allocate a job!\n");
        }
    } else {
        Unload(resource);
        result = 1;
    }
    MutexUnlock(gResources.mLock);
    return result;
}
