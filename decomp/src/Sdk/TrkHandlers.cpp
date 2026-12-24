#include "Sdk/Trk.hpp"
#include "Sdk/TrkVectors.hpp"

// The options of a request
enum { kSpaceKept = 0x08, kNotSupported = 0x02 };           // for memory
enum { kRegisters, kFloats, kSpecial, kPaired };
enum { kStepCount = 0, kStepRange = 1, kStepOver = 0x10, kStepOverRange = 0x11 };

void TrkStartReply(TrkBuffer* buffer, u8 kind, u8 result) {
    TrkClear(buffer, 1);
    TrkAppendU8(buffer, kind);
    TrkAppendU8(buffer, result);
}

s32 TrkSendReply(TrkBuffer* buffer) {
    s32 error;
    s32 tries = 3;
    do {
        error = TrkSend(buffer);
        tries--;
    } while (error != 0 && tries > 0);
    return error;
}

s32 TrkReply(TrkBuffer* buffer, u8 kind, u8 result) {
    TrkStartReply(buffer, kind, result);
    return TrkSendReply(buffer);
}

s32 TrkOnUnknown(TrkBuffer* buffer) { return TrkReply(buffer, kTrkReply, kTrkReplyUnknown); }

s32 TrkOnConnect(TrkBuffer* buffer) { return TrkReply(buffer, kTrkReply, kTrkOk); }

s32 TrkOnDisconnect(TrkBuffer* buffer) {
    TrkEvent event;
    const s32 error = TrkReply(buffer, kTrkReply, kTrkOk);
    if (error == 0) {
        TrkMakeEvent(&event, kTrkQuit);
        TrkPostEvent(&event);
    }
    return error;
}

s32 TrkOnReset(TrkBuffer* buffer) {
    TrkReply(buffer, kTrkReply, kTrkOk);
    fn_80005278();
    return 0;
}

s32 TrkOnVersions(TrkBuffer* buffer) {
    s32 error;
    TrkVersions versions;
    if (buffer->mLength != 1) return TrkReply(buffer, kTrkReply, kTrkReplyBadSize);
    TrkStartReply(buffer, kTrkReply, kTrkOk);
    error = TrkGetVersions(&versions);
    if (error == 0) error = TrkAppendU8(buffer, versions.mKernelMajor);
    if (error == 0) error = TrkAppendU8(buffer, versions.mKernelMinor);
    if (error == 0) error = TrkAppendU8(buffer, versions.mProtocolMajor);
    if (error == 0) error = TrkAppendU8(buffer, versions.mProtocolMinor);
    if (error != 0) return TrkReply(buffer, kTrkReply, kTrkReplyFailed);
    return TrkSendReply(buffer);
}

s32 TrkOnSupportMask(TrkBuffer* buffer) {
    s32 error;
    u8 mask[32];
    if (buffer->mLength != 1) return TrkReply(buffer, kTrkReply, kTrkReplyBadSize);
    TrkStartReply(buffer, kTrkReply, kTrkOk);
    error = TrkGetSupportMask(mask);
    if (error == 0) error = TrkAppend(buffer, mask, sizeof(mask));
    if (error == 0) error = TrkAppendU8(buffer, 2);
    if (error != 0) return TrkReply(buffer, kTrkReply, kTrkReplyFailed);
    return TrkSendReply(buffer);
}

s32 TrkOnCpuType(TrkBuffer* buffer) {
    s32 error;
    TrkCpuType type;
    if (buffer->mLength != 1) return TrkReply(buffer, kTrkReply, kTrkReplyBadSize);
    TrkStartReply(buffer, kTrkReply, kTrkOk);
    error = TrkGetCpuType(&type);
    if (error == 0) error = TrkAppendU8(buffer, type.mMajor);
    if (error == 0) error = TrkAppendU8(buffer, type.mMinor);
    if (error == 0) error = TrkAppendU8(buffer, type.mBigEndian);
    if (error == 0) error = TrkAppendU8(buffer, type.mSizes[0]);
    if (error == 0) error = TrkAppendU8(buffer, type.mSizes[1]);
    if (error == 0) error = TrkAppendU8(buffer, type.mSizes[2]);
    if (error == 0) error = TrkAppendU8(buffer, type.mSizes[3]);
    if (error != 0) return TrkReply(buffer, kTrkReply, kTrkReplyFailed);
    return TrkSendReply(buffer);
}

