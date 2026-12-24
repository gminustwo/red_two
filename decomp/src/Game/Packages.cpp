#include "Game/Packages.hpp"
#include "Sdk/OS.hpp"

#include "Engine/DebugText.hpp"
#include "Engine/ImageBanks.hpp"
#include "Engine/ModelPackage.hpp"
#include "Engine/Renderer.hpp"
#include "Game/Game.hpp"
#include "Game/Loading.hpp"
#include "Game/MissionTables.hpp"
#include "Game/Progress.hpp"
#include "Sdk/Printf.hpp"
#include "System/Heap.hpp"
#include "System/Log.hpp"
#include "System/Memory.hpp"
#include "System/Resource.hpp"
#include "System/Str.hpp"
#include "System/Thread.hpp"
#include "System/VM.hpp"
#include "System/Zlib.hpp"

PackageAhead gPackagesAhead[PackageAhead::kMost];
PackageProgress gPackageProgress;
PackageJob gLastJob;
char gReadAheadName[0x80];

Package* gPackages;
s32 gNumPackageInfos;
const PackageInfo* gPackageInfos;
Mutex* gPackageLock;
Mutex* gPackageCalls;
s32 gPackageCallsHeld;
MessageQueue* gPackageJobs;
MessageQueue* gPackageJobsDone;
bool gPackageWholeReads;
bool gPackagesReady;
PackageChunk* gPackageChunks;
bool gReadAheadDone;
u32 gInflateMemory;

extern const ImageHash lbl_8005DF38;            // the pictures for the cheat code that shows other textures, a guess
extern const ImageHash lbl_8005DF4C;

static inline Resource* OpenFile(const char* name) { return gsysLoadResource(name, nullptr, 4, ResourceAnyFile()); }

static inline void WantImages(ImageFound function) {
    fn_7FD40F38(function);
    fn_7FD40F40(&lbl_8005DF38);
    fn_7FD40F40(&lbl_8005DF4C);
}

void fn_7FD5978C() {
    for (int i = 0; i < PackageAhead::kMost; i++) {
        gPackagesAhead[i].mData = nullptr;
        gPackagesAhead[i].mInfo = nullptr;
    }
    gPackages = nullptr;
    gPackageLock = MutexCreate(false);
    gPackageProgress.mBytes = 0;
    gPackageProgress.mJobs = 0;
    gPackageProgress.mMegabytes = 0.0f;
    gPackageProgress.mDone = false;
    gPackageCalls = MutexCreate(false);
    gPackageCallsHeld = 0;
    gPackageJobs = MessageQueueCreate(256);
    gPackageJobsDone = MessageQueueCreate(256);
    ThreadStart(ThreadCreate(2, 0x4000, 10, reinterpret_cast<void* (*)(void*)>(PackageThread)), nullptr);
    gPackagesReady = true;
    const u32 size = ResourceFindLength("resDir", nullptr, false, ResourceAnyFile());
    gNumPackageInfos = size / sizeof(PackageInfo);
    gPackageInfos = static_cast<PackageInfo*>(fn_7FD59D30("resDir", 0, size, 1, 0, nullptr, 0));
    LoadingWait();
}

// A picture that was asked for is there: with the cheat on, others are read over it.
void PackageSwapImage(const ImageHash* image, u8* pixels) {
    if (!(gProgress.mCheats & 0x200000)) return;
    if (MemCompare(&lbl_8005DF38, image, sizeof(ImageHash)) == 0)
        PackageRead(pixels, "plCraft/test_512_tpd", 0x2A0, 0x2AAA0, false, 0, nullptr, 0);
    if (MemCompare(&lbl_8005DF4C, image, sizeof(ImageHash)) == 0)
        PackageRead(pixels, "plCraft/test_1024_tpd", 0xAA0, 0xAAAA0, false, 0, nullptr, 0);
}

bool fn_7FD599E0(bool lock) {
    if (!gPackagesReady) {
        if (lock) return true;
        return false;
    }
    if (lock) {
        if (gPackageCallsHeld++ == 0) MutexLock(gPackageCalls);
    } else {
        if (gPackageCallsHeld > 0 && --gPackageCallsHeld == 0) MutexUnlock(gPackageCalls);
    }
    return gPackageCallsHeld > 0;
}

