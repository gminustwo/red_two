#pragma once

#include "Sdk/OS.hpp"
#include "types.h"

// Paged memory: 16 MB at 0x7F000000, of which some pages are in main memory and the others in audio memory (ARAM).
// The game proper lives there. A page has a slot in ARAM once it was written out or brought in.
enum {
    kVMBase = 0x7F000000,
    kVMSize = 0x1000000,
    kVMPageSize = 0x1000,
};

// A page's worth of main memory.
struct VMFrame {
    enum { kAddress = 0x0FFFFFFF, kLocked = 0x10000000 };

    VMFrame* mNext;         // among the free ones
    u8* mPage;              // the page it holds, or null
    u32 mState;             // the physical address, and kLocked when it must stay where it is
};
CHECK_SIZEOF(VMFrame, 0xC);

// A page's worth of ARAM.
struct VMSlot {
    enum {
        kFree = 0x0000,
        kStored = 0x4000,   // holds the only copy of a page
        kClean = 0x8000,    // the page is in main memory and still the same
        kDirty = 0xC000,    // the page is in main memory and may have been written to
        kTaken = 0xF000,    // between two lists
        kStateMask = 0xF000,
    };
    enum { kNone = 0xFFFF };

    u16 mNext;
    u16 mPrev;
    u16 mState;             // the lower 12 bits: unknown, only cleared
    u16 x06_;
    u8* mPage;
};
CHECK_SIZEOF(VMSlot, 0xC);

// The processor's own page table.
struct VMTableEntry {
    u32 mUpper;             // 0x80000000 valid, 0x3F the page's upper bits
    u32 mLower;             // the physical address, 0x80 written to, 3 read only
};
struct VMTableGroup {
    VMTableEntry mEntries[8];
};
CHECK_SIZEOF(VMTableGroup, 0x40);

// A program as the tools make it. Where a part doesn't exist its address is 0.
struct DolHeader {
    u32 mTextOffsets[7];                                    // in the file
    u32 mDataOffsets[11];
    u32 mTexts[7];                                          // +0x48: addresses
    u32 mDatas[11];                                         // +0x64
    u32 mTextSizes[7];                                      // +0x90
    u32 mDataSizes[11];                                     // +0xAC
    u32 mBss;                                               // +0xD8
    u32 mBssSize;
    u32 mEntry;                                             // +0xE0
    u8 xe4_[0x1C];
};
CHECK_OFFSETOF(DolHeader, mBss, 0xD8);
CHECK_SIZEOF(DolHeader, 0x100);

extern VMTableGroup* gVMTable;
extern u32 gVMFramesAddress;                                // physical, of the first frame
extern u32 gVMFrameBytes;
extern u32 gVMFrameCount;
extern u32 gVMAramBase;
extern u32 gVMAramSize;
extern u8* gVMRangeStart;                                   // the part of the paged memory that is left for a heap
extern u8* gVMRangeEnd;
extern VMSlot* gVMSlots;
extern u16 gVMFree;                                         // first slots of the lists, by state
extern u16 gVMDirty;
extern u16 gVMClean;
extern u16 gVMStored;
extern u16 gVMStoredCount;
extern u16 gVMDirtyCount;
extern u16 gVMFreeCount;
extern u16* gVMSlotOf;                                      // every page's slot
extern VMFrame* gVMFrames;
extern VMFrame* gVMFreeFrames;
extern OSErrorHandler gVMDsiHandler;                        // for the faults that aren't ours
extern OSErrorHandler gVMIsiHandler;
extern u32 gVMRandom;
extern bool gVMReady;

void VMSetup(const void*, u32 aramBase, u32 aramSize, u32 frameBytes);
void VMGetRange(u8** start, u8** end);
u32 VMRoom();                                               // bytes of ARAM left, less 64 KB
u32 fn_800094D8();                                          // bytes of ARAM that can be written: free slots and dirty ones

void VMInit(VMTableGroup* table);
u32 VMProgramRange(const DolHeader* program, u32* end);     // its lowest address, and the end of the highest part
void VMLoadProgram(const DolHeader* program);               // every part to its place
void VMInstallDsiVector(OSErrorHandler handler);            // src/System/VMVectors.cpp: the handler for faults at 0x7xxxxxxx
void VMInstallIsiVector(OSErrorHandler handler);
u32 VMInitSlots(void* memory, u32 aramBase, u32 aramSize, u32 vmSize);     // the bytes used, with mSlotOf behind it
u16 VMTakeSlot();                                           // kNone when there is nothing left
void VMUnlinkSlot(u16 slot);
void VMMarkDirty(u16 slot, u8* page);
VMFrame* VMFindFrame(const void* page);
bool VMPageOut(VMFrame* frame);                             // false when ARAM is full
u32 VMPageIn(void* page, bool write, bool fresh, bool lock);         // the page's physical address
void VMDsiPager(u16 error, OSContext* context, ...);
void VMIsiPager(u16 error, OSContext* context, ...);

u32 VMLockPage(void* page, bool fresh);                     // fresh: its old contents don't matter
void VMUnlockPage(void* page);
void VMPageOutRange(void* start, u32 size);
void VMDiscardPage(void* page);
void VMDiscardRange(void* start, u32 size);                 // only the pages that are wholly inside