s32 TrkOnReadMemory(TrkBuffer* buffer) {
    u8 data[kTrkMaxData];
    u32 count;
    u32 start;
    u16 length;
    u8 options;
    u8 kind;
    s32 error;
    u8 result;
    if (buffer->mLength != 8) return TrkReply(buffer, kTrkReply, kTrkReplyBadSize);
    TrkSeek(buffer, 0);
    error = TrkReadU8(buffer, &kind);
    if (error == 0) error = TrkReadU8(buffer, &options);
    if (error == 0) error = TrkReadU16(buffer, &length);
    if (error == 0) error = TrkReadU32(buffer, &start);
    if (options & kNotSupported) return TrkReply(buffer, kTrkReply, kTrkReplyUnsupported);
    if (length > kTrkMaxData) return TrkReply(buffer, kTrkReply, kTrkReplyBadParameter);
    TrkStartReply(buffer, kTrkReply, kTrkOk);
    if (error == 0) {
        count = length;
        error = TrkAccessMemory(data, start, &count, options & kSpaceKept ? 0 : 1, 1);
        length = count;
        if (error == 0) error = TrkAppendU16(buffer, length);
        if (error == 0) error = TrkAppend(buffer, data, count);
    }
    if (error != 0) {
        switch (error) {
        case kTrkFaulted:
            result = kTrkReplyFaulted;
            break;
        case kTrkBadRange:
            result = kTrkReplyBadRange;
            break;
        case kTrkBadRegister:
        default:
            result = kTrkReplyFailed;
            break;
        }
        return TrkReply(buffer, kTrkReply, result);
    }
    return TrkSendReply(buffer);
}

s32 TrkOnWriteMemory(TrkBuffer* buffer) {
    u8 data[kTrkMaxData];
    u32 count;
    u32 start;
    u16 length;
    u8 options;
    u8 kind;
    s32 error;
    u8 result;
    if (buffer->mLength <= 8) return TrkReply(buffer, kTrkReply, kTrkReplyBadSize);
    TrkSeek(buffer, 0);
    error = TrkReadU8(buffer, &kind);
    if (error == 0) error = TrkReadU8(buffer, &options);
    if (error == 0) error = TrkReadU16(buffer, &length);
    if (error == 0) error = TrkReadU32(buffer, &start);
    if (options & kNotSupported) return TrkReply(buffer, kTrkReply, kTrkReplyUnsupported);
    if (buffer->mLength != length + 8u || length > kTrkMaxData) return TrkReply(buffer, kTrkReply, kTrkReplyBadParameter);
    if (error == 0) {
        count = length;
        error = TrkRead(buffer, data, count);
        if (error == 0) error = TrkAccessMemory(data, start, &count, options & kSpaceKept ? 0 : 1, 0);
        length = count;
    }
    if (error == 0) TrkStartReply(buffer, kTrkReply, kTrkOk);
    if (error == 0) error = TrkAppendU16(buffer, length);
    if (error != 0) {
        switch (error) {
        case kTrkFaulted:
            result = kTrkReplyFaulted;
            break;
        case kTrkBadRange:
            result = kTrkReplyBadRange;
            break;
        case kTrkBadRegister:
        default:
            result = kTrkReplyFailed;
            break;
        }
        return TrkReply(buffer, kTrkReply, result);
    }
    return TrkSendReply(buffer);
}

s32 TrkOnReadRegisters(TrkBuffer* buffer) {
    u32 size;
    u16 last;
    u16 first;
    u8 options;
    u8 kind;
    s32 error;
    u8 result;
    if (buffer->mLength != 6) return TrkReply(buffer, kTrkReply, kTrkReplyBadSize);
    TrkSeek(buffer, 0);
    error = TrkReadU8(buffer, &kind);
    if (error == 0) error = TrkReadU8(buffer, &options);
    if (error == 0) error = TrkReadU16(buffer, &first);
    if (error == 0) error = TrkReadU16(buffer, &last);
    if (!fn_8004C878()) return TrkReply(buffer, kTrkReply, kTrkReplyNotStopped);
    if (first > last) return TrkReply(buffer, kTrkReply, kTrkReplyBadRegister);
    if (error == 0) TrkStartReply(buffer, kTrkReply, kTrkOk);
    switch (options & 7) {
    case kRegisters:
        error = TrkAccessRegisters(first, last, buffer, &size, 1);
        break;
    case kFloats:
        error = TrkAccessFloats(first, last, buffer, &size, 1);
        break;
    case kSpecial:
        error = TrkAccessSpecial(first, last, buffer, &size, 1);
        break;
    case kPaired:
        error = TrkAccessPaired(first, last, buffer, &size, 1);
        break;
    default:
        error = kTrkUnsupported;
        break;
    }
    if (error != 0) {
        switch (error) {
        case kTrkUnsupported:
            result = kTrkReplyUnsupported;
            break;
        case kTrkBadRegister:
            result = kTrkReplyBadRegister;
            break;
        case kTrkFaulted:
            result = kTrkReplyFaulted;
            break;
        default:
            result = kTrkReplyFailed;
            break;
        }
        return TrkReply(buffer, kTrkReply, result);
    }
    return TrkSendReply(buffer);
}

