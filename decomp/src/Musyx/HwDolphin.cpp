#include "Musyx/HwDolphin.hpp"

#include "Musyx/DspCtrl.hpp"
#include "Musyx/Hardware.hpp"
#include "Musyx/Synth.hpp"
#include "Sdk/Audio.hpp"
#include "Sdk/OS.hpp"
#include "Sdk/OSTime.hpp"
#include "Sdk/PPCArch.hpp"

enum { kBuffers = 4, kSamples = 160, kBufferBytes = kSamples * 4, kDspDataBytes = 0x2000 };

// In the order of the game's memory; the game's compiler needs them defined here, the test runs have to find the game's.
#ifdef __MWERKS__
#define OWN static
#else
#define OWN extern
#endif

struct DspProgram {
    DSPTask mTask;
    u8 x50_[0x10];
    u8 mData[kDspDataBytes];
};

extern const u8 kDspCode[];
extern u16 sDspCodeBytes;

OWN DspProgram sDsp;

OWN MixCallback sMix;
OWN u8* sBuffers;
OWN volatile u32 sDspIsDone;
OWN volatile u32 sMixWaits;                                     // the sound processor wasn't done in time
OWN volatile u32 sMixing;
OWN volatile u32 sBufferStart;                                           // in ticks
OWN volatile u32 sDspIsReady;
OWN volatile u16 sInterruptsOff;                                // how many times
OWN volatile BOOL sInterrupts;                                           // before the first of them
OWN u8 sBuffer;

void salCallback() {
    sBuffer = (sBuffer + 1) % kBuffers;
    AIInitDMA(reinterpret_cast<u32>(sBuffers) - 0x80000000 + sBuffer * kBufferBytes, kBufferBytes);
    sBufferStart = OSGetTick();
    if (sDspIsDone) {
        if (!sMixing) {
            sMixing = 1;
            OSEnableInterrupts();
            sMix();
            OSDisableInterrupts();
            sMixing = 0;
        }
    } else {
        sMixWaits = 1;
    }
}

void dspInitCallback(DSPTask*) {
    sDspIsDone = 1;
    sDspIsReady = 1;
}

void dspResumeCallback(DSPTask*) {
    sDspIsDone = 1;
    if (sMixWaits) {
        sMixWaits = 0;
        if (!sMixing) {
            sMixing = 1;
            OSEnableInterrupts();
            sMix();
            OSDisableInterrupts();
            sMixing = 0;
        }
    }
}

u32 fn_80026ADC(MixCallback callback, u32 flags, u32* mixFrequency) {
    if ((sBuffers = static_cast<u8*>(fn_80026E50(kBuffers * kBufferBytes))) != nullptr) {
        fn_80005298(sBuffers, 0, kBuffers * kBufferBytes);
        DCFlushRange(sBuffers, kBuffers * kBufferBytes);
        sMix = callback;
        sBuffer = 1;
        sMixWaits = 0;
        sDspIsDone = 1;
        sMixing = 0;
        AIRegisterDMACallback(salCallback);
        AIInitDMA(reinterpret_cast<u32>(sBuffers) - 0x80000000 + sBuffer * kBufferBytes, kBufferBytes);
        gSynthInfo.mSamples = 32;
        *mixFrequency = 32000;
        return 1;
    }
    return 0;
}

void fn_80026BA8() { AIStartDMA(); }

s16* fn_80026BC8() {
    return reinterpret_cast<s16*>(sBuffers + u8((sBuffer + 2) % kBuffers) * kBufferBytes);
}

u32 fn_80026BF4(u32 flags) {
    sDsp.mTask.mCode = reinterpret_cast<u32>(kDspCode);
    sDsp.mTask.mCodeLength = sDspCodeBytes;
    sDsp.mTask.mCodeAddress = 0;
    sDsp.mTask.mData = reinterpret_cast<u32>(sDsp.mData);
    sDsp.mTask.mDataLength = kDspDataBytes;
    sDsp.mTask.mDataAddress = 0;
    sDsp.mTask.mInitVector = 0x10;
    sDsp.mTask.mResumeVector = 0x30;
    sDsp.mTask.mOnInit = dspInitCallback;
    sDsp.mTask.mOnResume = dspResumeCallback;
    sDsp.mTask.mOnDone = nullptr;
    sDsp.mTask.mOnRequest = nullptr;
    sDsp.mTask.mPriority = 0;
    DSPInit();
    DSPAddTask(&sDsp.mTask);
    sDspIsReady = 0;
    fn_80026DA0();
    while (!sDspIsReady) {}
    fn_80026DD8();
    return 1;
}

void salCtrlDsp(s16* out) {
    salBuildCommandList(out, fn_80026D28());
    const u32 list = reinterpret_cast<u32>(gDspList);
    sDspIsDone = 0;
    PPCSync();
    DSPSendMailToDSP(0xBABE0000 | gDspListFirstSize);
    while (DSPCheckMailToDSP()) {}
    DSPSendMailToDSP(list);
    while (DSPCheckMailToDSP()) {}
}

u32 fn_80026D28() {
    const u32 now = OSGetTick();
    return (now - sBufferStart) * 8 / (TICKS_PER_SECOND / 125000);
}

void fn_80026D74() {
    sInterrupts = OSDisableInterrupts();
    sInterruptsOff = 1;
}

void fn_80026DA0() {
    if (--sInterruptsOff == 0) OSRestoreInterrupts(sInterrupts);
}

void fn_80026DD8() {
    if (sInterruptsOff++ == 0) sInterrupts = OSDisableInterrupts();
}

void fn_80026E10() { OSDisableInterrupts(); }

void fn_80026E30() { OSEnableInterrupts(); }
