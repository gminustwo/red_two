#include "System/Pad.hpp"

#include "System/Memory.hpp"
#include "System/Reset.hpp"

PadState gPads;

const u32 kPortBits[PadState::kNumPads] = {0x80000000, 0x40000000, 0x20000000, 0x10000000};

u32 PadInit() {
    MemSet(&gPads, 0, sizeof(gPads));
    PADReset(0xF0000000);
    PADSetSamplingRate(8);
    return 1;
}

u32 PadUpdate() {
    PADRead(gPads.mStatus);
    ResetReadPad(gPads.mStatus);
    PADClamp(gPads.mStatus);
    for (int i = 0; i < PadState::kNumPads; i++) {
        if (gPads.mStatus[i].mError == 0) {
            gPads.mPads[i].mChecked = true;
            gPads.mPads[i].mConnected = true;
            gPads.mPads[i].mStickX = gPads.mStatus[i].mStickX / 72.0f;
            gPads.mPads[i].mStickY = gPads.mStatus[i].mStickY / 72.0f;
            gPads.mPads[i].mCStickX = gPads.mStatus[i].mCStickX / 74.0f;
            gPads.mPads[i].mCStickY = gPads.mStatus[i].mCStickY / 74.0f;
            gPads.mPads[i].mAnalogA = gPads.mStatus[i].mAnalogA / 15.0f;
            gPads.mPads[i].mAnalogB = gPads.mStatus[i].mAnalogB / 15.0f;
            gPads.mPads[i].mLeft = gPads.mStatus[i].mLeft / 140.0f;
            gPads.mPads[i].mRight = gPads.mStatus[i].mRight / 140.0f;
            gPads.mPads[i].mPressed = gPads.mStatus[i].mButtons & (gPads.mPads[i].mHeld ^ gPads.mStatus[i].mButtons);
            gPads.mPads[i].mHeld = gPads.mStatus[i].mButtons;
        } else {
            gPads.mPads[i].mChecked = false;
            if (gPads.mStatus[i].mError == -1) {
                gPads.mPads[i].mChecked = true;
                gPads.mPads[i].mConnected = false;
                PADReset(kPortBits[i]);
                gPads.mPads[i].mStickX = 0.0f;
                gPads.mPads[i].mStickY = 0.0f;
                gPads.mPads[i].mCStickX = 0.0f;
                gPads.mPads[i].mCStickY = 0.0f;
                gPads.mPads[i].mAnalogA = 0.0f;
                gPads.mPads[i].mAnalogB = 0.0f;
                gPads.mPads[i].mLeft = 0.0f;
                gPads.mPads[i].mRight = 0.0f;
                gPads.mPads[i].mPressed = 0;
                gPads.mPads[i].mHeld = 0;
            }
        }
    }
    return 1;
}

Pad* PadGet(s32 port) { return &gPads.mPads[port]; }
