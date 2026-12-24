#include "Sdk/OSReset.hpp"

#include "Sdk/Hardware.hpp"
#include "Sdk/OSTime.hpp"

// The console's reset button. It bounces, so a press counts after 100 microseconds, and a release after 40 milliseconds.

enum { kButtonUp = 0x10000 };       // gPiRegs[0]

typedef void (*ResetButtonCallback)();

ResetButtonCallback gResetButtonCallback;
BOOL gResetButtonDown;
BOOL gResetButtonState;             // the last answer
s64 gResetButtonHeldUp;             // since when; 0: it was never let go
s64 gResetButtonHeldDown;

void ResetButtonInterrupt(s16 interrupt, OSContext* context) {
    gResetButtonHeldDown = OSGetSystemTime();
    while (OSGetSystemTime() - gResetButtonHeldDown < TICKS_OF_US(100) && !(gPiRegs[0] & kButtonUp)) {}
    if (!(gPiRegs[0] & kButtonUp)) {
        gResetButtonState = gResetButtonDown = true;
        OSMaskInterrupts(0x200);
        if (gResetButtonCallback != nullptr) {
            ResetButtonCallback callback = gResetButtonCallback;
            gResetButtonCallback = nullptr;
            callback();
        }
    }
    gPiRegs[0] = 2;
}

BOOL OSGetResetButtonState() {
    BOOL state;
    const BOOL enabled = OSDisableInterrupts();
    if (!(gPiRegs[0] & kButtonUp)) {
        if (!gResetButtonDown) {
            gResetButtonDown = true;
            state = gResetButtonHeldUp != 0 ? true : false;
            gResetButtonHeldDown = OSGetSystemTime();
        } else {
            state = gResetButtonHeldUp != 0 || TICKS_OF_US(100) < OSGetSystemTime() - gResetButtonHeldDown ? true : false;
        }
    } else if (gResetButtonDown) {
        gResetButtonDown = false;
        state = gResetButtonState;
        if (state) gResetButtonHeldUp = OSGetSystemTime();
    } else if (gResetButtonHeldUp != 0 && OSGetSystemTime() - gResetButtonHeldUp < TICKS_OF_MS(40)) {
        state = true;
    } else {
        state = false;
        gResetButtonHeldUp = 0;
    }
    gResetButtonState = state;
    OSRestoreInterrupts(enabled);
    return state;
}
