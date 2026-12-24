#include "Game/GameModes.hpp"
#include "System/Memory.hpp"
#include "System/System.hpp"

static const SysMemory sMemory = {0xA00000, 0x600000, "rogue2vm.dol", 0x180000};

u32 SysGetConfig(s32 what, void* out, u32 size) {
    switch (what) {
        case kSysMemory:
            MemCopy(out, &sMemory, size);
            return sizeof(sMemory);
        case kSysGame:
            static_cast<SysGame*>(out)->mStart = GameMain;
            static_cast<SysGame*>(out)->mPriority = 24;
            static_cast<SysGame*>(out)->mStackSize = 0x2000;
            return sizeof(SysGame);
        case kSysResources:
            *static_cast<const char**>(out) = "/Rogue2";
            return 4;
        default:
            return 0;
    }
}
