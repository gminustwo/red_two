#include "Sdk/PAD.hpp"

#include "Sdk/Mem.hpp"
#include "Sdk/OSReset.hpp"
#include "Sdk/SI.hpp"

enum { kNoChannel = 32 };
enum { kErrors = 0xF };             // of a transfer's status

// What answers on a channel (gPadTypes)
enum {
    kTypeWireless = 0x80000000,
    kTypeReceived = 0x40000000,     // the receiver has heard of its controller
    kTypeMask = 0x18000000,
    kTypeConsole = 0x08000000,      // one for this console
    kTypeNoController = 0x04000000,
    kTypeWirelessState = 0x02000000,
    kTypeStandard = 0x01000000,
    kTypeNoMotor = 0x20000000,
    kTypeFixed = 0x00100000,        // the receiver is bound to one controller,
    kTypeId = 0x00CFFF00,           // this one
    kTypeLite = 0x00040000,         // its kind
    kTypeOther = 0x00080000,
    kTypeKind = 0x00070000
};

enum { kAnalogModes = 0x700 };
enum { kCommandPoll = 0x400000, kCommandFix = 0x4E000000, kCommandProbe = 0x4D000000 };

#ifdef __MWERKS__
u16 gPadFixMode : 0x800030E0;       // 14 bits that tell this console from its neighbors
#else
#define gPadFixMode (*reinterpret_cast<u16*>(0x800030E0))
static inline int __cntlzw(u32 bits) { return bits != 0 ? __builtin_clz(bits) : 32; }
#endif

#define PAD_BIT(channel) (0x80000000U >> (channel))

typedef void (*PadMakeStatus)(s32 channel, PADStatus* status, u32* data);

struct PadRate {
    u8 mLines;                      // between two questions
    u8 mTimes;                      // for every picture
};

void PadTypeCallback(s32 channel, u32 status, OSContext* context);
void PadOriginCallback(s32 channel, u32 status, OSContext* context);
void PadMakeStatus0(s32 channel, PADStatus* status, u32* data);
void PadMakeStatus1(s32 channel, PADStatus* status, u32* data);
void PadMakeStatus2(s32 channel, PADStatus* status, u32* data);
BOOL PadOnReset(BOOL last);

// What changes as the library runs. The test runs have to find the game's own.
#ifdef __MWERKS__
#define STARTS_AS(variable, value) variable = value
#else
#define STARTS_AS(variable, value) extern variable
#endif

BOOL gPadInitialized;
u32 gPadEnabledBits;
u32 gPadResettingBits;
u32 gPadWaitingBits;                // receivers without a controller so far
u32 gPadRecalibrateBits;
u32 gPadCheckBits;                  // ask for the type again when one doesn't answer,
u32 gPadCheckingBits;               // and already asked
u32 gPadTypeCommand = 0;
STARTS_AS(s32 gPadResettingChannel, kNoChannel);
u32 gPadStickPatchBits = 0xF0000000;
STARTS_AS(u32 gPadAnalogMode, 0x300);
STARTS_AS(u32 gPadSpec, 5);
STARTS_AS(PadMakeStatus gPadMakeStatus, PadMakeStatus2);
u32 gPadReadOriginCommand = 0x41000000;
u32 gPadCalibrateCommand = 0x42000000;
BOOL gPadRecalibrated;
u32 gPadForcedSpec;
u32 gPadFixBits;

u32 gPadKinds[kPadNumChannels];     // gPadTypes at the last reset
u32 gPadTypes[kPadNumChannels];
PADStatus gPadOrigins[kPadNumChannels];
u32 gPadProbeCommands[kPadNumChannels];
u32 gPadFixCommands[kPadNumChannels];

OSResetFunction gPadResetFunction = {PadOnReset, 127, nullptr, nullptr};

static u16 GetWirelessId(s32 channel) {
    const OSSramEx* sram = OSLockSramEx();
    const u16 id = sram->mPadIds[channel];
    OSUnlockSramEx(false);
    return id;
}

