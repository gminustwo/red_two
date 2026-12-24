#include "Sdk/DVD.hpp"
#include "Sdk/OSReset.hpp"

// The head of the program on the disc that loads games
struct LoaderHeader {
    char mDate[16];
    u32 mEntry;                     // +0x10
    u32 mSize;                      // +0x14
    u32 mRebootSize;                // +0x18: a second part behind the first, for this
    u32 x1c_;
};
CHECK_SIZEOF(LoaderHeader, 0x20);

const s32 kLoaderOnDisc = 0x2440;

// Memory that outlives the restart
#ifdef __MWERKS__
u32 gResetCode : 0x817FFFFC;
u32 gResetMenu : 0x817FFFF8;
u8 gRebooted : 0x800030E2;
#else
#define gResetCode (*reinterpret_cast<u32*>(0x817FFFFC))
#define gResetMenu (*reinterpret_cast<u32*>(0x817FFFF8))
#define gRebooted (*reinterpret_cast<u8*>(0x800030E2))
#endif
#define REBOOT_CODE reinterpret_cast<u8*>(0x81300000)

LoaderHeader gRebootHeader;
volatile BOOL gRebootDiscReady;

// Assembly in the game, as the memory behind it is another program now
#ifdef __MWERKS__
asm void RebootRun(register u8* code) {
    fralloc
    bl OSDisableInterrupts
    bl ICFlashInvalidate
    sync
    isync
    mtlr code
    blr
}
#else
void RebootRun(u8* code) {
    OSDisableInterrupts();
    ICFlashInvalidate();
    __builtin_ppc_sync();
    __builtin_ppc_isync();
    reinterpret_cast<void (*)()>(code)();
}
#endif

void RebootDiscReady(s32, DVDCommandBlock*) { gRebootDiscReady = true; }

static inline void ReadLoader(DVDCommandBlock* block, void* to, u32 size, s32 offset) {
    while (!gRebootDiscReady) {}
    fn_8003AD8C(block, to, size, kLoaderOnDisc + offset, nullptr);
    while (true) {
        switch (static_cast<const volatile DVDCommandBlock*>(block)->mStatus) {
        case 0:
            return;
        case 1:
            break;
        case -1:
        case 2:
        case 3:
        case 4:
        case 5:
        case 6:
        case 7:
        case 8:
        case 9:
        case 10:
        case 11:
            OSDoHotReset(gResetCode);
            break;
        }
    }
}

void OSReboot(u32 code, BOOL menu) {
    OSContext context;
    OSDisableInterrupts();
    gResetCode = code;
    gResetMenu = 0;
    gRebooted = true;
    OSClearContext(&context);
    OSSetCurrentContext(&context);
    DVDInit();
    fn_8003B498(RebootDiscReady);
    if (!fn_8003B3B4()) OSDoHotReset(gResetCode);
    OSMaskInterrupts(0xFFFFFFE0);
    OSUnmaskInterrupts(0x400);
    OSEnableInterrupts();

    DVDCommandBlock header;
    ReadLoader(&header, &gRebootHeader, sizeof(LoaderHeader), 0);
    const s32 offset = gRebootHeader.mSize + sizeof(LoaderHeader);
    const u32 size = (gRebootHeader.mRebootSize + 31) & ~31;
    DVDCommandBlock block;
    ReadLoader(&block, REBOOT_CODE, size, offset);
    ICInvalidateRange(reinterpret_cast<u32>(REBOOT_CODE), size);
    RebootRun(REBOOT_CODE);
}
