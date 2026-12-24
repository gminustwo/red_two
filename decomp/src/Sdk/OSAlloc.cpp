#include "Sdk/OS.hpp"

// A block of a heap, free or not, with its header in front.
struct HeapCell {
    HeapCell* mPrev;
    HeapCell* mNext;
    s32 mSize;                      // with the header
};

static const u32 kCellHeader = 32;
static const u32 kSmallestCell = 64;

struct HeapDescriptor {
    s32 mSize;                      // -1 while the heap doesn't exist
    HeapCell* mFree;                // sorted by address
    HeapCell* mUsed;
};

extern volatile s32 gCurrentHeap;
extern HeapDescriptor* gHeapDescriptors;
extern s32 gNumHeapDescriptors;
extern void* gHeapArenaStart;
extern void* gHeapArenaEnd;

#define ALIGN_UP(x) ((x) + 31 & ~31)
#define ALIGN_DOWN(x) ((x) & ~31)
#define IS_ALIGNED(x) (((x) & 31) == 0)

static inline HeapCell* CellPush(HeapCell* list, HeapCell* cell) {
    cell->mNext = list;
    cell->mPrev = nullptr;
    if (list) list->mPrev = cell;
    return cell;
}

static inline HeapCell* CellRemove(HeapCell* list, HeapCell* cell) {
    if (cell->mNext) cell->mNext->mPrev = cell->mPrev;
    if (!cell->mPrev) return cell->mNext;
    cell->mPrev->mNext = cell->mNext;
    return list;
}

HeapCell* CellInsert(HeapCell* list, HeapCell* cell) {
    HeapCell* prev;
    HeapCell* next;
    for (next = list, prev = nullptr; next; prev = next, next = next->mNext) {
        if (cell <= next) break;
    }
    cell->mNext = next;
    cell->mPrev = prev;
    if (next) {
        next->mPrev = cell;
        if (reinterpret_cast<u8*>(cell) + cell->mSize == reinterpret_cast<u8*>(next)) {
            cell->mSize += next->mSize;
            next = next->mNext;
            cell->mNext = next;
            if (next) next->mPrev = cell;
        }
    }
    if (prev) {
        prev->mNext = cell;
        if (reinterpret_cast<u8*>(prev) + prev->mSize == reinterpret_cast<u8*>(cell)) {
            prev->mSize += cell->mSize;
            prev->mNext = next;
            if (next) next->mPrev = prev;
        }
        return list;
    }
    return cell;
}

void* OSAllocFromHeap(s32 heap, u32 size) {
    HeapDescriptor* const descriptor = &gHeapDescriptors[heap];
    const s32 needed = ALIGN_UP(size + kCellHeader);
    HeapCell* cell;
    for (cell = descriptor->mFree; cell; cell = cell->mNext) {
        if (needed <= cell->mSize) break;
    }
    if (!cell) return nullptr;

    const s32 rest = cell->mSize - needed;
    if (rest < kSmallestCell) {
        descriptor->mFree = CellRemove(descriptor->mFree, cell);
    } else {
        cell->mSize = needed;
        HeapCell* const left = reinterpret_cast<HeapCell*>(reinterpret_cast<u8*>(cell) + needed);
        left->mSize = rest;
        left->mPrev = cell->mPrev;
        left->mNext = cell->mNext;
        if (left->mNext) left->mNext->mPrev = left;
        if (left->mPrev)
            left->mPrev->mNext = left;
        else
            descriptor->mFree = left;
    }
    descriptor->mUsed = CellPush(descriptor->mUsed, cell);
    return reinterpret_cast<u8*>(cell) + kCellHeader;
}

void OSFreeToHeap(s32 heap, void* memory) {
    HeapCell* const cell = reinterpret_cast<HeapCell*>(static_cast<u8*>(memory) - kCellHeader);
    HeapDescriptor* const descriptor = &gHeapDescriptors[heap];
    descriptor->mUsed = CellRemove(descriptor->mUsed, cell);
    descriptor->mFree = CellInsert(descriptor->mFree, cell);
}

s32 OSSetCurrentHeap(s32 heap) {
    const s32 old = gCurrentHeap;
    gCurrentHeap = heap;
    return old;
}