s32 TrkOnWriteRegisters(TrkBuffer* buffer) {
    u32 size;
    u16 last;
    u16 first;
    u8 options;
    u8 kind;
    s32 error;
    u8 result;
    if (buffer->mLength <= 6) return TrkReply(buffer, kTrkReply, kTrkReplyBadSize);
    TrkSeek(buffer, 0);
    error = TrkReadU8(buffer, &kind);
    if (error == 0) error = TrkReadU8(buffer, &options);
    if (error == 0) error = TrkReadU16(buffer, &first);
    if (error == 0) error = TrkReadU16(buffer, &last);
    if (!fn_8004C878()) return TrkReply(buffer, kTrkReply, kTrkReplyNotStopped);
    if (first > last) return TrkReply(buffer, kTrkReply, kTrkReplyBadRegister);
    switch (options) {
    case kRegisters:
        error = TrkAccessRegisters(first, last, buffer, &size, 0);
        break;
    case kFloats:
        error = TrkAccessFloats(first, last, buffer, &size, 0);
        break;
    case kSpecial:
        error = TrkAccessSpecial(first, last, buffer, &size, 0);
        break;
    case kPaired:
        error = TrkAccessPaired(first, last, buffer, &size, 0);
        break;
    default:
        error = kTrkUnsupported;
        break;
    }
    if (error == 0) TrkStartReply(buffer, kTrkReply, kTrkOk);
    if (error != 0) {
        switch (error) {
        case kTrkUnsupported:
            result = kTrkReplyUnsupported;
            break;
        case kTrkBadRegister:
            result = kTrkReplyBadRegister;
            break;
        case kTrkEnd:
            result = kTrkReplyBadSize;
            break;
        case kTrkFaulted:
            result = kTrkReplyFaulted;
            break;
        default:
            result = kTrkReplyFailed;
            break;
        }
        return TrkReply(buffer, kTrkReply, result);
    }
    return TrkSendReply(buffer);
}

s32 TrkOnFlushCache(TrkBuffer* buffer) {
    u32 end;
    u32 start;
    u8 options;
    u8 kind;
    s32 error;
    u8 result;
    if (buffer->mLength != 10) return TrkReply(buffer, kTrkReply, kTrkReplyBadSize);
    TrkSeek(buffer, 0);
    error = TrkReadU8(buffer, &kind);
    if (error == 0) error = TrkReadU8(buffer, &options);
    if (error == 0) error = TrkReadU32(buffer, &start);
    if (error == 0) error = TrkReadU32(buffer, &end);
    if (!fn_8004C878()) return TrkReply(buffer, kTrkReply, kTrkReplyNotStopped);
    if (start > end) return TrkReply(buffer, kTrkReply, kTrkReplyBadRange);
    if (error == 0) error = fn_8004C83C(options, start, end);
    if (error == 0) TrkStartReply(buffer, kTrkReply, kTrkOk);
    if (error != 0) {
        switch (error) {
        case kTrkUnsupported:
            result = kTrkReplyUnsupported;
            break;
        default:
            result = kTrkReplyFailed;
            break;
        }
        return TrkReply(buffer, kTrkReply, result);
    }
    return TrkSendReply(buffer);
}

s32 TrkOnContinue(TrkBuffer* buffer) {
    s32 error;
    if (!fn_8004C878()) return TrkReply(buffer, kTrkReply, kTrkReplyNotStopped);
    error = TrkReply(buffer, kTrkReply, kTrkOk);
    if (error == 0) error = fn_8004D4EC();
    return error;
}

s32 TrkOnStep(TrkBuffer* buffer) {
    u32 end;
    u32 start;
    u8 count;
    u8 options;
    u8 kind;
    s32 error;
    u32 pc;
    if (buffer->mLength < 3) return TrkReply(buffer, kTrkReply, kTrkReplyBadSize);
    TrkSeek(buffer, 0);
    error = TrkReadU8(buffer, &kind);
    if (error == 0) error = TrkReadU8(buffer, &options);
    if (!fn_8004C878()) return TrkReply(buffer, kTrkReply, kTrkReplyNotStopped);
    switch (options) {
    case kStepCount:
    case kStepOver:
        if (error == 0) TrkReadU8(buffer, &count);
        if (count < 1) return TrkReply(buffer, kTrkReply, kTrkReplyBadParameter);
        break;
    case kStepRange:
    case kStepOverRange:
        if (buffer->mLength != 10) return TrkReply(buffer, kTrkReply, kTrkReplyBadSize);
        if (error == 0) error = TrkReadU32(buffer, &start);
        if (error == 0) TrkReadU32(buffer, &end);
        pc = fn_8004C73C();
        if (pc < start || pc > end) return TrkReply(buffer, kTrkReply, kTrkReplyBadParameter);
        break;
    default:
        return TrkReply(buffer, kTrkReply, kTrkReplyUnsupported);
    }
    error = TrkReply(buffer, kTrkReply, kTrkOk);
    if (error == 0) {
        switch (options) {
        case kStepCount:
        case kStepOver:
            error = fn_8004C6B0(count, options == kStepOver);
            break;
        case kStepRange:
        case kStepOverRange:
            error = fn_8004C6F4(start, end, options == kStepOverRange);
            break;
        }
    }
    return error;
}

s32 TrkOnStop(TrkBuffer* buffer) {
    if (fn_8004C898() == 0) return TrkReply(buffer, kTrkReply, kTrkOk);
    return TrkReply(buffer, kTrkReply, kTrkReplyError);
}
