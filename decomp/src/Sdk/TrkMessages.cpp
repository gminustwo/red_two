#include "Sdk/Trk.hpp"
#include "Sdk/TrkVectors.hpp"

TrkBuffer gTrkBuffers[kTrkBuffers];

s32 TrkSend(TrkBuffer* buffer) { return fn_8004D424(buffer->mData, buffer->mLength); }

void TrkSetUsed(TrkBuffer* buffer, s32 used) { buffer->mUsed = used; }

s32 TrkInitBuffers() {
    for (s32 i = 0; i < kTrkBuffers; i++) {
        TrkInitLock(&gTrkBuffers[i]);
        TrkLock(&gTrkBuffers[i]);
        TrkSetUsed(&gTrkBuffers[i], 0);
        TrkUnlock(&gTrkBuffers[i]);
    }
    return 0;
}

s32 TrkTakeBuffer(s32* id, TrkBuffer** out) {
    s32 error = kTrkNoneFree;
    *out = nullptr;
    for (s32 i = 0; i < kTrkBuffers; i++) {
        TrkBuffer* const buffer = TrkGetBuffer(i);
        TrkLock(buffer);
        if (!buffer->mUsed) {
            TrkClear(buffer, 1);
            TrkSetUsed(buffer, 1);
            error = 0;
            *out = buffer;
            *id = i;
            i = kTrkBuffers;
        }
        TrkUnlock(buffer);
    }
    return error;
}

TrkBuffer* TrkGetBuffer(s32 id) {
    TrkBuffer* buffer = nullptr;
    if (id >= 0 && id < kTrkBuffers) buffer = &gTrkBuffers[id];
    return buffer;
}

void TrkFreeBuffer(s32 id) {
    if (id != kTrkNoBuffer && id >= 0 && id < kTrkBuffers) {
        TrkBuffer* const buffer = &gTrkBuffers[id];
        TrkLock(buffer);
        TrkSetUsed(buffer, 0);
        TrkUnlock(buffer);
    }
}

void TrkClear(TrkBuffer* buffer, u8 keepData) {
    buffer->mLength = 0;
    buffer->mPosition = 0;
    if (!keepData) fn_80003320(buffer->mData, nullptr, kTrkBufferSize);     // copies from address 0; nobody asks for it
}

s32 TrkSeek(TrkBuffer* buffer, u32 position) {
    s32 error = 0;
    if (position > kTrkBufferSize) {
        error = kTrkFull;
    } else {
        buffer->mPosition = position;
        if (position > buffer->mLength) buffer->mLength = position;
    }
    return error;
}

s32 TrkAppend(TrkBuffer* buffer, const void* data, u32 size) {
    s32 error = 0;
    if (size == 0) return 0;
    const u32 room = kTrkBufferSize - buffer->mPosition;
    if (room < size) {
        error = kTrkFull;
        size = room;
    }
    if (size == 1) {
        buffer->mData[buffer->mPosition] = *static_cast<const u8*>(data);
    } else {
        fn_80003320(buffer->mData + buffer->mPosition, data, size);
    }
    buffer->mPosition += size;
    buffer->mLength = buffer->mPosition;
    return error;
}

s32 TrkRead(TrkBuffer* buffer, void* data, u32 size) {
    s32 error = 0;
    if (size == 0) return 0;
    const u32 rest = buffer->mLength - buffer->mPosition;
    if (size > rest) {
        error = kTrkEnd;
        size = rest;
    }
    fn_80003320(data, buffer->mData + buffer->mPosition, size);
    buffer->mPosition += size;
    return error;
}

// Messages hold the highest byte first. The bytes are turned around when this processor does it the other way.

s32 TrkAppendU16(TrkBuffer* buffer, u16 value) {
    u8 turned[2];
    const u8* from;
    if (gTrkBigEndian) {
        from = reinterpret_cast<u8*>(&value);
    } else {
        const u8* const bytes = reinterpret_cast<u8*>(&value);
        from = turned;
        turned[0] = bytes[1];
        turned[1] = bytes[0];
    }
    return TrkAppend(buffer, from, sizeof(value));
}

