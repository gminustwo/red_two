#include "Sdk/GXCommand.hpp"
#include "Sdk/GXFifo.hpp"

#include "Sdk/Mem.hpp"
#include "Sdk/OS.hpp"

// Commands collected in memory, for the chip to run later: a list takes the place of the processor's end of the FIFO.

struct GXListFifo {                 // the front of a GXFifoObj
    u8* mBase;
    u8* mTop;
    u32 mSize;
    u32 mHigh;
    u32 mLow;
    u8* mRead;                      // +0x14
    u8* mWrite;
    u32 mDistance;                  // +0x1C
    u8 mWrapped;
};
CHECK_SIZEOF(GXListFifo, 0x24);

GXListFifo gGxListFifo;
GXData gGxListSaved;                // the library's copy as it was before the list
GXFifoObj* gGxListOldFifo;

void fn_80037410(void* list, u32 size) {
    GXFifoObj* const old = fn_80031A34();
    if (gGx->mDirty != 0) fn_800330A4();
    if (gGx->mSaveDisplayList) fn_8000538C(&gGxListSaved, gGx, sizeof(GXData));

    gGxListFifo.mBase = static_cast<u8*>(list);
    gGxListFifo.mTop = static_cast<u8*>(list) + size - 4;
    gGxListFifo.mSize = size;
    gGxListFifo.mDistance = 0;
    gGxListFifo.mRead = static_cast<u8*>(list);
    gGxListFifo.mWrite = static_cast<u8*>(list);
    gGx->mInDisplayList = 1;
    fn_80031498(old);
    gGxListOldFifo = old;
    fn_80031210(reinterpret_cast<GXFifoObj*>(&gGxListFifo));
}

static inline u32 Wrapped(u32 writeAt) { return writeAt >> 26 & 1; }

u32 fn_800374D8() {
    if (gGx->mDirty != 0) fn_800330A4();
    const u8 wrapped = Wrapped(gGxPi[5]);
    GXSaveCpuFifo(reinterpret_cast<GXFifoObj*>(&gGxListFifo));
    fn_80031210(gGxListOldFifo);
    if (gGx->mSaveDisplayList) {
        const BOOL enabled = OSDisableInterrupts();
        const u32 cpEnable = gGx->mCpEnable;
        fn_8000538C(gGx, &gGxListSaved, sizeof(GXData));
        gGx->mCpEnable = cpEnable;
        OSRestoreInterrupts(enabled);
    }
    gGx->mInDisplayList = 0;
    if (!wrapped) return gGxListFifo.mDistance;
    return 0;                       // it was too long
}

void fn_800375AC(const void* list, u32 size) {
    if (gGx->mDirty != 0) fn_800330A4();
    if (*reinterpret_cast<u32*>(gGx) != 0) GXSendEmptyVertices();       // mFlushVertices and mNoFlush in one
    gGxFifo.mU8 = 0x40;
    gGxFifo.mU32 = reinterpret_cast<u32>(list);
    gGxFifo.mU32 = size;
}
