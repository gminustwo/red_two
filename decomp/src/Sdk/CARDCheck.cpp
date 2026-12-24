#include "Sdk/CARDPriv.hpp"

#include "Sdk/Mem.hpp"
#include "Sdk/OSReset.hpp"
#include "System/Runtime.hpp"

// Whether what the card holds is in order, and repairing it from the second copy.

#ifdef __MWERKS__
#define SHIFT_RIGHT(x, n) ((x) >> (n))
#else
#define SHIFT_RIGHT(x, n) fn_8004FA94(x, n)     // the game's compiler calls this for the shift
#endif

#define NEXT_COVER(x) SHIFT_RIGHT((x) * 1103515245 + 12345, 16)

void CARDCheckSum(void* data, s32 size, u16* sum, u16* sumOfInverse) {
    u16* p = static_cast<u16*>(data);
    size /= s32(sizeof(u16));
    *sum = *sumOfInverse = 0;
    for (; size > 0; size--) {
        *sum += *p;
        *sumOfInverse += ~*p;
        p++;
    }
    if (*sum == 0xFFFF) *sum = 0;
    if (*sumOfInverse == 0xFFFF) *sumOfInverse = 0;
}

s32 CardVerifyId(CARDControl* card) {
    CARDIdBlock* id = reinterpret_cast<CARDIdBlock*>(card->mWorkArea);
    OSSramEx* sram;
    s64 cover;
    u16 sum;
    u16 sumOfInverse;
    s32 i;

    if (id->mDevice != 0 || id->mSize != card->mSize) return kCardBroken;
    CARDCheckSum(id, sizeof(CARDIdBlock) - 2 * sizeof(u16), &sum, &sumOfInverse);
    if (id->mSum != sum || id->mSumOfInverse != sumOfInverse) return kCardBroken;
    if (id->mEncoding != OSGetFontEncode()) return kCardEncoding;

    // It was made for the card with this number
    cover = *reinterpret_cast<s64*>(&id->mSerial[12]);
    sram = OSLockSramEx();
    for (i = 0; i < 12; i++) {
        cover = NEXT_COVER(cover);
        if (id->mSerial[i] != u8(sram->mFlashId[card - gCards][i] + cover)) {
            OSUnlockSramEx(false);
            return kCardBroken;
        }
        cover = NEXT_COVER(cover);
        cover &= 0x7FFF;
    }
    OSUnlockSramEx(false);
    return kCardReady;
}

// How many of the two copies are broken; to `number` goes the one to repair, or the older one
s32 CardVerifyDir(CARDControl* card, s32* number) {
    CARDDirEntry* dirs[2];
    CARDDirEnd* ends[2];
    u16 sum;
    u16 sumOfInverse;
    s32 i;
    s32 broken = 0;
    s32 which = 0;

    for (i = 0; i < 2; i++) {
        dirs[i] = reinterpret_cast<CARDDirEntry*>(card->mWorkArea + (1 + i) * kCardBlockSize);
        ends[i] = reinterpret_cast<CARDDirEnd*>(&dirs[i][kCardFiles]);
        CARDCheckSum(dirs[i], kCardBlockSize - 2 * sizeof(u16), &sum, &sumOfInverse);
        if (sum != ends[i]->mSum || sumOfInverse != ends[i]->mSumOfInverse) {
            card->mDir = nullptr;
            which = i;
            broken++;
        }
    }
    if (broken == 0) {
        if (!card->mDir) {
            if (ends[0]->mVersion - ends[1]->mVersion < 0) {
                which = 0;
            } else {
                which = 1;
            }
            card->mDir = dirs[which];
            fn_8000538C(dirs[which], dirs[which ^ 1], kCardBlockSize);
        } else {
            which = card->mDir == dirs[0] ? 0 : 1;
        }
    }
    if (number) *number = which;
    return broken;
}

s32 CardVerifyFat(CARDControl* card, s32* number) {
    u16* fats[2];
    u16* fat;
    u16 sum;
    u16 sumOfInverse;
    u16 block;
    u16 free;
    s32 i;
    s32 broken = 0;
    s32 which = 0;

    for (i = 0; i < 2; i++) {
        fat = fats[i] = reinterpret_cast<u16*>(card->mWorkArea + (3 + i) * kCardBlockSize);
        CARDCheckSum(&fat[kFatVersion], kCardBlockSize - 2 * sizeof(u16), &sum, &sumOfInverse);
        if (fat[kFatSum] != sum || fat[kFatSumOfInverse] != sumOfInverse) {
            card->mFat = nullptr;
            which = i;
            broken++;
            continue;
        }
        free = 0;
        for (block = kCardSystemBlocks; block < card->mBlocks; block++) {
            if (fat[block] == kFatEmpty) free++;
        }
        if (free != fat[kFatFree]) {
            card->mFat = nullptr;
            which = i;
            broken++;
            continue;
        }
    }
    if (broken == 0) {
        if (!card->mFat) {
            if (s16(fats[0][kFatVersion]) - s16(fats[1][kFatVersion]) < 0) {
                which = 0;
            } else {
                which = 1;
            }
            card->mFat = fats[which];
            fn_8000538C(fats[which], fats[which ^ 1], kCardBlockSize);
        } else {
            which = card->mFat == fats[0] ? 0 : 1;
        }
    }
    if (number) *number = which;
    return broken;
}