const u8* fn_7FD59A84() {
    PackageJob* job;
    while ((job = static_cast<PackageJob*>(MessageQueuePoll(gPackageJobsDone))) != nullptr) {
        switch (job->mKind) {
            case PackageJob::kReadAhead: break;
            case PackageJob::kPackage:
                job->mPackage.mPackage->mReading = false;
                if (job->mPackage.mFlags & kPackageUse) {
                    if (!(job->mPackage.mFlags & kPackageKeepImages))
                        WantImages(PackageSwapImage);
                    else
                        fn_7FD40F38(nullptr);
                    PackageAddImages(job->mPackage.mPackage, job->mPackage.mPackage->mEntries, nullptr);
                    fn_7FD40F38(nullptr);
                    PackageAddModels(job->mPackage.mPackage, job->mPackage.mPackage->mEntries, nullptr);
                }
                if (job->mPackage.mLoaded) job->mPackage.mLoaded();
                break;
            case PackageJob::kFile:
                if (job->mFile.mLoaded) job->mFile.mLoaded(job->mFile.mData, job->mFile.mSize, job->mFile.mUser);
                break;
        }
        if (!job->mKeep) HeapFree(job);
        MutexLock(gPackageLock);
        gPackageProgress.mJobs--;
        MutexUnlock(gPackageLock);
    }
    MutexLock(gPackageLock);
    gPackageProgress.mDone = gPackageProgress.mJobs == 0 ? true : false;
    gPackageProgress.mMegabytes = gPackageProgress.mBytes / 2097152.0f;
    MutexUnlock(gPackageLock);
    return &gPackageProgress.mDone;
}

#ifdef __MWERKS__
// Shows what is left to read. The game has the text of this function and not its code: nothing used it.
void PackagesPrint() {
    const s32 hundredths = s32(100.0f * gPackageProgress.mMegabytes);
    DebugPrint("loading: %d.%02d (%d bytes)", hundredths / 100, hundredths % 100, gPackageProgress.mBytes);
    DebugPrint("prefetch: %d bytes", gPackageProgress.mAhead);
}
#endif

// Asks for a file, or a part of it. The result: where it will be; null if the thread makes the room.
void* PackageRead(void* to, const char* name, u32 start, u32 size, u8 alloc, u32 heapFlags, FileLoaded loaded, u32 user) {
    if (size == 0) size = ResourceFindLength(name, nullptr, false, ResourceAnyFile()) - start;
    if (alloc) to = HeapAlloc(size, heapFlags);
    MutexLock(gPackageLock);
    gPackageProgress.mDone = false;
    gPackageProgress.mBytes += size;
    gPackageProgress.mJobs++;
    MutexUnlock(gPackageLock);
    PackageJob* job = static_cast<PackageJob*>(HeapAlloc(sizeof(PackageJob), kHeapPaged));
    job->mKind = PackageJob::kFile;
    job->mSilent = false;
    job->mKeep = false;
    StrCopy(job->mName, name);
    job->mFile.mStart = start;
    job->mFile.mSize = size;
    job->mFile.mData = to;
    job->mFile.mHeapFlags = heapFlags;
    job->mFile.mLoaded = loaded;
    job->mFile.mUser = user;
    MessageQueueSend(gPackageJobs, job, kSendWait);
    return to;
}

void* fn_7FD59D30(const char* name, u32 start, u32 size, u8 alloc, u32 heapFlags, FileLoaded loaded, u32 user) {
    return PackageRead(nullptr, name, start, size, alloc, heapFlags, loaded, user);
}

