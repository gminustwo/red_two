#include "Sdk/DVD.hpp"

#include "Sdk/DVDLow.hpp"
#include "Sdk/Hardware.hpp"
#include "Sdk/Mem.hpp"
#include "Sdk/OSThread.hpp"
#include "Sdk/OSTime.hpp"
#include "Sdk/String.hpp"

// Runs the orders for the disc drive one after the other, and gets over what goes wrong: every step ends with an interrupt that
// starts the next one.

enum {                              // DVDCommandBlock::mCommand
    kRead = 1,
    kSeek = 2,
    kChangeDisc = 3,
    kLoaderRead = 4,                // these two before the disc is known
    kReadDiscID = 5,
    kPlayStream = 6,
    kCancelStream = 7,
    kEndStream = 8,
    kStreamError = 9,
    kStreamPlayPlace = 10,
    kStreamStart = 11,
    kStreamLength = 12,
    kSetAudioBuffer = 13,
    kInquiry = 14,
    kLoaderChangeDisc = 15
};
enum {                              // DVDCommandBlock::mStatus
    kFailed = -1,
    kEnded = 0,
    kRunning = 1,
    kWaiting = 2,
    kCoverIsClosed = 3,
    kNoDisc = 4,
    kCoverIsOpen = 5,
    kWrongDisc = 6,
    kStoppedMotor = 7,
    kPaused = 8,
    kIgnored = 9,
    kCanceled = 10,
    kRetrying = 11
};
enum {                              // what a callback gets in place of a length
    kResultFailed = -1,
    kResultIgnored = -2,
    kResultCanceled = -3,
    kResultCoverClosed = -4
};
enum { kErrorFromPort = 0x1234567, kErrorTimeout = 0x1234568 };

// The part of the disc after its ID
struct DVDHeader {
    u32 mProgram;
    u32 mTable;                     // +0x04: where the file table is on the disc
    u32 mTableLength;
    u32 mTableMaxLength;
    void* mTableTo;                 // +0x10
    u8 x14_[0xC];
};
CHECK_SIZEOF(DVDHeader, 0x20);

typedef void (*DVDState)(DVDCommandBlock* block);

u8 gDvdBuffer[0x80] __attribute__((aligned(32)));     // a disc ID or a DVDHeader
DVDCommandBlock gDvdNoBlock;
OSAlarm gDvdResetAlarm;

BOOL gDvdInvalidates = true;

OSThreadQueue gDvdCancelQueue;
DVDCommandBlock* gDvdBlock;
DVDDiskID* gDvdDiscID;
OSBootInfo* gDvdBoot;
volatile BOOL gDvdPaused;
volatile BOOL gDvdHasPaused;
BOOL gDvdStreamEnds;
BOOL gDvdFatal;
volatile u32 gDvdCommand;
volatile u32 gDvdCanceling;
DVDCommandCallback gDvdCancelDone;
volatile u32 gDvdResume;            // how the next order starts after a canceled one
u32 gDvdCancelError;
u32 gDvdLastError;
volatile s32 gDvdRetries;
BOOL gDvdNeedsReset;
BOOL gDvdFromBootRom;
BOOL gDvdInited;
DVDState gDvdLastState;             // what is tried again after an error

void DVDStateReadFileTable(DVDCommandBlock* block);
void DVDFileTableRead(u32 why);
void DVDFailed(u32 why);
void DVDTimedOut();
void DVDStateGetError();
void DVDGotError(u32 why);
void DVDSeekedAgain(u32 why);
void DVDGotErrorAgain(u32 why);
void DVDStateRetry();
void DVDStoppedToRetry(u32 why);
void DVDStateCheckDisc();
void DVDStateSetAudio(DVDCommandBlock* block);
void DVDStateReadHeader(DVDCommandBlock* block);
void DVDStoppedWrongDisc(u32 why);
void DVDHeaderRead(u32 why);
void DVDAudioSet(u32 why);
void DVDResetDone(OSAlarm* alarm, OSContext* context);
void DVDStateCoverClosed();
void DVDStateReadDiscID(DVDCommandBlock* block);
void DVDDiscIDRead(u32 why);
void DVDStateWaitForCover();
void DVDCoverClosed(u32 why);
void DVDStateReady();
void DVDStateBusy(DVDCommandBlock* block);
void DVDCommandDone(u32 why);

