#include "Sdk/CARDPriv.hpp"

#include "Sdk/EXI.hpp"
#include "Sdk/OSReset.hpp"
#include "Sdk/OSTime.hpp"

// Memory cards: single commands over the serial bus, and who has the card.

enum { kCardFrequency = 4, kIdFrequency = 0 };
enum {
    kReadSegment = 0x52, kGetId = 0x00, kEnableInterrupt = 0x81, kReadStatus = 0x83, kClearStatus = 0x89,
    kEraseSector = 0xF1, kWritePage = 0xF2, kEraseCard = 0xF4
};
enum { kStatusFailed = 0x18 };          // erasing or writing

// How the card wants an address
#define SECTOR_HIGH(address) (((address) >> 17) & 0x7F)
#define SECTOR_LOW(address) (((address) >> 9) & 0xFF)
#define PAGE(address) (((address) >> 7) & 3)
#define PAGE_OFFSET(address) ((address) & 0x7F)

CARDControl gCards[kCardSlots];
CARDDiskId gCardAnyDisk;
const CARDDiskId* gCardDisk;

BOOL CARDReset(BOOL last);
OSResetFunction gCardReset = {CARDReset, 127, nullptr, nullptr};

void CARDDefaultCallback(s32 slot, s32 result) {}

void CARDSyncCallback(s32 slot, s32 result) {
    CARDControl* card = &gCards[slot];
    OSWakeupThread(&card->mWaiting);
}

void CARDPulledOut(s32 slot, OSContext* context) {
    CARDControl* card = &gCards[slot];
    CARDCallback callback;
    if (!card->mMounted) return;
    card->mMounted = false;
    card->mResult = kCardNoCard;
    EXISetExiCallback(slot, nullptr);
    OSCancelAlarm(&card->mAlarm);
    callback = card->mOnExi;
    if (callback) {
        card->mOnExi = nullptr;
        callback(slot, kCardNoCard);
    }
    // While it is being mounted the mounting itself fails
    callback = card->mOnDetach;
    if (callback && card->mStep >= 7) {
        card->mOnDetach = nullptr;
        callback(slot, kCardNoCard);
    }
}

s32 CardRetry(s32 slot);

void CARDExiInterrupt(s32 slot, OSContext* context) {
    CARDControl* card = &gCards[slot];
    CARDCallback callback;
    u8 status;
    s32 result;

    OSCancelAlarm(&card->mAlarm);
    if (!card->mMounted) return;
    if (!EXILock(slot, 0, nullptr)) {
        result = kCardFatal;
        goto fatal;
    }
    if ((result = CARDReadStatus(slot, &status)) < 0 || (result = CARDClearStatus(slot)) < 0) goto error;
    if ((result = (status & kStatusFailed) ? kCardIoError : kCardReady) == kCardIoError && --card->mRetries > 0) {
        result = CardRetry(slot);
        if (result >= 0) return;
        goto fatal;
    }

error:
    EXIUnlock(slot);
fatal:
    callback = card->mOnExi;
    if (callback) {
        card->mOnExi = nullptr;
        callback(slot, result);
    }
}

void CardTransferred(s32 slot, OSContext* context) {
    CARDControl* card = &gCards[slot];
    CARDCallback callback;
    BOOL failed = !EXIDeselect(slot);
    EXIUnlock(slot);
    callback = card->mOnTransfer;
    if (callback) {
        card->mOnTransfer = nullptr;
        callback(slot, (!failed && EXIProbe(slot)) ? kCardReady : kCardNoCard);
    }
}

void CARDBusFree(s32 slot, OSContext* context) {
    CARDControl* card = &gCards[slot];
    CARDCallback callback = card->mOnUnlock;
    if (callback) {
        card->mOnUnlock = nullptr;
        callback(slot, EXIProbe(slot) ? kCardUnlocked : kCardNoCard);
    }
}

