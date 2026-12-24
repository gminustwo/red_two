#include "Sdk/EXI.hpp"

#include "Sdk/Hardware.hpp"
#include "Sdk/OSTime.hpp"
#include "Sdk/String.hpp"

enum { kNumChannels = 3, kRegisters = 5, kMostWaiting = 3 };

// One channel's registers
enum { kStatus, kDmaAddress, kDmaSize, kControl, kImmediate };
#define REG(channel, name) gExiRegs[(channel) * kRegisters + (name)]

enum {                                      // kStatus
    kDeviceMask = 0x1, kDeviceInterrupt = 0x2, kTransferMask = 0x4, kTransferInterrupt = 0x8,
    kFrequency = 0x70, kSelected = 0x380,
    kCardMask = 0x400, kCardInterrupt = 0x800, kCardThere = 0x1000,
    kMasks = kDeviceMask | kTransferMask | kCardMask
};
enum { kKeepStatus = kMasks | kFrequency | kSelected };         // all but the interrupts, which writing 1 ends

struct EXIWaiting {
    u32 mDevice;
    EXICallback mCallback;
};

struct EXIChannel {
    EXICallback mDeviceCallback;
    EXICallback mTransferCallback;
    EXICallback mCardCallback;              // when the card is pulled out
    volatile u32 mState;                    // +0x0C
    s32 mReadSize;                          // of a short transfer that reads
    u8* mReadData;
    u32 mDevice;                            // +0x18: the one it is locked for
    s32 mNumWaiting;
    EXIWaiting mWaiting[kMostWaiting];      // +0x20: for the lock
};
CHECK_SIZEOF(EXIChannel, 0x38);

EXIChannel gExi[kNumChannels];

// Since when a card is in the slot, in tenths of a second; kept in low memory.
#ifdef __MWERKS__
u32 gCardTimes[2] : 0x800030C0;
#else
#define gCardTimes (reinterpret_cast<u32*>(0x800030C0))
#endif

// Interrupts 9 to 16: device, transfer and card of the channels
#define DEVICE_BIT(channel) (0x400000u >> (channel) * 3)
#define TRANSFER_BIT(channel) (0x200000u >> (channel) * 3)
#define CARD_BIT(channel) (0x100000u >> (channel) * 3)
#define ALL_BITS(channel) (0x700000u >> (channel) * 3)
enum { kDebuggerInterrupt = 25, kDebuggerBit = 0x40 };

u32 EXIClearInterrupts(s32 channel, BOOL device, BOOL transfer, BOOL card);

void EXIUpdateInterruptMask(s32 channel, EXIChannel* exi) {
    EXIChannel* const third = &gExi[2];
    switch (channel) {
    case 0:                                 // the third channel's device reports here
        if ((!exi->mDeviceCallback && !third->mDeviceCallback) || (exi->mState & kEXILocked))
            OSMaskInterrupts(0x410000);
        else
            OSUnmaskInterrupts(0x410000);
        break;
    case 1:
        if (!exi->mDeviceCallback || (exi->mState & kEXILocked))
            OSMaskInterrupts(0x80000);
        else
            OSUnmaskInterrupts(0x80000);
        break;
    case 2:
        if (!OSGetInterruptHandler(kDebuggerInterrupt) || (exi->mState & kEXILocked))
            OSMaskInterrupts(kDebuggerBit);
        else
            OSUnmaskInterrupts(kDebuggerBit);
        break;
    }
}

static inline void EXIFinish(s32 channel) {
    EXIChannel* const exi = &gExi[channel];
    if (exi->mState & kEXIBusy) {
        u8* data;
        u32 word;
        s32 i;
        s32 size;
        if ((exi->mState & kEXIImmediate) && (size = exi->mReadSize) != 0) {
            data = exi->mReadData;
            word = REG(channel, kImmediate);
            for (i = 0; i < size; i++) *data++ = u8(word >> (3 - i) * 8);
        }
        exi->mState &= ~kEXIBusy;
    }
}