void fn_7FD59D94(void* buffer, const char* file, const char* name, u32 flags, void (*loaded)()) {
    u32 size;
    Package* package;
    const PackageInfo* info;
    PackageAhead* ahead = PackageFindAhead(name);
    if (!ahead) {
        info = gPackageInfos;
        for (int i = 0; i < gNumPackageInfos; info++, i++)
            if (StrCompareNoCase(info->mName, name) == 0) break;
    } else {
        info = ahead->mInfo;
    }

    package = static_cast<Package*>(HeapAlloc(sizeof(Package), 0x20000));
    package->mNext = gPackages;
    StrCopy(package->mName, name);
    package->mInfo = info;
    package->mData = static_cast<u8*>(buffer);
    package->mCount = 0;
    package->mBorrowed = buffer ? true : false;
    package->mReading = true;
    gPackages = package;

    if (ahead) {
        if (!buffer) {
            package->mData = static_cast<u8*>(HeapAlloc(info->mSize, (flags & kPackagePaged ? kHeapPaged : 0) | 0x20000));
            package->mBorrowed = false;
        } else {
            package->mData = static_cast<u8*>(buffer);
            package->mBorrowed = true;
        }
        if (ahead->mReading) LoadingWait();
        ZStream stream;
        stream.mInLeft = info->mPacked;
        stream.mOutLeft = info->mSize;
        stream.mIn = ahead->mData;
        stream.mOut = package->mData;
        stream.mAlloc = InflateAlloc;
        stream.mFree = InflateFree;
        stream.mUser = nullptr;
        inflateInit_(&stream, "1.1.3", sizeof(ZStream));
        inflate(&stream, kZSyncFlush);
        adler32(adler32(0, nullptr, 0), package->mData, info->mSize);       // not compared with anything
        inflateEnd(&stream);
        package->mReading = false;
        size = info->mSize;
        package->mEntries = (PackageEntry*)(package->mData + (size - *(const u32*)&package->mData[size - 4]));
        // the entries hold distances in bytes from the first one
        u32 at = 0;
        for (PackageEntry* entry = package->mEntries; entry->mName[0]; entry++, at += sizeof(PackageEntry))
            entry->mCount = (entry->mCount - at) / sizeof(PackageEntry);
        if (flags & kPackageUse) {
            if (!(flags & kPackageKeepImages))
                WantImages(PackageSwapImage);
            else
                fn_7FD40F38(nullptr);
            PackageAddImages(package, package->mEntries, nullptr);
            fn_7FD40F38(nullptr);
            PackageAddModels(package, package->mEntries, nullptr);
        }
        DCFlushRange(package->mData, size);
        if (loaded) loaded();
    } else {
        MutexLock(gPackageLock);
        gPackageProgress.mDone = false;
        gPackageProgress.mBytes += info->mPacked;
        gPackageProgress.mJobs++;
        MutexUnlock(gPackageLock);
        PackageJob* job = static_cast<PackageJob*>(HeapAlloc(sizeof(PackageJob), kHeapPaged));
        job->mKind = PackageJob::kPackage;
        job->mSilent = false;
        job->mKeep = false;
        job->mPackage.mPackage = package;
        job->mPackage.mFlags = flags;
        job->mPackage.mLoaded = loaded;
        StrCopy(job->mName, file);
        MessageQueueSend(gPackageJobs, job, kSendWait);
        if (!(flags & kPackageLater)) LoadingWait();
    }
}

void fn_7FD5A0B4(const char* file, const char* package, u32 flags, void (*loaded)()) {
    fn_7FD59D94(nullptr, file, package, flags, loaded);
}

void fn_7FD5A0F0(const char* name) {
    Package* package;
    Package* prev = nullptr;
    package = gPackages;
    while (package) {
        if (StrCompareNoCase(name, package->mName) == 0) break;
        prev = package;
        package = package->mNext;
    }
    // the game doesn't look whether it found one
    if (!prev)
        gPackages = package->mNext;
    else
        prev->mNext = package->mNext;
    while (package->mCount > 0) {
        package->mCount--;
        switch (package->mItems[package->mCount].mKind) {
            case PackageItem::kModel: PackageDrop(package->mItems[package->mCount].mModel); break;
            case PackageItem::kImages: fn_7FD34140(lbl_80096200, package->mItems[package->mCount].mImages); break;
        }
    }
    if (!package->mBorrowed) HeapFree(package->mData);
    HeapFree(package);
}

bool fn_7FD5A1EC(const char* name) {
    for (Package* package = gPackages; package; package = package->mNext)
        if (StrCompareNoCase(name, package->mName) == 0) return true;
    return false;
}

void PackageAheadLoaded(u8* data, u32 size, PackageAhead* ahead) {
    ahead->mData = data;
    ahead->mReading = false;
    VMPageOutRange(data, size);
}

bool fn_7FD5A27C(const char* file, const char* name, s32 r5) {
    if (PackageFindAhead(name)) return true;
    const PackageInfo* info = gPackageInfos;
    int i;
    for (i = 0; i < gNumPackageInfos; info++, i++)
        if (StrCompareNoCase(info->mName, name) == 0) break;
    int free;
    for (free = 0; free < PackageAhead::kMost; free++)
        if (!gPackagesAhead[free].mInfo) break;
    if (free >= PackageAhead::kMost) return false;
    gPackagesAhead[free].mData = nullptr;
    gPackagesAhead[free].mInfo = info;
    gPackagesAhead[free].x08_ = 0;
    gPackagesAhead[free].x0c_ = r5;
    gPackagesAhead[free].mReading = true;
    PackageRead(nullptr, file, 0, info->mPacked, false, kHeapPaged, reinterpret_cast<FileLoaded>(PackageAheadLoaded),
                reinterpret_cast<u32>(&gPackagesAhead[free]));
    return true;
}

