#pragma once

#include "types.h"

// Playing samples higher and lower

u16 PitchUpOne(u16 pitch);                      // a half tone
u32 PitchOfKey(u8 key, u32 sample);             // 0x1000 is the mixer's rate; sample: SynthVoice::mSampleRate, or -1