s32 CARDReadId(s32 slot, u32* id) {
    BOOL failed;
    u32 command;
    if (!EXISelect(slot, 0, kIdFrequency)) return kCardNoCard;
    command = kGetId << 24;
    failed = !EXIImm(slot, &command, 2, kEXIWrite, nullptr);
    failed |= !EXISync(slot);
    failed |= !EXIImm(slot, id, 4, kEXIRead, nullptr);
    failed |= !EXISync(slot);
    failed |= !EXIDeselect(slot);
    if (failed) return kCardNoCard;
    if ((*id & 0xFFFF0000) || (*id & 3)) return kCardWrongDevice;
    return kCardReady;
}

s32 CARDEnableInterrupt(s32 slot, BOOL on) {
    BOOL failed;
    u32 command;
    if (!EXISelect(slot, 0, kCardFrequency)) return kCardNoCard;
    command = on ? 0x81010000 : 0x81000000;
    failed = !EXIImm(slot, &command, 2, kEXIWrite, nullptr);
    failed |= !EXISync(slot);
    failed |= !EXIDeselect(slot);
    return failed ? kCardNoCard : kCardReady;
}

s32 CARDReadStatus(s32 slot, u8* status) {
    BOOL failed;
    u32 command;
    if (!EXISelect(slot, 0, kCardFrequency)) return kCardNoCard;
    command = 0x83000000;
    failed = !EXIImm(slot, &command, 2, kEXIWrite, nullptr);
    failed |= !EXISync(slot);
    failed |= !EXIImm(slot, status, 1, kEXIRead, nullptr);
    failed |= !EXISync(slot);
    failed |= !EXIDeselect(slot);
    return failed ? kCardNoCard : kCardReady;
}

s32 CARDClearStatus(s32 slot) {
    BOOL failed;
    u32 command;
    if (!EXISelect(slot, 0, kCardFrequency)) return kCardNoCard;
    command = 0x89000000;
    failed = !EXIImm(slot, &command, 1, kEXIWrite, nullptr);
    failed |= !EXISync(slot);
    failed |= !EXIDeselect(slot);
    return failed ? kCardNoCard : kCardReady;
}

void CardTooLate(OSAlarm* alarm, OSContext* context) {
    s32 slot;
    CARDControl* card;
    CARDCallback callback;
    for (slot = 0; slot < kCardSlots; slot++) {
        card = &gCards[slot];
        if (alarm == &card->mAlarm) break;
    }
    if (!card->mMounted) return;
    EXISetExiCallback(slot, nullptr);
    callback = card->mOnExi;
    if (callback) {
        card->mOnExi = nullptr;
        callback(slot, kCardIoError);
    }
}

static inline void SetAlarmFor(CARDControl* card) {
    OSCancelAlarm(&card->mAlarm);
    switch (card->mCommand[0]) {
    case kWritePage:
        OSSetAlarm(&card->mAlarm, TICKS_OF_MS(100), CardTooLate);
        break;
    case 0xF3:
        break;
    case kEraseCard:
    case kEraseSector:
        OSSetAlarm(&card->mAlarm, s64(2) * TICKS_PER_SECOND * (card->mSectorSize / kCardBlockSize), CardTooLate);
        break;
    }
}

s32 CardRetry(s32 slot) {
    CARDControl* card = &gCards[slot];
    if (!EXISelect(slot, 0, kCardFrequency)) {
        EXIUnlock(slot);
        return kCardNoCard;
    }
    SetAlarmFor(card);
    if (!EXIImmEx(slot, card->mCommand, card->mCommandLength, kEXIWrite)) {
        EXIDeselect(slot);
        EXIUnlock(slot);
        return kCardNoCard;
    }
    if (card->mCommand[0] == kReadSegment &&
        !EXIImmEx(slot, card->mWorkArea + sizeof(CARDIdBlock), card->mLatency, kEXIWrite)) {
        EXIDeselect(slot);
        EXIUnlock(slot);
        return kCardNoCard;
    }
    if (card->mDmaType == 0xFFFFFFFF) {
        EXIDeselect(slot);
        EXIUnlock(slot);
        return kCardReady;
    }
    if (!EXIDma(slot, card->mBuffer, card->mCommand[0] == kReadSegment ? kCardSegment : kCardPage, card->mDmaType,
                CardTransferred)) {
        EXIDeselect(slot);
        EXIUnlock(slot);
        return kCardNoCard;
    }
    return kCardReady;
}

