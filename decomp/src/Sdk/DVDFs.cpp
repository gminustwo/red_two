#include "Sdk/DVD.hpp"

#include "Sdk/String.hpp"

// The files of a disc by their names. The loader leaves the disc's table of them in memory.

struct DVDEntry {
    u32 mKindAndName;               // the high byte isn't 0 for a folder; the rest says where in the names its name is
    u32 mStart;                     // on the disc; of a folder: the entry of the folder around it
    u32 mLength;                    // of a folder: the entry after its last one
};
CHECK_SIZEOF(DVDEntry, 0xC);

OSBootInfo* gDvdBootInfo;
DVDEntry* gDvdEntries;
char* gDvdEntryNames;
u32 gDvdEntryCount;
u32 gDvdCurrentDir;
u32 gDvdLongNames;                  // allows more than 8.3 characters

#define NameOf(entry) (gDvdEntryNames + (gDvdEntries[entry].mKindAndName & 0xFFFFFF))

#define IS_FOLDER(entry) ((gDvdEntries[entry].mKindAndName & 0xFF000000) == 0 ? false : true)

static inline BOOL IsFolder(u32 entry) { return IS_FOLDER(entry); }

void DVDFsInit() {
    gDvdBootInfo = reinterpret_cast<OSBootInfo*>(0x80000000);
    gDvdEntries = static_cast<DVDEntry*>(gDvdBootInfo->mFileTable);
    if (gDvdEntries) {
        gDvdEntryCount = gDvdEntries[0].mLength;
        gDvdEntryNames = reinterpret_cast<char*>(&gDvdEntries[gDvdEntryCount]);
    }
}

// Whether the path goes on with this name, in capitals or not
static inline BOOL IsSame(const char* path, const char* name) {
    while (*name != '\0') {
        if (fn_80050D2C(*path++) != fn_80050D2C(*name++)) return false;
    }
    if (*path == '/' || *path == '\0') return true;
    return false;
}

s32 DVDConvertPathToEntrynum(const char* path) {
    const char* at;
    BOOL isFolder;
    u32 length;
    u32 folder;
    u32 i;
    const char* const whole = path;
    const char* ending;
    BOOL isLong;
    BOOL hasEnding;
    folder = gDvdCurrentDir;
    while (true) {
        if (*path == '\0') return folder;
        if (*path == '/') {
            folder = 0;
            path++;
            continue;
        }
        if (*path == '.') {
            if (path[1] == '.') {
                if (path[2] == '/') {
                    folder = gDvdEntries[folder].mStart;
                    path += 3;
                    continue;
                }
                if (path[2] == '\0') return gDvdEntries[folder].mStart;
            } else if (path[1] == '/') {
                path += 2;
                continue;
            } else if (path[1] == '\0') {
                return folder;
            }
        }

        if (!gDvdLongNames) {
            hasEnding = false;
            isLong = false;
            for (at = path; *at != '\0' && *at != '/'; at++) {
                if (*at == '.') {
                    if (at - path > 8 || hasEnding == true) {
                        isLong = true;
                        break;
                    }
                    ending = at + 1;
                    hasEnding = true;
                } else if (*at == ' ') {
                    isLong = true;
                }
            }
            if (hasEnding == true && at - ending > 3) isLong = true;
            if (isLong) {
                OSPanic("dvdfs.c", 0x175,
                        "DVDConvertEntrynumToPath(possibly DVDOpen or DVDChangeDir or DVDOpenDir): specified directory or "
                        "file (%s) doesn't match standard 8.3 format. This is a temporary restriction and will be removed soon\n",
                        whole);
            }
        } else {
            for (at = path; *at != '\0' && *at != '/'; at++) {}
        }

        isFolder = *at == '\0' ? false : true;
        length = at - path;
        for (i = folder + 1; i < gDvdEntries[folder].mLength; i = IsFolder(i) ? gDvdEntries[i].mLength : i + 1) {
            if (IsFolder(i) == false && isFolder == true) continue;
            if (IsSame(path, NameOf(i)) == true) goto found;
        }
        return -1;

    found:
        if (!isFolder) return i;
        folder = i;
        path += length + 1;
    }
}

BOOL fn_80038E10(const char* name, DVDFileInfo* file) {
    char folder[0x80];
    const s32 entry = DVDConvertPathToEntrynum(name);
    if (entry < 0) {
        DVDGetCurrentDir(folder, sizeof(folder));
        OSReport("Warning: DVDOpen(): file '%s' was not found under %s.\n", name, folder);
        return false;
    }
    if (IS_FOLDER(entry)) return false;
    file->mStart = gDvdEntries[entry].mStart;
    file->mLength = gDvdEntries[entry].mLength;
    file->mCallback = nullptr;
    file->mStatus = 0;
    return true;
}

BOOL fn_80038ED8(DVDFileInfo* file) {
    fn_8003B2DC(reinterpret_cast<DVDCommandBlock*>(file));
    return true;
}

static u32 CopyName(char* to, const char* from, u32 size) {
    u32 left = size;
    while (left != 0 && *from != '\0') {
        *to++ = *from++;
        left--;
    }
    return size - left;
}

// Returns how long the path is; as long as there is room if it doesn't fit
u32 DVDEntryToPath(u32 entry, char* path, u32 size) {
    if (entry == 0) return 0;
    const char* const name = NameOf(entry);
    u32 at = DVDEntryToPath(gDvdEntries[entry].mStart, path, size);
    if (at == size) return at;
    path[at++] = '/';
    at += CopyName(path + at, name, size - at);
    return at;
}

static BOOL DVDFolderToPath(u32 folder, char* path, u32 size) {
    u32 at = DVDEntryToPath(folder, path, size);
    if (at == size) {
        path[size - 1] = '\0';
        return false;
    }
    if (IsFolder(folder)) {
        if (at == size - 1) {
            path[at] = '\0';
            return false;
        }
        path[at++] = '/';
    }
    path[at] = '\0';
    return true;
}

BOOL DVDGetCurrentDir(char* path, u32 size) { return DVDFolderToPath(gDvdCurrentDir, path, size); }

BOOL DVDReadAsyncPrio(DVDFileInfo* file, void* to, s32 size, s32 offset, DVDCallback done, s32 priority) {
    if (!(0 <= offset && offset < file->mLength))
        OSPanic("dvdfs.c", 0x2DF, "DVDReadAsync(): specified area is out of the file  ");
    if (!(0 <= offset + size && offset + size < file->mLength + 32))
        OSPanic("dvdfs.c", 0x2E5, "DVDReadAsync(): specified area is out of the file  ");
    file->mCallback = done;
    fn_8003ACB0(reinterpret_cast<DVDCommandBlock*>(file), to, size, file->mStart + offset, DVDFileReadDone, priority);
    return true;
}

void DVDFileReadDone(s32 result, DVDCommandBlock* block) {
    DVDFileInfo* const file = reinterpret_cast<DVDFileInfo*>(block);
    if (file->mCallback) file->mCallback(result, file);
}
