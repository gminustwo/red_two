#include "Sdk/EXI.hpp"
#include "Sdk/Hardware.hpp"
#include "Sdk/Mem.hpp"
#include "Sdk/OSReset.hpp"
#include "Sdk/OSThread.hpp"
#include "Sdk/SI.hpp"
#include "Sdk/SaveRegisters.hpp"
#include "Sdk/TrkState.hpp"

struct OSDebugInfo {                        // from the disc, with settings of the development tools
    u8 x00_[0xC];
    u32 mLevel;                             // from 2 on a debugger is there
    u8 x10_[0x10];
    u32 x20_;
    u32 mPadSpec;                           // +0x24
};

extern OSBootInfo* gOSBootInfo;
extern u32* gOSDebugInfo;                   // OSDebugInfo::mLevel
extern BOOL gOSInitialized;
extern OSExceptionHandler* gOSExceptionHandlers;
extern u32 lbl_8009672C;                    // OSDebugInfo::x20_, for the disc's part
extern u32 lbl_800967F4;                    // OSDebugInfo::mPadSpec
extern u8 lbl_800AE1E0[], lbl_800AC1D8[], lbl_81700000[];       // the end of the program, with and without its stack; the end of memory

enum { kNumExceptions = 15, kResetInterrupt = 22, kNop = 0x60000000 };
enum { kMacEmulator = 0x10000000, kPcEmulator, kArthur, kMinnow, kHardware };

#define kDebugVector 0x80000060

void OSInitExceptions();

#ifdef __MWERKS__
#pragma peephole off                        // as after an assembly function, which the program doesn't have here
#endif

u32 OSGetConsoleType() {
    if (gOSBootInfo == nullptr || gOSBootInfo->mConsoleType == 0) return kArthur;
    return gOSBootInfo->mConsoleType;
}

void OSInit() {
    if (gOSInitialized) return;
    gOSInitialized = true;
    OSDisableInterrupts();

    gOSDebugInfo = nullptr;
    gOSBootInfo = reinterpret_cast<OSBootInfo*>(0x80000000);
    lbl_8009672C = 0;
    OSDebugInfo* const debug = *reinterpret_cast<OSDebugInfo**>(0x800000F4);
    if (debug) {
        gOSDebugInfo = &debug->mLevel;
        lbl_8009672C = debug->x20_;
        lbl_800967F4 = debug->mPadSpec;
    }

    OSSetArenaLo(gOSBootInfo->mArenaLo == nullptr ? lbl_800AE1E0 : gOSBootInfo->mArenaLo);
    if (gOSBootInfo->mArenaLo == nullptr && gOSDebugInfo && *gOSDebugInfo < 2)
        OSSetArenaLo(reinterpret_cast<u8*>((u32(lbl_800AC1D8) + 31) & ~31));
    OSSetArenaHi(gOSBootInfo->mArenaHi == nullptr ? lbl_81700000 : gOSBootInfo->mArenaHi);

    OSInitExceptions();
    OSInitSystemCall();
    OSInitModules();
    OSInitInterrupts();
    OSSetInterruptHandler(kResetInterrupt, ResetButtonInterrupt);
    OSInitContexts();
    OSInitCache();
    EXIInit();
    SIInit();
    OSInitSram();
    OSInitThreads();
    OSInitAudioSystem();

    if (gOSBootInfo->mConsoleType & kConsoleDevelopment)
        gOSBootInfo->mConsoleType = kHardware;
    else
        gOSBootInfo->mConsoleType = 1;
    gOSBootInfo->mConsoleType += (gPiRegs[11] & 0xF0000000) >> 28;

    OSReport("\nDolphin OS $Revision: 37 $.\n");
    OSReport("Kernel built : %s %s\n", "Jul 19 2001", "05:43:42");
    OSReport("Console Type : ");
    const u32 type = OSGetConsoleType();
    if (!(type & kConsoleDevelopment)) {
        OSReport("Retail %d\n", type);
    } else {
        switch (type) {
        case kMacEmulator: OSReport("Mac Emulator\n"); break;
        case kPcEmulator: OSReport("PC Emulator\n"); break;
        case kArthur: OSReport("EPPC Arthur\n"); break;
        case kMinnow: OSReport("EPPC Minnow\n"); break;
        default: OSReport("Development HW%d\n", type - kMinnow); break;
        }
    }
    OSReport("Memory %d MB\n", gOSBootInfo->mMemorySize >> 20);
    OSReport("Arena : 0x%x - 0x%x\n", OSGetArenaLo(), OSGetArenaHi());
    if (gOSDebugInfo && *gOSDebugInfo >= 2) fn_8004CC74();
    OSEnableInterrupts();
}

