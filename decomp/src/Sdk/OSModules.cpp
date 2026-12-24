#include "Sdk/OS.hpp"

struct ModuleQueue {
    void* mFirst;
    void* mLast;
};

// In low memory: the list of loaded modules, and their names.
#ifdef __MWERKS__
ModuleQueue gModules : 0x800030C8;
void* gModuleNames : 0x800030D0;
#else
#define gModules (*reinterpret_cast<ModuleQueue*>(0x800030C8))
#define gModuleNames (*reinterpret_cast<void**>(0x800030D0))
#endif

void OSInitModules() {
    gModules.mFirst = gModules.mLast = nullptr;
    gModuleNames = nullptr;
}