BOOL EXIImm(s32 channel, void* data, s32 size, u32 type, EXICallback done) {
    EXIChannel* const exi = &gExi[channel];
    const BOOL enabled = OSDisableInterrupts();
    if ((exi->mState & kEXIBusy) || !(exi->mState & kEXISelected)) {
        OSRestoreInterrupts(enabled);
        return false;
    }
    exi->mTransferCallback = done;
    if (exi->mTransferCallback) {
        EXIClearInterrupts(channel, false, true, false);
        OSUnmaskInterrupts(TRANSFER_BIT(channel));
    }
    exi->mState |= kEXIImmediate;
    if (type != kEXIRead) {
        u32 word = 0;
        for (long i = 0; i < size; i++) word |= static_cast<u8*>(data)[i] << (3 - i) * 8;
        REG(channel, kImmediate) = word;
    }
    exi->mReadData = static_cast<u8*>(data);
    exi->mReadSize = type != kEXIWrite ? size : 0;
    REG(channel, kControl) = type << 2 | 1 | (size - 1) << 4;
    OSRestoreInterrupts(enabled);
    return true;
}

BOOL EXIImmEx(s32 channel, void* data, s32 size, u32 type) {
    while (size) {
        const s32 part = size < 4 ? size : 4;
        if (!EXIImm(channel, data, part, type, nullptr)) return false;
        if (!EXISync(channel)) return false;
        data = static_cast<u8*>(data) + part;
        size -= part;
    }
    return true;
}

BOOL EXIDma(s32 channel, void* data, s32 size, u32 type, EXICallback done) {
    EXIChannel* const exi = &gExi[channel];
    const BOOL enabled = OSDisableInterrupts();
    if ((exi->mState & kEXIBusy) || !(exi->mState & kEXISelected)) {
        OSRestoreInterrupts(enabled);
        return false;
    }
    exi->mTransferCallback = done;
    if (exi->mTransferCallback) {
        EXIClearInterrupts(channel, false, true, false);
        OSUnmaskInterrupts(TRANSFER_BIT(channel));
    }
    exi->mState |= kEXIDma;
    REG(channel, kDmaAddress) = u32(data) & 0x03FFFFE0;
    REG(channel, kDmaSize) = size;
    REG(channel, kControl) = type << 2 | 3;
    OSRestoreInterrupts(enabled);
    return true;
}

BOOL EXISync(s32 channel) {
    EXIChannel* const exi = &gExi[channel];
    BOOL ok = false;
    while (exi->mState & kEXISelected) {
        if (REG(channel, kControl) & 1) continue;
        const BOOL enabled = OSDisableInterrupts();
        if (exi->mState & kEXISelected) {
            EXIFinish(channel);
            // What an empty development board answers doesn't count.
            if (OSGetDIConfig() != 0xFF || exi->mReadSize != 4 || (REG(channel, kStatus) & kFrequency)
                || REG(channel, kImmediate) != 0x01010000)
                ok = true;
        }
        OSRestoreInterrupts(enabled);
        break;
    }
    return ok;
}

u32 EXIClearInterrupts(s32 channel, BOOL device, BOOL transfer, BOOL card) {
    u32 status;
    const u32 old = status = REG(channel, kStatus);
    status &= kKeepStatus;
    if (device) status |= kDeviceInterrupt;
    if (transfer) status |= kTransferInterrupt;
    if (card) status |= kCardInterrupt;
    REG(channel, kStatus) = status;
    return old;
}

EXICallback EXISetExiCallback(s32 channel, EXICallback callback) {
    EXIChannel* const exi = &gExi[channel];
    EXICallback old;
    const BOOL enabled = OSDisableInterrupts();
    old = exi->mDeviceCallback;
    exi->mDeviceCallback = callback;
    if (channel != 2)
        EXIUpdateInterruptMask(channel, exi);
    else
        EXIUpdateInterruptMask(0, &gExi[0]);
    OSRestoreInterrupts(enabled);
    return old;
}

BOOL EXIProbe(s32 channel) {
    EXIChannel* const exi = &gExi[channel];
    if (channel == 2) return true;

    BOOL enabled;
    BOOL there = true;
    enabled = OSDisableInterrupts();
    const u32 status = REG(channel, kStatus);
    if (!(exi->mState & kEXIAttached)) {
        if (status & kCardInterrupt) {      // pulled out in between
            EXIClearInterrupts(channel, false, false, true);
            gCardTimes[channel] = 0;
        }
        if (status & kCardThere) {
            const u32 now = u32(MS_OF_TICKS(OSGetTime()) / 100) + 1;
            if (gCardTimes[channel] == 0) gCardTimes[channel] = now;
            if (s32(now - gCardTimes[channel]) < 3) there = false;
        } else {
            gCardTimes[channel] = 0;
            there = false;
        }
    } else if (!(status & kCardThere) || (status & kCardInterrupt)) {
        gCardTimes[channel] = 0;
        there = false;
    }
    OSRestoreInterrupts(enabled);
    return there;
}

