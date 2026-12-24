#include "Sdk/DVDLow.hpp"

#include "Sdk/DVD.hpp"
#include "Sdk/Hardware.hpp"
#include "Sdk/OSTime.hpp"

// gDiRegs
enum { kStatus = 0, kCover = 1, kCommand = 2, kMemory = 5, kLength = 6, kControl = 7 };
// kStatus and kCover hold each interrupt beside the bit to its right, which lets it through; writing 1 ends it
enum { kStatusMasks = 0x2A, kStatusInterrupts = 0x54, kErrorInterrupt = 4, kDoneInterrupt = 0x10, kBreakInterrupt = 0x40 };
enum { kCoverMask = 2, kCoverInterrupt = 4 };
enum { kStart = 1, kStartDma = 3 };             // kControl

enum { kReset = 9 };                            // gPiRegs

#define TIMEOUT (TICKS_PER_SECOND * 10)
#define TIMEOUT_LONG (TICKS_PER_SECOND * 20)
const u32 kLongRead = 0xA00000;

// What waits for the end of the command before it
struct DvdCommand {
    enum { kEnd = -1, kRead = 1, kSeek = 2 };
    s32 mKind;
    void* mTo;
    u32 mLength;
    u32 mOffset;                    // +0x0C
    DVDLowCallback mDone;
};
CHECK_SIZEOF(DvdCommand, 0x14);

struct DvdRead {
    void* mTo;
    u32 mLength;
    u32 mOffset;
};

DvdCommand gDvdCommands[3];
OSAlarm gDvdWaitAlarm;
OSAlarm gDvdTimeoutAlarm;
OSAlarm gDvdBreakAlarm;             // not used
DvdRead gDvdLastRead;
DvdRead gDvdThisRead;

volatile BOOL gDvdFirstRead = 1;
volatile BOOL gDvdStopAtNext;
u32 gDvdReadLength;
DVDLowCallback gDvdDone;
DVDLowCallback gDvdCoverDone;
volatile s64 gDvdResetTime;
volatile u32 gDvdWasReset;
volatile BOOL gDvdWaitsForCover;
BOOL gDvdBreaking;
volatile u32 gDvdSeekMode;          // 0 to read at once, 1 to seek first where the drive needs it
u32 gDvdSeekPlace;
volatile s64 gDvdReadEnd;
s64 gDvdReadStart;
volatile BOOL gDvdReading;
volatile s32 gDvdNextCommand;

void DVDLowReadNow(void* to, u32 length, u32 offset, DVDLowCallback done);

void DVDLowInitWA() {
    gDvdNextCommand = 0;
    gDvdCommands[0].mKind = DvdCommand::kEnd;
    DVDLowSetWAType(0, 0);
    OSInitAlarm();
}

static BOOL NextCommand() {
    const s32 next = gDvdNextCommand;
    if (gDvdCommands[next].mKind == DvdCommand::kRead) {
        gDvdNextCommand++;
        DVDLowReadNow(gDvdCommands[next].mTo, gDvdCommands[next].mLength, gDvdCommands[next].mOffset, gDvdCommands[next].mDone);
        return true;
    }
    if (gDvdCommands[next].mKind == DvdCommand::kSeek) {
        gDvdNextCommand++;
        DVDLowSeek(gDvdCommands[next].mOffset, gDvdCommands[next].mDone);
        return true;
    }
    return false;
}

