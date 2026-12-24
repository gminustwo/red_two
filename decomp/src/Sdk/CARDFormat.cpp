#include "Sdk/CARDPriv.hpp"

#include "Sdk/Hardware.hpp"
#include "Sdk/Mem.hpp"
#include "Sdk/OSReset.hpp"
#include "System/Runtime.hpp"

// Making a card's system blocks anew, which loses all files.

#ifdef __MWERKS__
#define SHIFT_RIGHT(x, n) ((x) >> (n))
#else
#define SHIFT_RIGHT(x, n) fn_8004FA94(x, n)     // the game's compiler calls this for the shift
#endif

#define NEXT_COVER(x) SHIFT_RIGHT((x) * 1103515245 + 12345, 16)

void CardFormatStep(s32 slot, s32 result) {
    CARDControl* card = &gCards[slot];
    CARDCallback callback;
    s32 block;
    if (result < 0) goto done;
    card->mStep++;
    if (card->mStep < kCardSystemBlocks) {
        result = CARDEraseSector(slot, card->mSectorSize * card->mStep, CardFormatStep);
        if (result >= 0) return;
        goto done;
    }
    if (card->mStep < 2 * kCardSystemBlocks) {
        block = card->mStep - kCardSystemBlocks;
        result = CARDWriteBlocks(slot, card->mSectorSize * block, kCardBlockSize, card->mWorkArea + block * kCardBlockSize,
                                 CardFormatStep);
        if (result >= 0) return;
        goto done;
    }
    card->mDir = reinterpret_cast<CARDDirEntry*>(card->mWorkArea + 1 * kCardBlockSize);
    fn_8000538C(card->mDir, card->mWorkArea + 2 * kCardBlockSize, kCardBlockSize);
    card->mFat = reinterpret_cast<u16*>(card->mWorkArea + 3 * kCardBlockSize);
    fn_8000538C(card->mFat, card->mWorkArea + 4 * kCardBlockSize, kCardBlockSize);

done:
    callback = card->mOnApi;
    card->mOnApi = nullptr;
    CARDPutControl(card, result);
    callback(slot, result);
}

s32 CARDFormatAsync(s32 slot, CARDCallback done) {
    CARDControl* card;
    CARDIdBlock* id;
    CARDDirEntry* dir;
    CARDDirEnd* end;
    u16* fat;
    OSSram* sram;
    OSSramEx* sramEx;
    s64 time;
    s64 cover;
    s32 result;
    s16 i;
    u16 video;

    result = CARDGetControl(slot, &card);
    if (result < 0) return result;

    id = reinterpret_cast<CARDIdBlock*>(card->mWorkArea);
    fn_80005298(id, 0xFF, kCardBlockSize);
    video = gViRegs[0x37];
    id->mEncoding = OSGetFontEncode();
    sram = OSLockSram();
    *reinterpret_cast<u32*>(&id->mSerial[0x14]) = sram->mCounterBias;
    *reinterpret_cast<u32*>(&id->mSerial[0x18]) = sram->mLanguage;
    OSUnlockSram(false);
    cover = time = OSGetTime();
    sramEx = OSLockSramEx();
    for (i = 0; i < 12; i++) {
        cover = NEXT_COVER(cover);
        id->mSerial[i] = sramEx->mFlashId[slot][i] + cover;
        cover = NEXT_COVER(cover);
        cover &= 0x7FFF;
    }
    OSUnlockSramEx(false);
    *reinterpret_cast<u32*>(&id->mSerial[0x1C]) = video;
    *reinterpret_cast<s64*>(&id->mSerial[0x0C]) = time;
    id->mDevice = 0;
    id->mSize = card->mSize;
    CARDCheckSum(id, sizeof(CARDIdBlock) - 2 * sizeof(u16), &id->mSum, &id->mSumOfInverse);

    for (i = 0; i < 2; i++) {
        dir = reinterpret_cast<CARDDirEntry*>(card->mWorkArea + (1 + i) * kCardBlockSize);
        fn_80005298(dir, 0xFF, kCardBlockSize);
        end = reinterpret_cast<CARDDirEnd*>(&dir[kCardFiles]);
        end->mVersion = i;
        CARDCheckSum(dir, kCardBlockSize - 2 * sizeof(u16), &end->mSum, &end->mSumOfInverse);
    }
    for (i = 0; i < 2; i++) {
        fat = reinterpret_cast<u16*>(card->mWorkArea + (3 + i) * kCardBlockSize);
        fn_80005298(fat, 0, kCardBlockSize);
        fat[kFatVersion] = i;
        fat[kFatFree] = card->mBlocks - kCardSystemBlocks;
        fat[kFatLast] = kCardSystemBlocks - 1;
        CARDCheckSum(&fat[kFatVersion], kCardBlockSize - 2 * sizeof(u16), &fat[kFatSum], &fat[kFatSumOfInverse]);
    }

    card->mOnApi = done ? done : CARDDefaultCallback;
    DCStoreRange(reinterpret_cast<u32>(card->mWorkArea), kCardSystemBlocks * kCardBlockSize);
    card->mStep = 0;
    result = CARDEraseSector(slot, card->mSectorSize * card->mStep, CardFormatStep);
    if (result < 0) CARDPutControl(card, result);
    return result;
}

s32 CARDFormat(s32 slot) {
    s32 result = CARDFormatAsync(slot, CARDSyncCallback);
    if (result < 0) return result;
    return CARDSync(slot);
}
