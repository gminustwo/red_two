#include "Sdk/Stdlib.hpp"

#include "Sdk/Mem.hpp"

// malloc's memory. A heap is cut into blocks; the free ones are in a ring. What asks for 76 bytes or less gets a cell of a
// chunk, a block divided into cells of one size.

struct Heap;
struct Chunk;

enum { kBlockUsed = 2, kPreviousUsed = 4, kBlockFlags = 0xF };      // in a block's mSize; sizes are multiples of 16

struct Block {
    u32 mSize;                                  // with this header; also the last word of a free block
    u32 mHeap;                                  // the lowest bit is set: a cell has its chunk there
    Block* mPrevious;                           // in the ring; from here on the memory of a used one
    Block* mNext;
};
CHECK_SIZEOF(Block, 0x10);

struct Heap {
    Heap* mPrevious;
    Heap* mNext;
    u32 x08_;
    u32 x0C_;
    u32 mLargest;                               // no free block is larger
    u32 mSize;                                  // the last word of the heap is where the ring begins, null when it's empty
};
CHECK_SIZEOF(Heap, 0x18);

struct Cell {
    Chunk* mChunk;
    Cell* mNext;                                // the next free one; the memory of a used one
};

struct Chunk {
    Chunk* mPrevious;
    Chunk* mNext;
    u32 mCellSize;
};
CHECK_SIZEOF(Chunk, 0xC);

struct ChunkPool {
    Chunk* mChunks;
    Cell* mFree;
    u32 mUsed;                                  // cells
};

const u32 gCellSizes[4] = {12, 28, 44, 76};
ChunkPool gChunkPools[4];
Heap* gHeaps;
int gHeapReady;

int fn_8004FE78(void* memory, u32 size);         // a new heap in this memory: 0 no room, 1 the first, 2 one more
void fn_80050504(Block* block, u32 size, Heap* heap, int previousUsed, int used);
void fn_80050554(Heap* heap, Block* block);
void* fn_80050394(u32 size);

#define BLOCK_SIZE(block) ((block)->mSize & ~kBlockFlags)
#define RING(heap) (*reinterpret_cast<Block**>(reinterpret_cast<char*>(heap) + BLOCK_SIZE(heap) - 4))
#define AFTER(block, size) reinterpret_cast<Block*>(reinterpret_cast<char*>(block) + (size))
#define LAST_WORD(block, size) (*reinterpret_cast<u32*>(reinterpret_cast<char*>(block) + (size) - 4))
#define BLOCK_OF(memory) reinterpret_cast<Block*>(reinterpret_cast<char*>(memory) - 8)
#define HEAP_OF(block) reinterpret_cast<Heap*>((block)->mHeap & ~1)

// Cuts a block in two
static inline void Divide(Block* block, u32 size) {
    const int isFree = !(block->mSize & kBlockUsed);
    const u32 whole = BLOCK_SIZE(block);
    Block* const rest = AFTER(block, size);
    Heap* const owner = HEAP_OF(block);
    const int previousUsed = block->mSize & kPreviousUsed;
    fn_80050504(block, size, owner, previousUsed, !isFree);
    fn_80050504(rest, whole - size, owner, !isFree, !isFree);
    if (isFree) {
        rest->mNext = block->mNext;
        rest->mNext->mPrevious = rest;
        rest->mPrevious = block;
        block->mNext = rest;
    }
}

// Takes the first free block with enough room and gives back what it doesn't need of it
Block* fn_800506CC(Heap* heap, u32 size) {
    Block* const first = RING(heap);
    if (first == nullptr) return nullptr;

    Block* block = first;
    u32 blockSize = BLOCK_SIZE(block);
    u32 largest = blockSize;
    while (blockSize < size) {
        block = block->mNext;
        blockSize = BLOCK_SIZE(block);
        if (largest < blockSize) largest = blockSize;
        if (block == first) {
            heap->mLargest = largest;
            return nullptr;
        }
    }

    if (blockSize - size >= 0x60) {
        Divide(block, size);
    }

    RING(heap) = block->mNext;
    const u32 flags = block->mSize;
    block->mSize = flags | kBlockUsed;
    AFTER(block, flags & ~kBlockFlags)->mSize |= kPreviousUsed;
    Block** const ring = &RING(heap);
    if (*ring == block) *ring = block->mNext;
    if (*ring == block) {
        *ring = nullptr;
        heap->mLargest = 0;
    } else {
        block->mNext->mPrevious = block->mPrevious;
        block->mPrevious->mNext = block->mNext;
    }
    return block;
}