void fn_7FD5A414(const char* name) {
    if (PackageAhead* const ahead = PackageFindAhead(name)) {
        HeapFree(ahead->mData);
        ahead->mData = nullptr;
        ahead->mInfo = nullptr;
    }
}

s32 fn_7FD5A458(const char* name) {
    PackageAhead* const ahead = PackageFindAhead(name);
    if (!ahead) return 0;
    if (ahead->mReading) return -1;
    return 1;
}

void fn_7FD5A4A0(s32 what) {
    char name[0x80];
    switch (what) {
        case kNextHangar: fn_80051498(name, "l%02d/%02d", gGame.mHangar, 0); break;
        case kNextMission: fn_80051498(name, "l%02d/%02d", gGame.mNextMission, 0); break;
        case kNextPart:
            if (gGame.mMissionPart + 1 < fn_7FC084A8())
                fn_80051498(name, "l%02d/%02d", gGame.mNextMission, gGame.mMissionPart + 2);
            break;                          // the last part: the name isn't set
        case kNextFrontEnd: StrCopy(name, "frontend"); break;
        case kNextBriefing: StrCopy(name, "briefing"); break;
        default: return;
    }
    MutexLock(gPackageLock);
    gPackageProgress.mJobs++;
    MutexUnlock(gPackageLock);
    PackageJob* job = static_cast<PackageJob*>(HeapAlloc(sizeof(PackageJob), kHeapPaged));
    job->mKind = PackageJob::kReadAhead;
    job->mSilent = false;
    job->mKeep = false;
    StrCopy(job->mName, name);
    MessageQueueSend(gPackageJobs, job, kSendWait);
}

void fn_7FD5A600() {
    gLastJob.mKind = PackageJob::kReadAhead;
    gLastJob.mSilent = true;
    gLastJob.mKeep = true;
    gLastJob.mName[0] = 0;
    MessageQueueSend(gPackageJobs, &gLastJob, kSendWait);
}

PackageAhead* PackageFindAhead(const char* name) {
    for (int i = 0; i < PackageAhead::kMost; i++)
        if (gPackagesAhead[i].mInfo && StrCompareNoCase(gPackagesAhead[i].mInfo->mName, name) == 0) return &gPackagesAhead[i];
    return nullptr;
}

bool fn_7FD5A6D8(const char* name, u32* packed, u32* size) {
    const PackageInfo* info = gPackageInfos;
    for (int i = 0; i < gNumPackageInfos; info++, i++) {
        if (StrCompareNoCase(info->mName, name) == 0) {
            if (packed) *packed = info->mPacked;
            if (size) *size = info->mSize;
            return true;
        }
    }
    return false;
}

// Finds a file by its path. deep: a name may be in any directory below, too.
PackageEntry* PackageFindEntry(PackageEntry* entry, const char* path, u8 deep) {
    char first[0x80];
    u8 more = false;
    PackageEntry* found = nullptr;
    StrCopy(first, path);
    char* slash = StrFindChar(first, '/');
    if (slash) {
        *slash = 0;
        more = true;
    }
    while (entry->mName[0] && !found) {
        if (StrCompareNoCase(entry->mName, first) == 0) {
            if (entry->mFlags & PackageEntry::kDirectory) {
                if (more && entry->mCount > 1) found = PackageFindEntry(entry + 1, StrFindChar(path, '/') + 1, deep);
                entry += entry->mCount;
            } else {
                found = entry;
            }
        } else if (entry->mFlags & PackageEntry::kDirectory) {
            if (deep) found = PackageFindEntry(entry + 1, path, deep);
            entry += entry->mCount;
        } else {
            if (entry->mCount <= 1) break;
            entry++;
        }
    }
    return found;
}

static inline void* FindResource(const char* path, u32* size, u8 deep) {
    for (Package* package = gPackages; package; package = package->mNext) {
        if (package->mReading) continue;
        if (const PackageEntry* const entry = PackageFindEntry(package->mEntries, path, deep)) {
            if (size) *size = entry->mSize;
            return package->mData + entry->mPlace;
        }
    }
    return nullptr;
}

