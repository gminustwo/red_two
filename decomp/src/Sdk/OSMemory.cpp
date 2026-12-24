#include "Sdk/OS.hpp"

u32 OSGetPhysicalMemSize() { return reinterpret_cast<OSBootInfo*>(0x80000000)->mMemorySize; }
