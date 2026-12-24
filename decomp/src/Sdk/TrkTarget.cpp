#include "Sdk/Trk.hpp"

#ifdef __MWERKS__
#pragma peephole off        // as after an assembly function: the file these belong to begins with some
#endif

extern u8 lbl_800924A8[];                       // where such a piece of code can keep a register

enum { kMsrTrace = 0x400, kTraceVector = 0xD00, kErrorRange = 0x700, kErrorUnsupported = 0x703 };
enum { kCallWrite = 0xD0, kCallRead = 0xD1 };
enum { kNop = 0x60000000, kReturn = 0x4E800020, kCodeSize = 5 };

s32 fn_8004C400(TrkBuffer* buffer) {
    u32 instruction;
    s32 error = TrkAppendU32(buffer, lbl_80092560.mPc);
    if (error == 0) error = TrkReadInstruction(&instruction, lbl_80092560.mPc);
    if (error == 0) error = TrkAppendU32(buffer, instruction);
    if (error == 0) error = TrkAppendU16(buffer, lbl_80092560.mException);
    return error;
}

s32 fn_8004C490(TrkBuffer* buffer) {
    u32 instruction;
    s32 error = TrkAppendU32(buffer, lbl_80067434.mPc);
    if (error == 0) error = TrkReadInstruction(&instruction, lbl_80067434.mPc);
    if (error == 0) error = TrkAppendU32(buffer, instruction);
    if (error == 0) error = TrkAppendU16(buffer, lbl_80067434.mId);
    return error;
}

s32 fn_8004C518(s32 on) {
    if (on) {
        lbl_80092560.mMsr |= kMsrTrace;
    } else {
        lbl_80092560.mMsr &= ~kMsrTrace;
    }
    return 0;
}

s32 fn_8004C554() {
    s32 other = 1;
    if (lbl_80067444.mActive && u16(lbl_80092560.mException) == kTraceVector) {
        switch (lbl_80067444.mKind) {
        case 0:
            if (lbl_80067444.mCount != 0) other = 0;
            break;
        case 1:
            if (lbl_80092560.mPc >= lbl_80067444.mStart && lbl_80092560.mPc <= lbl_80067444.mEnd) other = 0;
            break;
        }
    }
    return other;
}

s32 fn_8004C5D8() {
    lbl_80067444.mActive = 1;
    fn_8004C518(1);
    if (lbl_80067444.mKind == 0 || lbl_80067444.mKind == 0x10) lbl_80067444.mCount--;
    fn_8004C888(0);
    return 0;
}

s32 fn_8004C648() {
    if (lbl_80067444.mActive) {
        fn_8004C518(0);
        if (fn_8004C554()) {
            lbl_80067444.mActive = 0;
        } else {
            fn_8004C5D8();
        }
    }
    return lbl_80067444.mActive;
}

s32 fn_8004C6B0(u32 count, s32 over) {
    if (over) return kErrorUnsupported;
    lbl_80067444.mKind = 0;
    lbl_80067444.mCount = count;
    return fn_8004C5D8();
}

s32 fn_8004C6F4(u32 start, u32 end, s32 over) {
    if (over) return kErrorUnsupported;
    lbl_80067444.mKind = 1;
    lbl_80067444.mStart = start;
    lbl_80067444.mEnd = end;
    return fn_8004C5D8();
}

u32 fn_8004C73C() { return lbl_80092560.mPc; }

s32 fn_8004C74C() {
    s32 error;
    u32* count;
    u8 call;
    TrkEvent event;
    u8 result;
    call = lbl_80092560.mGpr[3];
    if (call != kCallRead && call != kCallWrite) {
        TrkMakeEvent(&event, kTrkExceptionStop);
        TrkPostEvent(&event);
        return 0;
    }
    count = reinterpret_cast<u32*>(lbl_80092560.mGpr[5]);
    error = TrkAccessFile(u8(lbl_80092560.mGpr[4]), reinterpret_cast<void*>(lbl_80092560.mGpr[6]), count, &result, 1, call == kCallRead);
    if (result == 0 && error != 0) result = 1;
    lbl_80092560.mGpr[3] = result;
    if (call == kCallRead) TrkFlushCache(reinterpret_cast<void*>(lbl_80092560.mGpr[6]), *count);
    lbl_80092560.mPc += 4;
    return error;
}

