#include "Sdk/Trk.hpp"

// How the debugger looks at the stopped program and changes it, and how it gets there and back.

enum { kMsrTranslate = 0x10, kMsrFloats = 0x2000 };
enum { kSprGqr0 = 912, kSprHid2 = 920, kPairedOn = 0xA0000000 };
enum { kTrapVector = 0x700, kTraceVector = 0xD00 };
enum { kSupportCall = 0x0FE00000 };             // the instruction (twi) that asks for a file of the other side

struct TrkMemory {
    u32 mStart, mEnd;
    s32 mReadable, mWritable;
};
extern const TrkMemory gTrkMemory[1];           // {0, 0xFFFFFFFF, 1, 1}

// The vector that came last, and the debugger's registers while it lets something else run
extern u16 gTrkVector;
extern TrkState gTrkOther;

// Assembly in the game, and no C++ for it: the test runs know nothing of these.
#ifdef __MWERKS__

asm s32 TrkGetMsr() {
    nofralloc
    mfmsr r3
    blr
}

asm void TrkSetMsr(register s32 msr) {
    nofralloc
    mtmsr msr
    blr
}

#endif

s32 TrkCheckMemory(u8* start, u32 size, u8 write) {
    const u8* const end = start + (size - 1);
    s32 error = kTrkBadRange;
    if (end < start) return kTrkBadRange;
    for (s32 i = 0; i < s32(sizeof(gTrkMemory) / sizeof(gTrkMemory[0])); i++) {
        if (start <= reinterpret_cast<u8*>(gTrkMemory[i].mEnd) && end >= reinterpret_cast<u8*>(gTrkMemory[i].mStart)) {
            if ((write == 0 && !gTrkMemory[i].mReadable) || (write == 1 && !gTrkMemory[i].mWritable)) {
                error = kTrkBadRange;
            } else {
                error = 0;
                if (start < reinterpret_cast<u8*>(gTrkMemory[i].mStart)) {
                    error = TrkCheckMemory(start, gTrkMemory[i].mStart - u32(start), write);
                }
                if (error == 0 && end > reinterpret_cast<u8*>(gTrkMemory[i].mEnd)) {
                    error = TrkCheckMemory(reinterpret_cast<u8*>(gTrkMemory[i].mEnd), u32(end) - gTrkMemory[i].mEnd, write);
                }
            }
            break;
        }
    }
    return error;
}

#ifdef __MWERKS__

asm void TrkCopyMemory(register void* to, register const void* from, register s32 size, register u32 msrTo, register u32 msrFrom) {
    nofralloc
    mfmsr r8
    li r10, 0
next:
    cmpw r10, size
    beq end
    mtmsr msrFrom
    sync
    lbzx r9, r10, from
    mtmsr msrTo
    sync
    stbx r9, r10, to
    addi r10, r10, 1
    b next
end:
    mtmsr r8
    sync
    blr
}

#endif

s32 TrkAccessMemory(void* data, u32 address, u32* size, s32, s32 read) {
    TrkExceptionInfo kept;
    void* at;
    s32 error;
    u32 msr;
    u32 msrProgram;
    kept = lbl_80067434;
    lbl_80067434.mHappened = 0;
    at = fn_8004CC94(reinterpret_cast<void*>(address));
    error = TrkCheckMemory(static_cast<u8*>(at), *size, read ? u8(0) : u8(1));
    if (error != 0) {
        *size = 0;
    } else {
        msr = TrkGetMsr();
        msrProgram = msr | (lbl_80092560.mMsr & kMsrTranslate);
        if (read) {
            TrkCopyMemory(data, at, *size, msr, msrProgram);
        } else {
            TrkCopyMemory(at, data, *size, msrProgram, msr);
            TrkFlushCache(at, *size);
            if (reinterpret_cast<void*>(address) != at) TrkFlushCache(reinterpret_cast<void*>(address), *size);
        }
    }
    if (lbl_80067434.mHappened) {
        *size = 0;
        error = kTrkFaulted;
    }
    lbl_80067434 = kept;
    return error;
}