static void SetWirelessId(s32 channel, u16 id) {
    OSSramEx* sram = OSLockSramEx();
    if (sram->mPadIds[channel] != id) {
        sram->mPadIds[channel] = id;
        OSUnlockSramEx(true);
    } else {
        OSUnlockSramEx(false);
    }
}

#ifndef __MWERKS__
__attribute__((always_inline))      // as the game's compiler does in most of the functions below
#endif
BOOL PadResetNext() {
    BOOL done = true;
    gPadResettingChannel = __cntlzw(gPadResettingBits);
    if (gPadResettingChannel >= 0 && gPadResettingChannel < kPadNumChannels) {
        fn_80005298(&gPadOrigins[gPadResettingChannel], 0, sizeof(PADStatus));
        gPadKinds[gPadResettingChannel] = gPadTypes[gPadResettingChannel] = 0;
        done = SITransfer(gPadResettingChannel, &gPadTypeCommand, 1, &gPadTypes[gPadResettingChannel], 3, PadTypeCallback, 0);
        const u32 bit = PAD_BIT(gPadResettingChannel);
        gPadResettingBits &= ~bit;
        if (!done) {
            gPadResettingBits = 0;
            gPadResettingChannel = kNoChannel;
        }
    }
    return done;
}

static void EnablePad(s32 channel) {
    const u32 bit = PAD_BIT(channel);
    u32 data[2];
    gPadEnabledBits |= bit;
    SIGetResponse(channel, data);
    SISetCommand(channel, gPadAnalogMode | kCommandPoll);
    SIEnablePolling(gPadEnabledBits);
}

static void EnableWaiting(s32 channel) {
    u32 data[2];
    u32 command;
    const u32 bit = PAD_BIT(channel);
    gPadEnabledBits |= bit;
    gPadWaitingBits |= bit;
    SIGetResponse(channel, data);
    if (!(gPadTypes[channel] & kTypeWirelessState)) {
        command = 0x4D0000 | channel << 14 | (gPadFixMode & 0x3FFF);
    } else if ((gPadTypes[channel] & (kTypeLite | kTypeOther)) == kTypeLite) {
        command = 0x500000;
    } else {
        command = (gPadTypes[channel] & kTypeKind) + 0x440000;
    }
    SISetCommand(channel, command);
    SIEnablePolling(gPadEnabledBits);
}

static void DisablePad(s32 channel) {
    const u32 bit = PAD_BIT(channel);
    const BOOL enabled = OSDisableInterrupts();
    SIDisablePolling(bit);
    gPadEnabledBits &= ~bit;
    gPadCheckBits &= ~bit;
    gPadCheckingBits &= ~bit;
    gPadWaitingBits &= ~bit;
    SetWirelessId(channel, 0);
    OSRestoreInterrupts(enabled);
}

void PadProbeCallback(s32 channel, u32 status, OSContext* context) {
    if (!(status & kErrors)) {
        const u32 type = gPadTypes[channel];
        if (!(type & kTypeOther) && !(type & kTypeLite)) {
            EnablePad(gPadResettingChannel);
            gPadCheckBits |= PAD_BIT(gPadResettingChannel);
        } else {
            EnableWaiting(gPadResettingChannel);
        }
    }
    PadResetNext();
}

