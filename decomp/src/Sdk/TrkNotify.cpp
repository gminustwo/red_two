#include "Sdk/Trk.hpp"

s32 TrkInitLock(void*) { return 0; }
s32 TrkLock(void*) { return 0; }
s32 TrkUnlock(void*) { return 0; }

s32 TrkNotify(u8 kind) {
    s32 reply;
    TrkBuffer* buffer;
    s32 id;
    s32 error = TrkTakeBuffer(&id, &buffer);
    if (error == 0) {
        if (TrkAppendU8(buffer, kind) == 0) {
            if (kind == kTrkStopped) {
                fn_8004C400(buffer);
            } else {
                fn_8004C490(buffer);
            }
        }
        error = TrkAsk(buffer, &reply, 2, 3, 1);
        if (error == 0) TrkFreeBuffer(reply);
        TrkFreeBuffer(id);
    }
    return error;
}
