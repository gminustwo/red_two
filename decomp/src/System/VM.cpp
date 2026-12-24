#include "System/VM.hpp"

#include "System/Memory.hpp"

#define PI_INTMR (*reinterpret_cast<volatile u32*>(0xCC003004))
#define DSP_CSR (*reinterpret_cast<volatile u16*>(0xCC00500A))

enum { kToAram = 0, kFromAram = 1 };
enum { kPiDsp = 0x40, kDspAramDone = 0x20 };

// Instructions that C++ has no words for.
#ifdef __MWERKS__
#define FLUSH_TLB(address) { const register void* page_ = (address); asm { tlbie page_; sync } }
#define READ_FAULT(cause, address) \
    register u32 cause; register void* address; asm { mfdsisr cause; mfdar address }
#define TLBIE(address) { const register void* page_ = (address); asm { tlbie page_ } }
// Where the page table is, and that addresses at 0x7xxxxxxx use it
static inline void SetTable(register u32 table) {
    register u32 none = 0;
    asm { mtsr 7, none; mtspr SDR1, table }
}
#else
void tlbie(const void* address);            // stand-ins: there are no such functions in the game
void SetTable(u32 table);
#define FLUSH_TLB(address) { tlbie(address); __sync_synchronize(); }
#define TLBIE(address) tlbie(address)
#define READ_FAULT(cause, address) \
    const u32 cause = __builtin_ppc_mfspr(18); void* const address = reinterpret_cast<void*>(__builtin_ppc_mfspr(19));
#endif

enum { kTableGroups = 1024, kCached = 0x80000000, kProgramLoaded = 0x80100000, kProgramSize = 0x300000 };

#define PAGE_INDEX(address) ((u32(address) - kVMBase) >> 12)
#define PAGE_START(address) reinterpret_cast<u8*>(u32(address) & ~0xFFF)
#define IS_PAGED(address) (u32(address) >> 28 == 7)

static inline VMTableEntry* TableEntry(const void* address) {
    VMTableGroup* group = &gVMTable[u32(address) >> 12 & 0x3FF];
    return &group->mEntries[u32(address) >> 22 & 7];
}

static inline bool IsNone(u16 slot) { return slot == VMSlot::kNone; }

static inline void PushFrame(VMFrame* frame) {
    frame->mPage = nullptr;
    frame->mNext = gVMFreeFrames;
    gVMFreeFrames = frame;
}

// Copies a page to or from ARAM and waits for it, behind the back of whoever else uses the ARAM's interrupt.
static inline void CopyPage(u32 type, u32 address, u16 slot) {
    const u32 aram = gVMAramBase + slot * kVMPageSize;
    const u32 mask = PI_INTMR;
    PI_INTMR = mask & ~kPiDsp;
    PPCSync();
    while (ARGetDMAStatus()) {}
    const bool pending = (DSP_CSR & kDspAramDone) != 0;
    PPCSync();
    ARStartDMA(type, address, aram, kVMPageSize);
    while (ARGetDMAStatus()) {}
    if (!pending) DSP_CSR = (DSP_CSR & 0xFF57) | kDspAramDone;
    PPCSync();
    PI_INTMR = mask;
}

u32 VMInitSlots(void* memory, u32 aramBase, u32 aramSize, u32 vmSize) {
    const u32 count = aramSize >> 12;
    gVMSlots = static_cast<VMSlot*>(memory);
    gVMAramBase = aramBase;
    gVMAramSize = aramSize;
    gVMSlots[0].mPrev = VMSlot::kNone;
    gVMSlots[0].mState = VMSlot::kFree;
    u32 i;
    for (i = 1; i < count; i++) {
        gVMSlots[i - 1].mNext = i;
        gVMSlots[i].mPrev = i - 1;
        gVMSlots[i].mState = VMSlot::kFree;
    }
    gVMFree = 0;
    gVMSlots[i - 1].mNext = VMSlot::kNone;
    gVMStored = VMSlot::kNone;
    gVMClean = VMSlot::kNone;
    gVMDirty = VMSlot::kNone;
    gVMStoredCount = 0;
    gVMDirtyCount = 0;
    gVMFreeCount = count;

    const u32 slotBytes = count * sizeof(VMSlot);
    const u32 pages = vmSize >> 12;
    gVMSlotOf = reinterpret_cast<u16*>(static_cast<u8*>(memory) + slotBytes);
    for (i = 0; i < pages; i++) gVMSlotOf[i] = VMSlot::kNone;
    OSReport("ARAM management at 0x%08x, effective address ARAM mapping at 0x%08x\n", gVMSlots, gVMSlotOf);
    return slotBytes + pages * sizeof(u16);
}

