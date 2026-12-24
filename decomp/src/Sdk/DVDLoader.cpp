#include "Sdk/DVD.hpp"

#include "Sdk/Mem.hpp"

// Does what the console's own loader does with a disc: reads who it is, its header and its table of files.

struct DVDLoaderHeader {            // the disc from +0x420 on
    u32 mProgram;
    u32 mTable;                     // +0x04: where the file table is on the disc
    u32 mTableLength;
    u32 mTableMaxLength;
    void* mTableTo;                 // +0x10
    u8 x14_[0xC];
};
CHECK_SIZEOF(DVDLoaderHeader, 0x20);

u8 gDvdLoaderHeader[0x3F];
DVDCommandBlock gDvdLoaderBlock;
s32 gDvdLoaderStep;
DVDLoaderHeader* gDvdHeader;
DVDDiskID* gDvdLoaderDiscID;

#define ALIGN_32(address) ((reinterpret_cast<u32>(address) + 31) & ~31)

void DVDLoaderRead(s32 result, DVDCommandBlock* block) {
    if (result > 0) {
        switch (gDvdLoaderStep) {
        case 0:
            gDvdLoaderStep = 1;
            fn_8003AD8C(block, gDvdHeader, sizeof(DVDLoaderHeader), 0x420, DVDLoaderRead);
            break;
        case 1:
            gDvdLoaderStep = 2;
            fn_8003AD8C(block, gDvdHeader->mTableTo, (gDvdHeader->mTableLength + 31) & ~31, gDvdHeader->mTable, DVDLoaderRead);
            break;
        }
    } else if (result != -1 && result == -4) {          // the disc was changed
        gDvdLoaderStep = 0;
        fn_8003AF30();
        fn_8003AE5C(block, gDvdLoaderDiscID, DVDLoaderRead);
    }
}

void DVDLoadFileTable() {
    u8 id[0x3F];
    OSGetArenaHi();
    OSBootInfo* boot;
    DVDDiskID* disc;
    gDvdLoaderDiscID = reinterpret_cast<DVDDiskID*>(ALIGN_32(id));
    gDvdHeader = reinterpret_cast<DVDLoaderHeader*>(ALIGN_32(gDvdLoaderHeader));
    fn_8003AF30();
    fn_8003AE5C(&gDvdLoaderBlock, gDvdLoaderDiscID, DVDLoaderRead);
    while (fn_8003AFC0() != 0) {}
    boot = reinterpret_cast<OSBootInfo*>(0x80000000);
    disc = reinterpret_cast<DVDDiskID*>(0x80000000);
    boot->mFileTable = gDvdHeader->mTableTo;
    boot->mFileTableMaxLength = gDvdHeader->mTableMaxLength;
    fn_8000538C(disc, gDvdLoaderDiscID, sizeof(DVDDiskID));
    OSReport("\n");
    OSReport("  Game Name ... %c%c%c%c\n", disc->mGame[0], disc->mGame[1], disc->mGame[2], disc->mGame[3]);
    OSReport("  Company ..... %c%c\n", disc->mCompany[0], disc->mCompany[1]);
    OSReport("  Disk # ...... %d\n", disc->mNumber);
    OSReport("  Game ver .... %d\n", disc->mVersion);
    OSReport("  Streaming ... %s\n", disc->mStreaming == 0 ? "OFF" : "ON");
    OSReport("\n");
    OSSetArenaHi(static_cast<u8*>(gDvdHeader->mTableTo));
}