s32 CARDVerify(CARDControl* card) {
    s32 broken;
    s32 result = CardVerifyId(card);
    if (result < 0) return result;
    broken = CardVerifyDir(card, nullptr);
    broken += CardVerifyFat(card, nullptr);
    switch (broken) {
    case 0:
        return kCardReady;
    case 1:
        return kCardBroken;
    default:
        return kCardBroken;
    }
}

s32 CARDCheckAsync(s32 slot, s32* transferred, CARDCallback done) {
    CARDControl* card;
    CARDDirEntry* dirs[2];
    u16* fats[2];
    u16* counts;
    s32 fatNumber;
    s32 dirNumber;
    s32 broken;
    s32 file;
    s32 result;
    u16 block;
    u16 length;
    u16 free;
    BOOL fatRepaired = false;
    BOOL dirRepaired = false;
    BOOL fatChanged = false;

    if (transferred) *transferred = 0;
    result = CARDGetControl(slot, &card);
    if (result < 0) return result;
    result = CardVerifyId(card);
    if (result < 0) return CARDPutControl(card, result);
    broken = CardVerifyDir(card, &dirNumber);
    broken += CardVerifyFat(card, &fatNumber);
    if (broken > 1) return CARDPutControl(card, kCardBroken);

    dirs[0] = reinterpret_cast<CARDDirEntry*>(card->mWorkArea + 1 * kCardBlockSize);
    dirs[1] = reinterpret_cast<CARDDirEntry*>(card->mWorkArea + 2 * kCardBlockSize);
    fats[0] = reinterpret_cast<u16*>(card->mWorkArea + 3 * kCardBlockSize);
    fats[1] = reinterpret_cast<u16*>(card->mWorkArea + 4 * kCardBlockSize);
    switch (broken) {
    case 0:
        break;
    case 1:
        if (!card->mDir) {
            card->mDir = dirs[dirNumber];
            fn_8000538C(dirs[dirNumber], dirs[dirNumber ^ 1], kCardBlockSize);
            dirRepaired = true;
        } else {
            card->mFat = fats[fatNumber];
            fn_8000538C(fats[fatNumber], fats[fatNumber ^ 1], kCardBlockSize);
            fatRepaired = true;
        }
        break;
    }

    // Count in the other copy's place how many files use each block
    counts = fats[fatNumber ^ 1];
    fn_80005298(counts, 0, kCardBlockSize);
    for (file = 0; file < kCardFiles; file++) {
        CARDDirEntry* entry = &card->mDir[file];
        if (entry->mGameName[0] == 0xFF) continue;
        for (block = entry->mStartBlock, length = 0; block != kFatEnd && length < entry->mBlocks;
             block = card->mFat[block], length++) {
            if (block < kCardSystemBlocks || block >= card->mBlocks || ++counts[block] > 1) {
                return CARDPutControl(card, kCardBroken);
            }
        }
        if (length != entry->mBlocks || block != kFatEnd) return CARDPutControl(card, kCardBroken);
    }

    // A block of no file is free
    free = 0;
    for (block = kCardSystemBlocks; block < card->mBlocks; block++) {
        u16* entry = &card->mFat[block];
        const u16 next = *entry;
        if (counts[block] == 0) {
            if (next != kFatEmpty) {
                *entry = kFatEmpty;
                fatChanged = true;
            }
            free++;
        } else if ((next < kCardSystemBlocks || next >= card->mBlocks) && next != kFatEnd) {
            return CARDPutControl(card, kCardBroken);
        }
    }
    if (free != card->mFat[kFatFree]) {
        card->mFat[kFatFree] = free;
        fatChanged = true;
    }
    if (fatChanged) {
        CARDCheckSum(&card->mFat[kFatVersion], kCardBlockSize - 2 * sizeof(u16), &card->mFat[kFatSum],
                     &card->mFat[kFatSumOfInverse]);
    }
    fn_8000538C(fats[fatNumber ^ 1], fats[fatNumber], kCardBlockSize);

    if (dirRepaired) {
        if (transferred) *transferred = kCardBlockSize;
        return CARDUpdateDir(slot, done);
    }
    if (fatRepaired | fatChanged) {
        if (transferred) *transferred = kCardBlockSize;
        return CARDUpdateFat(slot, card->mFat, done);
    }
    CARDPutControl(card, kCardReady);
    if (done) {
        const BOOL enabled = OSDisableInterrupts();
        done(slot, kCardReady);
        OSRestoreInterrupts(enabled);
    }
    return kCardReady;
}

s32 CARDCheck(s32 slot) {
    s32 transferred;
    s32 result = CARDCheckAsync(slot, &transferred, CARDSyncCallback);
    if (result < 0 || &transferred == nullptr) return result;
    return CARDSync(slot);
}
