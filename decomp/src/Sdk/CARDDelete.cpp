#include "Sdk/CARDPriv.hpp"

#include "Sdk/Mem.hpp"

void CARDDeleteCallback(s32 slot, s32 result) {
    CARDControl* const card = &gCards[slot];
    const CARDCallback done = card->mOnApi;
    card->mOnApi = nullptr;
    if (result >= 0) {
        result = CARDFreeChain(slot, card->mStartBlock, done);
        if (result >= 0) return;
    }
    CARDPutControl(card, result);
    if (done != nullptr) done(slot, result);
}

s32 CARDDeleteAsync(s32 slot, const char* name, CARDCallback done) {
    CARDControl* card;
    s32 number;
    s32 result = CARDGetControl(slot, &card);
    if (result < 0) return result;
    result = CARDFindFile(card, name, &number);
    if (result < 0) return CARDPutControl(card, result);
    if (fn_800470B8(card, number)) return CARDPutControl(card, kCardBusy);

    CARDDirEntry* const entry = &CARDGetDir(card)[number];
    card->mStartBlock = entry->mStartBlock;
    fn_80005298(entry, 0xFF, sizeof(CARDDirEntry));
    card->mOnApi = done != nullptr ? done : CARDDefaultCallback;
    result = CARDUpdateDir(slot, CARDDeleteCallback);
    if (result < 0) CARDPutControl(card, result);
    return result;
}

s32 CARDDelete(s32 slot, const char* name) {
    const s32 result = CARDDeleteAsync(slot, name, CARDSyncCallback);
    if (result < 0) return result;
    return CARDSync(slot);
}
