#include "Sdk/Trk.hpp"

// A reply about a file without its data: two bytes, a result and a length. The game has the same number twice.
enum { kReadReplySize = 5, kWriteReplySize = 5 };
enum { kTurnsToWait = 79999980 };

s32 TrkAccessFile(u32 file, void* data, u32* size, u8* result, s32 answered, s32 read) {
    s32 reply;
    TrkBuffer* buffer;
    s32 id;
    u16 length;
    u8 replyResult;
    u32 at;
    TrkBuffer* replyBuffer;
    s32 error;
    s32 done;
    u32 part;
    if (data == nullptr || *size == 0) return 2;
    *result = 0;
    done = 0;
    at = 0;
    error = 0;
    while (!done && at < *size && error == 0 && *result == 0) {
        if (*size - at > kTrkMaxData) {
            part = kTrkMaxData;
        } else {
            part = *size - at;
        }
        error = TrkTakeBuffer(&id, &buffer);
        if (error == 0) error = TrkAppendU8(buffer, read ? kTrkReadFile : kTrkWriteFile);
        if (error == 0) error = TrkAppendU32(buffer, file);
        if (error == 0) error = TrkAppendU16(buffer, part);
        if (!read && error == 0) error = TrkAppendU8s(buffer, static_cast<u8*>(data) + at, part);
        if (error == 0) {
            if (answered) {
                length = 0;
                replyResult = 0;
                const s32 console = read && file == 0;          // someone has to type: there is no end to that wait
                error = TrkAsk(buffer, &reply, read ? s32(kReadReplySize) : s32(kWriteReplySize), 3, !console);
                if (error == 0) {
                    replyBuffer = TrkGetBuffer(reply);
                    TrkSeek(replyBuffer, 2);
                }
                if (error == 0) error = TrkReadU8(replyBuffer, &replyResult);
                if (error == 0) error = TrkReadU16(replyBuffer, &length);
                if (read && error == 0) {
                    if (replyBuffer->mLength != length + kReadReplySize) {
                        length = replyBuffer->mLength - kReadReplySize;
                        if (replyResult == 0) replyResult = 1;
                    }
                    if (length <= part) error = TrkReadU8s(replyBuffer, static_cast<u8*>(data) + at, length);
                }
                if (length != part) {
                    if (!read || length >= part) {
                        if (replyResult == 0) replyResult = 1;
                    }
                    part = length;
                    done = 1;
                }
                *result = replyResult;
                TrkFreeBuffer(reply);
            } else {
                error = TrkSend(buffer);
            }
        }
        TrkFreeBuffer(id);
        at += part;
    }
    *size = at;
    return error;
}

s32 TrkAsk(TrkBuffer* buffer, s32* reply, u32 minLength, s32 retries, s32 limited) {
    u8 result;
    u8 kind;
    s32 error;
    TrkBuffer* replyBuffer;
    u32 turns;
    s32 tries;
    s32 bad;
    error = 0;
    bad = 1;
    *reply = kTrkNoBuffer;
    tries = retries + 1;
    while (tries != 0 && *reply == kTrkNoBuffer && error == 0) {
        error = TrkSend(buffer);
        if (error == 0) {
            if (limited) turns = 0;
            for (;;) {
                do {
                    *reply = TrkReceive();
                    if (*reply != kTrkNoBuffer) break;
                } while (!limited || ++turns < kTurnsToWait);
                if (*reply == kTrkNoBuffer) break;
                bad = 0;
                replyBuffer = TrkGetBuffer(*reply);
                TrkSeek(replyBuffer, 0);
                error = TrkReadU8(replyBuffer, &kind);
                if (error != 0) break;
                if (kind >= kTrkReply) break;
                TrkPostRequest(*reply);         // a request instead: that is for later
                *reply = kTrkNoBuffer;
            }
            if (*reply != kTrkNoBuffer) {
                if (replyBuffer->mLength < minLength) bad = 1;
                if (error == 0 && !bad) error = TrkReadU8(replyBuffer, &result);
                if (error == 0 && !bad) {
                    if (kind != kTrkReply || result != kTrkOk) bad = 1;
                }
                if (error != 0 || bad) {
                    TrkFreeBuffer(*reply);
                    *reply = kTrkNoBuffer;
                }
            }
        }
        tries--;
    }
    if (*reply == kTrkNoBuffer) error = kTrkNoAnswer;
    return error;
}
