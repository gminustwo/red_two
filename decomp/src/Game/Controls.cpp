#include "Game/Controls.hpp"

#include "Game/Demo.hpp"
#include "System/Memory.hpp"
#include "System/Pad.hpp"

Controls gControls;

extern bool lbl_80095D68;           // only ever cleared here

void ControlsRead() {
    const Pad* pad = PadGet(0);
    const u16* map;
    u32 held = 0;
    if (pad->mChecked) {
        map = gControls.mMap;
        for (int i = 0; i < Controls::kNumButtons; i++) {
            held |= pad->mHeld & (1 << i) ? *map : 0;
            map++;
        }
        gControls.mStickX = pad->mStickX;
        gControls.mStickY = -pad->mStickY;
        gControls.mCStickX = pad->mCStickX;
        gControls.mCStickY = -pad->mCStickY;
        gControls.mAnalogA = pad->mAnalogA;
        gControls.mAnalogB = pad->mAnalogB;
        gControls.mLeft = pad->mLeft;
        gControls.mRight = pad->mRight;
        const u32 changed = gControls.mHeld ^ u16(held);
        gControls.mPressed = u16(held) & changed;
        gControls.mHeld = held;
    } else {
        gControls.mPressed = 0;
    }
}

bool ControlsStick(f32* x, f32* y) {
    if (x) *x = gControls.mStickX;
    if (y) *y = gControls.mStickY;
    return true;
}

bool ControlsAxisValue(f32* value, u32 axis) {
    switch (axis) {
        case kAxisStickX: *value = gControls.mStickX; break;
        case kAxisStickY: *value = gControls.mStickY; break;
        case kAxisCStickX: *value = gControls.mCStickX; break;
        case kAxisCStickY: *value = gControls.mCStickY; break;
        case kAxisAnalogA: *value = gControls.mAnalogA; break;
        case kAxisAnalogB: *value = gControls.mAnalogB; break;
        case kAxisLeft: *value = gControls.mLeft; break;
        case kAxisRight: *value = gControls.mRight; break;
    }
    return true;
}

f32 ControlsSetAxis(u32 axis, f32 value) {
    f32 old;                        // stays unset for an axis there isn't
    switch (axis) {
        case kAxisStickX: old = gControls.mStickX; gControls.mStickX = value; break;
        case kAxisStickY: old = gControls.mStickY; gControls.mStickY = value; break;
        case kAxisCStickX: old = gControls.mCStickX; gControls.mCStickX = value; break;
        case kAxisCStickY: old = gControls.mCStickY; gControls.mCStickY = value; break;
        case kAxisAnalogA: old = gControls.mAnalogA; gControls.mAnalogA = value; break;
        case kAxisAnalogB: old = gControls.mAnalogB; gControls.mAnalogB = value; break;
        case kAxisLeft: old = gControls.mLeft; gControls.mLeft = value; break;
        case kAxisRight: old = gControls.mRight; gControls.mRight = value; break;
    }
    return old;
}

bool ControlsHeldOf(u32* held, u32 buttons) {
    if (held) *held = gControls.mHeld & buttons;
    return true;
}

bool ControlsHeld(u32 buttons) {
    if (gControls.mHeld & buttons) return true;
    return false;
}

bool ControlsPressed(u32 buttons) {
    if (gControls.mPressed & buttons) return true;
    return false;
}

bool ControlsInit() {
    for (long i = 0; i < Controls::kNumButtons; i++) gControls.mPlainMap[i] = 1 << i;
    MemSet(&gControls, 0, 0x28);
    gControls.mMap = gControls.mPlainMap;
    lbl_80095D68 = false;
    return true;
}

void fn_7FC07C08() {}

static inline bool Pressed(u32 buttons) { return gControls.mPressed & buttons ? true : false; }

bool ControlsTick(f32) {
    ControlsRead();
    if (lbl_80096350) {
        if (Pressed(0x1F00)) {      // A, B, X, Y or Start
            DemoEnd(true);
        } else {
            DemoClearControls(&gControls);
        }
    }
    return true;
}