u16 VMTakeSlot() {
    u16 slot;
    if (gVMFree != VMSlot::kNone) {
        slot = gVMFree;
        gVMFree = gVMSlots[slot].mNext;
        if (gVMFree != VMSlot::kNone) gVMSlots[gVMFree].mPrev = VMSlot::kNone;
        gVMFreeCount--;
    } else if (gVMDirty != VMSlot::kNone) {     // its page loses it, and gets a new one when it has to go
        gVMSlotOf[PAGE_INDEX(gVMSlots[gVMDirty].mPage)] = VMSlot::kNone;
        slot = gVMDirty;
        gVMDirty = gVMSlots[slot].mNext;
        if (gVMDirty != VMSlot::kNone) gVMSlots[gVMDirty].mPrev = VMSlot::kNone;
        gVMDirtyCount--;
    } else if (gVMClean != VMSlot::kNone) {
        gVMSlotOf[PAGE_INDEX(gVMSlots[gVMClean].mPage)] = VMSlot::kNone;
        slot = gVMClean;
        gVMClean = gVMSlots[slot].mNext;
        if (gVMClean != VMSlot::kNone) gVMSlots[gVMClean].mPrev = VMSlot::kNone;
    } else {
        return VMSlot::kNone;
    }
    gVMSlots[slot].mState = (gVMSlots[slot].mState & ~VMSlot::kStateMask) | VMSlot::kTaken;
    return slot;
}

void VMUnlinkSlot(u16 index) {
    VMSlot* slot = &gVMSlots[index];
    if ((slot->mState & VMSlot::kStateMask) == VMSlot::kTaken) return;

    switch (slot->mState & VMSlot::kStateMask) {
    case VMSlot::kFree: gVMFreeCount--; break;
    case VMSlot::kDirty: gVMDirtyCount--; break;
    }

    if (slot->mPrev != VMSlot::kNone) {
        gVMSlots[slot->mPrev].mNext = slot->mNext;
    } else {
        u16* list;
        switch (slot->mState & VMSlot::kStateMask) {
        case VMSlot::kFree: list = &gVMFree; break;
        case VMSlot::kStored: list = &gVMStored; break;
        case VMSlot::kClean: list = &gVMClean; break;
        case VMSlot::kDirty: list = &gVMDirty; break;
        }
        *list = slot->mNext;
    }
    if (slot->mNext != VMSlot::kNone) gVMSlots[slot->mNext].mPrev = slot->mPrev;

    if ((slot->mState & VMSlot::kStateMask) != VMSlot::kFree) gVMSlotOf[PAGE_INDEX(slot->mPage)] = VMSlot::kNone;
    if ((slot->mState & VMSlot::kStateMask) == VMSlot::kStored) gVMStoredCount--;
}

static inline void SetState(u16 slot, u16 state) {
    gVMSlots[slot].mState = (gVMSlots[slot].mState & ~VMSlot::kStateMask) | state;
}

static inline void MarkDirty(u16 slot, u8* page) {
    VMUnlinkSlot(slot);
    gVMSlots[slot].mState = (gVMSlots[slot].mState & ~VMSlot::kStateMask) | VMSlot::kDirty;
    gVMSlots[slot].mNext = gVMDirty;
    gVMSlots[slot].mPrev = VMSlot::kNone;
    gVMDirtyCount++;
    if (gVMDirty != VMSlot::kNone) gVMSlots[gVMDirty].mPrev = slot;
    gVMDirty = slot;
    gVMSlotOf[PAGE_INDEX(page)] = slot;
    gVMSlots[slot].mPage = page;
}