void DVDInterrupt(s16 interrupt, OSContext* context) {
    OSContext own;
    DVDLowCallback done;
    u32 why = 0;
    u32 status, masks, interrupts;

    OSCancelAlarm(&gDvdTimeoutAlarm);
    if (gDvdReading) {
        gDvdReadEnd = OSGetSystemTime();
        gDvdFirstRead = false;
        gDvdLastRead.mTo = gDvdThisRead.mTo;
        gDvdLastRead.mLength = gDvdThisRead.mLength;
        gDvdLastRead.mOffset = gDvdThisRead.mOffset;
        if (gDvdStopAtNext == true) why |= kDvdStopped;
    }
    gDvdReading = false;
    gDvdStopAtNext = false;

    status = gDiRegs[kStatus];
    masks = status & kStatusMasks;
    interrupts = status & kStatusInterrupts & masks << 1;
    if (interrupts & kBreakInterrupt) why |= kDvdStopped;
    if (interrupts & kDoneInterrupt) why |= kDvdDone;
    if (interrupts & kErrorInterrupt) why |= kDvdError;
    if (why != 0) gDvdWasReset = false;
    gDiRegs[kStatus] = interrupts | masks;

    // The cover seems to move right after a reset
    if (gDvdWasReset && OSGetSystemTime() - gDvdResetTime < TICKS_OF_MS(200)) {
        status = gDiRegs[kCover];
        masks = status & kCoverMask;
        interrupts = status & kCoverInterrupt & masks << 1;
        if (interrupts & kCoverInterrupt) {
            if (gDvdCoverDone != nullptr) gDvdCoverDone(kDvdCoverClosed);
            gDvdCoverDone = nullptr;
        }
        gDiRegs[kCover] = gDiRegs[kCover];
    } else if (gDvdWaitsForCover) {
        status = gDiRegs[kCover];
        masks = status & kCoverMask;
        interrupts = status & kCoverInterrupt & masks << 1;
        if (interrupts & kCoverInterrupt) why |= kDvdCoverClosed;
        gDiRegs[kCover] = interrupts | masks;
        gDvdWaitsForCover = false;
    } else {
        gDiRegs[kCover] = 0;
    }

    if ((why & kDvdStopped) && !gDvdBreaking) why &= ~kDvdStopped;
    if (why & kDvdDone) {
        if (NextCommand()) return;
    } else {
        gDvdCommands[0].mKind = DvdCommand::kEnd;
        gDvdNextCommand = 0;
    }

    OSClearContext(&own);
    OSSetCurrentContext(&own);
    if (why != 0) {
        done = gDvdDone;
        gDvdDone = nullptr;
        if (done != nullptr) done(why);
        gDvdBreaking = false;
    }
    OSClearContext(&own);
    OSSetCurrentContext(context);
}

void DVDAlarmForWA(OSAlarm* alarm, OSContext* context) { NextCommand(); }

void DVDAlarmForTimeout(OSAlarm* alarm, OSContext* context) {
    OSContext own;
    DVDLowCallback done;

    OSMaskInterrupts(0x400);
    OSClearContext(&own);
    OSSetCurrentContext(&own);
    done = gDvdDone;
    gDvdDone = nullptr;
    if (done != nullptr) done(kDvdTimeout);
    OSClearContext(&own);
    OSSetCurrentContext(context);
}

static inline void StartTimeout(u32 ticks) {
    OSCreateAlarm(&gDvdTimeoutAlarm);
    OSSetAlarm(&gDvdTimeoutAlarm, ticks, DVDAlarmForTimeout);
}

void DVDLowReadNow(void* to, u32 length, u32 offset, DVDLowCallback done) {
    gDvdStopAtNext = false;
    gDvdDone = done;
    gDvdReading = true;
    gDvdReadStart = OSGetSystemTime();
    gDiRegs[kCommand] = 0xA8000000;
    gDiRegs[kCommand + 1] = offset / 4;
    gDiRegs[kCommand + 2] = length;
    gDiRegs[kMemory] = reinterpret_cast<u32>(to);
    gDiRegs[kLength] = length;
    gDvdReadLength = length;
    gDiRegs[kControl] = kStartDma;
    if (length > kLongRead) StartTimeout(TIMEOUT_LONG);
    else StartTimeout(TIMEOUT);
}