void PadUpdateOrigin(s32 channel) {
    const u32 bit = PAD_BIT(channel);
    PADStatus* origin = &gPadOrigins[channel];
    switch (gPadAnalogMode & kAnalogModes) {
    case 0x000:
    case 0x500:
    case 0x600:
    case 0x700:
        origin->mLeft &= ~15;
        origin->mRight &= ~15;
        origin->mAnalogA &= ~15;
        origin->mAnalogB &= ~15;
        break;
    case 0x100:
        origin->mCStickX &= ~15;
        origin->mCStickY &= ~15;
        origin->mAnalogA &= ~15;
        origin->mAnalogB &= ~15;
        break;
    case 0x200:
        origin->mCStickX &= ~15;
        origin->mCStickY &= ~15;
        origin->mLeft &= ~15;
        origin->mRight &= ~15;
        break;
    case 0x300:
        break;
    case 0x400:
        break;
    }
    origin->mStickX -= 128;
    origin->mStickY -= 128;
    origin->mCStickX -= 128;
    origin->mCStickY -= 128;
    if (gPadStickPatchBits & bit) {
        if (origin->mStickX > 64 && (gPadTypes[channel] & 0xFFFF0000) == 0x09000000) origin->mStickX = 0;
    }
}

void PadOriginCallback(s32 channel, u32 status, OSContext* context) {
    if (!(status & kErrors)) {
        PadUpdateOrigin(gPadResettingChannel);
        EnablePad(gPadResettingChannel);
    }
    PadResetNext();
}

void PadOriginUpdateCallback(s32 channel, u32 status, OSContext* context) {
    if (!(gPadEnabledBits & PAD_BIT(channel))) return;
    if (!(status & kErrors)) PadUpdateOrigin(channel);
}

void PadFixCallback(s32 channel, u32 status, OSContext* context) {
    if (!(status & kErrors)) {
        const u32 type = gPadTypes[gPadResettingChannel];
        const u32 id = GetWirelessId(gPadResettingChannel) << 8;
        if (!(type & kTypeFixed) || (id & kTypeId) != (type & kTypeId)) {
            PadResetNext();
        } else if ((type & kTypeReceived) && !(type & kTypeOther) && !(type & kTypeLite)) {
            SITransfer(gPadResettingChannel, &gPadReadOriginCommand, 1, &gPadOrigins[gPadResettingChannel], 10, PadOriginCallback, 0);
        } else {
            SITransfer(gPadResettingChannel, &gPadProbeCommands[gPadResettingChannel], 3, &gPadOrigins[gPadResettingChannel], 8,
                       PadProbeCallback, 0);
        }
        return;
    }
    PadResetNext();
}

