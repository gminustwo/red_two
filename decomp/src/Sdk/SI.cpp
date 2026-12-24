#include "Sdk/SI.hpp"

#include "Sdk/Hardware.hpp"
#include "Sdk/OSTime.hpp"

enum { kChannels = 4, kNoChannel = -1, kMaxBytes = 128 };
enum { kInterruptSI = 20 };

// gSiRegs
enum { kCommand = 0, kInputHigh = 1, kInputLow = 2, kPoll = 12, kControl = 13, kStatus = 14, kBuffer = 32 };
enum { kSend = 0x80000000 };        // kStatus: takes over the commands. kControl: clears the interrupt

// The transfer that runs
struct SIState {
    s32 mChannel;
    u32 mPoll;                      // +0x04
    u32 mInputBytes;
    u32* mInput;                    // +0x0C
    SICallback mDone;
};
CHECK_SIZEOF(SIState, 0x14);

// One that waits for its time or for the others
struct SIPacket {
    s32 mChannel;
    void* mOutput;
    u32 mOutputBytes;               // +0x08
    void* mInput;
    u32 mInputBytes;                // +0x10
    SICallback mDone;
    s64 mTime;                      // +0x18
};
CHECK_SIZEOF(SIPacket, 0x20);

union SIControl {
    u32 mAll;
    struct {
        u32 mDone : 1;              // an interrupt; writing 1 ends it
        u32 mDoneInterrupt : 1;
        u32 mError : 1;
        u32 mRead : 1;
        u32 mReadInterrupt : 1;
        u32 : 4;
        u32 mOutputBytes : 7;       // 0 stands for 128
        u32 : 1;
        u32 mInputBytes : 7;
        u32 : 5;
        u32 mChannel : 2;
        u32 mStart : 1;
    } mBits;
};

SIState gSI = {kNoChannel, 0, 0, nullptr, nullptr};
SIPacket gSIPackets[kChannels];
OSAlarm gSIAlarms[kChannels];

BOOL SIBusy() { return gSI.mChannel != kNoChannel ? true : false; }

u32 SICompleteTransfer() {
    u32 status = gSiRegs[kStatus];
    gSiRegs[kControl] = 0x80000000;
    if (gSI.mChannel != kNoChannel) {
        u8* input = reinterpret_cast<u8*>(gSI.mInput);
        u32 i;
        u32 count = gSI.mInputBytes / 4;
        for (i = 0; i < count; i++) {
            *reinterpret_cast<u32*>(input) = gSiRegs[kBuffer + i];
            input += 4;
        }
        count = gSI.mInputBytes & 3;
        if (count != 0) {
            const u32 last = gSiRegs[kBuffer + i];
            for (i = 0; i < count; i++) *input++ = u8(last >> ((3 - i) * 8));
        }
        status >>= 8 * (kChannels - 1 - gSI.mChannel);
        status &= 0xF;
        gSI.mChannel = kNoChannel;
    }
    return status;
}

BOOL SIStart(s32 channel, void* output, u32 outputBytes, void* input, u32 inputBytes, SICallback done);

// The first one whose time has come, counted from the channel after this one
static inline void StartWaiting(s32 channel) {
    for (s32 i = 0; i < kChannels; i++) {
        channel++;
        channel %= kChannels;
        SIPacket* packet = &gSIPackets[channel];
        if (packet->mChannel != kNoChannel && packet->mTime <= OSGetTime()) {
            if (SIStart(packet->mChannel, packet->mOutput, packet->mOutputBytes, packet->mInput, packet->mInputBytes,
                        packet->mDone)) {
                OSCancelAlarm(&gSIAlarms[channel]);
                packet->mChannel = kNoChannel;
            }
            break;
        }
    }
}

void SIInterrupt(s16 interrupt, OSContext* context) {
    const s32 channel = gSI.mChannel;
    const u32 status = SICompleteTransfer();
    SICallback done = gSI.mDone;
    gSI.mDone = nullptr;

    StartWaiting(channel);
    if (done != nullptr) done(channel, status, context);
}

void SIInit() {
    gSIPackets[0].mChannel = gSIPackets[1].mChannel = gSIPackets[2].mChannel = gSIPackets[3].mChannel = kNoChannel;
    gSiRegs[kPoll] = 0;
    while (gSiRegs[kControl] & 1) {}
    gSiRegs[kControl] = 0x80000000;
    OSSetInterruptHandler(kInterruptSI, SIInterrupt);
    OSUnmaskInterrupts(0x800);
}