void DVDInit() {
    const u32* magic;
    if (gDvdInited) return;
    OSInitAlarm();
    gDvdInited = true;
    DVDFsInit();
    DVDQueueClear();
    DVDLowInitWA();
    gDvdBoot = reinterpret_cast<OSBootInfo*>(0x80000000);
    gDvdDiscID = reinterpret_cast<DVDDiskID*>(0x80000000);
    OSSetInterruptHandler(0x15, DVDInterrupt);
    OSUnmaskInterrupts(0x400);
    OSInitThreadQueue(&gDvdCancelQueue);
    gDiRegs[0] = 0x2A;
    gDiRegs[1] = 0;
    magic = &gDvdBoot->mMagic;
    if (*magic == 0xE5207C22) {
        OSReport("app booted via JTAG\n");
        OSReport("load fst\n");
        DVDLoadFileTable();
    } else if (*magic == 0x0D15EA5E) {
        OSReport("app booted from bootrom\n");
    } else {
        gDvdFromBootRom = true;
        OSReport("bootrom\n");
    }
}

static inline const DVDHeader* Header() { return reinterpret_cast<const DVDHeader*>(gDvdBuffer); }

void DVDStateReadFileTable(DVDCommandBlock*) {
    gDvdLastState = DVDStateReadFileTable;
    DVDLowRead(gDvdBoot->mFileTable, (Header()->mTableLength + 31) & ~31, Header()->mTable, DVDFileTableRead);
}

void DVDFileTableRead(u32 why) {
    DVDCommandBlock* block;
    if (why == kDvdTimeout) {
        gDvdBlock->mStatus = kFailed;
        DVDTimedOut();
        return;
    }
    if (why & kDvdDone) {
        gDvdRetries = 0;
        block = gDvdBlock;
        gDvdBlock = &gDvdNoBlock;
        block->mStatus = kEnded;
        if (block->mDone) block->mDone(0, block);
        DVDStateReady();
    } else {
        DVDStateGetError();
    }
}

void DVDFailed(u32 why) {
    DVDCommandBlock* block;
    if (why == kDvdTimeout) {
        gDvdBlock->mStatus = kFailed;
        DVDTimedOut();
        return;
    }
    gDvdFatal = true;
    block = gDvdBlock;
    gDvdBlock = &gDvdNoBlock;
    if (block->mDone) block->mDone(kResultFailed, block);
    if (gDvdCanceling) {
        gDvdCanceling = false;
        if (gDvdCancelDone) gDvdCancelDone(0, block);
    }
    DVDStateReady();
}

void DVDTimedOut() {
    DVDStoreError(kErrorTimeout);
    fn_8003AF30();
    DVDFailed(0);
}

void DVDStateGetError() { DVDLowRequestError(DVDGotError); }

enum { kErrorOfState = 0, kErrorFatal = 1, kErrorRetry = 2, kErrorSeek = 3 };

u32 DVDErrorKind(u32 error) {
    if (error == 0x20400) {
        gDvdLastError = error;
        return kErrorFatal;
    }
    error &= 0xFFFFFF;
    if (error == 0x62800 || error == 0x23A00 || error == 0xB5A01) return kErrorOfState;
    gDvdRetries++;
    if (gDvdRetries == 2) {
        if (error == gDvdLastError) {
            gDvdLastError = error;
            return kErrorFatal;
        }
        gDvdLastError = error;
        return kErrorRetry;
    }
    gDvdLastError = error;
    if (error == 0x31100 || gDvdBlock->mCommand == kReadDiscID) return kErrorRetry;
    return kErrorSeek;
}

// Ends the running order if somebody wants to cancel it
static BOOL CheckCancel(u32 resume) {
    DVDCommandBlock* block;
    if (gDvdCanceling) {
        gDvdResume = resume;
        gDvdCanceling = false;
        block = gDvdBlock;
        gDvdBlock = &gDvdNoBlock;
        block->mStatus = kCanceled;
        if (block->mDone) block->mDone(kResultCanceled, block);
        if (gDvdCancelDone) gDvdCancelDone(0, block);
        DVDStateReady();
        return true;
    }
    return false;
}