// Where the processor goes for each of the exceptions
static u32 sExceptionVectors[kNumExceptions] = {
    0x100, 0x200, 0x300, 0x400, 0x500, 0x600, 0x700, 0x800, 0x900, 0xC00, 0xD00, 0xF00, 0x1300, 0x1400, 0x1700
};

// These are code that gets copied; the names in the middle and at the end give the sizes.
extern "C" {
void OSDebugIntegrator();
void OSDebugJump();
void OSExceptionVector();
void OSExceptionVectorDebug();              // goes to the debugger when it wants the exception, else nothing
void OSExceptionVectorNumber();             // its first instruction loads the exception's number
void OSExceptionVectorEnd();
}
#define ADDRESS(function) reinterpret_cast<u8*>(function)

static void InstallDebugIntegrator() {
    u32 size;
    u8* to;
    to = reinterpret_cast<u8*>(kDebugVector);
    if (*reinterpret_cast<u32*>(kDebugVector) == 0) {
        DBPrintf("Installing OSDBIntegrator\n");
        size = ADDRESS(OSDebugJump) - ADDRESS(OSDebugIntegrator);
        fn_8000538C(to, ADDRESS(OSDebugIntegrator), size);
        DCFlushRangeNoSync(to, size);
        PPC_SYNC();
        ICInvalidateRange(reinterpret_cast<u32>(to), size);
    }
}

void OSInitExceptions() {
    u32* const number = reinterpret_cast<u32*>(ADDRESS(OSExceptionVectorNumber));
    const u32* at;
    u32 jumpSize;
    u8 exception;
    const u32 instruction = *number;
    const u8* const vector = ADDRESS(OSExceptionVector);
    const u32 size = ADDRESS(OSExceptionVectorEnd) - ADDRESS(OSExceptionVector);
    InstallDebugIntegrator();

    at = sExceptionVectors;
    jumpSize = ADDRESS(OSSetExceptionHandler) - ADDRESS(OSDebugJump);
    for (exception = 0; exception < kNumExceptions; at++, exception++) {
        if (gOSDebugInfo && *gOSDebugInfo >= 2 && DBIsExceptionMarked(exception)) {
            DBPrintf(">>> OSINIT: exception %d commandeered by TRK\n", exception);
            continue;
        }
        *number = instruction | exception;
        if (DBIsExceptionMarked(exception)) {
            DBPrintf(">>> OSINIT: exception %d vectored to debugger\n", exception);
            fn_8000538C(ADDRESS(OSExceptionVectorDebug), ADDRESS(OSDebugJump), jumpSize);
        } else {
            u32* word = reinterpret_cast<u32*>(ADDRESS(OSExceptionVectorDebug));
            for (u32 i = 0; i < jumpSize; i += 4) *word++ = kNop;
        }
        u8* const to = reinterpret_cast<u8*>(*at + 0x80000000);
        fn_8000538C(to, vector, size);
        DCFlushRangeNoSync(to, size);
        PPC_SYNC();
        ICInvalidateRange(reinterpret_cast<u32>(to), size);
    }

    gOSExceptionHandlers = reinterpret_cast<OSExceptionHandler*>(0x80003000);
    for (u8 last = 0; last < kNumExceptions; last++) OSSetExceptionHandler(last, OSDefaultExceptionHandler);
    *number = instruction;
    DBPrintf("Exceptions initialized...\n");
}