BOOL SIStart(s32 channel, void* output, u32 outputBytes, void* input, u32 inputBytes, SICallback done) {
    const BOOL enabled = OSDisableInterrupts();
    if (gSI.mChannel != kNoChannel) {
        OSRestoreInterrupts(enabled);
        return false;
    }

    u32 status = gSiRegs[kStatus];
    status &= 0xF000000 >> (8 * channel);
    gSiRegs[kStatus] = status;
    gSI.mChannel = channel;
    gSI.mDone = done;
    gSI.mInputBytes = inputBytes;
    gSI.mInput = static_cast<u32*>(input);

    const u32 count = (outputBytes + 3) / 4;
    for (u32 i = 0; i < count; i++) gSiRegs[kBuffer + i] = static_cast<u32*>(output)[i];

    SIControl control;
    control.mAll = 0;
    control.mBits.mDone = 1;
    control.mBits.mDoneInterrupt = done != nullptr ? 1 : 0;
    control.mBits.mOutputBytes = outputBytes == kMaxBytes ? 0 : outputBytes;
    control.mBits.mInputBytes = inputBytes == kMaxBytes ? 0 : inputBytes;
    control.mBits.mChannel = channel;
    control.mBits.mStart = 1;
    gSiRegs[kControl] = control.mAll;
    OSRestoreInterrupts(enabled);
    return true;
}

u32 SIGetStatus() { return gSiRegs[kStatus]; }

void SISetCommand(s32 channel, u32 command) { gSiRegs[3 * channel + kCommand] = command; }

void SITransferCommands() { gSiRegs[kStatus] = kSend; }

u32 SISetXY(u32 lines, u32 times) {
    u32 poll = lines << 16;
    poll |= times << 8;
    const BOOL enabled = OSDisableInterrupts();
    gSI.mPoll &= ~0x3FFFF00;
    gSI.mPoll |= poll;
    poll = gSI.mPoll;
    OSRestoreInterrupts(enabled);
    return poll;
}

u32 SIEnablePolling(u32 poll) {
    if (poll == 0) return gSI.mPoll;
    const BOOL enabled = OSDisableInterrupts();
    poll >>= 24;
    const u32 channels = poll >> 4 & 0xF;
    gSI.mPoll &= ~channels;
    poll &= channels | 0x3FFFFF0;
    poll &= ~0x3FFFF00;
    gSI.mPoll |= poll;
    poll = gSI.mPoll;
    gSiRegs[kStatus] = kSend;
    gSiRegs[kPoll] = poll;
    OSRestoreInterrupts(enabled);
    return poll;
}

u32 SIDisablePolling(u32 poll) {
    if (poll == 0) return gSI.mPoll;
    const BOOL enabled = OSDisableInterrupts();
    poll >>= 24;
    poll &= 0xF0;
    poll = gSI.mPoll & ~poll;
    gSiRegs[kPoll] = poll;
    gSI.mPoll = poll;
    OSRestoreInterrupts(enabled);
    return poll;
}

void SIGetResponse(s32 channel, u32* data) {
    data[0] = gSiRegs[3 * channel + kInputHigh];
    data[1] = gSiRegs[3 * channel + kInputLow];
}

void SIAlarm(OSAlarm* alarm, OSContext* context) {
    const s32 channel = alarm - gSIAlarms;
    SIPacket* packet = &gSIPackets[channel];
    if (packet->mChannel != kNoChannel) {
        if (SIStart(packet->mChannel, packet->mOutput, packet->mOutputBytes, packet->mInput, packet->mInputBytes, packet->mDone)) {
            packet->mChannel = kNoChannel;
        }
    }
}

BOOL SITransfer(s32 channel, void* output, u32 outputBytes, void* input, u32 inputBytes, SICallback done, s64 time) {
    SIPacket* packet = &gSIPackets[channel];
    const BOOL enabled = OSDisableInterrupts();
    if (packet->mChannel != kNoChannel) {
        OSRestoreInterrupts(enabled);
        return false;
    }
    const s64 now = OSGetTime();
    if (time == 0) time = now;
    if (now < time) {
        OSSetAbsAlarm(&gSIAlarms[channel], time, SIAlarm);
    } else if (SIStart(channel, output, outputBytes, input, inputBytes, done)) {
        OSRestoreInterrupts(enabled);
        return true;
    }
    packet->mChannel = channel;
    packet->mOutput = output;
    packet->mOutputBytes = outputBytes;
    packet->mInput = input;
    packet->mInputBytes = inputBytes;
    packet->mDone = done;
    packet->mTime = time;
    OSRestoreInterrupts(enabled);
    return true;
}