void PadTypeCallback(s32 channel, u32 status, OSContext* context) {
    status &= kErrors;
    if (status != 0) gPadTypes[gPadResettingChannel] = 0;

    u32 id;
    const u32 bit = PAD_BIT(gPadResettingChannel);
    const u32 type = gPadTypes[gPadResettingChannel];
    gPadKinds[gPadResettingChannel] = type;
    const u32 recalibrate = gPadRecalibrateBits & bit;
    gPadRecalibrateBits &= ~bit;
    const BOOL fix = gPadFixBits & bit;
    gPadFixBits &= ~bit;

    if (status != 0 || (type & kTypeMask) != kTypeConsole) {
        SetWirelessId(gPadResettingChannel, 0);
        PadResetNext();
        return;
    }

    if (gPadSpec < 2) {
        EnablePad(gPadResettingChannel);
        PadResetNext();
        return;
    }

    if (!(type & kTypeWireless) || (type & kTypeNoController)) {
        SetWirelessId(gPadResettingChannel, 0);
        if (!(type & kTypeStandard)) {
            PadResetNext();
            return;
        }
        if (recalibrate) {
            SITransfer(gPadResettingChannel, &gPadCalibrateCommand, 3, &gPadOrigins[gPadResettingChannel], 10, PadOriginCallback, 0);
        } else {
            SITransfer(gPadResettingChannel, &gPadReadOriginCommand, 1, &gPadOrigins[gPadResettingChannel], 10, PadOriginCallback, 0);
        }
        return;
    }

    id = GetWirelessId(gPadResettingChannel) << 8;
    if (fix && (id & kTypeFixed)) {
        gPadFixCommands[gPadResettingChannel] = kCommandFix | kTypeFixed | (id & kTypeId);
        SITransfer(gPadResettingChannel, &gPadFixCommands[gPadResettingChannel], 3, &gPadTypes[gPadResettingChannel], 3,
                   PadFixCallback, 0);
        return;
    }

    if (type & kTypeFixed) {
        if ((id & kTypeId) != (type & kTypeId)) {
            if (!(id & kTypeFixed)) {
                id = type & kTypeId;
                id |= kTypeFixed;
                SetWirelessId(gPadResettingChannel, u16(id >> 8 & 0xFFFF));
            }
            gPadFixCommands[gPadResettingChannel] = kCommandFix | id;
            SITransfer(gPadResettingChannel, &gPadFixCommands[gPadResettingChannel], 3, &gPadTypes[gPadResettingChannel], 3,
                       PadFixCallback, 0);
        } else if ((type & kTypeReceived) && !(type & kTypeOther) && !(type & kTypeLite)) {
            SITransfer(gPadResettingChannel, &gPadReadOriginCommand, 1, &gPadOrigins[gPadResettingChannel], 10, PadOriginCallback, 0);
        } else {
            SITransfer(gPadResettingChannel, &gPadProbeCommands[gPadResettingChannel], 3, &gPadOrigins[gPadResettingChannel], 8,
                       PadProbeCallback, 0);
        }
    } else if (type & kTypeReceived) {
        u32 newId = type & kTypeId;
        newId |= kTypeFixed;
        SetWirelessId(gPadResettingChannel, u16(newId >> 8 & 0xFFFF));
        gPadFixCommands[gPadResettingChannel] = kCommandFix | newId;
        SITransfer(gPadResettingChannel, &gPadFixCommands[gPadResettingChannel], 3, &gPadTypes[gPadResettingChannel], 3,
                   PadFixCallback, 0);
    } else {
        SetWirelessId(gPadResettingChannel, 0);
        EnableWaiting(gPadResettingChannel);
        PadResetNext();
    }
}

BOOL PADReset(u32 pads) {
    BOOL enabled;
    BOOL done = false;
    enabled = OSDisableInterrupts();
    pads &= ~(gPadWaitingBits | gPadCheckBits | gPadCheckingBits);
    gPadResettingBits |= pads;
    gPadEnabledBits &= ~pads;
    gPadCheckBits &= ~pads;
    if (gPadSpec == 4) gPadRecalibrateBits |= pads;
    SIDisablePolling(gPadResettingBits);
    if (gPadResettingChannel == kNoChannel) done = PadResetNext();
    OSRestoreInterrupts(enabled);
    return done;
}

static BOOL PADRecalibrate(u32 pads) {
    BOOL enabled;
    BOOL done = false;
    enabled = OSDisableInterrupts();
    pads &= ~(gPadWaitingBits | gPadCheckBits | gPadCheckingBits);
    gPadResettingBits |= pads;
    gPadEnabledBits &= ~pads;
    gPadRecalibrateBits |= pads;
    SIDisablePolling(gPadResettingBits);
    if (gPadResettingChannel == kNoChannel) done = PadResetNext();
    OSRestoreInterrupts(enabled);
    return done;
}

BOOL PADInit() {
    if (!gPadInitialized) {
        if (gPadForcedSpec != 0) PADSetSpec(gPadForcedSpec);
        if (gPadFixBits == 0xFFFFFFFF) {
            const s64 time = OSGetTime();
            gPadFixMode = u16(((time & 0xFFFF) + (time >> 16 & 0xFFFF) + (time >> 32 & 0xFFFF) + (time >> 48 & 0xFFFF)) & 0x3FFF);
        }
        for (s32 i = 0; i < kPadNumChannels; i++) gPadProbeCommands[i] = kCommandProbe | i << 22 | (gPadFixMode & 0x3FFF) << 8;
        gPadInitialized = true;
        PADSetSamplingRate(0);
        OSRegisterResetFunction(&gPadResetFunction);
    }
    return PADReset(0xF0000000);
}

