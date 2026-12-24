#pragma once

#include "types.h"

// Small helpers of the sound system, and what starts it.

struct SynthVoice;

typedef s32 (*ServiceCompare)(const void* key, const void* entry);

u16 fn_800250A8();                                              // a random number
s16 fn_800250C8(u16 angle);                                     // the sine of a 4096th of a turn, 0x7FFF for 1
void* fn_80025134(const void* key, const void* table, s32 count, s32 size, ServiceCompare compare);     // binary search
void fn_800251CC(u32* time);                                    // from milliseconds to the unit of the clock
void fn_800251DC(u32* time, SynthVoice* voice);                 // from the voice's ticks
u32 fn_80025224(u32 time);                                      // to milliseconds
