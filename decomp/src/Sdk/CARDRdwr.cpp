#include "Sdk/CARDPriv.hpp"

// Reading and writing any number of segments or pages, one after the other.

void CardSegmentRead(s32 slot, s32 result) {
    CARDControl* card = &gCards[slot];
    CARDCallback callback;
    if (result < 0) goto done;
    card->mTransferred += kCardSegment;
    card->mAddress += kCardSegment;
    card->mBuffer += kCardSegment;
    if (--card->mRepeat <= 0) goto done;
    result = CARDReadSegment(slot, CardSegmentRead);
    if (result >= 0) return;

done:
    if (!card->mOnApi) CARDPutControl(card, result);
    callback = card->mOnBlocks;
    if (callback) {
        card->mOnBlocks = nullptr;
        callback(slot, result);
    }
}

s32 CARDReadBlocks(s32 slot, u32 address, s32 size, void* to, CARDCallback done) {
    CARDControl* card = &gCards[slot];
    if (!card->mMounted) return kCardNoCard;
    card->mOnBlocks = done;
    card->mRepeat = u32(size) / kCardSegment;
    card->mAddress = address;
    card->mBuffer = static_cast<u8*>(to);
    return CARDReadSegment(slot, CardSegmentRead);
}

void CardPageWritten(s32 slot, s32 result) {
    CARDControl* card = &gCards[slot];
    CARDCallback callback;
    if (result < 0) goto done;
    card->mTransferred += kCardPage;
    card->mAddress += kCardPage;
    card->mBuffer += kCardPage;
    if (--card->mRepeat <= 0) goto done;
    result = CARDWritePage(slot, CardPageWritten);
    if (result >= 0) return;

done:
    if (!card->mOnApi) CARDPutControl(card, result);
    callback = card->mOnBlocks;
    if (callback) {
        card->mOnBlocks = nullptr;
        callback(slot, result);
    }
}

s32 CARDWriteBlocks(s32 slot, u32 address, s32 size, void* from, CARDCallback done) {
    CARDControl* card = &gCards[slot];
    if (!card->mMounted) return kCardNoCard;
    card->mOnBlocks = done;
    card->mRepeat = u32(size) / kCardPage;
    card->mAddress = address;
    card->mBuffer = static_cast<u8*>(from);
    return CARDWritePage(slot, CardPageWritten);
}
