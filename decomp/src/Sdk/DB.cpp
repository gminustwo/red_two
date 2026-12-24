#include "Sdk/OS.hpp"

// What a debugger on the development hardware and the program share, at a fixed place

struct DBInterface {
    BOOL mPresent;
    u32 mExceptions;                // +0x04: the debugger wants those
    u32 mDestination;               // +0x08: where they go, a physical address
};

DBInterface* gDB;
BOOL gDBVerbose;

void DBExceptionDestination();

void DBInit() {
    gDB = reinterpret_cast<DBInterface*>(0x80000040);
    reinterpret_cast<DBInterface*>(0x80000040)->mDestination = reinterpret_cast<u32>(DBExceptionDestination) - 0x80000000;
    gDBVerbose = true;
}

void DBExceptionDestinationAux() {
    const u32 physical = *reinterpret_cast<u32*>(0xC0);
    OSContext* const context = reinterpret_cast<OSContext*>(physical + 0x80000000);
    OSReport("DBExceptionDestination\n");
    OSDumpContext(context);
    PPCHalt();
}

// Reached with the translation of addresses off, which it turns on. Assembly in the game; the test runs cannot check that.
#ifdef __MWERKS__
asm void DBExceptionDestination() {
    nofralloc
    mfmsr r3
    ori r3, r3, 0x30
    mtmsr r3
    b DBExceptionDestinationAux
}
#else
void DBExceptionDestination() {
    __builtin_ppc_mtmsr(__builtin_ppc_mfmsr() | 0x30);
    DBExceptionDestinationAux();
}
#endif

BOOL DBIsExceptionMarked(u8 exception) { return gDB->mExceptions & 1 << exception; }

void DBPrintf(const char* format, ...) {}