void DVDLowSeekTwice(void* to, u32 length, u32 offset, DVDLowCallback done) {
    u32 place;
    if ((offset & ~0x7FFF) == 0) place = 0;
    else place = (offset & ~0x7FFF) + gDvdSeekPlace;
    gDvdCommands[0].mKind = DvdCommand::kSeek;
    gDvdCommands[0].mOffset = place;
    gDvdCommands[0].mDone = done;
    gDvdCommands[1].mKind = DvdCommand::kRead;
    gDvdCommands[1].mTo = to;
    gDvdCommands[1].mLength = length;
    gDvdCommands[1].mOffset = offset;
    gDvdCommands[1].mDone = done;
    gDvdCommands[2].mKind = DvdCommand::kEnd;
    gDvdNextCommand = 0;
    DVDLowSeek(place, done);
}

// Whether the drive has not read that far ahead already. Blocks are 32 KB.
#define BLOCK(place) ((place) >> 15)
static BOOL IsFar(const DvdRead* read, const DvdRead* last) {
    u32 end, block;
    block = BLOCK(read->mOffset);
    end = BLOCK(last->mOffset + last->mLength - 1);
    const u32 ahead = (fn_8003B3AC()->mStreaming ? true : false) ? 5 : 15;
    if (block > end - 2 || block < end + ahead + 3) return true;
    return false;
}

static void WaitThenRead(void* to, u32 length, u32 offset, DVDLowCallback done, s64 ticks) {
    gDvdCommands[0].mKind = DvdCommand::kRead;
    gDvdCommands[0].mTo = to;
    gDvdCommands[0].mLength = length;
    gDvdCommands[0].mOffset = offset;
    gDvdCommands[0].mDone = done;
    gDvdCommands[1].mKind = DvdCommand::kEnd;
    gDvdNextCommand = 0;
    OSCreateAlarm(&gDvdWaitAlarm);
    OSSetAlarm(&gDvdWaitAlarm, ticks, DVDAlarmForWA);
}

BOOL DVDLowRead(void* to, u32 length, u32 offset, DVDLowCallback done) {
    gDiRegs[kLength] = length;
    gDvdThisRead.mTo = to;
    gDvdThisRead.mLength = length;
    gDvdThisRead.mOffset = offset;
    if (gDvdSeekMode == 0) {
        gDvdCommands[0].mKind = DvdCommand::kEnd;
        gDvdNextCommand = 0;
        DVDLowReadNow(to, length, offset, done);
    } else if (gDvdSeekMode == 1) {
        if (gDvdFirstRead) {
            DVDLowSeekTwice(to, length, offset, done);
        } else if (!IsFar(&gDvdThisRead, &gDvdLastRead)) {
            gDvdCommands[0].mKind = DvdCommand::kEnd;
            gDvdNextCommand = 0;
            DVDLowReadNow(to, length, offset, done);
        } else {
            // It begins in the block where the last one ended, or in the one behind it
            const u32 end = BLOCK(gDvdLastRead.mOffset + gDvdLastRead.mLength - 1);
            if (end == BLOCK(gDvdThisRead.mOffset) || end + 1 == BLOCK(gDvdThisRead.mOffset)) {
                const s64 passed = OSGetSystemTime() - gDvdReadEnd;
                if (TICKS_OF_MS(5) < passed) {
                    gDvdCommands[0].mKind = DvdCommand::kEnd;
                    gDvdNextCommand = 0;
                    DVDLowReadNow(to, length, offset, done);
                } else {
                    WaitThenRead(to, length, offset, done, TICKS_OF_MS(5) - passed + TICKS_OF_US(500));
                }
            } else {
                DVDLowSeekTwice(to, length, offset, done);
            }
        }
    }
    return true;
}

BOOL DVDLowSeek(u32 offset, DVDLowCallback done) {
    gDvdDone = done;
    gDvdStopAtNext = false;
    gDiRegs[kCommand] = 0xAB000000;
    gDiRegs[kCommand + 1] = offset / 4;
    gDiRegs[kControl] = kStart;
    StartTimeout(TIMEOUT);
    return true;
}