void VMMarkDirty(u16 slot, u8* page) { MarkDirty(slot, page); }

static inline void MarkStored(u16 slot, u8* page) {
    VMUnlinkSlot(slot);
    SetState(slot, VMSlot::kStored);
    gVMSlots[slot].mNext = gVMStored;
    gVMSlots[slot].mPrev = VMSlot::kNone;
    if (gVMStored != VMSlot::kNone) gVMSlots[gVMStored].mPrev = slot;
    gVMStored = slot;
    gVMSlotOf[PAGE_INDEX(page)] = slot;
    gVMSlots[slot].mPage = page;
    gVMStoredCount++;
}

static inline void MarkClean(u16 slot, u8* page) {
    VMUnlinkSlot(slot);
    SetState(slot, VMSlot::kClean);
    gVMSlots[slot].mNext = gVMClean;
    gVMSlots[slot].mPrev = VMSlot::kNone;
    if (gVMClean != VMSlot::kNone) gVMSlots[gVMClean].mPrev = slot;
    gVMClean = slot;
    gVMSlotOf[PAGE_INDEX(page)] = slot;
    gVMSlots[slot].mPage = page;
}

static inline void MarkFree(u16 slot) {
    VMUnlinkSlot(slot);
    SetState(slot, VMSlot::kFree);
    gVMSlots[slot].mNext = gVMFree;
    gVMSlots[slot].mPrev = VMSlot::kNone;
    gVMFreeCount++;
    if (gVMFree != VMSlot::kNone) gVMSlots[gVMFree].mPrev = slot;
    gVMFree = slot;
}

VMFrame* VMFindFrame(const void* page) {
    for (u32 i = 0; i < gVMFrameCount; i++) {
        if (page == gVMFrames[i].mPage) return &gVMFrames[i];
    }
    return nullptr;
}

bool VMPageOut(VMFrame* frame) {
    u16 slot;
    const u32 address = frame->mState & VMFrame::kAddress;
    slot = gVMSlotOf[PAGE_INDEX(frame->mPage)];
    const bool isNew = IsNone(slot);
    if (isNew) {
        slot = VMTakeSlot();
        if (slot == VMSlot::kNone) return false;
    }

    VMTableEntry* entry = TableEntry(frame->mPage);
    entry->mUpper = 0;
    PPCSync();
    FLUSH_TLB(frame->mPage);
    if (entry->mLower & 0x80 || isNew) {
        DCStoreRange(0x80000000 + address, kVMPageSize);
        CopyPage(kToAram, address, slot);
    }
    MarkStored(slot, frame->mPage);
    return true;
}

u32 VMPageIn(void* page, bool write, bool fresh, bool lock) {
    VMTableEntry* entry = TableEntry(page);

    VMFrame* frame;
    if (gVMFreeFrames) {
        frame = gVMFreeFrames;
        gVMFreeFrames = gVMFreeFrames->mNext;
    } else {        // any frame that isn't locked
        do {
            gVMRandom *= 0xA8351D63;
            const u32 pick = gVMRandom >> 6 & 0xFFFF;
            frame = &gVMFrames[pick % gVMFrameCount];
        } while (frame->mState & VMFrame::kLocked);
    }

    page = PAGE_START(page);
    const u32 physical = frame->mState & VMFrame::kAddress;
    if (frame->mPage && !VMPageOut(frame)) {
    outOfMemory:
        OSReport("*** FATAL VM ERROR: Out of ARAM memory.\n");
        PPCHalt();
    }
    frame->mPage = static_cast<u8*>(page);
    DCInvalidateRange(0x80000000 + physical, kVMPageSize);
    ICInvalidateRange(0x80000000 + physical, kVMPageSize);

    u16 slot = gVMSlotOf[PAGE_INDEX(page)];
    if (slot == VMSlot::kNone) {
        slot = VMTakeSlot();
        if (slot == VMSlot::kNone) goto outOfMemory;
    }
    if (!write) {
        MarkClean(slot, static_cast<u8*>(page));
    } else {
        MarkDirty(slot, static_cast<u8*>(page));
    }
    if (!fresh) CopyPage(kFromAram, physical, slot);

    entry->mLower = physical;
    if (!write) entry->mLower |= 3;         // the first write to it is to be noticed
    entry->mUpper = 0x80000000 | (u32(page) >> 22 & 0x3F);
    PPCSync();
    FLUSH_TLB(page);
    if (lock) frame->mState |= VMFrame::kLocked;
    return physical;
}

