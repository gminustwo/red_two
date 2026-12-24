#pragma once

#include "types.h"

// What the debugger's part ("Metrowerks Target Resident Kernel") knows about the program that it stopped: src/Sdk/TrkStart.cpp,
// TrkRegisters.cpp, TrkGlue.cpp and TrkTarget.cpp, up to 0x8004D520.

struct TrkRegisters {                           // all registers of the program
    u32 mGpr[32];
    u32 mPc;
    u32 mLr;
    u32 mCr;
    u32 mCtr;
    u32 mXer;
    u8 x94_[0x1A8 - 0x94];                      // the floats
    u32 mSr[16];
    u32 mTimeLow, mTimeHigh;
    u32 mHid0, mHid1;
    u32 mMsr;
    u32 mPvr;
    u32 mIbat[8];
    u32 mDbat[8];
    u32 x240_[7];                               // of other processors
    u32 mSdr1;
    u32 mDar;
    u32 mDsisr;
    u32 mSprg[4];
    u32 mDec;
    u32 mIabr;
    u32 mEar;
    u32 mDabr;
    u32 mPmc[4];
    u32 mSia;
    u32 mMmcr[2];
    u32 mThrm[3];
    u32 mIctc;
    u32 mL2cr;
    u32 x2b8_[16];                              // of other processors
    u32 mException;                             // the vector it came by
    u32 mGqr[8];
    u32 mHid2;
    u32 mWpar;
    u32 mDma[2];
    u8 x32c_[0x42C - 0x32C];
    u32 mHeldLr;                                // while the serial line's interrupt is seen to
};
CHECK_OFFSETOF(TrkRegisters, mSr, 0x1A8);
CHECK_OFFSETOF(TrkRegisters, mMsr, 0x1F8);
CHECK_OFFSETOF(TrkRegisters, mSdr1, 0x25C);
CHECK_OFFSETOF(TrkRegisters, mDabr, 0x284);
CHECK_OFFSETOF(TrkRegisters, mException, 0x2F8);
CHECK_SIZEOF(TrkRegisters, 0x430);

struct TrkState {
    u32 mGpr[32];                               // the debugger's own registers
    u32 mLr;
    u32 mCtr;
    u32 mXer;
    u32 mMsr;                                   // +0x8C
    u32 mDar;
    u32 mDsisr;
    s32 mStopped;
    s32 mInterrupted;                           // +0x9C: it was the serial line that stopped the program
    volatile u8* mInputPending;                 // set by the interrupt when the other side sends something
};
CHECK_SIZEOF(TrkState, 0xA4);

struct TrkRestoreFlags {
    u8 mTime;                                   // whether the time base is given back as well
    u8 mDec;
    u8 x02_[7];
};

extern TrkRegisters lbl_80092560;               // gTRKCPUState
extern TrkState lbl_800924B8;                   // gTRKState
extern TrkRestoreFlags lbl_80067428;

struct TrkExceptionInfo {                       // one that the debugger itself ran into
    u32 mPc;
    u32 mStatus;
    u16 mId;
    u16 x0a_;
    u8 mInDebugger;                             // +0x0C: the debugger runs, not the program
    u8 mHappened;                               // +0x0D
    u8 x0e_[2];
};
CHECK_SIZEOF(TrkExceptionInfo, 0x10);

struct TrkStep {                                // the program runs one instruction, or until it leaves a range
    s32 mActive;
    u8 mKind;                                   // 0: mCount instructions, 1: until it is outside of mStart to mEnd
    u32 mCount;
    u32 mStart, mEnd;
};

struct TrkBuffer;                               // a message to or from the other side
struct TrkEvent {
    u8 mKind;
    u32 mId;
    s32 mBuffer;
};

extern TrkExceptionInfo lbl_80067434;
extern TrkStep lbl_80067444;

// Results: 0, or the number of an error
s32 fn_8004C400(TrkBuffer* buffer);             // adds where the program stopped, the instruction there and why
s32 fn_8004C490(TrkBuffer* buffer);             // the same of an exception inside the debugger
s32 fn_8004C518(s32 on);                        // the processor's own tracing: an exception after each instruction
s32 fn_8004C554();                              // whether the stop is something else than the end of a step
s32 fn_8004C5D8();                              // the next instruction of a step
s32 fn_8004C648();                              // after a stop; returns whether the step goes on
s32 fn_8004C6B0(u32 count, s32 over);           // steps over calls are not supported
s32 fn_8004C6F4(u32 start, u32 end, s32 over);
u32 fn_8004C73C();                              // where the program is
s32 fn_8004C74C();                              // the program's own call for a file on the other side
s32 fn_8004C83C(s32 options, u32 start, u32 end);   // new instructions there
s32 fn_8004C878();                              // whether the program is stopped
void fn_8004C888(s32 stopped);
s32 fn_8004C898();                              // stops it
// Registers that only an instruction can name: a small piece of code is written on the stack and called.
s32 fn_8004C8C0(void* value, u32 number, s32 read);     // a special register,
s32 fn_8004C970(void* value, u32 number, s32 read);     // a float register as a pair,
s32 fn_8004C9E8(void* value, u32 number, s32 read);     // or as a double; 32: FPSCR, 33: FPECR
s32 fn_8004CB68(void* value, u32* code, s32 read);
void fn_8004CBD0(volatile u8* pending);

void fn_8004CBE0();                             // starts the debugger's part; its arguments are main's
void fn_8004CC74();                             // lets it hear the serial line's interrupt
void* fn_8004CC94(void* address);               // where the debugger finds it: in the cached memory
void fn_8004CCA0(u32 offset);                   // puts one vector of the debugger in its place
void fn_8004CD00();                             // all that the start of the program asks for
s32 fn_8004CD94();
void fn_8004CDD4();                             // keeps the special registers in lbl_80092560,
void fn_8004CF8C();                             // and gives them back

// The serial line: a table of the driver's functions, chosen by the kind of hardware.
typedef void (*TrkInterruptFn)(s32 interrupt, void* context);

struct TrkDriver {
    void (*mInit)(volatile u8** pending, TrkInterruptFn interrupt);
    void (*mEnableInterrupts)();
    s32 (*mPoll)();
    s32 (*mRead)(void* data, u32 size);
    s32 (*mWrite)(const void* data, u32 size);
    void (*mReserve)();
    void (*mUnreserve)();
};
extern TrkDriver lbl_80067498;                  // gDBCommTable

u8 fn_8004D144();                               // the kind of processor, as the debugger counts them
s32 fn_8004D14C();                              // the debugger's own main
void fn_8004D194(void* context, u32 exception); // goes on in the debugger with a thread's registers
void fn_8004D21C(s32 interrupt, void* context); // the interrupt of the serial line
s32 fn_8004D254(s32 hardware);                  // 1: the one with a chip at the memory card's place
void fn_8004D33C();
s32 fn_8004D340(u32 rate, u32 x, u32 y, volatile u8** pending);
void fn_8004D380();
s32 fn_8004D3B0();
s32 fn_8004D3E0(void* data, u32 size);          // 0, or -1 for an error
s32 fn_8004D424(const void* data, u32 size);
void fn_8004D468();
void fn_8004D498();
void fn_8004D4C8(const char* text);
s32 fn_8004D4EC();                              // lets the program run until it stops again
