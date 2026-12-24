#include "Sdk/CARDPriv.hpp"

#include "Sdk/EXI.hpp"
#include "Sdk/OSReset.hpp"

// Getting a card ready: what it is, unlocking it, reading its system blocks.

enum { kStatusUnlocked = 0x40 };
enum { kStepUnlock, kStepUnlocked, kStepRead, kStepReady = kStepRead + kCardSystemBlocks };

// What the card's name says of it
#define SIZE_OF(id) ((id) & 0xFC)
#define SECTOR_SIZE_OF(id) kSectorSizes[((id) & 0x3800) >> 11]
#define LATENCY_OF(id) kLatencies[((id) & 0x700) >> 8]
extern const u32 kSectorSizes[8];
extern const u32 kLatencies[8];
const u32 kSectorSizes[8] = {0x2000, 0x4000, 0x8000, 0x10000, 0x20000, 0x40000, 0, 0};
const u32 kLatencies[8] = {4, 8, 16, 32, 64, 128, 256, 512};

s32 CARDProbeEx(s32 slot, s32* size, s32* sectorSize) {
    CARDControl* card;
    BOOL enabled;
    s32 result;
    s32 probe;
    u32 id;
    if (slot < 0 || slot >= kCardSlots) return kCardFatal;
    card = &gCards[slot];
    enabled = OSDisableInterrupts();
    probe = EXIProbeEx(slot);
    if (probe == -1) {
        result = kCardNoCard;
    } else if (probe == 0) {
        result = kCardBusy;
    } else if (card->mMounted) {
        if (card->mStep < kStepUnlocked) {
            result = kCardBusy;
        } else {
            if (size) *size = card->mSize;
            if (sectorSize) *sectorSize = card->mSectorSize;
            result = kCardReady;
        }
    } else if (EXIGetState(slot) & kEXIAttached) {
        result = kCardWrongDevice;
    } else if (!EXIGetID(slot, 0, &id)) {
        result = kCardBusy;
    } else if ((id & 0xFFFF0000) || (id & 3)) {
        result = kCardWrongDevice;
    } else {
        if (size) *size = SIZE_OF(id);
        if (sectorSize) *sectorSize = SECTOR_SIZE_OF(id);
        result = kCardReady;
    }
    OSRestoreInterrupts(enabled);
    return result;
}

s32 CardMountStep(s32 slot) {
    CARDControl* card = &gCards[slot];
    OSSramEx* sram;
    u32 id;
    s32 result;
    s32 step;
    s32 i;
    u8 status;
    u8 sum;

    if (card->mStep == kStepUnlock) {
        result = CARDReadId(slot, &id);
        if (result < 0) goto error;
        card->mSize = SIZE_OF(id);
        card->mSectorSize = SECTOR_SIZE_OF(id);
        card->mBlocks = card->mSize * 1024 * 1024 / 8 / card->mSectorSize;
        card->mLatency = LATENCY_OF(id);
        if (card->mSectorSize == 0 || card->mBlocks < 8) {
            result = kCardWrongDevice;
            goto error;
        }
        result = CARDClearStatus(slot);
        if (result < 0) goto error;
        result = CARDReadStatus(slot, &status);
        if (result < 0) goto error;
        if (!EXIProbe(slot)) {
            result = kCardNoCard;
            goto error;
        }
        if (!(status & kStatusUnlocked)) {
            result = CARDUnlock(slot, card->mId);
            if (result < 0) goto error;
            sram = OSLockSramEx();
            sum = 0;
            for (i = 0; i < s32(sizeof(card->mId)); i++) {
                sram->mFlashId[slot][i] = card->mId[i];
                sum += card->mId[i];
            }
            sram->mFlashIdSums[slot] = ~sum;
            OSUnlockSramEx(true);
            return result;
        }
        card->mStep = kStepUnlocked;
        sram = OSLockSramEx();
        sum = 0;
        for (i = 0; i < s32(sizeof(card->mId)); i++) sum += sram->mFlashId[slot][i];
        OSUnlockSramEx(false);
        if (sram->mFlashIdSums[slot] != u8(~sum)) {
            result = kCardIoError;
            goto error;
        }
    }
    if (card->mStep == kStepUnlocked) {
        card->mStep = kStepRead;
        result = CARDEnableInterrupt(slot, true);
        if (result < 0) goto error;
        EXISetExiCallback(slot, CARDExiInterrupt);
        EXIUnlock(slot);
        DCInvalidateRange(reinterpret_cast<u32>(card->mWorkArea), kCardSystemBlocks * kCardBlockSize);
    }
    step = card->mStep - kStepRead;
    result = CARDReadBlocks(slot, card->mSectorSize * step, kCardBlockSize, card->mWorkArea + step * kCardBlockSize,
                            CARDMountCallback);
    if (result < 0) CARDPutControl(card, result);
    return result;

error:
    EXIUnlock(slot);
    CARDDoUnmount(slot, result);
    return result;
}

