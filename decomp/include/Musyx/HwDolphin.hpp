#pragma once

#include "types.h"

// The console's side of the sound system: what plays, the sound processor and interrupts.

typedef void (*MixCallback)();

u32 fn_80026ADC(MixCallback callback, u32 flags, u32* mixFrequency);        // sets up what plays; false: no memory
void fn_80026BA8();                                             // and starts it
s16* fn_80026BC8();                                             // the buffer that is to be filled now
u32 fn_80026BF4(u32 flags);                                     // starts the sound processor
void salCtrlDsp(s16* out);                                      // has it make the next 5 milliseconds
u32 fn_80026D28();                                              // microseconds since the last buffer started
void fn_80026D74();                                             // interrupts off for the first time
void fn_80026E10();                                             // interrupts off, and on; these can't be nested
void fn_80026E30();