void DVDGotError(u32 why) {
    u32 error;
    u32 state;
    u32 resume;
    u32 kind;
    if (why == kDvdTimeout) {
        gDvdBlock->mStatus = kFailed;
        DVDTimedOut();
        return;
    }
    if (why & kDvdError) {
        gDvdBlock->mStatus = kFailed;
        DVDStoreError(kErrorFromPort);
        DVDLowStopMotor(DVDFailed);
        return;
    }
    error = gDiRegs[8];
    state = error & 0xFF000000;
    kind = DVDErrorKind(error);
    if (kind == kErrorFatal) {
        gDvdBlock->mStatus = kFailed;
        DVDStoreError(error);
        DVDLowStopMotor(DVDFailed);
        return;
    }
    if (kind == kErrorRetry || kind == kErrorSeek) resume = 0;
    else if (state == 0x1000000) resume = 4;
    else if (state == 0x2000000) resume = 6;
    else if (state == 0x3000000) resume = 3;
    else resume = 5;
    if (CheckCancel(resume)) return;

    if (kind == kErrorRetry) {
        DVDStoreError(error);
        DVDStateRetry();
    } else if (kind == kErrorSeek) {
        if ((error & 0xFFFFFF) == 0x31100) DVDLowSeek(gDvdBlock->mOffset, DVDSeekedAgain);
        else gDvdLastState(gDvdBlock);
    } else if (state == 0x1000000) {
        gDvdBlock->mStatus = kCoverIsOpen;
        DVDStateWaitForCover();
    } else if (state == 0x2000000) {
        gDvdBlock->mStatus = kCoverIsClosed;
        DVDStateCoverClosed();
    } else if (state == 0x3000000) {
        gDvdBlock->mStatus = kNoDisc;
        DVDStateWaitForCover();
    } else {
        gDvdBlock->mStatus = kFailed;
        DVDStoreError(kErrorFromPort);
        DVDLowStopMotor(DVDFailed);
    }
}

void DVDSeekedAgain(u32 why) {
    if (why == kDvdTimeout) {
        gDvdBlock->mStatus = kFailed;
        DVDTimedOut();
        return;
    }
    if (why & kDvdDone) DVDStateRetry();
    else DVDLowRequestError(DVDGotErrorAgain);
}

void DVDGotErrorAgain(u32 why) {
    if (why == kDvdTimeout) {
        gDvdBlock->mStatus = kFailed;
        DVDTimedOut();
        return;
    }
    gDvdBlock->mStatus = kFailed;
    if (why & kDvdError) {
        DVDStoreError(kErrorFromPort);
        DVDLowStopMotor(DVDFailed);
    } else {
        DVDStoreError(gDiRegs[8]);
        DVDLowStopMotor(DVDFailed);
    }
}

void DVDStateRetry() { DVDLowStopMotor(DVDStoppedToRetry); }

void DVDStoppedToRetry(u32 why) {
    if (why == kDvdTimeout) {
        gDvdBlock->mStatus = kFailed;
        DVDTimedOut();
        return;
    }
    if (why & kDvdError) {
        gDvdBlock->mStatus = kFailed;
        DVDStoreError(kErrorFromPort);
        DVDLowStopMotor(DVDFailed);
        return;
    }
    gDvdRetries = 0;
    if (gDvdCommand == kLoaderRead || gDvdCommand == kReadDiscID || gDvdCommand == kSetAudioBuffer ||
        gDvdCommand == kLoaderChangeDisc) {
        gDvdNeedsReset = true;
    }
    if (!CheckCancel(2)) {
        gDvdBlock->mStatus = kRetrying;
        DVDStateWaitForCover();
    }
}

void DVDStateCheckDisc() {
    switch (gDvdCommand) {
    case kChangeDisc:
        if (fn_8005106C(gDvdBuffer, gDvdBlock->mDisk, 0x1C)) {
            DVDLowStopMotor(DVDStoppedWrongDisc);
        } else {
            fn_8000538C(gDvdDiscID, gDvdBuffer, sizeof(DVDDiskID));
            gDvdBlock->mStatus = kRunning;
            DCInvalidateRange(reinterpret_cast<u32>(gDvdBuffer), sizeof(DVDHeader));
            gDvdLastState = DVDStateReadHeader;
            DVDStateReadHeader(gDvdBlock);
        }
        break;
    default:
        if (fn_8005106C(gDvdBuffer, gDvdDiscID, sizeof(DVDDiskID))) {
            DVDLowStopMotor(DVDStoppedWrongDisc);
        } else {
            gDvdLastState = DVDStateSetAudio;
            DVDStateSetAudio(gDvdBlock);
        }
        break;
    }
}