void CardUnlocked(s32 slot, s32 result) {
    CARDCallback callback;
    CARDControl* card = &gCards[slot];
    if (result >= 0) {
        card->mOnUnlock = CardUnlocked;
        if (!EXILock(slot, 0, CARDBusFree)) {
            result = kCardReady;
        } else {
            card->mOnUnlock = nullptr;
            result = CardRetry(slot);
        }
    }
    if (result < 0) {
        switch (card->mCommand[0]) {
        case kReadSegment:
            callback = card->mOnTransfer;
            if (callback) {
                card->mOnTransfer = nullptr;
                callback(slot, result);
            }
            break;
        case 0xF3:
            break;
        case kWritePage:
        case kEraseCard:
        case kEraseSector:
            callback = card->mOnExi;
            if (callback) {
                card->mOnExi = nullptr;
                callback(slot, result);
            }
            break;
        }
    }
}

s32 CardStart(s32 slot, CARDCallback onTransfer, CARDCallback onExi) {
    CARDControl* card = &gCards[slot];
    if (!card->mMounted) return kCardNoCard;
    if (onTransfer) card->mOnTransfer = onTransfer;
    if (onExi) card->mOnExi = onExi;
    card->mOnUnlock = CardUnlocked;
    if (!EXILock(slot, 0, CARDBusFree)) return kCardBusy;
    card->mOnUnlock = nullptr;
    if (!EXISelect(slot, 0, kCardFrequency)) {
        EXIUnlock(slot);
        return kCardNoCard;
    }
    SetAlarmFor(card);
    return kCardReady;
}

s32 CARDReadSegment(s32 slot, CARDCallback done) {
    s32 result;
    CARDControl* card = &gCards[slot];
    card->mCommand[0] = kReadSegment;
    card->mCommand[1] = SECTOR_HIGH(card->mAddress);
    card->mCommand[2] = SECTOR_LOW(card->mAddress);
    card->mCommand[3] = PAGE(card->mAddress);
    card->mCommand[4] = PAGE_OFFSET(card->mAddress);
    card->mCommandLength = 5;
    card->mDmaType = kEXIRead;
    card->mRetries = 0;
    result = CardStart(slot, done, nullptr);
    if (result == kCardBusy) return kCardReady;
    if (result < 0) return result;
    if (!EXIImmEx(slot, card->mCommand, card->mCommandLength, kEXIWrite) ||
        !EXIImmEx(slot, card->mWorkArea + sizeof(CARDIdBlock), card->mLatency, kEXIWrite) ||
        !EXIDma(slot, card->mBuffer, kCardSegment, card->mDmaType, CardTransferred)) {
        card->mOnTransfer = nullptr;
        EXIDeselect(slot);
        EXIUnlock(slot);
        return kCardNoCard;
    }
    return kCardReady;
}

s32 CARDWritePage(s32 slot, CARDCallback done) {
    s32 result;
    CARDControl* card = &gCards[slot];
    card->mCommand[0] = kWritePage;
    card->mCommand[1] = SECTOR_HIGH(card->mAddress);
    card->mCommand[2] = SECTOR_LOW(card->mAddress);
    card->mCommand[3] = PAGE(card->mAddress);
    card->mCommand[4] = PAGE_OFFSET(card->mAddress);
    card->mCommandLength = 5;
    card->mDmaType = kEXIWrite;
    card->mRetries = 3;
    result = CardStart(slot, nullptr, done);
    if (result == kCardBusy) return kCardReady;
    if (result < 0) return result;
    if (!EXIImmEx(slot, card->mCommand, card->mCommandLength, kEXIWrite) ||
        !EXIDma(slot, card->mBuffer, kCardPage, card->mDmaType, CardTransferred)) {
        card->mOnExi = nullptr;
        EXIDeselect(slot);
        EXIUnlock(slot);
        return kCardNoCard;
    }
    return kCardReady;
}