void CARDMountCallback(s32 slot, s32 result) {
    CARDControl* card = &gCards[slot];
    CARDCallback callback;
    switch (result) {
    case kCardReady:
        if (++card->mStep < kStepReady) {
            result = CardMountStep(slot);
            if (result >= 0) return;
        } else {
            result = CARDVerify(card);
        }
        break;
    case kCardUnlocked:
        result = CardMountStep(slot);
        if (result >= 0) return;
        break;
    case kCardIoError:
    case kCardNoCard:
        CARDDoUnmount(slot, result);
        break;
    }
    callback = card->mOnApi;
    card->mOnApi = nullptr;
    CARDPutControl(card, result);
    callback(slot, result);
}

s32 CARDMountAsync(s32 slot, void* workArea, CARDCallback detached, CARDCallback done) {
    CARDControl* card;
    BOOL enabled;
    if (slot < 0 || slot >= kCardSlots) return kCardFatal;
    card = &gCards[slot];
    enabled = OSDisableInterrupts();
    if (card->mResult == kCardBusy) {
        OSRestoreInterrupts(enabled);
        return kCardBusy;
    }
    if (!card->mMounted && (EXIGetState(slot) & kEXIAttached)) {
        OSRestoreInterrupts(enabled);
        return kCardWrongDevice;
    }
    card->mResult = kCardBusy;
    card->mWorkArea = static_cast<u8*>(workArea);
    card->mOnDetach = detached;
    card->mOnApi = done ? done : CARDDefaultCallback;
    card->mOnExi = nullptr;
    if (!card->mMounted && !EXIAttach(slot, CARDPulledOut)) {
        card->mResult = kCardNoCard;
        OSRestoreInterrupts(enabled);
        return kCardNoCard;
    }
    card->mStep = kStepUnlock;
    card->mMounted = true;
    EXISetExiCallback(slot, nullptr);
    OSCancelAlarm(&card->mAlarm);
    card->mDir = nullptr;
    card->mFat = nullptr;
    OSRestoreInterrupts(enabled);

    card->mOnUnlock = CARDMountCallback;
    if (!EXILock(slot, 0, CARDBusFree)) return kCardReady;
    card->mOnUnlock = nullptr;
    return CardMountStep(slot);
}

s32 CARDMount(s32 slot, void* workArea, void (*detached)(s32 slot, s32 result)) {
    s32 result = CARDMountAsync(slot, workArea, detached, CARDSyncCallback);
    if (result < 0) return result;
    return CARDSync(slot);
}

void CARDDoUnmount(s32 slot, s32 result) {
    CARDControl* card = &gCards[slot];
    BOOL enabled = OSDisableInterrupts();
    if (card->mMounted) {
        EXISetExiCallback(slot, nullptr);
        EXIDetach(slot);
        OSCancelAlarm(&card->mAlarm);
        card->mMounted = false;
        card->mResult = result;
        card->mStep = kStepUnlock;
    }
    OSRestoreInterrupts(enabled);
}

s32 CARDUnmount(s32 slot) {
    CARDControl* card;
    s32 result = CARDGetControl(slot, &card);
    if (result < 0) return result;
#ifndef __MWERKS__
    [[clang::always_inline]]
#endif
    CARDDoUnmount(slot, kCardNoCard);
    return kCardReady;
}
