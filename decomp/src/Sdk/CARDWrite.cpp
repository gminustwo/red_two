#include "Sdk/CARDPriv.hpp"

#include "Sdk/OSTime.hpp"

void CARDEraseCallback(s32 slot, s32 result);

void CARDWriteCallback(s32 slot, s32 result) {
    CARDControl* const card = &gCards[slot];
    CARDCallback done;
    CARDFileInfo* file;
    if (result < 0) goto end;
    {
        file = card->mFile;
        if (file->mLength < 0) {
            result = kCardCanceled;
            goto end;
        }
        file->mLength -= card->mSectorSize;
        if (file->mLength <= 0) {
            CARDDirEntry* const entry = &CARDGetDir(card)[file->mNumber];
            entry->mTime = u32(OSGetTime() / TICKS_PER_SECOND);
            done = card->mOnApi;
            card->mOnApi = nullptr;
            result = CARDUpdateDir(slot, done);
        } else {
            const u16* const fat = CARDGetFat(card);
            file->mOffset += card->mSectorSize;
            file->mBlock = fat[file->mBlock];
            if (file->mBlock < kCardSystemBlocks || file->mBlock >= card->mBlocks) {
                result = kCardBroken;
                goto end;
            }
            result = CARDEraseSector(slot, card->mSectorSize * u32(file->mBlock), CARDEraseCallback);
        }
        if (result >= 0) return;
    }
end:
    done = card->mOnApi;
    card->mOnApi = nullptr;
    CARDPutControl(card, result);
    done(slot, result);
}

void CARDEraseCallback(s32 slot, s32 result) {
    CARDControl* const card = &gCards[slot];
    if (result >= 0) {
        const CARDFileInfo* const file = card->mFile;
        result = CARDWriteBlocks(slot, card->mSectorSize * u32(file->mBlock), card->mSectorSize, card->mBuffer, CARDWriteCallback);
        if (result >= 0) return;
    }
    const CARDCallback done = card->mOnApi;
    card->mOnApi = nullptr;
    CARDPutControl(card, result);
    done(slot, result);
}

s32 CARDWriteAsync(CARDFileInfo* file, const void* from, s32 length, s32 offset, CARDCallback done) {
    CARDControl* card;
    s32 result = CARDSeek(file, length, offset, &card);
    if (result < 0) return result;
    if ((offset & (card->mSectorSize - 1)) != 0 || (length & (card->mSectorSize - 1)) != 0) return CARDPutControl(card, kCardFatal);
    const CARDDirEntry* const entry = &CARDGetDir(card)[file->mNumber];
    result = CARDMayWrite(entry);
    if (result < 0) return CARDPutControl(card, result);

    DCStoreRange(reinterpret_cast<u32>(from), length);
    card->mOnApi = done != nullptr ? done : CARDDefaultCallback;
    card->mBuffer = static_cast<u8*>(const_cast<void*>(from));
    result = CARDEraseSector(file->mSlot, card->mSectorSize * u32(file->mBlock), CARDEraseCallback);
    if (result < 0) CARDPutControl(card, result);
    return result;
}

s32 CARDWrite(CARDFileInfo* file, const void* data, s32 size, s32 offset) {
    const s32 result = CARDWriteAsync(file, data, size, offset, CARDSyncCallback);
    if (result < 0) return result;
    return CARDSync(file->mSlot);
}