#ifdef __MWERKS__

asm void OSDebugIntegrator() {
    nofralloc
    li r5, 0x40                     // the interface that the debugger left there
    mflr r3
    stw r3, 0xC(r5)
    lwz r3, 8(r5)
    oris r3, r3, 0x8000
    mtlr r3
    li r3, 0x30
    mtmsr r3
    blr
}

asm void OSDebugJump() {
    nofralloc
    bla 0x60
}

#else

// Stand-ins: what is copied has to be this machine's instructions.
void OSDebugIntegrator() {}
void OSDebugJump() {}

#endif

OSExceptionHandler OSSetExceptionHandler(u8 exception, OSExceptionHandler handler) {
    const OSExceptionHandler old = gOSExceptionHandlers[exception];
    gOSExceptionHandlers[exception] = handler;
    return old;
}

OSExceptionHandler OSGetExceptionHandler(u8 exception) { return gOSExceptionHandlers[exception]; }

#ifdef __MWERKS__

// Runs without address translation: keeps what the handler needs to start and goes there with translation on.
asm void OSExceptionVector() {
    nofralloc
    mtsprg 0, r4
    lwz r4, 0xC0(r0)                // the current context's physical address
    stw r3, OSContext.mGpr[3](r4)
    mfsprg r3, 0
    stw r3, OSContext.mGpr[4](r4)
    stw r5, OSContext.mGpr[5](r4)
    lhz r3, OSContext.mState(r4)
    ori r3, r3, 2
    sth r3, OSContext.mState(r4)
    mfcr r3
    stw r3, OSContext.mCr(r4)
    mflr r3
    stw r3, OSContext.mLr(r4)
    mfctr r3
    stw r3, OSContext.mCtr(r4)
    mfxer r3
    stw r3, OSContext.mXer(r4)
    mfsrr0 r3
    stw r3, OSContext.mSrr0(r4)
    mfsrr1 r3
    stw r3, OSContext.mSrr1(r4)
    mr r5, r3
    entry OSExceptionVectorDebug
    nop
    mfmsr r3
    ori r3, r3, 0x30
    mtsrr1 r3
    entry OSExceptionVectorNumber
    li r3, 0
    lwz r4, 0xD4(r0)                // the current context
    rlwinm. r5, r5, 0, 30, 30
    bne recoverable
    lis r5, OSDefaultExceptionHandler@ha
    addi r5, r5, OSDefaultExceptionHandler@l
    mtsrr0 r5
    rfi
recoverable:
    rlwinm r5, r3, 2, 22, 29
    lwz r5, 0x3000(r5)              // gOSExceptionHandlers
    mtsrr0 r5
    rfi
    entry OSExceptionVectorEnd
    nop
}

asm void OSDefaultExceptionHandler(register u8 exception, register OSContext* context) {
    nofralloc
    SAVE_REGISTERS(context)
    mfdsisr r5
    mfdar r6
    b OSUnhandledException
}

#else

void OSExceptionVector() {}                 // a stand-in; the names inside it exist only in the assembly above

// A stand-in: doesn't keep the registers.
void OSDefaultExceptionHandler(u8 exception, OSContext* context) {
    OSUnhandledException(exception, context, __builtin_ppc_mfspr(18), __builtin_ppc_mfspr(19));
}

#endif

void OSInitPairedSingles() {
    PPCMthid2(PPCMfhid2() | 0xA0000000);
    ICFlashInvalidate();
    PPC_SYNC();
#ifdef __MWERKS__
    asm {
        li r3, 0
        mtspr GQR0, r3
    }
#else
    __builtin_ppc_mtspr(912, 0);
#endif
}

u32 OSGetDIConfig() { return gDiRegs[9] & 0xFF; }
