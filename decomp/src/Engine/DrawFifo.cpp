#include "Engine/DrawFifo.hpp"

#include "Sdk/OS.hpp"
#include "System/Heap.hpp"
#include "System/Memory.hpp"

enum FifoKind { kFifoNone, kFifoWhole, kFifoShort };        // which of the level's is in use

GXFifoObj gFifoWhole;
GXFifoObj gFifoShort;                                    // without the end that is lent out
GXFifoObj* gFifoFirst;                                   // the one from before the level
u8* gFifoMemory;
u32 gFifoSize;
u32 gFifoShortSize;
s32 gFifoKind;
s32 gFifoOldKind;
void* gFifoLent;
GXFifoObj* gFifoOld;

void fn_7FD2B934(u32 size) {
    gFifoFirst = fn_80031A34();
    MemClear(&gFifoWhole, sizeof(gFifoWhole));
    MemClear(&gFifoShort, sizeof(gFifoShort));
    size = (size + 31) & ~31;
    gFifoMemory = static_cast<u8*>(HeapAlloc(size + 64, 0));
    fn_80031128(&gFifoWhole, gFifoMemory, size);
    fn_80031204(&gFifoWhole, size - 0x4000, size / 2);
    DrawFifoUse(&gFifoWhole);
    gFifoSize = size;
    gFifoKind = kFifoWhole;
}

void fn_7FD2B9D8() {
    DrawFifoUse(gFifoFirst);
    HeapFree(gFifoMemory);
    gFifoMemory = nullptr;
    gFifoFirst = nullptr;
    gFifoSize = 0;
    gFifoKind = kFifoNone;
}

u8* fn_7FD2BA18(u32* size) {
    if (gFifoKind == kFifoWhole) {
        *size = gFifoSize;
        gFifoOld = &gFifoWhole;
    } else if (gFifoKind == kFifoShort) {
        *size = gFifoShortSize;
        gFifoOld = &gFifoShort;
    } else {
        *size = 0;
        return nullptr;
    }
    DrawFifoUse(gFifoFirst);
    gFifoOldKind = gFifoKind;
    gFifoKind = kFifoNone;
    return gFifoMemory;
}

void fn_7FD2BAA4() {
    if (gFifoOld) {
        DrawFifoUse(gFifoOld);
        gFifoOld = nullptr;
        gFifoKind = gFifoOldKind;
    }
}

void* fn_7FD2BAE0(u32 size) {
    gFifoShortSize = (gFifoSize - (size + 33)) & ~31;
    u8* const memory = gFifoMemory + (gFifoSize - size);
    fn_80031128(&gFifoShort, gFifoMemory, gFifoShortSize);
    fn_80031204(&gFifoShort, gFifoShortSize - 0x4000, gFifoShortSize / 2);
    DrawFifoUse(&gFifoShort);
    gFifoLent = memory;
    gFifoKind = kFifoShort;
    return memory;
}

void fn_7FD2BB6C(void*) {
    DrawFifoUse(&gFifoWhole);
    gFifoLent = nullptr;
    gFifoKind = kFifoWhole;
}

void DrawFifoUse(GXFifoObj* fifo) {
    const u32 size = fn_800316C8(fifo);
    DCInvalidateRange(reinterpret_cast<u32>(fn_800316C0(fifo)), size);
    fn_80032B44();
    u8 overHigh;
    u8 underLow;
    u8 readIdle;
    u8 commandIdle;
    u8 breakpoint;
    readIdle = commandIdle = 0;
    while (!commandIdle || !readIdle) fn_800315C4(&overHigh, &underLow, &readIdle, &commandIdle, &breakpoint);
    GXFifoObj* const cpu = fn_80031A34();
    GXFifoObj* const chip = fn_80031A3C();
    fn_80031498(cpu);
    fn_80031594(chip);
    fn_80031210(fifo);
    fn_80031320(fifo);
}
