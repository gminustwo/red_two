#include "Sdk/CARDPriv.hpp"

#include "Sdk/String.hpp"

BOOL CARDIsNamed(const CARDDirEntry* entry, const char* name) {
    const char* own = reinterpret_cast<const char*>(entry->mFileName);
    char letter;
    s32 left = 32;
    while (--left >= 0) {
        if (*own++ != (letter = *name++)) return false;
        if (letter == '\0') return true;
    }
    if (*name == '\0') return true;         // 32 letters without an end
    return false;
}

s32 CARDMayWrite(const CARDDirEntry* entry) {
    if (entry->mGameName[0] == 0xFF) return kCardNoFile;
    if (gCardDisk == &gCardAnyDisk || (fn_8005106C(entry->mGameName, gCardDisk->mGameName, 4) == 0 &&
                                       fn_8005106C(entry->mCompany, gCardDisk->mCompany, 2) == 0)) {
        return kCardReady;
    }
    return kCardNoPermission;
}

s32 CARDMayRead(const CARDDirEntry* entry) {
    if (entry->mGameName[0] == 0xFF) return kCardNoFile;
    if (entry->mPermission & 4) return kCardReady;
    return kCardNoPermission;
}

s32 CARDFindFile(CARDControl* card, const char* name, s32* number) {
    CARDDirEntry* dir;
    CARDDirEntry* entry;
    s32 i;
    s32 result;
    if (!card->mMounted) return kCardNoCard;
    dir = CARDGetDir(card);
    for (i = 0; i < kCardFiles; i++) {
        entry = &dir[i];
        result = CARDMayWrite(entry);
        if (result < 0) continue;
        if (CARDIsNamed(entry, name)) {
            *number = i;
            return kCardReady;
        }
    }
    return kCardNoFile;
}

s32 CARDOpen(s32 slot, const char* name, CARDFileInfo* file) {
    CARDControl* card;
    CARDDirEntry* entry;
    s32 number;
    s32 result;
    file->mSlot = -1;
    result = CARDGetControl(slot, &card);
    if (result < 0) return result;
    result = CARDFindFile(card, name, &number);
    if (result >= 0) {
        entry = &CARDGetDir(card)[number];
        if (!(entry->mStartBlock >= kCardSystemBlocks && entry->mStartBlock < card->mBlocks)) {
            result = kCardBroken;
        } else {
            file->mSlot = slot;
            file->mNumber = number;
            file->mOffset = 0;
            file->mBlock = entry->mStartBlock;
        }
    }
    return CARDPutControl(card, result);
}

s32 CARDClose(CARDFileInfo* file) {
    CARDControl* card;
    s32 result = CARDGetControl(file->mSlot, &card);
    if (result < 0) return result;
    file->mSlot = -1;
    return CARDPutControl(card, kCardReady);
}

BOOL fn_800470B8(const CARDControl* card, s32 number) { return false; }