// Joins a free block with the one in front of it, if that is free too
static inline Block* JoinPrevious(Block* block, Block** ring) {
    if (!(block->mSize & kPreviousUsed)) {
        const u32 size = LAST_WORD(block, 0);
        if (size & kBlockUsed) return block;

        Block* const previous = reinterpret_cast<Block*>(reinterpret_cast<char*>(block) - size);
        previous->mSize &= kBlockFlags;
        previous->mSize |= (size + BLOCK_SIZE(block)) & ~kBlockFlags;
        if (!(previous->mSize & kBlockUsed)) LAST_WORD(previous, size + BLOCK_SIZE(block)) = size + BLOCK_SIZE(block);
        if (*ring == block) *ring = (*ring)->mNext;
        block->mNext->mPrevious = block->mPrevious;
        block->mNext->mPrevious->mNext = block->mNext;
        return previous;
    }
    return block;
}

void fn_8005044C(Block* block, Block** ring);

// Frees a block: it goes to the front of the ring, together with free neighbors
void fn_80050554(Heap* heap, Block* block) {
    const u32 size = BLOCK_SIZE(block);
    block->mSize &= ~kBlockUsed;
    AFTER(block, size)->mSize &= ~kPreviousUsed;
    LAST_WORD(block, size) = size;

    Block** const ring = &RING(heap);
    if (*ring) {
        block->mPrevious = (*ring)->mPrevious;
        block->mPrevious->mNext = block;
        block->mNext = *ring;
        (*ring)->mPrevious = block;
        *ring = block;
        *ring = JoinPrevious(*ring, ring);
        fn_8005044C(*ring, ring);
    } else {
        *ring = block;
        block->mPrevious = block;
        block->mNext = block;
    }
    if (heap->mLargest < BLOCK_SIZE(*ring)) heap->mLargest = BLOCK_SIZE(*ring);
}

void fn_80050504(Block* block, u32 size, Heap* heap, int previousUsed, int used) {
    block->mHeap = reinterpret_cast<u32>(heap) | 1;
    block->mSize = size;
    if (previousUsed) block->mSize |= kPreviousUsed;
    if (used) {
        block->mSize |= kBlockUsed;
        AFTER(block, size)->mSize |= kPreviousUsed;
    } else {
        LAST_WORD(block, size) = size;
    }
}

// Joins a free block with the one behind it, if that is free too
void fn_8005044C(Block* block, Block** ring) {
    Block* const next = AFTER(block, BLOCK_SIZE(block));
    if (next->mSize & kBlockUsed) return;

    const u32 whole = BLOCK_SIZE(block) + BLOCK_SIZE(next);
    block->mSize &= kBlockFlags;
    block->mSize |= whole & ~kBlockFlags;
    if (!(block->mSize & kBlockUsed)) LAST_WORD(block, whole) = whole;
    if (!(block->mSize & kBlockUsed)) {
        AFTER(block, whole)->mSize &= ~kPreviousUsed;
    } else {
        AFTER(block, whole)->mSize |= kPreviousUsed;
    }
    if (*ring == next) *ring = (*ring)->mNext;
    if (*ring == next) *ring = nullptr;
    next->mNext->mPrevious = next->mPrevious;
    next->mPrevious->mNext = next->mNext;
}

Heap* fn_80050444(u32 size) { return nullptr; }          // would make one more heap

static inline Heap* FirstHeap(u32 size) {
    Heap* const heap = gHeaps ? gHeaps : fn_80050444(size);
    return heap;
}

static inline void* MemoryOf(Block* block) {
    char* const memory = reinterpret_cast<char*>(block) + 8;
    return memory;
}

void* fn_80050394(u32 size) {
    size += 8;
    size = (size + 15) & ~15;
    if (size < 0x60) size = 0x60;
    Heap* heap = FirstHeap(size);
    if (heap == nullptr) return nullptr;

    Block* block;
    for (;;) {
        if (size <= heap->mLargest) {
            Block* const found = fn_800506CC(heap, size);
            block = found;
            if (found) {
                gHeaps = heap;
                break;
            }
        }
        heap = heap->mNext;
        if (heap == gHeaps) return nullptr;
    }
    return MemoryOf(block);
}

// Divides a new chunk into cells
void fn_80050260(Chunk* chunk, Chunk* previous, Chunk* next, u32 pool, Cell* cells, u32 size) {
    chunk->mPrevious = previous;
    chunk->mNext = next;
    chunk->mCellSize = gCellSizes[pool];
    const u32 step = gCellSizes[pool] + 4;
    const u32 count = size / step;
    char* at = reinterpret_cast<char*>(cells);
    for (u32 i = 0; i < count - 1; i++) {
        char* const next = at + step;
        reinterpret_cast<Cell*>(at)->mChunk = chunk;
        reinterpret_cast<Cell*>(at)->mNext = reinterpret_cast<Cell*>(next);
        at = next;
    }
    Cell* const cell = reinterpret_cast<Cell*>(at);
    cell->mChunk = chunk;
    cell->mNext = gChunkPools[pool].mFree;
    gChunkPools[pool].mFree = cells;
}