s32 CARDEraseSector(s32 slot, u32 address, CARDCallback done) {
    s32 result;
    s32 sent;
    CARDControl* card = &gCards[slot];
    card->mCommand[0] = kEraseSector;
    card->mCommand[1] = SECTOR_HIGH(address);
    card->mCommand[2] = SECTOR_LOW(address);
    card->mCommandLength = 3;
    card->mDmaType = 0xFFFFFFFF;            // nothing follows the command
    card->mRetries = 3;
    result = CardStart(slot, nullptr, done);
    if (result == kCardBusy) return kCardReady;
    if (result < 0) return result;
    sent = kCardReady;
    if (!EXIImmEx(slot, card->mCommand, card->mCommandLength, kEXIWrite)) {
        card->mOnExi = nullptr;
        sent = kCardNoCard;
    }
    EXIDeselect(slot);
    EXIUnlock(slot);
    return sent;
}

void CARDInit() {
    s32 slot;
    if (gCardDisk) return;
    DSPInit();
    OSInitAlarm();
    for (slot = 0; slot < kCardSlots; slot++) {
        CARDControl* card = &gCards[slot];
        card->mResult = kCardNoCard;
        OSInitThreadQueue(&card->mWaiting);
        OSCreateAlarm(&card->mAlarm);
    }
    CARDSetDisk(reinterpret_cast<const CARDDiskId*>(0x80000000));
    OSRegisterResetFunction(&gCardReset);
}

void CARDSetDisk(const CARDDiskId* disk) { gCardDisk = disk ? disk : &gCardAnyDisk; }

s32 CARDGetControl(s32 slot, CARDControl** out) {
    s32 result;
    BOOL enabled;
    CARDControl* card;
    if (slot < 0 || slot >= kCardSlots || !gCardDisk) return kCardFatal;
    enabled = OSDisableInterrupts();
    card = &gCards[slot];
    if (!card->mMounted) {
        result = kCardNoCard;
    } else if (card->mResult == kCardBusy) {
        result = kCardBusy;
    } else {
        card->mResult = kCardBusy;
        result = kCardReady;
        card->mOnApi = nullptr;
        *out = card;
    }
    OSRestoreInterrupts(enabled);
    return result;
}

s32 CARDPutControl(CARDControl* card, s32 result) {
    BOOL enabled = OSDisableInterrupts();
    if (card->mMounted) card->mResult = result;
    OSRestoreInterrupts(enabled);
    return result;
}

static inline s32 GetResult(s32 slot) {
    if (slot < 0 || slot >= kCardSlots) return kCardFatal;
    return gCards[slot].mResult;
}

s32 CARDFreeBlocks(s32 slot, s32* bytes, s32* files) {
    CARDControl* card;
    s32 result;
    u16* fat;
    CARDDirEntry* dir;
    u16 i;
    result = CARDGetControl(slot, &card);
    if (result < 0) return result;
    fat = CARDGetFat(card);
    dir = CARDGetDir(card);
    if (!fat || !dir) return CARDPutControl(card, kCardBroken);
    if (bytes) *bytes = card->mSectorSize * fat[kFatFree];
    if (files) {
        *files = 0;
        for (i = 0; i < kCardFiles; i++) {
            const CARDDirEntry* entry = &dir[i];
            if (entry->mFileName[0] == 0xFF) ++*files;
        }
    }
    return CARDPutControl(card, kCardReady);
}

s32 CARDSync(s32 slot) {
    CARDControl* card = &gCards[slot];
    s32 result;
    BOOL enabled = OSDisableInterrupts();
    while ((result = GetResult(slot)) == kCardBusy) OSSleepThread(&card->mWaiting);
    OSRestoreInterrupts(enabled);
    return result;
}

BOOL CARDReset(BOOL last) {
    if (!last) {
        if (CARDUnmount(0) == kCardBusy || CARDUnmount(1) == kCardBusy) return false;
    }
    return true;
}