s32 TrkReadInstruction(u32* out, u32 address) {
    u32 size = sizeof(*out);
    s32 error = TrkAccessMemory(out, address, &size, 0, 1);
    if (error == 0 && size != sizeof(*out)) error = kTrkBadRange;
    return error;
}

s32 TrkAccessRegisters(u32 first, u32 last, TrkBuffer* buffer, u32* size, s32 read) {
    TrkExceptionInfo kept;
    s32 error;
    u32 count;
    u32* at;
    if (last > 36) return kTrkBadRegister;
    kept = lbl_80067434;
    lbl_80067434.mHappened = 0;
    at = &lbl_80092560.mGpr[first];
    count = last - first + 1;
    *size = count * sizeof(u32);
    if (read) {
        error = TrkAppendU32s(buffer, at, count);
    } else {
        error = TrkReadU32s(buffer, at, count);
    }
    if (lbl_80067434.mHappened) {
        *size = 0;
        error = kTrkFaulted;
    }
    lbl_80067434 = kept;
    return error;
}

s32 TrkAccessFloats(u32 first, u32 last, TrkBuffer* buffer, u32* size, s32 read) {
    u64 value;
    TrkExceptionInfo kept;
    s32 error;
    u32 i;
    if (last > 33) return kTrkBadRegister;
    kept = lbl_80067434;
    lbl_80067434.mHappened = 0;
    TrkSetMsr(TrkGetMsr() | kMsrFloats);
    *size = 0;
    error = 0;
    for (i = first; i <= last && error == 0; i++) {
        if (read) {
            fn_8004C9E8(&value, i, read);
            error = TrkAppendU64(buffer, value);
        } else {
            TrkReadU64(buffer, &value);
            error = fn_8004C9E8(&value, i, read);
        }
        *size += sizeof(value);
    }
    if (lbl_80067434.mHappened) {
        *size = 0;
        error = kTrkFaulted;
    }
    lbl_80067434 = kept;
    return error;
}

// `last` is never before `first`: the requests are checked for that. If it were, nothing would set the result.
s32 TrkAccessSpecial(u32 first, u32 last, TrkBuffer* buffer, u32* size, s32 read) {
    TrkExceptionInfo kept;
    s32 error;
    u32* at;
    if (last > 96) return kTrkBadRegister;
    kept = lbl_80067434;
    lbl_80067434.mHappened = 0;
    *size = 0;
    if (first <= last) {
        at = reinterpret_cast<u32*>(&lbl_80092560.mSr) + first;         // these and all that follow
        const u32 count = last - first + 1;
        *size += count * sizeof(u32);
        if (read) {
            error = TrkAppendU32s(buffer, at, count);
        } else {
            if (at <= &lbl_80092560.mTimeHigh && at + count - 1 >= &lbl_80092560.mTimeLow) lbl_80067428.mTime = 1;
            if (at <= &lbl_80092560.mDec && at + count - 1 >= &lbl_80092560.mDec) lbl_80067428.mDec = 1;
            error = TrkReadU32s(buffer, at, count);
        }
    }
    if (lbl_80067434.mHappened) {
        *size = 0;
        error = kTrkFaulted;
    }
    lbl_80067434 = kept;
    return error;
}