s32 fn_8004C83C(s32, u32 start, u32 end) {
    if (start < end) {
        TrkFlushCache(reinterpret_cast<void*>(start), end - start);
        return 0;
    }
    return kErrorRange;
}

s32 fn_8004C878() { return lbl_800924B8.mStopped; }

void fn_8004C888(s32 stopped) { lbl_800924B8.mStopped = stopped; }

s32 fn_8004C898() {
    fn_8004C888(1);
    return 0;
}

#define SPR(number) (((number) & 0xFE0) << 6 | 0x7C800000 | ((number) & 0x1F) << 16)

s32 fn_8004C8C0(void* value, u32 number, s32 read) {
    u32 code[kCodeSize] = {kNop, kNop, kNop, kNop, kNop};
    if (read) {
        code[0] = SPR(number) | 0x2A6;          // mfspr r4, number
        code[1] = 0x90830000;                   // stw r4, 0(r3)
    } else {
        code[0] = 0x80830000;                   // lwz r4, 0(r3)
        code[1] = SPR(number) | 0x3A6;          // mtspr number, r4
    }
    return fn_8004CB68(value, code, read);
}

s32 fn_8004C970(void* value, u32 number, s32 read) {
    u32 code[kCodeSize] = {kNop, kNop, kNop, kNop, kNop};
    if (read) {
        code[0] = number << 21 | 0xF0030000;    // psq_st number, 0(r3)
    } else {
        code[0] = number << 21 | 0xE0030000;    // psq_l number, 0(r3)
    }
    return fn_8004CB68(value, code, read);
}

s32 fn_8004C9E8(void* value, u32 number, s32 read) {
    u32 code[kCodeSize] = {kNop, kNop, kNop, kNop, kNop};
    s32 error = 0;
    if (number < 32) {
        if (read) {
            code[0] = number << 21 | 0xD8030000;    // stfd number, 0(r3)
        } else {
            code[0] = number << 21 | 0xC8030000;    // lfd number, 0(r3)
        }
        error = fn_8004CB68(value, code, read);
    } else if (number == 32) {
        if (read) {
            code[0] = 0xD8240000;               // stfd f1, 0(r4)
            code[1] = 0xFC20048E;               // mffs f1
            code[2] = 0xD8230000;               // stfd f1, 0(r3)
            code[3] = 0xC8240000;               // lfd f1, 0(r4)
        } else {
            code[0] = 0xD8240000;
            code[1] = 0xD8230000;               // stfd f1, 0(r3): lfd was meant, so the value never gets there
            code[2] = 0xFDFE0D8E;               // mtfsf 0xFF, f1
            code[3] = 0xC8240000;
        }
        error = fn_8004CB68(value, code, read);
        *static_cast<u64*>(value) &= 0xFFFFFFFF;
    } else if (number == 33) {
        if (!read) static_cast<u32*>(value)[0] = static_cast<u32*>(value)[1];
        error = fn_8004C8C0(value, 0x3FE, read);
        if (read) *static_cast<u64*>(value) = u64(static_cast<u32*>(value)[0]) & 0xFFFFFFFF;
    }
    return error;
}

s32 fn_8004CB68(void* value, u32* code, s32) {
    typedef void (*Code)(void* value, void* keep);
    code[kCodeSize - 1] = kReturn;
    TrkFlushCache(code, kCodeSize * sizeof(u32));
    reinterpret_cast<Code>(code)(value, lbl_800924A8);
    return 0;
}

void fn_8004CBD0(volatile u8* pending) { lbl_800924B8.mInputPending = pending; }
