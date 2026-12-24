#include "Musyx/Hardware.hpp"

void* fn_80026E50(u32 size) { return gSoundHooks.mAlloc(size); }

void fn_80026E78(void* memory) { gSoundHooks.mFree(memory); }