s32 TrkAccessPaired(u32 first, u32 last, TrkBuffer* buffer, u32* size, s32 read) {
    u32 value[2];
    TrkExceptionInfo kept;
    u32 special;
    s32 error;
    u32 i;
    if (last > 31) return kTrkBadRegister;
    kept = lbl_80067434;
    lbl_80067434.mHappened = 0;
    fn_8004C8C0(&special, kSprHid2, 1);
    special |= kPairedOn;
    fn_8004C8C0(&special, kSprHid2, 0);
    special = 0;
    fn_8004C8C0(&special, kSprGqr0, 0);
    *size = 0;
    error = 0;
    for (i = first; i <= last && error == 0; i++) {
        if (read) {
            fn_8004C970(value, i, read);
            error = TrkAppendU64(buffer, *reinterpret_cast<u64*>(value));
        } else {
            TrkReadU64(buffer, reinterpret_cast<u64*>(value));
            error = fn_8004C970(value, i, read);
        }
        *size += sizeof(value);
    }
    if (lbl_80067434.mHappened) {
        *size = 0;
        error = kTrkFaulted;
    }
    lbl_80067434 = kept;
    return error;
}

s32 TrkGetVersions(TrkVersions* out) {
    out->mKernelMajor = 0;
    out->mKernelMinor = 5;
    out->mProtocolMajor = 1;
    out->mProtocolMinor = 9;
    return 0;
}

s32 TrkGetSupportMask(u8 out[32]) {
    out[0] = 0x7A;
    out[1] = 0;
    out[2] = 0x4F;
    out[3] = 7;
    out[4] = 0;
    out[5] = 0;
    out[6] = 0;
    out[7] = 0;
    out[8] = 0;
    out[9] = 0;
    out[10] = 0;
    out[11] = 0;
    out[12] = 0;
    out[13] = 0;
    out[14] = 0;
    out[15] = 0;
    out[16] = 1;
    out[17] = 0;
    out[18] = 3;
    out[19] = 0;
    out[20] = 0;
    out[21] = 0;
    out[22] = 0;
    out[23] = 0;
    out[24] = 0;
    out[25] = 0;
    out[26] = 3;
    out[27] = 0;
    out[28] = 0;
    out[29] = 0;
    out[30] = 0;
    out[31] = 0x80;
    return 0;
}

s32 TrkGetCpuType(TrkCpuType* out) {
    out->mMajor = 0;
    out->mMinor = fn_8004D144();
    out->mBigEndian = gTrkBigEndian;
    out->mSizes[0] = 4;
    out->mSizes[1] = 8;
    out->mSizes[2] = 4;
    out->mSizes[3] = 8;
    return 0;
}

// Assembly in the game, and no C++ for it: the test runs know nothing of these.
#ifdef __MWERKS__

// Every vector goes on here: r2 is the old address, r3 the vector, r4 the old state, their old values are in the SPRGs.
asm void TrkInterrupt() {
    nofralloc
    mtspr SRR0, r2
    mtspr SRR1, r4
    mfspr r4, SPRG3
    mfcr r2
    mtspr SPRG3, r2
    lis r2, lbl_800924B8@h
    ori r2, r2, lbl_800924B8@l
    lwz r2, TrkState.mMsr(r2)
    ori r2, r2, 0x8002
    xori r2, r2, 0x8002             // no interrupts
    sync
    mtmsr r2
    sync
    lis r2, gTrkVector@h
    ori r2, r2, gTrkVector@l
    sth r3, 0(r2)
    cmpwi r3, 0x500
    bne stopped
    lis r2, lbl_80092560@h
    ori r2, r2, lbl_80092560@l
    mflr r3
    stw r3, TrkRegisters.mHeldLr(r2)
    bl fn_8004D33C
    lis r2, lbl_80092560@h
    ori r2, r2, lbl_80092560@l
    lwz r3, TrkRegisters.mHeldLr(r2)
    mtlr r3
    lis r2, lbl_800924B8@h
    ori r2, r2, lbl_800924B8@l
    lwz r2, TrkState.mInputPending(r2)
    lbz r2, 0(r2)
    cmpwi r2, 0
    beq back
    lis r2, lbl_80067434@h
    ori r2, r2, lbl_80067434@l
    lbz r2, TrkExceptionInfo.mInDebugger(r2)
    cmpwi r2, 1
    beq back
    lis r2, lbl_800924B8@h
    ori r2, r2, lbl_800924B8@l
    li r3, 1
    stb r3, TrkState.mInterrupted(r2)
    b TrkException
back:
    lis r2, gTrkOther@h
    ori r2, r2, gTrkOther@l
    lwz r3, 0x88(r2)
    mtcrf 0xFF, r3
    lwz r3, 0xC(r2)
    lwz r2, 8(r2)
    rfi
stopped:
}