void PadReceiveCheckCallback(s32 channel, u32 status, OSContext* context) {
    const u32 type = gPadTypes[channel];
    const u32 bit = PAD_BIT(channel);
    const u32 on = gPadEnabledBits & bit;
    gPadCheckBits &= ~bit;
    gPadCheckingBits &= ~bit;
    if (!on) return;
    if (!(status & kErrors) && (type & kTypeWireless) && (type & kTypeWirelessState) && (type & kTypeReceived) &&
        !(type & kTypeNoController)) {
        SITransfer(channel, &gPadReadOriginCommand, 1, &gPadOrigins[channel], 10, PadOriginUpdateCallback, 0);
    } else {
        DisablePad(channel);
    }
}

u32 PADRead(PADStatus* status) {
    u32 data[2];
    s32 i;
    u32 motors = 0;
    for (i = 0; i < kPadNumChannels; i++, status++) {
        const u32 bit = PAD_BIT(i);
        const s32 shift = 8 * (kPadNumChannels - 1 - i);
        if ((gPadResettingBits & bit) || gPadResettingChannel == i) {
            status->mError = kPadNotReady;
            fn_80005298(status, 0, 10);
            continue;
        }
        if (!(gPadEnabledBits & bit)) {
            status->mError = kPadNoController;
            fn_80005298(status, 0, 10);
            continue;
        }

        const u32 answers = SIGetStatus();
        if (answers & 8 << shift) {
            if (gPadCheckBits & bit) {
                status->mError = kPadNone;
                fn_80005298(status, 0, 10);
                if (!(gPadCheckingBits & bit)) {
                    const BOOL enabled = OSDisableInterrupts();
                    if (SITransfer(i, &gPadTypeCommand, 1, &gPadTypes[i], 3, PadReceiveCheckCallback, 0)) gPadCheckingBits |= bit;
                    OSRestoreInterrupts(enabled);
                }
                continue;
            }
            DisablePad(i);
            status->mError = kPadNoController;
            fn_80005298(status, 0, 10);
            continue;
        }

        if (!(gPadWaitingBits & bit) && !(gPadTypes[i] & kTypeNoMotor)) motors |= bit;
        if (!(answers & 32 << shift)) {
            status->mError = kPadTransfer;
            fn_80005298(status, 0, 10);
            continue;
        }
        SIGetResponse(i, data);
        if (data[0] & 0x80000000) {
            status->mError = kPadTransfer;
            fn_80005298(status, 0, 10);
            continue;
        }
        if (gPadWaitingBits & bit) {
            status->mError = kPadNoController;
            fn_80005298(status, 0, 10);
            continue;
        }

        gPadMakeStatus(i, status, data);
        if (status->mButtons & 0x2000) {            // its resting position is a new one
            status->mError = kPadTransfer;
            fn_80005298(status, 0, 10);
            SITransfer(i, &gPadReadOriginCommand, 1, &gPadOrigins[i], 10, PadOriginUpdateCallback, 0);
            continue;
        }
        status->mError = kPadNone;
        status->mButtons &= ~0x80;
    }
    return motors;
}

PadRate kPadRatesNtsc[12] = {
    {247, 2}, {14, 19}, {29, 9}, {37, 7}, {52, 5}, {65, 4}, {87, 3}, {87, 3}, {87, 3}, {131, 2}, {131, 2}, {131, 2}};
PadRate kPadRatesPal[12] = {
    {148, 3}, {13, 24}, {26, 12}, {39, 8}, {52, 6}, {62, 5}, {78, 4}, {104, 3}, {104, 3}, {104, 3}, {104, 3}, {156, 2}};

