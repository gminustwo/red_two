#pragma once

#include "Sdk/OS.hpp"

// The time base counts a quarter of the bus clock, 40.5 million a second, from the year 2000 on.

#ifdef __MWERKS__
u32 gBusClock : 0x800000F8;
#else
#define gBusClock (*reinterpret_cast<u32*>(0x800000F8))
#endif

#define TICKS_PER_SECOND (gBusClock / 4)
#define TICKS_OF_US(us) ((us) * (TICKS_PER_SECOND / 125000) / 8)
#define MS_OF_TICKS(ticks) ((ticks) / (TICKS_PER_SECOND / 1000))
#define TICKS_OF_MS(ms) ((ms) * (TICKS_PER_SECOND / 1000))

s64 OSGetSystemTime();              // corrected by what the clock was set to
