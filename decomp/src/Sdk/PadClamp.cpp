#include "Sdk/PAD.hpp"

struct PadClampRegion {
    u8 mLowTrigger;
    u8 mHighTrigger;
    s8 mStickDead;                  // around the middle
    s8 mStickMost;                  // along an axis
    s8 mStickCorner;                // the same on both axes: the octagon's corner
    s8 mCStickDead;
    s8 mCStickMost;
    s8 mCStickCorner;
};

PadClampRegion gPadClampRegion = {30, 180, 15, 72, 40, 15, 59, 31};

void PadClampStick(s8* stickX, s8* stickY, s8 most, s8 corner, s8 dead) {
    int x = *stickX;
    int y = *stickY;
    int signX;
    int signY;
    if (x >= 0) {
        signX = 1;
    } else {
        signX = -1;
        x = -x;
    }
    if (y >= 0) {
        signY = 1;
    } else {
        signY = -1;
        y = -y;
    }

    if (x <= dead) {
        x = 0;
    } else {
        x -= dead;
    }
    if (y <= dead) {
        y = 0;
    } else {
        y -= dead;
    }
    if (x == 0 && y == 0) {
        *stickX = *stickY = 0;
        return;
    }

    if (corner * y <= corner * x) {
        const int reach = corner * x + (most - corner) * y;
        if (corner * most < reach) {
            x = s8(corner * most * x / reach);
            y = s8(corner * most * y / reach);
        }
    } else {
        const int reach = corner * y + (most - corner) * x;
        if (corner * most < reach) {
            x = s8(corner * most * x / reach);
            y = s8(corner * most * y / reach);
        }
    }
    *stickX = signX * x;
    *stickY = signY * y;
}

static void ClampTrigger(u8* trigger) {
    if (*trigger <= gPadClampRegion.mLowTrigger) {
        *trigger = 0;
    } else {
        if (gPadClampRegion.mHighTrigger < *trigger) *trigger = gPadClampRegion.mHighTrigger;
        *trigger -= gPadClampRegion.mLowTrigger;
    }
}

void PADClamp(PADStatus* status) {
    for (int i = 0; i < kPadNumChannels; i++, status++) {
        if (status->mError != kPadNone) continue;
        PadClampStick(&status->mStickX, &status->mStickY, gPadClampRegion.mStickMost, gPadClampRegion.mStickCorner,
                      gPadClampRegion.mStickDead);
        PadClampStick(&status->mCStickX, &status->mCStickY, gPadClampRegion.mCStickMost, gPadClampRegion.mCStickCorner,
                      gPadClampRegion.mCStickDead);
        ClampTrigger(&status->mLeft);
        ClampTrigger(&status->mRight);
    }
}
