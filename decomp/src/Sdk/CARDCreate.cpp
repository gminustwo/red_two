#include "Sdk/CARDPriv.hpp"

#include "Sdk/Mem.hpp"
#include "Sdk/OSTime.hpp"
#include "Sdk/String.hpp"

void CARDCreateCallback(s32 slot, s32 result) {
    CARDControl* const card = &gCards[slot];
    CARDDirEntry* entry;
    const CARDCallback done = card->mOnApi;
    card->mOnApi = nullptr;
    if (result >= 0) {
        entry = &CARDGetDir(card)[card->mFreeEntry];
        fn_8000538C(entry->mGameName, gCardDisk->mGameName, sizeof(entry->mGameName));
        fn_8000538C(entry->mCompany, gCardDisk->mCompany, sizeof(entry->mCompany));
        entry->mPermission = 4;
        entry->mCopies = 0;
        entry->mStartBlock = card->mStartBlock;
        entry->mBannerFormat = 0;
        entry->mIconAt = 0xFFFFFFFF;
        entry->mIconFormat = 0;
        entry->mIconSpeed = 0;
        entry->mCommentAt = 0xFFFFFFFF;
        entry->mIconSpeed = (entry->mIconSpeed & ~3) | 1;
        card->mFile->mOffset = 0;
        card->mFile->mBlock = entry->mStartBlock;
        entry->mTime = u32(OSGetTime() / TICKS_PER_SECOND);
        result = CARDUpdateDir(slot, done);
        if (result >= 0) return;
    }
    CARDPutControl(card, result);
    if (done != nullptr) done(slot, result);
}

s32 CARDCreateAsync(s32 slot, const char* name, u32 size, CARDFileInfo* file, CARDCallback done) {
    if (fn_800531C8(name) > 32) return kCardNameTooLong;
    CARDControl* card;
    s32 result = CARDGetControl(slot, &card);
    if (result < 0) return result;
    if (size == 0 || size % card->mSectorSize != 0) return kCardFatal;

    CARDDirEntry* dir;
    u16 empty = 0xFFFF;
    dir = CARDGetDir(card);
    for (u16 i = 0; i < kCardFiles; i++) {
        CARDDirEntry* const entry = &dir[i];
        if (entry->mGameName[0] == 0xFF) {
            if (empty == 0xFFFF) empty = i;
        } else if (fn_8005106C(entry->mGameName, gCardDisk->mGameName, 4) == 0 &&
                   fn_8005106C(entry->mCompany, gCardDisk->mCompany, 2) == 0 && CARDIsNamed(entry, name)) {
            return CARDPutControl(card, kCardExists);
        }
    }
    if (empty == 0xFFFF) return CARDPutControl(card, kCardNoEntry);
    const u16* const fat = CARDGetFat(card);
    if (card->mSectorSize * fat[kFatFree] < size) return CARDPutControl(card, kCardNoSpace);

    card->mOnApi = done != nullptr ? done : CARDDefaultCallback;
    card->mFreeEntry = empty;
    CARDDirEntry* const entry = &dir[empty];
    entry->mBlocks = size / card->mSectorSize;
    fn_800530D0(reinterpret_cast<char*>(entry->mFileName), name, sizeof(entry->mFileName));
    card->mFile = file;
    file->mSlot = slot;
    file->mNumber = empty;
    result = CARDAllocBlocks(slot, size / card->mSectorSize, CARDCreateCallback);
    if (result < 0) return CARDPutControl(card, result);
    return result;
}

s32 CARDCreate(s32 slot, const char* name, u32 size, CARDFileInfo* file) {
    const s32 result = CARDCreateAsync(slot, name, size, file, CARDSyncCallback);
    if (result < 0) return result;
    return CARDSync(slot);
}
