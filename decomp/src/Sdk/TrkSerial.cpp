#include "Sdk/Trk.hpp"

struct TrkSerialState {             // left over from a line without a chip of its own; nothing else reads it
    s32 mBuffer;
    u8 x04_[4];
    u8 x08_;
    u8 x09_[3];
    u32 x0c_;
    u8 x10_[4];
};
CHECK_SIZEOF(TrkSerialState, 0x14);
TrkSerialState gTrkSerial;

s32 TrkReceive() {
    TrkBuffer* buffer;
    s32 id;
    s32 part;
    s32 size = fn_8004D3B0();
    if (size > 0) {
        TrkTakeBuffer(&id, &buffer);
        if (size > kTrkBufferSize) {
            while (size > 0) {
                if (size > kTrkBufferSize) {
                    part = kTrkBufferSize;
                } else {
                    part = size;
                }
                fn_8004D3E0(buffer->mData, part);
                size -= part;
            }
            TrkReply(buffer, kTrkNotUnderstood, kTrkReplyTooLong);
        } else if (fn_8004D3E0(buffer->mData, size) == 0) {
            buffer->mLength = size;
            return id;
        }
    }
    if (id != kTrkNoBuffer) TrkFreeBuffer(id);
    return kTrkNoBuffer;
}

void TrkPollInput() {
    TrkBuffer* buffer;
    const s32 id = TrkReceive();
    if (id != kTrkNoBuffer) {
        buffer = TrkGetBuffer(id);
        TrkSeek(buffer, 0);
        u8 kind;
        TrkReadU8(buffer, &kind);
        if (kind < kTrkReply) {
            TrkPostRequest(id);
        } else {
            TrkFreeBuffer(id);
        }
    }
}

void TrkPostRequest(s32 buffer) {
    TrkEvent event;
    TrkMakeEvent(&event, kTrkRequest);
    event.mBuffer = buffer;
    gTrkSerial.mBuffer = kTrkNoBuffer;
    TrkPostEvent(&event);
}

s32 TrkInitSerial() {
    gTrkSerial.mBuffer = kTrkNoBuffer;
    gTrkSerial.x08_ = 0;
    gTrkSerial.x0c_ = 0;
    return 0;
}

s32 TrkEndSerial() { return 0; }

void TrkInitBoard() {}