void* fn_7FD5A8A4(const char* path, u32* size) { return FindResource(path, size, false); }

void* fn_7FD5A93C(const char* path, u32* size) { return FindResource(path, size, true); }

// Hands the renderer all pictures of a package: each "x_tpd" with the list "x_tpi".
void PackageAddImages(Package* package, PackageEntry* entry, const char* directory) {
    char path[0x80];
    char name[0x20];
    char file[0x80];
    while (entry->mName[0]) {
        if (entry->mName[0] == '_') {
            entry += entry->mFlags & PackageEntry::kDirectory ? entry->mCount : 1;
        } else if (entry->mFlags & PackageEntry::kDirectory) {
            if (!directory)
                StrCopy(path, entry->mName);
            else
                fn_80051498(path, "%s/%s", directory, entry->mName);
            PackageAddImages(package, entry + 1, path);
            entry += entry->mCount;
        } else {
            const int length = StrLength(entry->mName);
            if (length > 4 && StrCompareNoCase(&entry->mName[length - 4], "_tpi") == 0) {
                StrCopy(name, entry->mName);
                name[length - 4] = 0;
                if (!directory)
                    fn_80051498(file, "%s_tpd", name);
                else
                    fn_80051498(file, "%s/%s_tpd", directory, name);
                u8* pixels;
                if ((pixels = static_cast<u8*>(FindResource(file, nullptr, false))) != nullptr) {
                    package->mItems[package->mCount].mKind = PackageItem::kImages;
                    package->mItems[package->mCount].mImages =
                        fn_7FD34114(lbl_80096200, file, reinterpret_cast<ImageList*>(package->mData + entry->mPlace), pixels);
                    package->mCount++;
                }
            }
            if (entry->mCount <= 1) break;
            entry++;
        }
    }
}

// And registers its models: "x_su" with "x_ge", "x_si" and "x_cl".
void PackageAddModels(Package* package, PackageEntry* entry, const char* directory) {
    char path[0x80];
    char name[0x20];
    ModelFiles files;
    while (entry->mName[0]) {
        if (entry->mName[0] == '_') {
            entry += entry->mFlags & PackageEntry::kDirectory ? entry->mCount : 1;
        } else if (entry->mFlags & PackageEntry::kDirectory) {
            if (!directory)
                StrCopy(path, entry->mName);
            else
                fn_80051498(path, "%s/%s", directory, entry->mName);
            PackageAddModels(package, entry + 1, path);
            entry += entry->mCount;
        } else {
            const int length = StrLength(entry->mName);
            if (length > 3) {
                const char* const ending = &entry->mName[length - 3];
                if (StrCompareNoCase(ending, "_su") == 0) {
                    StrCopy(name, entry->mName);
                    name[length - 3] = 0;
                    if (!PackageExists(name)) {
                        fn_80051498(path, "%s/%s_su", directory, name);
                        files.mSkeleton = reinterpret_cast<ModelSkeleton*>(FindResource(path, nullptr, false));
                        fn_80051498(path, "%s/%s_ge", directory, name);
                        files.mGeometry = reinterpret_cast<ModelGeometry*>(FindResource(path, nullptr, false));
                        fn_80051498(path, "%s/%s_si", directory, name);
                        files.mTextures = reinterpret_cast<ModelTextures*>(FindResource(path, nullptr, false));
                        fn_80051498(path, "%s/%s_cl", directory, name);
                        files.mCollision = reinterpret_cast<ModelCollision*>(FindResource(path, nullptr, false));
                        opkgRegisterStaticPackage(name, &files, 0);
                        package->mItems[package->mCount].mKind = PackageItem::kModel;
                        StrCopy(package->mItems[package->mCount].mModel, name);
                        package->mCount++;
                    }
                } else {
                    StrCompareNoCase(ending, "_an");        // the animations need nothing done
                }
            }
            if (entry->mCount <= 1) break;
            entry++;
        }
    }
}

// The rest runs on the thread.

// Drops what was read ahead.
void PackageDropChunks() {
    PackageChunk* chunk = gPackageChunks;
    while (chunk) {
        PackageChunk* const next = chunk->mNext;
        HeapFree(chunk);
        chunk = next;
    }
    gPackageChunks = nullptr;
    gReadAheadName[0] = 0;
    MutexLock(gPackageLock);
    gPackageProgress.mAhead = 0;
    MutexUnlock(gPackageLock);
}

