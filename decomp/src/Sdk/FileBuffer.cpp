#include "Sdk/Stdio.hpp"

void fn_80050CF4(CFile* file) {
    file->mAt = file->mBuffer;
    file->mLeft = file->mBufferSize;
    file->mLeft -= file->mPlace & file->mPlaceMask;
    file->mBufferPlace = file->mPlace;
}

static inline void ConvertText(u8* data, u32* count) {}      // nothing to change on this console

int fn_80050C28(CFile* file, u32* written) {
    const u32 count = file->mAt - file->mBuffer;
    if (count) {
        file->mLeft = count;
        if (!file->mBinary) ConvertText(file->mBuffer, &file->mLeft);
        const int trouble = file->mWrite(file->mHandle, file->mBuffer, &file->mLeft, file->mIdle);
        if (written) *written = file->mLeft;
        if (trouble) return trouble;
        file->mPlace += file->mLeft;
    }
    fn_80050CF4(file);
    return 0;
}
