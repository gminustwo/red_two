#pragma once

#include "types.h"
#include "Sdk/PPCArch.hpp"

// The parts of the GameCube SDK that the system half of the game calls, declared from how they are used.

typedef int BOOL;
#ifdef __MWERKS__
#if !__option(bool)
enum { false, true };       // these libraries were C: "-bool", "off" in a unit's .json makes comparisons int
#endif
#endif

typedef void* OSMessage;
struct OSThread;
struct OSThreadQueue {
    OSThread* mFirst;
    OSThread* mLast;
};
struct OSMessageQueue {
    OSThreadQueue mSenders;         // waiting for room
    OSThreadQueue mReceivers;       // +0x08: waiting for a message
    OSMessage* mMessages;
    s32 mCapacity;
    s32 mFirst;
    s32 mUsed;
};
CHECK_SIZEOF(OSMessageQueue, 0x20);

// Everything the processor holds, kept for a thread or while an exception is handled.
struct OSContext {
    static const u32 kFpuSaved = 1;             // mState
    static const u32 kException = 2;            // it was stopped by an exception: all of its registers count

    u32 mGpr[32];
    u32 mCr;                // +0x80
    u32 mLr;
    u32 mCtr;
    u32 mXer;
    f64 mFpr[32];           // +0x90
    u32 x190_;
    u32 mFpscr;             // +0x194
    u32 mSrr0;              // +0x198: the instruction that was interrupted
    u32 mSrr1;              // +0x19C: the machine state there
    u16 mMode;
    u16 mState;             // +0x1A2
    u32 mGqr[8];
    u32 x1c4_;
    f64 mPsf[32];           // +0x1C8: the second halves of the paired singles
};
CHECK_OFFSETOF(OSContext, mSrr0, 0x198);
CHECK_SIZEOF(OSContext, 0x2C8);

typedef void (*OSErrorHandler)(u16 error, OSContext* context, ...);

void OSReport(const char* format, ...);
void OSPanic(const char* file, s32 line, const char* format, ...);
OSErrorHandler OSSetErrorHandler(u16 error, OSErrorHandler handler);        // returns the old one
void OSUnhandledException(u8 exception, OSContext* context, u32 dsisr, u32 dar);

struct OSBootInfo {         // at 0x80000000, written by the disc's loader
    u8 x00_[0x20];          // a DVDDiskID
    u32 mMagic;             // 0x0D15EA5E from the loader, 0xE5207C22 from a debugger
    u32 mVersion;
    u32 mMemorySize;        // +0x28
    u32 mConsoleType;       // +0x2C
    u8* mArenaLo;
    u8* mArenaHi;           // +0x34
    void* mFileTable;       // the disc's names
    u32 mFileTableMaxLength;
};
enum { kConsoleDevelopment = 0x10000000 };
u32 OSGetConsoleType();
void OSInit();
void OSInitPairedSingles();
u32 OSGetDIConfig();
void OSInitModules();
void OSInitSystemCall();
void DBInit();
void DBPrintf(const char* format, ...);                    // prints nothing
BOOL DBIsExceptionMarked(u8 exception);                     // the debugger wants it
u16 OSGetFontEncode();      // 1 for Japanese

typedef void (*OSExceptionHandler)(u8 exception, OSContext* context);
OSExceptionHandler OSSetExceptionHandler(u8 exception, OSExceptionHandler handler);
OSExceptionHandler OSGetExceptionHandler(u8 exception);
void OSDefaultExceptionHandler(u8 exception, OSContext* context);

typedef void (*OSInterruptHandler)(s16 interrupt, OSContext* context);
OSInterruptHandler OSSetInterruptHandler(s16 interrupt, OSInterruptHandler handler);
OSInterruptHandler OSGetInterruptHandler(s16 interrupt);
void OSInitInterrupts();
void ResetButtonInterrupt(s16 interrupt, OSContext* context);
u32 OSMaskInterrupts(u32 mask);                             // bit 31 - n stands for interrupt n; both return the old mask
u32 OSUnmaskInterrupts(u32 mask);
BOOL OSEnableInterrupts();
BOOL OSDisableInterrupts();
BOOL OSRestoreInterrupts(BOOL enabled);