s32 EXIProbeEx(s32 channel) {
    if (EXIProbe(channel)) return 1;
    if (gCardTimes[channel] != 0) return 0;
    return -1;
}

BOOL EXIAttach(s32 channel, EXICallback pulledOut) {
    EXIChannel* const exi = &gExi[channel];
    const BOOL enabled = OSDisableInterrupts();
    if (exi->mState & kEXIAttached) {
        OSRestoreInterrupts(enabled);
        return false;
    }
    if (!EXIProbe(channel)) {
        OSRestoreInterrupts(enabled);
        return false;
    }
    EXIClearInterrupts(channel, true, false, false);
    exi->mCardCallback = pulledOut;
    OSUnmaskInterrupts(CARD_BIT(channel));
    exi->mState |= kEXIAttached;
    OSRestoreInterrupts(enabled);
    return true;
}

BOOL EXIDetach(s32 channel) {
    EXIChannel* const exi = &gExi[channel];
    const BOOL enabled = OSDisableInterrupts();
    if (!(exi->mState & kEXIAttached)) {
        OSRestoreInterrupts(enabled);
        return true;
    }
    if ((exi->mState & kEXILocked) && exi->mDevice == 0) {
        OSRestoreInterrupts(enabled);
        return false;
    }
    exi->mState &= ~kEXIAttached;
    OSMaskInterrupts(ALL_BITS(channel));
    OSRestoreInterrupts(enabled);
    return true;
}

BOOL EXISelect(s32 channel, u32 device, u32 frequency) {
    EXIChannel* const exi = &gExi[channel];
    const BOOL enabled = OSDisableInterrupts();
    if ((exi->mState & kEXISelected)
        || (channel != 2
            && ((device == 0 && !(exi->mState & kEXIAttached) && !EXIProbe(channel)) || !(exi->mState & kEXILocked)
                || exi->mDevice != device))) {
        OSRestoreInterrupts(enabled);
        return false;
    }
    exi->mState |= kEXISelected;
    u32 status = REG(channel, kStatus);
    status &= kMasks;
    status |= (1 << device) << 7 | frequency << 4;
    REG(channel, kStatus) = status;
    if (exi->mState & kEXIAttached) {
        switch (channel) {
        case 0: OSMaskInterrupts(CARD_BIT(0)); break;
        case 1: OSMaskInterrupts(CARD_BIT(1)); break;
        }
    }
    OSRestoreInterrupts(enabled);
    return true;
}

BOOL EXIDeselect(s32 channel) {
    EXIChannel* const exi = &gExi[channel];
    u32 status;
    const BOOL enabled = OSDisableInterrupts();
    if (!(exi->mState & kEXISelected)) {
        OSRestoreInterrupts(enabled);
        return false;
    }
    exi->mState &= ~kEXISelected;
    status = REG(channel, kStatus);
    REG(channel, kStatus) = status & kMasks;
    if (exi->mState & kEXIAttached) {
        switch (channel) {
        case 0: OSUnmaskInterrupts(CARD_BIT(0)); break;
        case 1: OSUnmaskInterrupts(CARD_BIT(1)); break;
        }
    }
    OSRestoreInterrupts(enabled);
    if (channel != 2 && (status & 0x80)) {  // the card: is it still there?
        if (EXIProbe(channel)) return true;
        return false;
    }
    return true;
}

void EXIDeviceInterrupt(s16 interrupt, OSContext* context) {
    const s32 channel = (interrupt - 9) / 3;
    EXIClearInterrupts(channel, true, false, false);
    const EXICallback callback = gExi[channel].mDeviceCallback;
    if (callback) callback(channel, context);
}

void EXITransferInterrupt(s16 interrupt, OSContext* context) {
    const s32 channel = (interrupt - 10) / 3;
    EXIChannel* const exi = &gExi[channel];
    OSMaskInterrupts(0x80000000u >> interrupt);
    EXIClearInterrupts(channel, false, true, false);
    const EXICallback callback = exi->mTransferCallback;
    if (callback) {
        exi->mTransferCallback = nullptr;
        EXIFinish(channel);
        callback(channel, context);
    }
}