void DVDStateSetAudio(DVDCommandBlock*) { DVDLowAudioBufferConfig(gDvdDiscID->mStreaming, 10, DVDAudioSet); }

void DVDStateReadHeader(DVDCommandBlock*) { DVDLowRead(gDvdBuffer, sizeof(DVDHeader), 0x420, DVDHeaderRead); }

void DVDStoppedWrongDisc(u32 why) {
    if (why == kDvdTimeout) {
        gDvdBlock->mStatus = kFailed;
        DVDTimedOut();
        return;
    }
    if (why & kDvdError) {
        gDvdBlock->mStatus = kFailed;
        DVDStoreError(kErrorFromPort);
        DVDLowStopMotor(DVDFailed);
        return;
    }
    gDvdRetries = 0;
    if (!CheckCancel(1)) {
        gDvdBlock->mStatus = kWrongDisc;
        DVDStateWaitForCover();
    }
}

void DVDHeaderRead(u32 why) {
    if (why == kDvdTimeout) {
        gDvdBlock->mStatus = kFailed;
        DVDTimedOut();
        return;
    }
    if (why & kDvdDone) {
        gDvdRetries = 0;
        DVDStateReadFileTable(gDvdBlock);
    } else {
        DVDStateGetError();
    }
}

void DVDAudioSet(u32 why) {
    if (why == kDvdTimeout) {
        gDvdBlock->mStatus = kFailed;
        DVDTimedOut();
        return;
    }
    if (why & kDvdDone) {
        gDvdRetries = 0;
        if (!CheckCancel(0)) {
            gDvdBlock->mStatus = kRunning;
            DVDStateBusy(gDvdBlock);
        }
    } else {
        DVDStateGetError();
    }
}

void DVDResetDone(OSAlarm*, OSContext*) {
    fn_8003AF30();
    DCInvalidateRange(reinterpret_cast<u32>(gDvdBuffer), sizeof(DVDDiskID));
    gDvdLastState = DVDStateReadDiscID;
    DVDStateReadDiscID(gDvdBlock);
}

void DVDStateCoverClosed() {
    DVDCommandBlock* block;
    switch (gDvdCommand) {
    case kLoaderRead:
    case kReadDiscID:
    case kSetAudioBuffer:
    case kLoaderChangeDisc:
        DVDQueueClear();
        block = gDvdBlock;
        gDvdBlock = &gDvdNoBlock;
        if (block->mDone) block->mDone(kResultCoverClosed, block);
        DVDStateReady();
        break;
    default:
        fn_8003AF30();
        OSCreateAlarm(&gDvdResetAlarm);
        OSSetAlarm(&gDvdResetAlarm, TICKS_OF_MS(1150), DVDResetDone);
        break;
    }
}

void DVDStateReadDiscID(DVDCommandBlock*) { DVDLowReadDiskID(gDvdBuffer, DVDDiscIDRead); }

void DVDDiscIDRead(u32 why) {
    if (why == kDvdTimeout) {
        gDvdBlock->mStatus = kFailed;
        DVDTimedOut();
        return;
    }
    if (why & kDvdDone) {
        gDvdRetries = 0;
        DVDStateCheckDisc();
    } else {
        DVDStateGetError();
    }
}

void DVDStateWaitForCover() { DVDLowWaitCoverClose(DVDCoverClosed); }

void DVDCoverClosed(u32) {
    gDiRegs[1] = 0;
    gDvdBlock->mStatus = kCoverIsClosed;
    DVDStateCoverClosed();
}