static inline u32 RoomAt(void* memory) {
    const u32* const owner = static_cast<u32*>(memory) - 1;
    if (!(*owner & 1)) return reinterpret_cast<Chunk*>(*owner)->mCellSize;
    return BLOCK_SIZE(BLOCK_OF(memory)) - 8;
}

void* fn_80050180(u32 size) {
    u32 pool = 0;
    while (size > gCellSizes[pool]) pool++;
    if (gChunkPools[pool].mFree == nullptr) {
        Chunk* const chunk = static_cast<Chunk*>(fn_80050394(4000));
        if (chunk == nullptr) return nullptr;
        fn_80050260(chunk, nullptr, gChunkPools[pool].mChunks, pool, reinterpret_cast<Cell*>(chunk + 1), RoomAt(chunk) - sizeof(Chunk));
        gChunkPools[pool].mChunks = chunk;
    }
    Cell* const cell = gChunkPools[pool].mFree;
    gChunkPools[pool].mFree = cell->mNext;
    gChunkPools[pool].mUsed++;
    return &cell->mNext;
}

void fn_800500C0(void* memory, u32 size) {
    u32 pool = 0;
    while (size > gCellSizes[pool]) pool++;
    Cell* const cell = reinterpret_cast<Cell*>(static_cast<char*>(memory) - 4);
    cell->mNext = gChunkPools[pool].mFree;
    gChunkPools[pool].mFree = cell;
    if (--gChunkPools[pool].mUsed == 0) {
        Chunk* chunk = gChunkPools[pool].mChunks;
        while (chunk) {
            Chunk* const next = chunk->mNext;
            Block* const block = BLOCK_OF(chunk);
            fn_80050554(HEAP_OF(block), block);
            chunk = next;
        }
        gChunkPools[pool].mChunks = nullptr;
        gChunkPools[pool].mFree = nullptr;
    }
}

void fn_80050054(void* memory) {
    if (memory) {
        const u32 size = RoomAt(memory);
        if (size <= 76) {
            fn_800500C0(memory, size);
        } else {
            Block* const block = BLOCK_OF(memory);
            fn_80050554(HEAP_OF(block), block);
        }
    }
}

extern char lbl_002CFFF0[];                     // the linker's heap for this. The addresses lie outside of the memory as the
extern char lbl_003CFFF0[];                     // game sees it: calloc would crash

static inline void* Allocate(u32 size) {
    if (size == 0) return nullptr;
    if (!gHeapReady) {
        gHeapReady = 1;
        char* const start = lbl_002CFFF0;
        char* const end = lbl_003CFFF0;
        if (end - start) fn_8004FE78(lbl_002CFFF0, end - start);
    }
    return size <= 76 ? fn_80050180(size) : fn_80050394(size);
}

void* fn_8004FFA4(u32 items, u32 size) {
    size *= items;
    void* const memory = Allocate(size);
    if (memory) fn_80005298(memory, 0, size);
    return memory;
}

// One free block, over all of it
static inline void Prepare(Heap* heap, u32 whole) {
    heap->mSize = whole | 3;
    *reinterpret_cast<u32*>(reinterpret_cast<char*>(heap) + whole - 8) = heap->mSize;
    Block* const block = reinterpret_cast<Block*>(heap + 1);
    fn_80050504(block, whole - 0x20, heap, 0, 0);
    heap->mLargest = whole - 0x20;
    RING(heap) = nullptr;
    fn_80050554(heap, block);
}

int fn_8004FE78(void* memory, u32 size) {
    int answer;
    u32 whole;
    Heap* heap;
    if (memory == nullptr) return 0;
    whole = (size + 15) & ~15;
    if (whole > size) whole -= 16;
    if (whole < 0x80) return 0;

    answer = gHeaps == nullptr ? 1 : 2;
    heap = static_cast<Heap*>(memory);
    Prepare(heap, whole);
    if (gHeaps) {
        heap->mPrevious = gHeaps->mPrevious;
        heap->mPrevious->mNext = heap;
        heap->mNext = gHeaps;
        gHeaps->mPrevious = heap;
        gHeaps = heap;
    } else {
        gHeaps = heap;
        heap->mPrevious = heap;
        heap->mNext = heap;
    }
    return answer;
}
