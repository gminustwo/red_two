#pragma once

#include "types.h"

// The serial line that printed text goes to on the development hardware. 0 when it worked.
u32 InitializeUART(u32 baud);
u32 ReadUARTN(void* to, u32 size);
s32 WriteUARTN(void* text, u32 size);
