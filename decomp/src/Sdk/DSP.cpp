#include "Sdk/Audio.hpp"

#include "Sdk/Hardware.hpp"

enum { kMailToHigh, kMailToLow, kMailFromHigh, kMailFromLow, kControl = 5 };       // gDspRegs
enum { kMailWaits = 0x8000 };
enum { kReset = 0x1, kHalt = 0x4, kDspInterrupt = 0x80, kDspReset = 0x800 };        // gDspRegs[kControl]
enum { kOtherInterrupts = 0x28 };           // written as 1 they would be cleared

BOOL gDspInitialized;

u32 DSPCheckMailToDSP() { return (gDspRegs[kMailToHigh] & kMailWaits) >> 15; }

u32 DSPCheckMailFromDSP() { return (gDspRegs[kMailFromHigh] & kMailWaits) >> 15; }

u32 DSPReadMailFromDSP() { return gDspRegs[kMailFromHigh] << 16 | gDspRegs[kMailFromLow]; }

void DSPSendMailToDSP(u32 mail) {
    gDspRegs[kMailToHigh] = mail >> 16;
    gDspRegs[kMailToLow] = mail;
}

void DSPInit() {
    DSPDebugPrintf("DSPInit(): Build Date: %s %s\n", "Jun 14 2001", "18:49:40");
    if (gDspInitialized == true) return;
    const BOOL enabled = OSDisableInterrupts();
    OSSetInterruptHandler(7, DSPInterrupt);
    OSUnmaskInterrupts(0x1000000);
    u16 control = gDspRegs[kControl];
    gDspRegs[kControl] = (control & ~(kOtherInterrupts | kDspInterrupt)) | kDspReset;
    control = gDspRegs[kControl];
    gDspRegs[kControl] = control & ~(kOtherInterrupts | kDspInterrupt | kHalt);
    gDspTemporaryTask = nullptr;
    gDspTask = nullptr;
    gDspLastTask = nullptr;
    gDspFirstTask = nullptr;
    gDspInitialized = true;
    OSRestoreInterrupts(enabled);
}

DSPTask* DSPAddTask(DSPTask* task) {
    const BOOL enabled = OSDisableInterrupts();
    DSPInsertTask(task);
    task->mState = DSPTask::kStart;
    task->mFlags = DSPTask::kAdded;
    OSRestoreInterrupts(enabled);
    if (task == gDspFirstTask) DSPBootTask(task);
    return task;
}

void DSPDebugPrintf(const char* format, ...) {}
