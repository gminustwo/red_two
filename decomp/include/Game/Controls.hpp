#pragma once

#include "types.h"

// What ControlsAxisValue and ControlsSetAxis take.
enum ControlsAxis {
    kAxisStickX, kAxisStickY, kAxisCStickX, kAxisCStickY, kAxisAnalogA, kAxisAnalogB, kAxisLeft, kAxisRight
};

// Buttons, for ControlsHeld and ControlsPressed.
enum {
    kPadLeft = 1,
    kPadRight = 2,
    kPadDown = 4,
    kPadUp = 8,
    kPadZ = 0x10,
    kPadR = 0x20,
    kPadL = 0x40,
    kPadA = 0x100,
    kPadB = 0x200,
    kPadX = 0x400,
    kPadY = 0x800,
    kPadStart = 0x1000
};

// The first controller, with its buttons renamed by a table.
struct Controls {
    enum { kNumButtons = 16 };

    f32 mStickX;
    f32 mStickY;
    f32 mCStickX;
    f32 mCStickY;
    f32 mAnalogA;                   // +0x10
    f32 mAnalogB;
    f32 mLeft;                      // +0x18: triggers
    f32 mRight;
    u16 mPressed;                   // +0x20: new in this frame
    u16 mHeld;                      // +0x22
    const u16* mMap;                // +0x24: for each button of the controller the bits it stands for
    u16 mPlainMap[kNumButtons];     // +0x28: every button for itself, the only map there is
};
CHECK_OFFSETOF(Controls, mMap, 0x24);
CHECK_SIZEOF(Controls, 0x48);

extern Controls gControls;

void ControlsRead();
bool ControlsStick(f32* x, f32* y);                 // both may be null
bool ControlsAxisValue(f32* value, u32 axis);
f32 ControlsSetAxis(u32 axis, f32 value);           // returns the old value
bool ControlsHeldOf(u32* held, u32 buttons);
bool ControlsHeld(u32 buttons);
bool ControlsPressed(u32 buttons);
bool ControlsInit();
void fn_7FC07C08();
bool ControlsTick(f32 dt);