void EXIDetachInterrupt(s16 interrupt, OSContext* context) {
    const s32 channel = (interrupt - 11) / 3;
    OSMaskInterrupts(ALL_BITS(channel));
    REG(channel, kStatus) = 0;
    EXIChannel* const exi = &gExi[channel];
    const EXICallback callback = exi->mCardCallback;
    exi->mState &= ~kEXIAttached;
    if (callback) {
        exi->mCardCallback = nullptr;
        callback(channel, context);
    }
}

void EXIInit() {
    OSMaskInterrupts(0x7F8000);
    gExiRegs[0] = 0;
    gExiRegs[5] = 0;
    gExiRegs[10] = 0;
    gExiRegs[0] = 0x2000;                   // the boot program's encryption off
    OSSetInterruptHandler(9, EXIDeviceInterrupt);
    OSSetInterruptHandler(10, EXITransferInterrupt);
    OSSetInterruptHandler(11, EXIDetachInterrupt);
    OSSetInterruptHandler(12, EXIDeviceInterrupt);
    OSSetInterruptHandler(13, EXITransferInterrupt);
    OSSetInterruptHandler(14, EXIDetachInterrupt);
    OSSetInterruptHandler(15, EXIDeviceInterrupt);
    OSSetInterruptHandler(16, EXITransferInterrupt);
    if (OSGetConsoleType() & kConsoleDevelopment) {
        gCardTimes[0] = gCardTimes[1] = 0;
        EXIProbe(0);
        EXIProbe(1);
    }
}

BOOL EXILock(s32 channel, u32 device, EXICallback free) {
    EXIChannel* const exi = &gExi[channel];
    const BOOL enabled = OSDisableInterrupts();
    if (exi->mState & kEXILocked) {
        if (free) {
            for (s32 i = 0; i < exi->mNumWaiting; i++) {
                if (exi->mWaiting[i].mDevice == device) {
                    OSRestoreInterrupts(enabled);
                    return false;
                }
            }
            exi->mWaiting[exi->mNumWaiting].mCallback = free;
            exi->mWaiting[exi->mNumWaiting].mDevice = device;
            exi->mNumWaiting++;
        }
        OSRestoreInterrupts(enabled);
        return false;
    }
    exi->mState |= kEXILocked;
    exi->mDevice = device;
    EXIUpdateInterruptMask(channel, exi);
    OSRestoreInterrupts(enabled);
    return true;
}

BOOL EXIUnlock(s32 channel) {
    EXIChannel* const exi = &gExi[channel];
    const BOOL enabled = OSDisableInterrupts();
    if (!(exi->mState & kEXILocked)) {
        OSRestoreInterrupts(enabled);
        return false;
    }
    exi->mState &= ~kEXILocked;
    EXIUpdateInterruptMask(channel, exi);
    if (exi->mNumWaiting > 0) {
        const EXICallback callback = exi->mWaiting[0].mCallback;
        if (--exi->mNumWaiting > 0) fn_800510DC(&exi->mWaiting[0], &exi->mWaiting[1], exi->mNumWaiting * sizeof(EXIWaiting));
        callback(channel, nullptr);
    }
    OSRestoreInterrupts(enabled);
    return true;
}

u32 EXIGetState(s32 channel) {
    const EXIChannel* const exi = &gExi[channel];
    return exi->mState;
}

BOOL EXIGetID(s32 channel, u32 device, u32* id) {
    if (channel != 2 && device == 0 && !EXIAttach(channel, nullptr)) return false;
    BOOL failed = !EXILock(channel, device, nullptr);
    if (!failed) {
        failed = !EXISelect(channel, device, 0);
        if (!failed) {
            u32 command = 0;
            failed |= !EXIImm(channel, &command, 2, kEXIWrite, nullptr);
            failed |= !EXISync(channel);
            failed |= !EXIImm(channel, id, 4, kEXIRead, nullptr);
            failed |= !EXISync(channel);
            failed |= !EXIDeselect(channel);
        }
        EXIUnlock(channel);
    }
    if (channel != 2 && device == 0) EXIDetach(channel);
    if (failed) return false;
    return true;
}