void DVDStateReady() {
    DVDCommandBlock* block;
    if (!DVDQueueHasAny()) {
        gDvdBlock = nullptr;
        return;
    }
    if (gDvdPaused) {
        gDvdHasPaused = true;
        gDvdBlock = nullptr;
        return;
    }
    gDvdBlock = DVDQueuePop();
    if (gDvdFatal) {
        gDvdBlock->mStatus = kFailed;
        block = gDvdBlock;
        gDvdBlock = &gDvdNoBlock;
        if (block->mDone) block->mDone(kResultFailed, block);
        DVDStateReady();
        return;
    }
    gDvdCommand = gDvdBlock->mCommand;
    if (gDvdResume) {
        switch (gDvdResume) {
        case 1:
            gDvdBlock->mStatus = kWrongDisc;
            DVDStateWaitForCover();
            break;
        case 2:
            gDvdBlock->mStatus = kRetrying;
            DVDStateWaitForCover();
            break;
        case 3:
            gDvdBlock->mStatus = kNoDisc;
            DVDStateWaitForCover();
            break;
        case 7:
            gDvdBlock->mStatus = kStoppedMotor;
            DVDStateWaitForCover();
            break;
        case 4:
            gDvdBlock->mStatus = kCoverIsOpen;
            DVDStateWaitForCover();
            break;
        case 6:
            gDvdBlock->mStatus = kCoverIsClosed;
            DVDStateCoverClosed();
            break;
        case 5:
            gDvdBlock->mStatus = kFailed;
            DVDStoreError(gDvdCancelError);
            DVDLowStopMotor(DVDFailed);
            break;
        }
        gDvdResume = 0;
        return;
    }
    gDvdBlock->mStatus = kRunning;
    DVDStateBusy(gDvdBlock);
}

enum { kMostAtOnce = 0x80000 };     // bytes the drive reads in one go

void DVDStateBusy(DVDCommandBlock* block) {
    gDvdLastState = DVDStateBusy;
    switch (block->mCommand) {
    case kReadDiscID:
        gDiRegs[1] = gDiRegs[1];
        block->mPartLength = sizeof(DVDDiskID);
        DVDLowReadDiskID(block->mTo, DVDCommandDone);
        break;
    case kRead:
    case kLoaderRead:
        gDiRegs[1] = gDiRegs[1];
        block->mPartLength = block->mLength - block->mDoneLength > kMostAtOnce ? kMostAtOnce : block->mLength - block->mDoneLength;
        DVDLowRead(static_cast<u8*>(block->mTo) + block->mDoneLength, block->mPartLength, block->mOffset + block->mDoneLength,
                   DVDCommandDone);
        break;
    case kSeek:
        gDiRegs[1] = gDiRegs[1];
        DVDLowSeek(block->mOffset, DVDCommandDone);
        break;
    case kChangeDisc:
        DVDLowStopMotor(DVDCommandDone);
        break;
    case kLoaderChangeDisc:
        DVDLowStopMotor(DVDCommandDone);
        break;
    case kPlayStream:
        gDiRegs[1] = gDiRegs[1];
        if (gDvdStreamEnds) {
            gDvdBlock->mPartLength = 0;
            DVDLowRequestAudioStatus(0, DVDCommandDone);
        } else {
            gDvdBlock->mPartLength = 1;
            DVDLowAudioStream(0, block->mLength, block->mOffset, DVDCommandDone);
        }
        break;
    case kCancelStream:
        gDiRegs[1] = gDiRegs[1];
        DVDLowAudioStream(0x10000, 0, 0, DVDCommandDone);
        break;
    case kEndStream:
        gDiRegs[1] = gDiRegs[1];
        gDvdStreamEnds = true;
        DVDLowAudioStream(0, 0, 0, DVDCommandDone);
        break;
    case kStreamError:
        gDiRegs[1] = gDiRegs[1];
        DVDLowRequestAudioStatus(0, DVDCommandDone);
        break;
    case kStreamPlayPlace:
        gDiRegs[1] = gDiRegs[1];
        DVDLowRequestAudioStatus(0x10000, DVDCommandDone);
        break;
    case kStreamStart:
        gDiRegs[1] = gDiRegs[1];
        DVDLowRequestAudioStatus(0x20000, DVDCommandDone);
        break;
    case kStreamLength:
        gDiRegs[1] = gDiRegs[1];
        DVDLowRequestAudioStatus(0x30000, DVDCommandDone);
        break;
    case kSetAudioBuffer:
        gDiRegs[1] = gDiRegs[1];
        DVDLowAudioBufferConfig(block->mOffset, block->mLength, DVDCommandDone);
        break;
    case kInquiry:
        gDiRegs[1] = gDiRegs[1];
        block->mPartLength = 0x20;
        DVDLowInquiry(block->mTo, DVDCommandDone);
        break;
    }
}

