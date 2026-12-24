#include "Sdk/Stdio.hpp"

#include "Sdk/Mem.hpp"

enum { kUnbuffered, kByLine, kFullyBuffered };
enum { kCanWrite = 2 };
enum { kIdle, kWriting };

u32 fn_80050D54(const void* data, u32 size, u32 count, CFile* file) {
    const u8* from;
    u32 left;
    u32 written;
    u32 part;
    if (fn_80053368(file, 0) == 0) fn_80053368(file, -1);
    left = size * count;
    if (left == 0 || file->mError || int(file->mKind) == kKindClosed) return 0;
    if (int(file->mKind) == kKindConsole) fn_80051494();

    const int gather = !file->mBinary || int(file->mKind) == kKindMemory || file->mBuffering == kFullyBuffered || file->mBuffering == kByLine;
    if (file->mState == kIdle && file->mAccess & kCanWrite) {
        file->mState = kWriting;
        fn_80050CF4(file);
    }
    if (file->mState != kWriting) {
        file->mError = 1;
        file->mLeft = 0;
        return 0;
    }

    from = static_cast<const u8*>(data);
    written = 0;
    if (left && (file->mAt != file->mBuffer || gather)) {
        const u32 used = file->mAt - file->mBuffer;
        file->mLeft = file->mBufferSize - used;
        do {
            part = file->mLeft;
            if (part > left) part = left;
            if (part) {
                fn_8000538C(file->mAt, from, part);
                from += part;
                written += part;
                left -= part;
                file->mAt += part;
                file->mLeft -= part;
            }
            if (file->mLeft == 0 && int(file->mKind) == kKindMemory) {
                written += left;
                break;
            }
            if (file->mLeft == 0 || file->mBuffering == kUnbuffered) {
                if (fn_80050C28(file, nullptr)) {
                    file->mError = 1;
                    left = 0;
                    file->mLeft = 0;
                    break;
                }
            }
        } while (left && gather);
    }
    if (left && !gather) {
        u8* const buffer = file->mBuffer;
        const u32 bufferSize = file->mBufferSize;
        file->mBuffer = const_cast<u8*>(from);
        file->mBufferSize = left;
        file->mAt = const_cast<u8*>(from) + left;
        if (fn_80050C28(file, &part)) {
            file->mError = 1;
            file->mLeft = 0;
        }
        written += part;
        file->mBuffer = buffer;
        file->mBufferSize = bufferSize;
        fn_80050CF4(file);
        file->mLeft = 0;
    }
    if (file->mBuffering != kFullyBuffered) file->mLeft = 0;
    return (written + size - 1) / size;
}
