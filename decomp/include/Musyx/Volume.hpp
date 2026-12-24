#pragma once

#include "types.h"

// The volumes of a voice in the left, right and surround channels, then the same for both effects. table: 0 for the
// steeper curve of DLS sounds, else volumes as squares. pan: 0 to 0x7F0000 from left to right, 0x800000:
// all in the surround channel. span: 0 to 0x7F0000 from front to back. delay: the ears differ in time, which needs less
// difference in volume. matrix: the effect B's place takes the two channels behind.
extern const f32 lbl_80063104[129];     // (n / 127) squared, the last one twice

void CalcVolumes(u8 table, f32* out, f32 volume, u32 pan, u32 span, f32 auxA, f32 auxB, u32 delay, u32 matrix);
