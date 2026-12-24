#include "System/Reset.hpp"

#include "Engine/Video.hpp"
#include "Sdk/Audio.hpp"
#include "Sdk/GX.hpp"
#include "Sdk/OSReset.hpp"
#include "System/Log.hpp"
#include "System/Pad.hpp"

#define BUS_CLOCK (*reinterpret_cast<const u32*>(0x800000F8))       // of the memory; a tick is 4 of its beats
#define TICKS_PER_MS (BUS_CLOCK / 4 / 1000)

enum { kButtonsReset = 0x1600, kResetMs = 500 };                    // START, X and B

void ResetInit() {
    gResetAllowed = nullptr;
    gResetHeld = false;
    gResetWanted = false;
    gResetPressed = false;
    gResetVideoReady = false;
}

void ResetVideoReady() { gResetVideoReady = true; }

void ResetReadPad(const PADStatus* status) {
    bool held = false;
    if (status->mError == 0 && (status->mButtons & kButtonsReset) == kButtonsReset) held = true;
    if (held) {
        const u32 now = OSGetTick();
        if (gResetHeld) {
            if ((now - gResetHeldSince) / TICKS_PER_MS >= kResetMs) gResetWanted = true;
        } else {
            gResetHeldSince = now;
        }
        gResetHeld = true;
    } else {
        gResetHeld = false;
    }
}

void ResetUpdate() {
    if (OSGetResetButtonState()) {
        gResetPressed = true;
    } else {
        if (gResetPressed) gResetWanted = true;
        gResetPressed = false;
    }
    if (gResetWanted) {
        if (gResetAllowed) {
            if (gResetAllowed()) ResetConsole(false, false);
        } else {
            ResetConsole(false, false);
        }
    }
}

void ResetConsole(bool hot, bool toMenu) {
    const BOOL enabled = OSDisableInterrupts();
    if (!hot) toMenu = false;
    VideoWait(false);
    fn_8003D130(true);
    fn_8003CFC0();
    fn_8003C448();
    fn_8003C448();
    fn_8003BD80(nullptr);
    fn_8003BD3C(nullptr);
    AIRegisterDMACallback(nullptr);
    AIStopDMA();
    AISetStreamVolLeft(0);
    AISetStreamVolRight(0);
    PADControlMotor(0, 0);
    if (gResetVideoReady) fn_80032BE0();
    LCQueueWait(0);
    LCDisable();
    OSRestoreInterrupts(enabled);
    LogPrintf("RESET: Bye bye...\n");
    OSResetSystem(hot ? kResetHot : kResetRestart, 0, toMenu);
}