u8* OSInitAlloc(u8* lo, u8* hi, s32 maxHeaps) {
    const u32 size = maxHeaps * sizeof(HeapDescriptor);
    gHeapDescriptors = reinterpret_cast<HeapDescriptor*>(lo);
    gNumHeapDescriptors = maxHeaps;
    for (s32 i = 0; i < gNumHeapDescriptors; i++) {
        HeapDescriptor* const descriptor = &gHeapDescriptors[i];
        descriptor->mSize = -1;
        descriptor->mFree = descriptor->mUsed = nullptr;
    }
    gCurrentHeap = -1;
    lo = reinterpret_cast<u8*>(gHeapDescriptors) + size;
    lo = reinterpret_cast<u8*>(ALIGN_UP(u32(lo)));
    gHeapArenaStart = lo;
    gHeapArenaEnd = reinterpret_cast<void*>(ALIGN_DOWN(u32(hi)));
    return lo;
}

s32 OSCreateHeap(u8* lo, u8* hi) {
    HeapCell* const cell = reinterpret_cast<HeapCell*>(ALIGN_UP(u32(lo)));
    hi = reinterpret_cast<u8*>(ALIGN_DOWN(u32(hi)));
    for (s32 i = 0; i < gNumHeapDescriptors; i++) {
        HeapDescriptor* const descriptor = &gHeapDescriptors[i];
        if (descriptor->mSize < 0) {
            descriptor->mSize = hi - reinterpret_cast<u8*>(cell);
            cell->mPrev = nullptr;
            cell->mNext = nullptr;
            cell->mSize = descriptor->mSize;
            descriptor->mFree = cell;
            descriptor->mUsed = nullptr;
            return i;
        }
    }
    return -1;
}

#define CHECK_HEAP(condition, text, line) \
    if (!(condition)) { \
        OSReport("OSCheckHeap: Failed " text " in %d", line); \
        return -1; \
    }

#define CHECK_CELL(line) \
    CHECK_HEAP(gHeapArenaStart <= cell && cell < gHeapArenaEnd, "InRange(cell, ArenaStart, ArenaEnd)", line) \
    CHECK_HEAP(IS_ALIGNED(u32(cell)), "OFFSET(cell, ALIGNMENT) == 0", line + 1) \
    CHECK_HEAP(!cell->mNext || cell->mNext->mPrev == cell, "cell->next == NULL || cell->next->prev == cell", line + 2) \
    CHECK_HEAP(kSmallestCell <= cell->mSize, "MINOBJSIZE <= cell->size", line + 3) \
    CHECK_HEAP(IS_ALIGNED(cell->mSize), "OFFSET(cell->size, ALIGNMENT) == 0", line + 4)

s32 OSCheckHeap(s32 heap) {
    s32 total = 0;
    s32 free = 0;
    CHECK_HEAP(gHeapDescriptors, "HeapArray", 0x37D)
    CHECK_HEAP(0 <= heap && heap < gNumHeapDescriptors, "0 <= heap && heap < NumHeaps", 0x37E)
    HeapDescriptor* const descriptor = &gHeapDescriptors[heap];
    CHECK_HEAP(0 <= descriptor->mSize, "0 <= hd->size", 0x381)

    HeapCell* cell;
    CHECK_HEAP(!descriptor->mUsed || !descriptor->mUsed->mPrev, "hd->allocated == NULL || hd->allocated->prev == NULL", 0x383)
    for (cell = descriptor->mUsed; cell; cell = cell->mNext) {
        CHECK_CELL(0x386)
        total += cell->mSize;
        CHECK_HEAP(0 < total && total <= descriptor->mSize, "0 < total && total <= hd->size", 0x38D)
    }

    CHECK_HEAP(!descriptor->mFree || !descriptor->mFree->mPrev, "hd->free == NULL || hd->free->prev == NULL", 0x395)
    for (cell = descriptor->mFree; cell; cell = cell->mNext) {
        CHECK_CELL(0x398)
        CHECK_HEAP(!cell->mNext || reinterpret_cast<char*>(cell) + cell->mSize < reinterpret_cast<char*>(cell->mNext),
                   "cell->next == NULL || (char*) cell + cell->size < (char*) cell->next", 0x39D)
        total += cell->mSize;
        free += cell->mSize - kCellHeader;
        CHECK_HEAP(0 < total && total <= descriptor->mSize, "0 < total && total <= hd->size", 0x3A1)
    }
    CHECK_HEAP(total == descriptor->mSize, "total == hd->size", 0x3A8)
    return free;
}