s32 TrkAppendU32(TrkBuffer* buffer, u32 value) {
    u8 turned[4];
    const u8* from;
    if (gTrkBigEndian) {
        from = reinterpret_cast<u8*>(&value);
    } else {
        const u8* const bytes = reinterpret_cast<u8*>(&value);
        from = turned;
        turned[0] = bytes[3];
        turned[1] = bytes[2];
        turned[2] = bytes[1];
        turned[3] = bytes[0];
    }
    return TrkAppend(buffer, from, sizeof(value));
}

s32 TrkAppendU64(TrkBuffer* buffer, u64 value) {
    u8 turned[8];
    const u8* from;
    if (gTrkBigEndian) {
        from = reinterpret_cast<u8*>(&value);
    } else {
        const u8* const bytes = reinterpret_cast<u8*>(&value);
        from = turned;
        turned[0] = bytes[7];
        turned[1] = bytes[6];
        turned[2] = bytes[5];
        turned[3] = bytes[4];
        turned[4] = bytes[3];
        turned[5] = bytes[2];
        turned[6] = bytes[1];
        turned[7] = bytes[0];
    }
    return TrkAppend(buffer, from, sizeof(value));
}

s32 TrkAppendU8s(TrkBuffer* buffer, const u8* data, s32 count) {
    s32 error;
    s32 i;
    for (i = 0, error = 0; error == 0 && i < count; i++) error = TrkAppendU8(buffer, data[i]);
    return error;
}

s32 TrkAppendU32s(TrkBuffer* buffer, const u32* data, s32 count) {
    s32 error;
    s32 i;
    for (i = 0, error = 0; error == 0 && i < count; i++) error = TrkAppendU32(buffer, data[i]);
    return error;
}

s32 TrkReadU8(TrkBuffer* buffer, u8* out) { return TrkRead(buffer, out, 1); }

s32 TrkReadU16(TrkBuffer* buffer, u16* out) {
    u8 turned[2];
    u8* to;
    if (gTrkBigEndian) {
        to = reinterpret_cast<u8*>(out);
    } else {
        to = turned;
    }
    const s32 error = TrkRead(buffer, to, sizeof(*out));
    if (!gTrkBigEndian && error == 0) {
        u8* const bytes = reinterpret_cast<u8*>(out);
        bytes[0] = to[1];
        bytes[1] = to[0];
    }
    return error;
}

s32 TrkReadU32(TrkBuffer* buffer, u32* out) {
    u8 turned[4];
    u8* to;
    if (gTrkBigEndian) {
        to = reinterpret_cast<u8*>(out);
    } else {
        to = turned;
    }
    const s32 error = TrkRead(buffer, to, sizeof(*out));
    if (!gTrkBigEndian && error == 0) {
        u8* const bytes = reinterpret_cast<u8*>(out);
        bytes[0] = to[3];
        bytes[1] = to[2];
        bytes[2] = to[1];
        bytes[3] = to[0];
    }
    return error;
}

s32 TrkReadU64(TrkBuffer* buffer, u64* out) {
    u8 turned[8];
    u8* to;
    if (gTrkBigEndian) {
        to = reinterpret_cast<u8*>(out);
    } else {
        to = turned;
    }
    const s32 error = TrkRead(buffer, to, sizeof(*out));
    if (!gTrkBigEndian && error == 0) {
        u8* const bytes = reinterpret_cast<u8*>(out);
        bytes[0] = to[7];
        bytes[1] = to[6];
        bytes[2] = to[5];
        bytes[3] = to[4];
        bytes[4] = to[3];
        bytes[5] = to[2];
        bytes[6] = to[1];
        bytes[7] = to[0];
    }
    return error;
}

s32 TrkReadU8s(TrkBuffer* buffer, u8* out, s32 count) {
    s32 error;
    s32 i;
    for (i = 0, error = 0; error == 0 && i < count; i++) error = TrkReadU8(buffer, &out[i]);
    return error;
}

s32 TrkReadU32s(TrkBuffer* buffer, u32* out, s32 count) {
    s32 error;
    s32 i;
    for (i = 0, error = 0; error == 0 && i < count; i++) error = TrkReadU32(buffer, &out[i]);
    return error;
}
