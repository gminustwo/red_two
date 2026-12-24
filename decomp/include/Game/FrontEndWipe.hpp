#pragma once

#include "Game/FrontEnd.hpp"
#include "types.h"

// (0x7FD7AE04 to 0x7FD7B71F) What runs over the picture from one screen of the menus to the next: a strip with a soft edge,
// behind it the new screen. struct FrontEndWipe is in Game/FrontEnd.hpp.

// A function for a kind of wipe; the game keeps them as pointers to member functions.
struct FrontEndWipeStep {
    s32 mOffset;
    s32 mVirtual;                   // -1 for a function that isn't
    void (*mStep)(FrontEndWipe*);

    void Call(FrontEndWipe* wipe) {
#ifdef __MWERKS__
        typedef void (FrontEndWipe::*Method)();
        (wipe->**reinterpret_cast<Method*>(this))();
#else
        mStep(wipe);
#endif
    }
};
CHECK_SIZEOF(FrontEndWipeStep, 0xC);

extern FrontEndWipeStep lbl_7FDE6488[2];    // starts one
extern FrontEndWipeStep lbl_7FDE64B8[2];    // runs it for a frame

void fn_7FD7AF48(FrontEndWipe* wipe, s32 kind, u8 flipped);
void WipeVerticalBegin(FrontEndWipe* wipe);
void WipeVerticalUpdate(FrontEndWipe* wipe);
void WipeCircularBegin(FrontEndWipe* wipe);
void WipeCircularUpdate(FrontEndWipe* wipe);