// What was read ahead of this file. false if that was another one.
bool PackageTakeChunks(u8* to, u32* size, const char* name) {
    if (StrCompareNoCase(name, gReadAheadName) != 0) return false;
    PackageChunk* chunk = gPackageChunks;
    u32 bytes = 0;
    while (chunk) {
        PackageChunk* const next = chunk->mNext;
        MemCopy(to + bytes, chunk->mData, chunk->mSize);
        bytes += chunk->mSize;
        HeapFree(chunk);
        chunk = next;
    }
    gPackageChunks = nullptr;
    gReadAheadName[0] = 0;
    MutexLock(gPackageLock);
    gPackageProgress.mAhead = 0;
    MutexUnlock(gPackageLock);
    *size = bytes;
    return true;
}

// Reads the next part of the file that will be wanted next, while nothing else is to be done. false if there is nothing.
bool PackageReadChunk() {
    if (gReadAheadName[0] == 0 || gReadAheadDone) return false;
    if (fn_800094D8() < sizeof(PackageChunk)) {
        gReadAheadDone = true;
        return false;
    }
    PackageChunk* chunk = static_cast<PackageChunk*>(HeapAlloc(sizeof(PackageChunk), kHeapPaged));
    chunk->mNext = nullptr;
    Resource* file = OpenFile(gReadAheadName);
    u32 left = gsysGetResourceLength(file, false);
    u32 start = 0;
    for (PackageChunk* p = gPackageChunks; p; p = p->mNext) start += p->mSize;
    if (start >= left) {
        HeapFree(chunk);
        gsysUnloadResource(file, nullptr);
        gReadAheadDone = true;
    }
    left -= start;
    if (left > PackageChunk::kSize) left = PackageChunk::kSize;
    gsysGetData(file, start, left, chunk->mData, nullptr);
    chunk->mSize = left;
    PackageChunk* last;
    if ((last = gPackageChunks) == nullptr) {
        gPackageChunks = chunk;
    } else {
        while (last->mNext) last = last->mNext;
        last->mNext = chunk;
    }
    if (left < PackageChunk::kSize) gReadAheadDone = true;
    gsysUnloadResource(file, nullptr);
    MutexLock(gPackageLock);
    gPackageProgress.mAhead += left;
    MutexUnlock(gPackageLock);
    return true;
}

// Reads a package and unpacks it on the way. The packed bytes go to the end of the same memory, 0x60 bytes behind.
void PackageReadPackage(PackageJob* job) {
    ZStream stream;
    u32 size;
    s32 error;                      // zlib's answer, which nothing looks at
    u32 ahead;
    Package* package;
    u32 start;
    const PackageInfo* info;
    Resource* file;
    u32 sum, at, left, part, done;
    package = job->mPackage.mPackage;
    info = package->mInfo;
    size = info->mSize + 0x60;
    start = size - info->mPacked;
    start &= ~31;
    file = OpenFile(job->mName);
    if (!package->mData)
        package->mData = static_cast<u8*>(HeapAlloc(size, (job->mPackage.mFlags & kPackagePaged ? kHeapPaged : 0) | 0x20000));
    if (!PackageTakeChunks(package->mData + start, &ahead, job->mName)) ahead = 0;
    stream.mInLeft = 0;
    stream.mOutLeft = info->mSize;
    stream.mIn = package->mData + start;
    stream.mOut = package->mData;
    stream.mAlloc = InflateAlloc;
    stream.mFree = InflateFree;
    stream.mUser = nullptr;
    stream.mOutTotal = 0;
    if (!gPackageWholeReads || ahead) {
        done = 0;
        if (ahead) {
            stream.mInLeft = ahead;
            error = inflateInit_(&stream, "1.1.3", sizeof(ZStream));
            sum = adler32(0, nullptr, 0);
            error = inflate(&stream, kZSyncFlush);
            sum = adler32(sum, package->mData, stream.mOutTotal);
            done = stream.mOutTotal;
            MutexLock(gPackageLock);
            gPackageProgress.mBytes -= ahead;
            MutexUnlock(gPackageLock);
        }
        at = ahead;
        left = info->mPacked - ahead;
        while (left != 0) {
            if ((part = left) > 0x40000) part = 0x40000;
            gsysGetData(file, at, part, &package->mData[start + at], nullptr);
            if (at == 0) {
                stream.mInLeft = part;
                error = inflateInit_(&stream, "1.1.3", sizeof(ZStream));
                sum = adler32(0, nullptr, 0);
            } else {
                stream.mInLeft += part;
            }
            error = inflate(&stream, kZSyncFlush);
            sum = adler32(sum, package->mData + done, stream.mOutTotal - done);
            done = stream.mOutTotal;
            left -= part;
            at += part;
            MutexLock(gPackageLock);
            gPackageProgress.mBytes -= part;
            MutexUnlock(gPackageLock);
        }
    } else {
        gsysGetData(file, 0, info->mPacked, package->mData + start, nullptr);
        stream.mInLeft = info->mPacked;
        error = inflateInit_(&stream, "1.1.3", sizeof(ZStream));
        error = inflate(&stream, kZSyncFlush);
        MutexLock(gPackageLock);
        gPackageProgress.mBytes -= info->mPacked;
        MutexUnlock(gPackageLock);
        sum = adler32(adler32(0, nullptr, 0), package->mData, info->mSize);
    }
    gsysUnloadResource(file, nullptr);
    if (sum != info->mChecksum) LogPrintf("ERROR: Checksum for resource %s does not match !\n", job->mName);
    inflateEnd(&stream);
    DCFlushRange(package->mData, info->mSize);
    size = info->mSize;
    package->mEntries = (PackageEntry*)(package->mData + (size - *(const u32*)&package->mData[size - 4]));
    u32 first = 0;
    for (PackageEntry* entry = package->mEntries; entry->mName[0]; entry++, first += sizeof(PackageEntry))
        entry->mCount = (entry->mCount - first) / sizeof(PackageEntry);
}

