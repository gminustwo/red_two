#include "Sdk/OS.hpp"

extern u8* gArenaHi;
extern u8* gArenaLo;

u8* OSGetArenaHi() { return gArenaHi; }
u8* OSGetArenaLo() { return gArenaLo; }
void OSSetArenaHi(u8* hi) { gArenaHi = hi; }
void OSSetArenaLo(u8* lo) { gArenaLo = lo; }
