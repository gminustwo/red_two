#pragma once

#include "types.h"

// The usual CRC-32, but not inverted before or after: the caller does that.
u32 Crc32(u32 crc, const void* data, u32 size);