void PADSetSamplingRate(u32 milliseconds) {
    if (milliseconds > 11) milliseconds = 11;
    const PadRate* rates;
    switch (fn_8003D268()) {
    case 0:
    case 2:
        rates = kPadRatesNtsc;
        break;
    case 1:
        rates = kPadRatesPal;
        break;
    default:
        OSPanic("Pad.c", 1296, "PADSetSamplingRate: unknown TV format");
        break;
    }
    SISetXY(rates[milliseconds].mLines, rates[milliseconds].mTimes);
    SIEnablePolling(gPadEnabledBits);
}

void PADControlMotor(s32 pad, u32 command) {
    const BOOL enabled = OSDisableInterrupts();
    const u32 bit = PAD_BIT(pad);
    if ((gPadEnabledBits & bit) && !(gPadWaitingBits & bit) && !(gPadTypes[pad] & kTypeNoMotor)) {
        if (gPadSpec < 2 && command == kPadMotorStopHard) command = kPadMotorStop;
        SISetCommand(pad, kCommandPoll | gPadAnalogMode | (command & 3));
        SITransferCommands();
    }
    OSRestoreInterrupts(enabled);
}

void PADSetSpec(u32 spec) {
    gPadForcedSpec = 0;
    switch (spec) {
    case 0:
        gPadMakeStatus = PadMakeStatus0;
        break;
    case 1:
        gPadMakeStatus = PadMakeStatus1;
        break;
    case 2:
    case 3:
    case 4:
    case 5:
        gPadMakeStatus = PadMakeStatus2;
        break;
    }
    gPadSpec = spec;
}

void PadMakeStatus0(s32 channel, PADStatus* status, u32* data) {
    status->mButtons = 0;
    status->mButtons |= (data[0] >> 16) & 0x0008 ? 0x0100 : 0;
    status->mButtons |= (data[0] >> 16) & 0x0020 ? 0x0200 : 0;
    status->mButtons |= (data[0] >> 16) & 0x0100 ? 0x0400 : 0;
    status->mButtons |= (data[0] >> 16) & 0x0001 ? 0x0800 : 0;
    status->mButtons |= (data[0] >> 16) & 0x0010 ? 0x1000 : 0;
    status->mStickX = s8(data[1] >> 16);
    status->mStickY = s8(data[1] >> 24);
    status->mCStickX = s8(data[1]);
    status->mCStickY = s8(data[1] >> 8);
    status->mLeft = u8(data[0] >> 8);
    status->mRight = u8(data[0]);
    status->mAnalogA = 0;
    status->mAnalogB = 0;
    if (status->mLeft >= 170) status->mButtons |= 0x40;
    if (status->mRight >= 170) status->mButtons |= 0x20;
    status->mStickX -= 128;
    status->mStickY -= 128;
    status->mCStickX -= 128;
    status->mCStickY -= 128;
}

void PadMakeStatus1(s32 channel, PADStatus* status, u32* data) {
    status->mButtons = 0;
    status->mButtons |= (data[0] >> 16) & 0x0080 ? 0x0100 : 0;
    status->mButtons |= (data[0] >> 16) & 0x0100 ? 0x0200 : 0;
    status->mButtons |= (data[0] >> 16) & 0x0020 ? 0x0400 : 0;
    status->mButtons |= (data[0] >> 16) & 0x0010 ? 0x0800 : 0;
    status->mButtons |= (data[0] >> 16) & 0x0200 ? 0x1000 : 0;
    status->mStickX = s8(data[1] >> 16);
    status->mStickY = s8(data[1] >> 24);
    status->mCStickX = s8(data[1]);
    status->mCStickY = s8(data[1] >> 8);
    status->mLeft = u8(data[0] >> 8);
    status->mRight = u8(data[0]);
    status->mAnalogA = 0;
    status->mAnalogB = 0;
    if (status->mLeft >= 170) status->mButtons |= 0x40;
    if (status->mRight >= 170) status->mButtons |= 0x20;
    status->mStickX -= 128;
    status->mStickY -= 128;
    status->mCStickX -= 128;
    status->mCStickY -= 128;
}