void VMDsiPager(u16 error, OSContext* context, ...) {
    enum { kNotMapped = 0x40000000, kProtected = 0x08000000, kStore = 0x02000000 };

    if (error == 2) {
        READ_FAULT(cause, address);
        if (cause & kNotMapped) {
            if (IS_PAGED(address)) {
                VMPageIn(address, (cause & kStore) != 0, false, false);
                return;
            }
        } else if ((cause & (kProtected | kStore)) == (kProtected | kStore) && IS_PAGED(address)) {
            // the first write to a page: what ARAM has of it is out of date from now on
            VMTableEntry* entry = TableEntry(address);
            entry->mUpper &= ~0x80000000;
            PPCSync();
            entry->mLower &= ~3;
            PPCSync();
            entry->mUpper |= 0x80000000;
            PPCSync();
            FLUSH_TLB(address);
            const u16 slot = gVMSlotOf[PAGE_INDEX(address)];
            if (slot != VMSlot::kNone) VMMarkDirty(slot, PAGE_START(address));
            return;
        }
        OSDumpContext(context);
        if (cause & kStore)
            OSReport("*** DSI Exception: Instruction at 0x%08x wrote to memory at 0x%08x\n", context->mSrr0, address);
        else
            OSReport("*** DSI Exception: Instruction at 0x%08x read from memory at 0x%08x\n", context->mSrr0, address);
    }
    if (gVMDsiHandler)
        gVMDsiHandler(error, context);
    else
        PPCHalt();
}

void VMIsiPager(u16 error, OSContext* context, ...) {
    if (error == 3) {
        void* const address = reinterpret_cast<void*>(context->mSrr0);
        if (IS_PAGED(address)) {
            VMPageIn(address, false, false, false);
            return;
        }
        OSDumpContext(context);
        OSReport("*** ISI Exception: Illegal instruction fetch at 0x%08x\n", context->mSrr0);
    }
    if (gVMIsiHandler)
        gVMIsiHandler(error, context);
    else
        PPCHalt();
}

u32 VMLockPage(void* page, bool fresh) {
    const BOOL enabled = OSDisableInterrupts();
    VMFrame* frame;
    u32 physical;
    if ((frame = VMFindFrame(page)) != nullptr) {
        frame->mState |= VMFrame::kLocked;
        physical = frame->mState & VMFrame::kAddress;
    } else {
        physical = VMPageIn(page, false, fresh, true);
    }
    OSRestoreInterrupts(enabled);
    return physical;
}

void VMUnlockPage(void* page) {
    const BOOL enabled = OSDisableInterrupts();
    VMFindFrame(page)->mState &= ~VMFrame::kLocked;
    OSRestoreInterrupts(enabled);
}

static inline void PageOutPage(u8* page) {
    const BOOL enabled = OSDisableInterrupts();
    VMFrame* frame = VMFindFrame(page);
    if (frame && !(frame->mState & VMFrame::kLocked) && VMPageOut(frame)) PushFrame(frame);
    OSRestoreInterrupts(enabled);
}

static inline void PageOutBetween(u32 start, u32 end) {
    u8* page = PAGE_START(start);
    u8* const last = reinterpret_cast<u8*>(end);
    for (; page < last; page += kVMPageSize) PageOutPage(page);
}

void VMPageOutRange(void* start, u32 size) {
    u8* page = PAGE_START(start);
    u8* const end = static_cast<u8*>(start) + size;
    for (; page < end; page += kVMPageSize) PageOutPage(page);
}