asm void TrkException() {
    nofralloc
    lis r2, gTrkVector@h
    ori r2, r2, gTrkVector@l
    lhz r3, 0(r2)
    lis r2, lbl_80067434@h
    ori r2, r2, lbl_80067434@l
    lbz r2, TrkExceptionInfo.mInDebugger(r2)
    cmpwi r2, 0
    bne ours
    lis r2, lbl_80092560@h          // the program was running: keep its registers, take the debugger's
    ori r2, r2, lbl_80092560@l
    stw r0, TrkRegisters.mGpr[0](r2)
    stw r1, TrkRegisters.mGpr[1](r2)
    mfspr r0, SPRG1
    stw r0, TrkRegisters.mGpr[2](r2)
    sth r3, TrkRegisters.mException(r2)
    sth r3, 0x2FA(r2)
    mfspr r0, SPRG2
    stw r0, TrkRegisters.mGpr[3](r2)
    stmw r4, TrkRegisters.mGpr[4](r2)
    mfspr r27, SRR0
    mflr r28
    mfspr r29, SPRG3
    mfctr r30
    mfxer r31
    stmw r27, TrkRegisters.mPc(r2)
    bl fn_8004CDD4
    lis r2, lbl_80067434@h
    ori r2, r2, lbl_80067434@l
    li r3, 1
    stb r3, TrkExceptionInfo.mInDebugger(r2)
    lis r2, lbl_800924B8@h
    ori r2, r2, lbl_800924B8@l
    lwz r0, TrkState.mMsr(r2)
    sync
    mtmsr r0
    sync
    lwz r0, TrkState.mLr(r2)
    mtlr r0
    lwz r0, TrkState.mCtr(r2)
    mtctr r0
    lwz r0, TrkState.mXer(r2)
    mtxer r0
    lwz r0, TrkState.mDsisr(r2)
    mtdsisr r0
    lwz r0, TrkState.mDar(r2)
    mtdar r0
    lmw r3, TrkState.mGpr[3](r2)
    lwz r0, TrkState.mGpr[0](r2)
    lwz r1, TrkState.mGpr[1](r2)
    lwz r2, TrkState.mGpr[2](r2)
    b TrkStopped
ours:                               // the debugger itself did it: note that, and go on behind the instruction
    lis r2, lbl_80067434@h
    ori r2, r2, lbl_80067434@l
    sth r3, TrkExceptionInfo.mId(r2)
    mfspr r3, SRR0
    stw r3, TrkExceptionInfo.mPc(r2)
    lhz r3, TrkExceptionInfo.mId(r2)
    cmpwi r3, 0x200
    beq skip
    cmpwi r3, 0x300
    beq skip
    cmpwi r3, 0x400
    beq skip
    cmpwi r3, 0x600
    beq skip
    cmpwi r3, 0x700
    beq skip
    cmpwi r3, 0x800
    beq skip
    cmpwi r3, 0x1000
    beq skip
    cmpwi r3, 0x1100
    beq skip
    cmpwi r3, 0x1200
    beq skip
    cmpwi r3, 0x1300
    beq skip
    b noted
skip:
    mfspr r3, SRR0
    addi r3, r3, 4
    mtspr SRR0, r3
noted:
    lis r2, lbl_80067434@h
    ori r2, r2, lbl_80067434@l
    li r3, 1
    stb r3, TrkExceptionInfo.mHappened(r2)
    mfspr r3, SPRG3
    mtcrf 0xFF, r3
    mfspr r2, SPRG1
    mfspr r3, SPRG2
    rfi
}

#endif