BOOL DVDLowWaitCoverClose(DVDLowCallback done) {
    gDvdDone = done;
    gDvdWaitsForCover = true;
    gDvdStopAtNext = false;
    gDiRegs[kCover] = kCoverMask;
    return true;
}

BOOL DVDLowReadDiskID(void* to, DVDLowCallback done) {
    gDvdDone = done;
    gDvdStopAtNext = false;
    gDiRegs[kCommand] = 0xA8000040;
    gDiRegs[kCommand + 1] = 0;
    gDiRegs[kCommand + 2] = 32;
    gDiRegs[kMemory] = reinterpret_cast<u32>(to);
    gDiRegs[kLength] = 32;
    gDiRegs[kControl] = kStartDma;
    StartTimeout(TIMEOUT);
    return true;
}

BOOL DVDLowStopMotor(DVDLowCallback done) {
    gDvdDone = done;
    gDvdStopAtNext = false;
    gDiRegs[kCommand] = 0xE3000000;
    gDiRegs[kControl] = kStart;
    StartTimeout(TIMEOUT);
    return true;
}

BOOL DVDLowRequestError(DVDLowCallback done) {
    gDvdDone = done;
    gDvdStopAtNext = false;
    gDiRegs[kCommand] = 0xE0000000;
    gDiRegs[kControl] = kStart;
    StartTimeout(TIMEOUT);
    return true;
}

BOOL DVDLowInquiry(void* to, DVDLowCallback done) {
    gDvdDone = done;
    gDvdStopAtNext = false;
    gDiRegs[kCommand] = 0x12000000;
    gDiRegs[kCommand + 2] = 32;
    gDiRegs[kMemory] = reinterpret_cast<u32>(to);
    gDiRegs[kLength] = 32;
    gDiRegs[kControl] = kStartDma;
    StartTimeout(TIMEOUT);
    return true;
}

BOOL DVDLowAudioStream(u32 command, u32 length, u32 offset, DVDLowCallback done) {
    gDvdDone = done;
    gDvdStopAtNext = false;
    gDiRegs[kCommand] = command | 0xE1000000;
    gDiRegs[kCommand + 1] = offset / 4;
    gDiRegs[kCommand + 2] = length;
    gDiRegs[kControl] = kStart;
    StartTimeout(TIMEOUT);
    return true;
}

BOOL DVDLowRequestAudioStatus(u32 command, DVDLowCallback done) {
    gDvdDone = done;
    gDvdStopAtNext = false;
    gDiRegs[kCommand] = command | 0xE2000000;
    gDiRegs[kControl] = kStart;
    StartTimeout(TIMEOUT);
    return true;
}

BOOL DVDLowAudioBufferConfig(BOOL on, u32 size, DVDLowCallback done) {
    gDvdDone = done;
    gDvdStopAtNext = false;
    gDiRegs[kCommand] = 0xE4000000 | (on ? 0x10000 : 0) | size;
    gDiRegs[kControl] = kStart;
    StartTimeout(TIMEOUT);
    return true;
}

void DVDLowReset() {
    gDiRegs[kCover] = kCoverMask;
    const u32 reset = gPiRegs[kReset];
    gPiRegs[kReset] = (reset & ~4) | 1;
    const s64 start = OSGetSystemTime();
    while (OSGetSystemTime() - start < TICKS_OF_US(12)) {}
    gPiRegs[kReset] = reset | 5;
    gDvdWasReset = true;
    gDvdResetTime = OSGetSystemTime();
}

BOOL DVDLowBreak() {
    gDvdStopAtNext = true;
    gDvdBreaking = true;
    return true;
}

DVDLowCallback DVDLowClearCallback() {
    gDiRegs[kCover] = 0;
    DVDLowCallback old = gDvdDone;
    gDvdDone = nullptr;
    return old;
}

void DVDLowSetWAType(u32 mode, u32 place) {
    const BOOL enabled = OSDisableInterrupts();
    gDvdSeekMode = mode;
    gDvdSeekPlace = place;
    OSRestoreInterrupts(enabled);
}