#define IsReading(command) ((command) == kRead || (command) == kLoaderRead || (command) == kReadDiscID || (command) == kInquiry)

void DVDCommandDone(u32 why) {
    DVDCommandBlock* block;
    u32 result;
    if (why == kDvdTimeout) {
        gDvdBlock->mStatus = kFailed;
        DVDTimedOut();
        return;
    }
    if (gDvdCommand == kChangeDisc || gDvdCommand == kLoaderChangeDisc) {
        if (why & kDvdError) {
            gDvdBlock->mStatus = kFailed;
            DVDStoreError(kErrorFromPort);
            DVDLowStopMotor(DVDFailed);
            return;
        }
        gDvdRetries = 0;
        if (gDvdCommand == kLoaderChangeDisc) gDvdNeedsReset = true;
        if (!CheckCancel(7)) {
            gDvdBlock->mStatus = kStoppedMotor;
            DVDStateWaitForCover();
        }
        return;
    }
    if (IsReading(gDvdCommand)) gDvdBlock->mDoneLength += gDvdBlock->mPartLength - gDiRegs[6];

    if (why & kDvdStopped) {
        gDvdCanceling = false;
        block = gDvdBlock;
        gDvdBlock = &gDvdNoBlock;
        block->mStatus = kCanceled;
        if (block->mDone) block->mDone(kResultCanceled, block);
        if (gDvdCancelDone) gDvdCancelDone(0, block);
        DVDStateReady();
        return;
    }
    if (why & kDvdDone) {
        gDvdRetries = 0;
        if (CheckCancel(0)) return;
        if (IsReading(gDvdCommand)) {
            if (gDvdBlock->mDoneLength != gDvdBlock->mLength) {
                DVDStateBusy(gDvdBlock);
                return;
            }
            block = gDvdBlock;
            gDvdBlock = &gDvdNoBlock;
            block->mStatus = kEnded;
            if (block->mDone) block->mDone(block->mDoneLength, block);
            DVDStateReady();
        } else if (gDvdCommand == kStreamError || gDvdCommand == kStreamPlayPlace || gDvdCommand == kStreamStart ||
                   gDvdCommand == kStreamLength) {
            if (gDvdCommand == kStreamStart || gDvdCommand == kStreamPlayPlace) result = gDiRegs[8] << 2;
            else result = gDiRegs[8];
            block = gDvdBlock;
            gDvdBlock = &gDvdNoBlock;
            block->mStatus = kEnded;
            if (block->mDone) block->mDone(result, block);
            DVDStateReady();
        } else if (gDvdCommand == kPlayStream) {
            if (gDvdBlock->mPartLength == 0) {
                if (gDiRegs[8] & 1) {
                    block = gDvdBlock;
                    gDvdBlock = &gDvdNoBlock;
                    block->mStatus = kIgnored;
                    if (block->mDone) block->mDone(kResultIgnored, block);
                    DVDStateReady();
                } else {
                    gDvdStreamEnds = false;
                    gDvdBlock->mPartLength = 1;
                    DVDLowAudioStream(0, gDvdBlock->mLength, gDvdBlock->mOffset, DVDCommandDone);
                }
            } else {
                block = gDvdBlock;
                gDvdBlock = &gDvdNoBlock;
                block->mStatus = kEnded;
                if (block->mDone) block->mDone(0, block);
                DVDStateReady();
            }
        } else {
            block = gDvdBlock;
            gDvdBlock = &gDvdNoBlock;
            block->mStatus = kEnded;
            if (block->mDone) block->mDone(0, block);
            DVDStateReady();
        }
        return;
    }
    if (gDvdCommand == kInquiry) {
        gDvdBlock->mStatus = kFailed;
        DVDStoreError(kErrorFromPort);
        DVDLowStopMotor(DVDFailed);
        return;
    }
    if (IsReading(gDvdCommand) && gDvdBlock->mDoneLength == gDvdBlock->mLength) {
        if (CheckCancel(0)) return;
        block = gDvdBlock;
        gDvdBlock = &gDvdNoBlock;
        block->mStatus = kEnded;
        if (block->mDone) block->mDone(block->mDoneLength, block);
        DVDStateReady();
        return;
    }
    DVDStateGetError();
}

