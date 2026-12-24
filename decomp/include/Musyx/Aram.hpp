#pragma once

#include "Musyx/Hardware.hpp"

// The sound memory: samples grow up from its start, the buffers of streams down from its end.

void fn_8002625C(u32 source, u32 dest, u32 bytes, u32 highPriority, SoundMemoryCallback callback, u32 user);    // copies
void fn_800263F4();                                             // waits until everything has been copied
void fn_80026404(u32 bytes);                                    // starts it with so much of the memory
u32 fn_80026638(u32 samples, u32 bytes);                        // adds samples; their address
void fn_800266A0(u32 samples, u32 bytes);                       // and gives them back, the last ones first
void fn_800266B8();                                             // no streams' buffers yet