// Without its resting position, and without running over
static s8 FromOriginS8(s8 value, s8 origin) {
    if (origin > 0) {
        const s8 least = s8(origin - 128);
        if (value < least) value = least;
    } else if (origin < 0) {
        const s8 most = s8(origin + 127);
        if (most < value) value = most;
    }
    return value -= origin;
}

static u8 FromOriginU8(u8 value, u8 origin) {
    if (value < origin) value = origin;
    return value -= origin;
}

void PadMakeStatus2(s32 channel, PADStatus* status, u32* data) {
    status->mButtons = u16(data[0] >> 16) & 0x3FFF;
    status->mStickX = s8(data[0] >> 8);
    status->mStickY = s8(data[0]);
    switch (gPadAnalogMode & kAnalogModes) {
    case 0x000:
    case 0x500:
    case 0x600:
    case 0x700:
        status->mCStickX = s8(data[1] >> 24);
        status->mCStickY = s8(data[1] >> 16);
        status->mLeft = u8((data[1] >> 12 & 15) << 4);
        status->mRight = u8((data[1] >> 8 & 15) << 4);
        status->mAnalogA = u8((data[1] >> 4 & 15) << 4);
        status->mAnalogB = u8((data[1] & 15) << 4);
        break;
    case 0x100:
        status->mCStickX = s8((data[1] >> 28 & 15) << 4);
        status->mCStickY = s8((data[1] >> 24 & 15) << 4);
        status->mLeft = u8(data[1] >> 16);
        status->mRight = u8(data[1] >> 8);
        status->mAnalogA = u8((data[1] >> 4 & 15) << 4);
        status->mAnalogB = u8((data[1] & 15) << 4);
        break;
    case 0x200:
        status->mCStickX = s8((data[1] >> 28 & 15) << 4);
        status->mCStickY = s8((data[1] >> 24 & 15) << 4);
        status->mLeft = u8((data[1] >> 20 & 15) << 4);
        status->mRight = u8((data[1] >> 16 & 15) << 4);
        status->mAnalogA = u8(data[1] >> 8);
        status->mAnalogB = u8(data[1]);
        break;
    case 0x300:
        status->mCStickX = s8(data[1] >> 24);
        status->mCStickY = s8(data[1] >> 16);
        status->mLeft = u8(data[1] >> 8);
        status->mRight = u8(data[1]);
        status->mAnalogA = 0;
        status->mAnalogB = 0;
        break;
    case 0x400:
        status->mCStickX = s8(data[1] >> 24);
        status->mCStickY = s8(data[1] >> 16);
        status->mLeft = 0;
        status->mRight = 0;
        status->mAnalogA = u8(data[1] >> 8);
        status->mAnalogB = u8(data[1]);
        break;
    }
    status->mStickX -= 128;
    status->mStickY -= 128;
    status->mCStickX -= 128;
    status->mCStickY -= 128;

    const PADStatus* origin = &gPadOrigins[channel];
    status->mStickX = FromOriginS8(status->mStickX, origin->mStickX);
    status->mStickY = FromOriginS8(status->mStickY, origin->mStickY);
    status->mCStickX = FromOriginS8(status->mCStickX, origin->mCStickX);
    status->mCStickY = FromOriginS8(status->mCStickY, origin->mCStickY);
    status->mLeft = FromOriginU8(status->mLeft, origin->mLeft);
    status->mRight = FromOriginU8(status->mRight, origin->mRight);
}

static BOOL PADSync() { return gPadResettingBits == 0 && gPadResettingChannel == kNoChannel && !SIBusy(); }

BOOL PadOnReset(BOOL last) {
    if (!last) {
        const BOOL idle = PADSync();
        if (!gPadRecalibrated && idle) {
            gPadRecalibrated = PADRecalibrate(0xF0000000);
            return false;
        }
        return idle;
    }
    gPadRecalibrated = false;
    return true;
}
