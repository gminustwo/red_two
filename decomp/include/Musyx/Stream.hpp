#pragma once

#include "Musyx/Sound.hpp"

// Sound that the game brings itself. A stream's buffer has a copy in the sound memory, which a voice plays in turns;
// the game fills what has been played.

// MusyX's u32 was an unsigned long, and its literals were not: the compiler treats a mix of the two in its own way.
#define kNoStream 0xFFFFFFFFUL
enum { kStreamAdpcm = 1, kStreamStopped = 0x10000, kStreamManual = 0x20000 };   // sndStreamAllocEx's flags: not started; the
                                                                                // game calls sndStreamARAMUpdate itself

void StreamsInit();
void StreamsHandle();
void fn_80012D04();                                             // nothing
void StreamKill(u32 number);                                    // its voice was taken away