static BOOL Give(s32 priority, DVDCommandBlock* block) {
    BOOL enabled;
    BOOL result;
    if (gDvdInvalidates && IsReading(block->mCommand)) DCInvalidateRange(reinterpret_cast<u32>(block->mTo), block->mLength);
    enabled = OSDisableInterrupts();
    block->mStatus = kWaiting;
    result = DVDQueuePush(priority, block);
    if (gDvdBlock == nullptr && !gDvdPaused) DVDStateReady();
    OSRestoreInterrupts(enabled);
    return result;
}

BOOL fn_8003ACB0(DVDCommandBlock* block, void* to, s32 size, u32 offset, DVDCommandCallback done, s32 priority) {
    BOOL result;
    block->mCommand = kRead;
    block->mTo = to;
    block->mLength = size;
    block->mOffset = offset;
    block->mDoneLength = 0;
    block->mDone = done;
    result = Give(priority, block);
    return result;
}

BOOL fn_8003AD8C(DVDCommandBlock* block, void* to, s32 size, s32 offset, DVDCommandCallback done) {
    BOOL result;
    block->mCommand = kLoaderRead;
    block->mTo = to;
    block->mLength = size;
    block->mOffset = offset;
    block->mDoneLength = 0;
    block->mDone = done;
    result = Give(2, block);
    return result;
}

BOOL fn_8003AE5C(DVDCommandBlock* block, DVDDiskID* id, DVDCommandCallback done) {
    BOOL result;
    block->mCommand = kReadDiscID;
    block->mTo = id;
    block->mLength = sizeof(DVDDiskID);
    block->mOffset = 0;
    block->mDoneLength = 0;
    block->mDone = done;
    result = Give(2, block);
    return result;
}

void fn_8003AF30() {
    DVDLowReset();
    gDiRegs[0] = 0x2A;
    gDiRegs[1] = gDiRegs[1];
    gDvdNeedsReset = false;
    gDvdResume = 0;
}

s32 fn_8003AF74(DVDFileInfo* file) {
    BOOL enabled;
    s32 status;
    enabled = OSDisableInterrupts();
    if (file->mStatus == kCoverIsClosed) status = kRunning;
    else status = file->mStatus;
    OSRestoreInterrupts(enabled);
    return status;
}

s32 fn_8003AFC0() {
    BOOL enabled;
    s32 status;
    enabled = OSDisableInterrupts();
    if (gDvdFatal) status = kFailed;
    else if (gDvdHasPaused) status = kPaused;
    else if (gDvdBlock == nullptr) status = kEnded;
    else if (gDvdBlock == &gDvdNoBlock) status = kEnded;
    else status = fn_8003AF74(reinterpret_cast<DVDFileInfo*>(gDvdBlock));
    OSRestoreInterrupts(enabled);
    return status;
}

BOOL fn_8003B06C(DVDCommandBlock* block, DVDCommandCallback done) {
    BOOL enabled;
    DVDLowCallback waits;
    enabled = OSDisableInterrupts();
    switch (block->mStatus) {
    case kFailed:
    case kEnded:
    case kCanceled:
        if (done) done(0, block);
        break;
    case kRunning:
        if (gDvdCanceling) {
            OSRestoreInterrupts(enabled);
            return false;
        }
        gDvdCanceling = true;
        gDvdCancelDone = done;
        if (block->mCommand == kLoaderRead || block->mCommand == kRead) DVDLowBreak();
        break;
    case kWaiting:
        DVDQueueRemove(block);
        block->mStatus = kCanceled;
        if (block->mDone) block->mDone(kResultCanceled, block);
        if (done) done(0, block);
        break;
    case kCoverIsClosed:
        switch (block->mCommand) {
        case kLoaderRead:
        case kReadDiscID:
        case kSetAudioBuffer:
        case kLoaderChangeDisc:
            if (done) done(0, block);
            break;
        default:
            if (gDvdCanceling) {
                OSRestoreInterrupts(enabled);
                return false;
            }
            gDvdCanceling = true;
            gDvdCancelDone = done;
            break;
        }
        break;
    case kNoDisc:
    case kCoverIsOpen:
    case kWrongDisc:
    case kStoppedMotor:
    case kRetrying:
        waits = DVDLowClearCallback();
        if (waits != DVDCoverClosed) {
            OSRestoreInterrupts(enabled);
            return false;
        }
        if (block->mStatus == kNoDisc) gDvdResume = 3;
        if (block->mStatus == kCoverIsOpen) gDvdResume = 4;
        if (block->mStatus == kWrongDisc) gDvdResume = 1;
        if (block->mStatus == kRetrying) gDvdResume = 2;
        if (block->mStatus == kStoppedMotor) gDvdResume = 7;
        block->mStatus = kCanceled;
        if (block->mDone) block->mDone(kResultCanceled, block);
        if (done) done(0, block);
        DVDStateReady();
        break;
    }
    OSRestoreInterrupts(enabled);
    return true;
}

