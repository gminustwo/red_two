#include "Sdk/Trk.hpp"

s32 TrkFindByteOrder();

s32 TrkInit() {
    s32 error = TrkFindByteOrder();
    if (error == 0) TrkInitBoard();
    if (error == 0) error = TrkInitEvents();
    if (error == 0) error = TrkInitBuffers();
    if (error == 0) error = TrkInitDispatch();
    if (error == 0) {
        const s32 failed = fn_8004D340(57600, 1, 0, &gTrkInputPending);
        fn_8004CBD0(gTrkInputPending);
        if (failed != 0) error = failed;
    }
    if (error == 0) error = TrkInitSerial();
    if (error == 0) error = fn_8004CD94();
    return error;
}

s32 TrkTerminate() {
    TrkEndSerial();
    return 0;
}

void TrkGreet() { fn_8004D4C8("MetroTRK for Dolphin v0.5"); }

s32 TrkFindByteOrder() {
    s32 error = 0;
    u8 bytes[4];
    gTrkBigEndian = 1;
    bytes[0] = 0x12;
    bytes[1] = 0x34;
    bytes[2] = 0x56;
    bytes[3] = 0x78;
    const u32 word = *reinterpret_cast<u32*>(bytes);
    if (word == 0x12345678) {
        gTrkBigEndian = 1;
    } else if (word == 0x78563412) {
        gTrkBigEndian = 0;
    } else {
        error = 1;
    }
    return error;
}
