#include "Sdk/DVD.hpp"

#include "Sdk/OSReset.hpp"

// The last trouble with the disc, as a byte in the console's battery memory: the drive's state times 30 and the error's number.

enum { kErrors = 16, kUnknown = 29, kMostStates = 6 };

u32 gDvdErrors[kErrors] = {0,       0x23A00, 0x62800, 0x30200, 0x31100, 0x52000, 0x52001, 0x52100,
                           0x52400, 0x52401, 0x52402, 0xB5A01, 0x56300, 0x20401, 0x20400, 0x40800};

static u8 NumberOf(u32 error) {
    for (u32 i = 0; i < kErrors; i++) {
        if (error == gDvdErrors[i]) return i;
    }
    return kUnknown;
}

static u8 Packed(u32 error) {
    u32 state;
    u32 code;
    u8 number;
    if (error == 0x1234567) return 255;     // from the port to the drive
    if (error == 0x1234568) return 254;     // the drive took too long
    state = error >> 24;
    code = error & 0xFFFFFF;
    number = NumberOf(code);
    if (state >= kMostStates) state = kMostStates;
    return number + state * 30;
}

void DVDStoreError(u32 error) {
    const u8 packed = Packed(error);
    OSLockSramEx()->mDiscError = packed;
    OSUnlockSramEx(true);
}
