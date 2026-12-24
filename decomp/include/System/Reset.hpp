#pragma once

#include "types.h"

struct PADStatus;

// Starting the console again, with its own button or with START, X and B.
void ResetInit();
void ResetVideoReady();                         // from now on there is a picture to end
void ResetReadPad(const PADStatus* status);     // the first controller's buttons
void ResetUpdate();                             // once each frame: starts the console again if somebody asked for it
void ResetConsole(bool hot, bool toMenu);       // toMenu: to the console's own menu, only with hot; doesn't return

extern bool gResetWanted;
extern bool gResetPressed;
extern bool gResetVideoReady;
extern bool (*gResetAllowed)();                 // whether it may happen now; nobody sets it
extern bool gResetHeld;
extern u32 gResetHeldSince;                     // ticks