void VMDiscardPage(void* page) {
    const BOOL enabled = OSDisableInterrupts();
    VMFrame* frame = VMFindFrame(page);
    if (frame) {
        if (frame->mState & VMFrame::kLocked) {
            OSRestoreInterrupts(enabled);
            return;
        }
        TableEntry(page)->mUpper = 0;
        PPCSync();
        FLUSH_TLB(page);
        PushFrame(frame);
    }

    const u16 slot = gVMSlotOf[PAGE_INDEX(page)];
    if (slot != VMSlot::kNone) MarkFree(slot);
    OSRestoreInterrupts(enabled);
}

void VMDiscardRange(void* start, u32 size) {
    u8* page = reinterpret_cast<u8*>((u32(start) + 0xFFF) & ~0xFFF);
    u8* const end = reinterpret_cast<u8*>((u32(start) + size) & ~0xFFF);
    for (; page < end; page += kVMPageSize) VMDiscardPage(page);
}

static inline u32 PhysicalOf(const void* address) { return u32(address) - kCached; }

void VMInit(VMTableGroup* table) {
    const BOOL enabled = OSDisableInterrupts();
    VMInstallDsiVector(VMDsiPager);
    gVMDsiHandler = nullptr;
    VMInstallIsiVector(VMIsiPager);
    gVMIsiHandler = nullptr;
    gVMReady = true;
    gVMTable = table;
    for (u32 i = 0; i < kTableGroups; i++) {
        for (u32 j = 0; j < 8; j++) gVMTable[i].mEntries[j].mUpper = 0;
    }
    PPCSync();
    SetTable(PhysicalOf(gVMTable));
    u32 page = kVMBase;
    for (u32 i = 0; i < kVMSize / kVMPageSize; i++) {
        TLBIE(reinterpret_cast<const void*>(page));
        page += kVMPageSize;
    }
    PPCSync();
    OSRestoreInterrupts(enabled);
}

#define WHOLE_LINES(size) ((size) + 31 & ~31)

u32 VMProgramRange(const DolHeader* program, u32* end) {
    u32 from = 0xFFFFFFFF;
    u32 to = 0;
    u32 i;
    for (i = 0; i < 7; i++) {
        if (program->mTexts[i]) {
            if (program->mTexts[i] < from) from = program->mTexts[i];
            if (program->mTexts[i] + WHOLE_LINES(program->mTextSizes[i]) > to) {
                to = program->mTexts[i] + WHOLE_LINES(program->mTextSizes[i]);
            }
        }
    }
    for (i = 0; i < 11; i++) {
        if (program->mDatas[i]) {
            if (program->mDatas[i] < from) from = program->mDatas[i];
            if (program->mDatas[i] + WHOLE_LINES(program->mDataSizes[i]) > to) {
                to = program->mDatas[i] + WHOLE_LINES(program->mDataSizes[i]);
            }
        }
    }
    if (program->mBss < from) from = program->mBss;
    if (program->mBss + WHOLE_LINES(program->mBssSize) > to) to = program->mBss + WHOLE_LINES(program->mBssSize);
    *end = to;
    return from;
}

void VMLoadProgram(const DolHeader* program) {
    u32 i;
    u32 size;
    for (i = 0; i < 7; i++) {
        if (program->mTexts[i]) {
            size = WHOLE_LINES(program->mTextSizes[i]);
            OSReport("Copying %d bytes of text section data to 0x%08x...\n", size, program->mTexts[i]);
            MemCopy(reinterpret_cast<void*>(program->mTexts[i]),
                    reinterpret_cast<const u8*>(program) + program->mTextOffsets[i], size);
            DCFlushRange(reinterpret_cast<void*>(program->mTexts[i]), size);
            ICInvalidateRange(program->mTexts[i], size);
        }
    }
    for (i = 0; i < 11; i++) {
        if (program->mDatas[i]) {
            size = WHOLE_LINES(program->mDataSizes[i]);
            OSReport("Copying %d bytes of data section data to 0x%08x...\n", size, program->mDatas[i]);
            MemCopy(reinterpret_cast<void*>(program->mDatas[i]),
                    reinterpret_cast<const u8*>(program) + program->mDataOffsets[i], size);
            DCFlushRange(reinterpret_cast<void*>(program->mDatas[i]), size);
        }
    }
    if (program->mBssSize) {
        OSReport("Clearing VM BSS area at 0x%08x (%d)...\n", program->mBss, program->mBssSize);
        DCZeroRange(reinterpret_cast<void*>(program->mBss), program->mBssSize);
        DCFlushRange(reinterpret_cast<void*>(program->mBss), program->mBssSize);
    }
    OSReport("VM Data copy finished.\n");
}