void OSLoadFpuRegisters(u32, OSContext* context);
void OSSaveFpuRegisters(u32, u32, OSContext* context);
void OSSetCurrentContext(OSContext* context);
OSContext* OSGetCurrentContext();
u32 OSSaveContext(OSContext* context);                      // 0 now, 1 when it is loaded again
void OSLoadContext(OSContext* context);                     // never returns
u32 OSGetStackPointer();
void OSClearContext(OSContext* context);
void OSInitContext(OSContext* context, u32 start, u32 stack);
void OSDumpContext(const OSContext* context);
void OSInitContexts();
void OSInitThreadQueue(OSThreadQueue* queue);
void OSSleepThread(OSThreadQueue* queue);
void OSWakeupThread(OSThreadQueue* queue);
u32 OSGetTick();
s64 OSGetTime();
struct OSCalendarTime {
    s32 mSecond;
    s32 mMinute;
    s32 mHour;
    s32 mDay;
    s32 mMonth;             // +0x10: from 0
    s32 mYear;
    s32 mWeekday;
    s32 mYearDay;
    s32 mMilliseconds;
    s32 mMicroseconds;
};
CHECK_SIZEOF(OSCalendarTime, 0x28);
void OSTicksToCalendarTime(s64 time, OSCalendarTime* out);
u32 OSGetPhysicalMemSize();
void OSSetProgressiveMode(u32 on);
u32 OSGetProgressiveMode();
u32 OSGetSoundMode();        // 1 for stereo

void OSInitMessageQueue(OSMessageQueue* queue, OSMessage* messages, s32 capacity);
BOOL OSSendMessage(OSMessageQueue* queue, OSMessage message, s32 block);
BOOL OSReceiveMessage(OSMessageQueue* queue, OSMessage* message, s32 block);
BOOL OSJamMessage(OSMessageQueue* queue, OSMessage message, s32 block);     // to the front

struct OSAlarm;
typedef void (*OSAlarmHandler)(OSAlarm* alarm, OSContext* context);
struct OSAlarm {
    OSAlarmHandler mHandler;            // null while it is not set
    u32 x04_;
    s64 mTime;                          // +0x08
    OSAlarm* mPrev;                     // +0x10
    OSAlarm* mNext;
    s64 mPeriod;                        // +0x18: 0 for once
    s64 mStart;                         // +0x20
};
CHECK_SIZEOF(OSAlarm, 0x28);
void OSInitAlarm();
void OSCreateAlarm(OSAlarm* alarm);
void OSSetAlarm(OSAlarm* alarm, s64 ticks, OSAlarmHandler handler);
void OSSetAbsAlarm(OSAlarm* alarm, s64 time, OSAlarmHandler handler);
void OSCancelAlarm(OSAlarm* alarm);

u8* OSGetArenaLo();
u8* OSGetArenaHi();
void OSSetArenaLo(u8* lo);
void OSSetArenaHi(u8* hi);
u8* OSInitAlloc(u8* lo, u8* hi, s32 maxHeaps);
s32 OSCreateHeap(u8* lo, u8* hi);
s32 OSSetCurrentHeap(s32 heap);
void* OSAllocFromHeap(s32 heap, u32 size);
void OSFreeToHeap(s32 heap, void* memory);
s32 OSCheckHeap(s32 heap);                                  // the bytes that are free, or -1

void OSInitCache();
void DCEnable();
void DCInvalidateRange(u32 address, u32 size);
void DCFlushRange(void* address, u32 size);
void DCStoreRange(u32 address, u32 size);
void DCFlushRangeNoSync(void* address, u32 size);
void DCStoreRangeNoSync(void* address, u32 size);
void DCZeroRange(void* address, u32 size);
void ICInvalidateRange(u32 address, u32 size);
void ICFlashInvalidate();
void ICEnable();
// The locked cache: 16 KB at 0xE0000000. A block is 32 bytes, 0 stands for 128 of them.
void LCEnable();
void LCDisable();
void LCLoadBlocks(void* cached, void* address, u32 blocks);
void LCStoreBlocks(void* address, void* cached, u32 blocks);
u32 LCStoreData(void* address, void* cached, u32 size);     // returns how many transfers it took
void LCQueueWait(u32 length);
void L2GlobalInvalidate();

void OSInitAudioSystem();
void OSStopAudioSystem();

u32 ARInit(u32* blockSizes, u32 blocks);
u32 ARGetDMAStatus();
void ARStartDMA(u32 type, u32 mainAddress, u32 aramAddress, u32 size);
void ARQInit();
void AIInit(u8* stack);

void DVDInit();
void VIInit();
u32 fn_8003D268();                                          // VIGetTvFormat: 0 America and Japan, 1 Europe, 2 Brazil
typedef void (*VIRetraceCallback)(u32 count);
VIRetraceCallback fn_8003BD3C(VIRetraceCallback function);  // VISetPreRetraceCallback
VIRetraceCallback fn_8003BD80(VIRetraceCallback function);  // VISetPostRetraceCallback
struct GXRenderModeObj;
void fn_8003C448();                                         // VIWaitForRetrace
void fn_8003C910(const GXRenderModeObj* mode);              // VIConfigure
void fn_8003CFC0();                                         // VIFlush
void fn_8003D0C4(void* pixels);                             // VISetNextFrameBuffer
void fn_8003D130(BOOL black);                               // VISetBlack
u32 fn_8003D274();                                          // VIGetDTVStatus: whether the cable for progressive pictures is in
void PADSetSpec(u32 spec);
BOOL PADInit();