void TrkStopped() {
    TrkEvent event;
    u32 instruction;
    u8 kind;
    if (lbl_800924B8.mInterrupted) {
        lbl_800924B8.mInterrupted = 0;
        return;
    }
    switch (u16(lbl_80092560.mException)) {
    case kTrapVector:
    case kTraceVector:
        TrkReadInstruction(&instruction, lbl_80092560.mPc);
        if (instruction == kSupportCall) {
            kind = kTrkSupport;
        } else {
            kind = kTrkBreakpoint;
        }
        break;
    default:
        kind = kTrkExceptionStop;
        break;
    }
    TrkMakeEvent(&event, kind);
    TrkPostEvent(&event);
}

#ifdef __MWERKS__

// Keeps the debugger's registers and goes back to the program. When it stops again, TrkException comes out at the end of this.
asm void TrkRunProgram() {
    nofralloc
    lis r3, lbl_800924B8@h
    ori r3, r3, lbl_800924B8@l
    stmw r0, TrkState.mGpr[0](r3)
    mfmsr r0
    stw r0, TrkState.mMsr(r3)
    mflr r0
    stw r0, TrkState.mLr(r3)
    mfctr r0
    stw r0, TrkState.mCtr(r3)
    mfxer r0
    stw r0, TrkState.mXer(r3)
    mfdsisr r0
    stw r0, TrkState.mDsisr(r3)
    mfdar r0
    stw r0, TrkState.mDar(r3)
    li r1, 0x8002
    nor r1, r1, r1
    mfmsr r3
    and r3, r3, r1                  // no interrupts
    mtmsr r3
    lis r2, lbl_800924B8@h
    ori r2, r2, lbl_800924B8@l
    lwz r2, TrkState.mInputPending(r2)
    lbz r2, 0(r2)
    cmpwi r2, 0
    beq run
    lis r2, lbl_800924B8@h
    ori r2, r2, lbl_800924B8@l
    li r3, 1
    stb r3, TrkState.mInterrupted(r2)
    b stay
run:
    lis r2, lbl_80067434@h
    ori r2, r2, lbl_80067434@l
    li r3, 0
    stb r3, TrkExceptionInfo.mInDebugger(r2)
    bl fn_8004CF8C
    lis r2, lbl_80092560@h
    ori r2, r2, lbl_80092560@l
    lmw r27, TrkRegisters.mPc(r2)
    mtspr SRR0, r27
    mtlr r28
    mtcrf 0xFF, r29
    mtctr r30
    mtxer r31
    lmw r3, TrkRegisters.mGpr[3](r2)
    lwz r0, TrkRegisters.mGpr[0](r2)
    lwz r1, TrkRegisters.mGpr[1](r2)
    lwz r2, TrkRegisters.mGpr[2](r2)
    rfi
stay:
    lis r2, lbl_800924B8@h
    ori r2, r2, lbl_800924B8@l
    lwz r0, TrkState.mMsr(r2)
    sync
    mtmsr r0
    sync
    lwz r0, TrkState.mLr(r2)
    mtlr r0
    lwz r0, TrkState.mCtr(r2)
    mtctr r0
    lwz r0, TrkState.mXer(r2)
    mtxer r0
    lwz r0, TrkState.mDsisr(r2)
    mtdsisr r0
    lwz r0, TrkState.mDar(r2)
    mtdar r0
    lmw r3, TrkState.mGpr[3](r2)
    lwz r0, TrkState.mGpr[0](r2)
    lwz r1, TrkState.mGpr[1](r2)
    lwz r2, TrkState.mGpr[2](r2)
    b TrkStopped
}

#endif

s32 TrkOnStopped(TrkEvent* event) {
    s32 error = 0;
    switch (event->mKind) {
    case kTrkBreakpoint:
    case kTrkExceptionStop:
        if (!fn_8004C648()) {
            fn_8004C888(1);
            error = TrkNotify(kTrkStopped);
        }
        break;
    }
    return error;
}
