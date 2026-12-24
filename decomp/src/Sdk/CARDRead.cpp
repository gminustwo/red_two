#include "Sdk/CARDPriv.hpp"

s32 CARDSeek(CARDFileInfo* file, s32 length, s32 offset, CARDControl** out) {
    CARDControl* card;
    const s32 result = CARDGetControl(file->mSlot, &card);
    if (result < 0) return result;
    if (file->mBlock < kCardSystemBlocks || file->mBlock >= card->mBlocks || card->mBlocks * card->mSectorSize <= file->mOffset) {
        return CARDPutControl(card, kCardFatal);
    }
    const CARDDirEntry* const dir = CARDGetDir(card);
    const CARDDirEntry* const entry = &dir[file->mNumber];
    if (entry->mBlocks * card->mSectorSize <= offset || entry->mBlocks * card->mSectorSize < offset + length) {
        return CARDPutControl(card, kCardLimit);
    }
    card->mFile = file;
    file->mLength = length;
    if (offset < file->mOffset) {
        file->mOffset = 0;
        file->mBlock = entry->mStartBlock;
        if (file->mBlock < kCardSystemBlocks || file->mBlock >= card->mBlocks) return CARDPutControl(card, kCardBroken);
    }
    const u16* const fat = CARDGetFat(card);
    while (u32(file->mOffset) < (offset & ~u32(card->mSectorSize - 1))) {
        file->mOffset += card->mSectorSize;
        file->mBlock = fat[file->mBlock];
        if (file->mBlock < kCardSystemBlocks || file->mBlock >= card->mBlocks) return CARDPutControl(card, kCardBroken);
    }
    file->mOffset = offset;
    *out = card;
    return kCardReady;
}

void CARDReadCallback(s32 slot, s32 result) {
    CARDControl* const card = &gCards[slot];
    if (result < 0) goto end;
    {
        CARDFileInfo* const file = card->mFile;
        if (file->mLength < 0) {
            result = kCardCanceled;
            goto end;
        }
        const s32 length = (u32(file->mOffset + card->mSectorSize) & ~(card->mSectorSize - 1)) - file->mOffset;
        file->mLength -= length;
        if (file->mLength <= 0) goto end;
        const u16* const fat = CARDGetFat(card);
        file->mOffset += length;
        file->mBlock = fat[file->mBlock];
        if (file->mBlock < kCardSystemBlocks || file->mBlock >= card->mBlocks) {
            result = kCardBroken;
            goto end;
        }
        result = CARDReadBlocks(slot, card->mSectorSize * u32(file->mBlock),
                                file->mLength < card->mSectorSize ? file->mLength : card->mSectorSize, card->mBuffer,
                                CARDReadCallback);
        if (result >= 0) return;
    }
end:
    const CARDCallback done = card->mOnApi;
    card->mOnApi = nullptr;
    CARDPutControl(card, result);
    done(slot, result);
}

s32 CARDReadAsync(CARDFileInfo* file, void* to, s32 length, s32 offset, CARDCallback done) {
    if ((offset & (kCardSegment - 1)) != 0 || (length & (kCardSegment - 1)) != 0) return kCardFatal;
    CARDControl* card;
    s32 result = CARDSeek(file, length, offset, &card);
    if (result < 0) return result;
    const CARDDirEntry* const entry = &CARDGetDir(card)[file->mNumber];
    result = CARDMayWrite(entry);
    if (result == kCardNoPermission) result = CARDMayRead(entry);
    if (result < 0) return CARDPutControl(card, result);

    DCInvalidateRange(reinterpret_cast<u32>(to), length);
    card->mOnApi = done != nullptr ? done : CARDDefaultCallback;
    offset = file->mOffset & (card->mSectorSize - 1);
    length = length < card->mSectorSize - offset ? length : card->mSectorSize - offset;
    result = CARDReadBlocks(file->mSlot, card->mSectorSize * u32(file->mBlock) + offset, length, to, CARDReadCallback);
    if (result < 0) CARDPutControl(card, result);
    return result;
}

s32 CARDRead(CARDFileInfo* file, void* data, s32 size, s32 offset) {
    const s32 result = CARDReadAsync(file, data, size, offset, CARDSyncCallback);
    if (result < 0) return result;
    return CARDSync(file->mSlot);
}