void VMSetup(const void*, u32 aramBase, u32 aramSize, u32 frameBytes) {
    u8* lo = OSGetArenaLo();
    u8* const hi = OSGetArenaHi();
    OSReport("--- GSYS VM init ---\nOriginal arena: 0x%08x - 0x%08x\n", lo, hi);
    DolHeader* const program = reinterpret_cast<DolHeader*>(OSGetArenaHi() - kProgramSize);
    MemCopy(program, reinterpret_cast<const void*>(u32(kProgramLoaded)), kProgramSize);

    gVMFrameBytes = frameBytes;
    OSReport("VM memory management table is at 0x%08x\n", lo);
    gVMFrames = reinterpret_cast<VMFrame*>(lo);
    gVMFrameCount = gVMFrameBytes >> 12;
    lo += gVMFrameCount * sizeof(VMFrame);
    u8* const table = lo + WHOLE_LINES(VMInitSlots(lo, aramBase, aramSize, kVMSize));
    gVMFreeFrames = gVMFrames;
    gVMTable = reinterpret_cast<VMTableGroup*>(u32(table) + 0xFFFF & ~0xFFFF);
    gVMFramesAddress = u32(reinterpret_cast<u8*>(gVMTable) + 0x10000) - kCached;
    u32 i;
    u32 address = gVMFramesAddress;
    for (i = 1; i < gVMFrameCount; i++) {
        gVMFrames[i - 1].mNext = &gVMFrames[i];
        gVMFrames[i - 1].mState = address;
        address += kVMPageSize;
        gVMFrames[i - 1].mPage = nullptr;
    }
    gVMFrames[i - 1].mNext = nullptr;
    gVMFrames[i - 1].mState = address;
    gVMFrames[i - 1].mPage = nullptr;
    VMInit(gVMTable);
    OSReport("%d bytes of virtual memory setup at 0x%08x using %d bytes of physical memory at 0x%08x\n",
             kVMSize, kVMBase, gVMFrameBytes, gVMFramesAddress);

    u32 end;
    const u32 start = VMProgramRange(program, &end);
    VMLoadProgram(program);
    PageOutBetween(start, end);
    if (end < kCached) {
        gVMRangeStart = reinterpret_cast<u8*>(u32(kVMBase));
        gVMRangeEnd = reinterpret_cast<u8*>(start & ~31);
        OSReport("User VM heap reserved from 0x%08x to 0x%08x\n", gVMRangeStart, gVMRangeEnd);
    } else {
        gVMRangeEnd = nullptr;
        gVMRangeStart = nullptr;
    }
    lo = reinterpret_cast<u8*>(gVMFramesAddress) + gVMFrameBytes + kCached;
    OSSetArenaLo(lo);
    OSReport("Truncated arena: 0x%08x - 0x%08x\n", lo, hi);
    OSReport("--- GSYS VM init done ---\n");
}

void VMGetRange(u8** start, u8** end) {
    *start = gVMRangeStart;
    *end = gVMRangeEnd;
}

u32 VMRoom() {
    const u32 used = (gVMStoredCount + 16) * kVMPageSize;
    if (used > gVMAramSize) return 0;
    return gVMAramSize - used;
}

u32 fn_800094D8() { return (gVMDirtyCount + gVMFreeCount) * kVMPageSize; }