void DVDCanceled(s32 result, DVDCommandBlock* block);

s32 fn_8003B2DC(DVDCommandBlock* block) {
    BOOL enabled;
    s32 status;
    u32 command;
    if (!fn_8003B06C(block, DVDCanceled)) return -1;
    enabled = OSDisableInterrupts();
    while (true) {
        status = static_cast<const volatile DVDCommandBlock*>(block)->mStatus;
        if (status == kEnded || status == kFailed || status == kCanceled) break;
        if (status == kCoverIsClosed) {
            command = static_cast<const volatile DVDCommandBlock*>(block)->mCommand;
            if (command == kLoaderRead || command == kReadDiscID || command == kSetAudioBuffer || command == kLoaderChangeDisc)
                break;
        }
        OSSleepThread(&gDvdCancelQueue);
    }
    OSRestoreInterrupts(enabled);
    return 0;
}

void DVDCanceled(s32, DVDCommandBlock*) { OSWakeupThread(&gDvdCancelQueue); }

DVDDiskID* fn_8003B3AC() { return reinterpret_cast<DVDDiskID*>(0x80000000); }

BOOL fn_8003B3B4() {
    BOOL enabled;
    BOOL result;
    s32 status;
    u32 cover;
    enabled = OSDisableInterrupts();
    if (gDvdFatal) status = kFailed;
    else if (gDvdHasPaused) status = kPaused;
    else if (gDvdBlock == nullptr) status = kEnded;
    else if (gDvdBlock == &gDvdNoBlock) status = kEnded;
    else status = gDvdBlock->mStatus;
    switch (status) {
    case kRunning:
    case kIgnored:
    case kCanceled:
    case kWaiting:
        result = true;
        break;
    case kFailed:
    case kRetrying:
    case kStoppedMotor:
    case kCoverIsClosed:
    case kNoDisc:
    case kCoverIsOpen:
    case kWrongDisc:
        result = false;
        break;
    case kEnded:
    case kPaused:
        cover = gDiRegs[1];
        if ((cover >> 2 & 1) || (cover & 1)) result = false;
        else result = true;
        break;
    }
    OSRestoreInterrupts(enabled);
    return result;
}

static void Pause() {
    BOOL enabled;
    enabled = OSDisableInterrupts();
    gDvdPaused = true;
    if (gDvdBlock == nullptr) gDvdHasPaused = true;
    OSRestoreInterrupts(enabled);
}

static void Resume() {
    BOOL enabled;
    enabled = OSDisableInterrupts();
    gDvdPaused = false;
    if (gDvdHasPaused) {
        gDvdHasPaused = false;
        DVDStateReady();
    }
    OSRestoreInterrupts(enabled);
}

static void CancelAll(DVDCommandCallback done) {
    BOOL enabled;
    DVDCommandBlock* block;
    enabled = OSDisableInterrupts();
    Pause();
    while ((block = DVDQueuePop()) != nullptr) fn_8003B06C(block, nullptr);
    if (gDvdBlock) fn_8003B06C(gDvdBlock, done);
    else if (done) done(0, nullptr);
    Resume();
    OSRestoreInterrupts(enabled);
}

void fn_8003B498(DVDCommandCallback done) {
    BOOL enabled;
    enabled = OSDisableInterrupts();
    DVDQueueClear();
    if (gDvdCanceling) {
        gDvdCancelDone = done;
    } else {
        if (gDvdBlock) gDvdBlock->mDone = nullptr;
        CancelAll(done);
    }
    OSRestoreInterrupts(enabled);
}
