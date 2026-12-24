#pragma once

#include "Sdk/PAD.hpp"

// PADStatus as fractions, and the buttons since the last time.
struct Pad {
    f32 mStickX, mStickY;
    f32 mCStickX, mCStickY; // +0x08
    f32 mAnalogA, mAnalogB; // +0x10
    f32 mLeft, mRight;      // +0x18
    u16 mHeld;              // +0x20
    u16 mPressed;           // +0x22: held now and not the last time
    bool mConnected;        // +0x24
    bool mChecked;          // +0x25: false when the SDK had nothing to say, not even that there is no controller
};
CHECK_SIZEOF(Pad, 0x28);

struct PadState {
    enum { kNumPads = 4 };

    PADStatus mStatus[kNumPads];
    Pad mPads[kNumPads];    // +0x30
};
CHECK_SIZEOF(PadState, 0xD0);

extern PadState gPads;

u32 PadInit();
u32 PadUpdate();
Pad* PadGet(s32 port);
