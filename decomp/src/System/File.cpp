#include "System/File.hpp"

#include "Game/Loading.hpp"
#include "Sdk/DVD.hpp"
#include "System/Heap.hpp"
#include "System/Memory.hpp"
#include "System/VM.hpp"

FileState gFiles;

// The SDK's disc functions

s32 FileErrorKind(s32 status) {
    switch (status) {
    case -1:
        return 1;
    case 4:
        return 3;
    case 5:
        return 2;
    case 6:
        return 4;
    case 11:
        return 5;
    default:
        return 0;
    }
}

u32 FileInit() {
    if (!gFiles.mReady) {
        MemSet(&gFiles, 0, sizeof(gFiles));
        gFiles.mFree = FileState::kNumFiles;
        gFiles.mDone = MutexCreate(true);
        gFiles.mBuffer = static_cast<u8*>(HeapAlloc(FileState::kBufferSize, 0x30002));
        gFiles.mReady = true;
    }
    return 1;
}

File* FileOpen(const char* name, const char*) {
    if (gFiles.mFree) {
        gFiles.mFree--;
        for (int i = 0; i < FileState::kNumFiles; i++) {
            if (!gFiles.mFiles[i].mUsed) {
                gFiles.mFiles[i].mUsed = true;
                gFiles.mFiles[i].mOffset = 0;
                if (fn_80038E10(name, &gFiles.mFiles[i].mDvd)) return &gFiles.mFiles[i];
                // the count of free files stays one too low
                gFiles.mFiles[i].mUsed = false;
                return nullptr;
            }
        }
    }
    return nullptr;
}

void FileClose(File* file) {
    fn_80038ED8(&file->mDvd);
    file->mUsed = false;
    gFiles.mFree++;
}

s32 FileSize(File* file) { return file->mDvd.mLength; }

BOOL FileSeek(File* file, s32 offset, s32 from) {
    const s32 size = file->mDvd.mLength;
    switch (from) {
    case kSeekSet:
        if (offset > size) offset = size;
        file->mOffset = offset;
        break;
    case kSeekCurrent:
        if ((file->mOffset += offset) < 0)
            file->mOffset = 0;
        else if (file->mOffset > size)
            file->mOffset = size;
        break;
    case kSeekEnd:
        if ((file->mOffset = size - offset) < 0)
            file->mOffset = 0;
        else if (file->mOffset > size)
            file->mOffset = size;
        break;
    }
    return 1;
}

void FileReadDone(s32 result, DVDFileInfo* file) {
    gFiles.mResult = result;
    if (result == -1)
        gFiles.mStatus = fn_8003AF74(file);
    else
        gFiles.mStatus = 0;
    MutexUnlock(gFiles.mDone);
}

// Reads and waits: size or 0. After an error the player is told and nothing goes on.
static inline u32 ReadNow(void* to, u32 size, s32 offset, File* file) {
    if (DVDReadAsyncPrio(&file->mDvd, to, size, offset & ~3, FileReadDone, 2)) {
        MutexLock(gFiles.mDone);
        if (gFiles.mStatus != 0)
            fn_7FC02EAC(FileErrorKind(gFiles.mStatus));
        else
            return size;
    } else {
        gFiles.mStatus = -1;
        fn_7FC02EAC(FileErrorKind(gFiles.mStatus));
    }
    return 0;
}

u32 FileReadAligned(void* to, u32 size, File* file) {
    if ((reinterpret_cast<u32>(to) & 0xF0000000) == 0x80000000) return ReadNow(to, size, file->mOffset, file);

    // paged memory: a page at a time, locked in main memory
    u32 total, at, part;
    s32 offset;
    u8* page;
    offset = file->mOffset;
    page = reinterpret_cast<u8*>(reinterpret_cast<u32>(to) & ~(kVMPageSize - 1));
    at = reinterpret_cast<u32>(to) & (kVMPageSize - 1);
    total = 0;
    while (size) {
        if ((part = kVMPageSize - at) > size) part = size;
        const u32 address = VMLockPage(page, part == kVMPageSize);
        page[at] = 0xFF;            // marks the page as written to, which the disc's transfer doesn't
        const u32 done = ReadNow(reinterpret_cast<void*>(address + at + 0x80000000), part, offset, file);
        total += done;
        VMUnlockPage(page);
        if (!done) {
            total = 0;
            break;
        }
        size -= part;
        offset += part;
        at = 0;
        page += kVMPageSize;
    }
    return total;
}

u32 FileRead(void* to, u32 size, u32 count, File* from) {
    File* file = from;
    u32 left = size * count;
    if (left == 0) return 0;
    gFiles.mStatus = 0;
    gFiles.mResult = 0;

    u32 tail = reinterpret_cast<u32>(to) & 31;
    if (tail == 0 && (file->mOffset & 3) == 0) {
        // straight into place, except for the last bytes
        if ((tail = left & 31) == 0) {
            const u32 done = FileReadAligned(to, left, file);
            if (done) {
                file->mOffset += done;
                return count;
            }
        } else {
            const u32 whole = left & ~31;
            if (whole) {
                const u32 done = FileReadAligned(to, whole, file);
                if (!done) return 0;
                file->mOffset += done;
                to = static_cast<u8*>(to) + done;
            }
            if (FileReadAligned(gFiles.mBuffer, 32, file)) {
                file->mOffset += tail;
                MemCopy(to, gFiles.mBuffer, tail);
                return count;
            }
        }
    } else {
        const u32 oddTo = reinterpret_cast<u32>(to) & 3;
        const s32 odd = file->mOffset & 3;
        if (oddTo == odd) {
            // The first bytes on their own, then the rest in place. This copies as many bytes as `to` is past a multiple
            // of 32, not as many as are missing to the next.
            if (left < tail) tail = left;
            if (!FileReadAligned(gFiles.mBuffer, 32, file)) return 0;
            MemCopy(to, gFiles.mBuffer + (file->mOffset & 3), tail);
            file->mOffset += tail;
            to = static_cast<u8*>(to) + tail;
            if ((left -= tail) == 0) return count;
            if (!FileRead(to, 1, left, file)) return 0;
            return count;
        }

        if (odd) {
            const u32 first = 4 - odd;
            if (!FileReadAligned(gFiles.mBuffer, 32, file)) return 0;
            MemCopy(to, gFiles.mBuffer + odd, first);
            file->mOffset += first;
            to = static_cast<u8*>(to) + first;
            left -= first;
        }
        while (left >= FileState::kBufferSize) {
            const u32 done = FileReadAligned(gFiles.mBuffer, FileState::kBufferSize, file);
            if (!done) return 0;
            MemCopy(to, gFiles.mBuffer, FileState::kBufferSize);
            file->mOffset += done;
            to = static_cast<u8*>(to) + done;
            left -= FileState::kBufferSize;
        }
        if (left) {
            u32 whole;
            if ((whole = left & ~31) != 0) {
                const u32 done = FileReadAligned(gFiles.mBuffer, whole, file);
                if (!done) return 0;
                MemCopy(to, gFiles.mBuffer, done);
                file->mOffset += done;
                to = static_cast<u8*>(to) + done;
            }
            const u32 rest = left & 31;
            if (FileReadAligned(gFiles.mBuffer, 32, file)) {
                file->mOffset += rest;
                MemCopy(to, gFiles.mBuffer, rest);
            }
        }
        return count;
    }
    return 0;
}
