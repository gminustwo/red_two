#include "System/System.hpp"

#include "Sdk/OS.hpp"
#include "Sdk/Start.hpp"
#include "System/Heap.hpp"
#include "System/Memory.hpp"
#include "System/File.hpp"
#include "System/Log.hpp"
#include "System/Pad.hpp"
#include "System/Reset.hpp"
#include "System/Thread.hpp"

extern u32 lbl_80095CA0[2];
extern bool lbl_80095CA8;                   // whether the picture is progressive
extern void (*_ctors[])();                  // the static constructors, up to a null

int main(int argc, char** argv) {
    // paint the end of the stack, presumably to see how deep it gets
    MemSet(lbl_8009C1D4, 0xFF, 0x400);
    PADSetSpec(4);
    PADInit();
    VIInit();
    LogInit();
    ResetInit();
    lbl_80095CA8 = false;
    ARInit(lbl_80095CA0, 2);
    ARQInit();
    AIInit(nullptr);
    LCEnable();
    HeapInit();
    ThreadInit();
    PadInit();

    SysGame game;
    SysGetConfig(kSysGame, &game, sizeof(game));
    FileInit();
    game.mStart();
    for (;;) {}
}

bool SysIsProgressive() { return lbl_80095CA8; }

void SysSetProgressive(bool on) {
    OSSetProgressiveMode(on ? 1 : 0);
    lbl_80095CA8 = on;
}

void SysInit() {
    DVDInit();
    HeapInit();
    OSReport("Calling static initializers (_ctors == 0x%08x)\n", _ctors);
    for (void (**ctor)() = _ctors; *ctor; ctor++) (*ctor)();
}