void PackageReadFile(PackageJob* job) {
    Resource* file = OpenFile(job->mName);
    if (!job->mFile.mData) job->mFile.mData = HeapAlloc(job->mFile.mSize, job->mFile.mHeapFlags | 0x20000);
    if (!gPackageWholeReads) {
        u32 at, left, part;
        u8* to = static_cast<u8*>(job->mFile.mData);
        left = job->mFile.mSize;
        at = 0;
        while (left != 0) {
            if ((part = left) > 0x40000) part = 0x40000;
            gsysGetData(file, job->mFile.mStart + at, part, to + at, nullptr);
            left -= part;
            at += part;
            MutexLock(gPackageLock);
            gPackageProgress.mBytes -= part;
            MutexUnlock(gPackageLock);
        }
    } else {
        gsysGetData(file, job->mFile.mStart, job->mFile.mSize, job->mFile.mData, nullptr);
        MutexLock(gPackageLock);
        gPackageProgress.mBytes -= job->mFile.mSize;
        MutexUnlock(gPackageLock);
    }
    gsysUnloadResource(file, nullptr);
    DCFlushRange(job->mFile.mData, job->mFile.mSize);
    if (job->mFile.mLoaded) {
        MutexLock(gPackageCalls);
        job->mFile.mLoaded(job->mFile.mData, job->mFile.mSize, job->mFile.mUser);
        MutexUnlock(gPackageCalls);
        job->mFile.mLoaded = nullptr;
    }
}

void* PackageThread() {
    gPackageChunks = nullptr;
    gReadAheadName[0] = 0;
    for (;;) {
        PackageJob* job = static_cast<PackageJob*>(MessageQueuePoll(gPackageJobs));
        if (!job) {
            if (PackageReadChunk()) continue;
            job = static_cast<PackageJob*>(MessageQueueReceive(gPackageJobs));
        }
        MutexLock(gPackageCalls);
        MutexUnlock(gPackageCalls);
        switch (job->mKind) {
            case PackageJob::kPackage: PackageReadPackage(job); break;
            case PackageJob::kFile: PackageReadFile(job); break;
            case PackageJob::kReadAhead:
                PackageDropChunks();
                StrCopy(gReadAheadName, job->mName);
                gReadAheadDone = false;
                break;
        }
        if (!job->mSilent)
            MessageQueueSend(gPackageJobsDone, job, kSendWait);
        else if (!job->mKeep)
            HeapFree(job);
    }
}

void* InflateAlloc(void*, u32 count, u32 size) {
    const u32 bytes = count * size;
    gInflateMemory += bytes;
    return HeapAlloc(bytes, 0x20008);
}

void InflateFree(void*, void* memory) {
    gInflateMemory -= HeapSizeOf(memory);
    HeapFree(memory);
}
