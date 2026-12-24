#include "Engine/Physics.hpp"
#include "Game/CraftParts.hpp"
#include "System/Heap.hpp"
#include "System/Memory.hpp"

extern const u32 lbl_7FDBE270[];    // the table of virtual functions

static inline u32 Rows(const SymmetricMatrix* m) { return m->mSize; }
static inline const u32& Count(const SymmetricMatrix* m) { return m->mCount; }

// Where a number of the upper half is: row <= column.
static inline u32 Index(const SymmetricMatrix* m, u32 row, u32 column) {
    return column + (row * Rows(m) - row * (row - 1) / 2) - row;
}

SymmetricMatrix::SymmetricMatrix(u32 size) {
#ifndef __MWERKS__          // that one does it by itself
    SetTable(this, 0, lbl_7FDBE270);
#endif
    mSize = size;
    mCount = mSize * (mSize + 1) / 2;
    mData = static_cast<f32*>(MemNewArray(mCount * sizeof(f32)));
}

// The compiler's form of a destructor: kind says whether to free the memory as well.
SymmetricMatrix* fn_7FC2D2BC(SymmetricMatrix* m, s16 kind) {
    if (m) {
        SetTable(m, 0, lbl_7FDBE270);
        MemDeleteArray(m->mData);
        if (kind > 0) MemDelete(m);
    }
    return m;
}

void SymmetricMatrixResize(SymmetricMatrix* m, u32 size) {
    if (m->mData) MemDeleteArray(m->mData);
    m->mSize = size;
    m->mCount = m->mSize * (m->mSize + 1) / 2;
    m->mData = static_cast<f32*>(MemNewArray(m->mCount * sizeof(f32)));
    SymmetricMatrixClear(m);
}

static inline void Clear(SymmetricMatrix* m) { MemSet(m->mData, 0, Count(m) * sizeof(f32)); }

void SymmetricMatrixClear(SymmetricMatrix* m) { MemSet(m->mData, 0, Count(m) * sizeof(f32)); }

void SymmetricMatrixIdentity(SymmetricMatrix* m) {
    Clear(m);
    for (u32 i = 0; i < m->mSize; i++) m->mData[Index(m, i, i)] = 1.0f;
}

bool SymmetricMatrixSub(SymmetricMatrix* m, const SymmetricMatrix* other) {
    if (m->mSize != other->mSize) return false;
    for (u32 i = 0; i < m->mCount; i++) m->mData[i] -= other->mData[i];
    return true;
}

void SymmetricMatrixScale(SymmetricMatrix* m, f32 scale) {
    for (u32 i = 0; i < m->mCount; i++) m->mData[i] *= scale;
}

// The whole matrix, for a while.
static inline f32& At(f32* a, const SymmetricMatrix* m, u32 row, u32 column) { return a[row * Rows(m) + column]; }

bool SymmetricMatrixInvert(SymmetricMatrix* m) {
    u32 i, other, k, from, to;
    f32* a = static_cast<f32*>(MemNewArray(m->mSize * m->mSize * sizeof(f32)));
    for (u32 row = 0; row < m->mSize; row++) {
        for (u32 column = 0; column < m->mSize; column++) {
            if (column < row)
                At(a, m, row, column) = m->mData[Index(m, column, row)];
            else
                At(a, m, row, column) = m->mData[Index(m, row, column)];
        }
    }
    for (k = 0; k < m->mSize; k++) {
        const f32 pivot = At(a, m, k, k);
        if (pivot == 0.0f) return false;        // and the copy is never freed
        const f32 scale = 1.0f / pivot;
        At(a, m, k, k) = 1.0f;
        for (u32 column = 0; column < m->mSize; column++) At(a, m, k, column) *= scale;
        for (other = 0; other < m->mSize; other++) {
            if (other != k) {
                const f32 factor = At(a, m, other, k);
                At(a, m, other, k) = 0.0f;
                for (i = 0; i < m->mSize; i++) At(a, m, other, i) -= factor * At(a, m, k, i);
            }
        }
    }
    for (u32 row = 0; row < m->mSize; row++) {
        from = row * m->mSize;
        to = from - row * (row - 1) / 2 - row;
        for (u32 column = row; column < m->mSize; column++) m->mData[to + column] = a[from + column];
    }
    MemDeleteArray(a);
    return true;
}

// The game's mistake: a number off the diagonal should take in[column] for out[row].
bool SymmetricMatrixApply(SymmetricMatrix* m, const LargeVector* in, LargeVector* out) {
    if (Size(m) != Count(out)) return false;
    LargeVectorClear(out);
    u32 at;
    for (u32 row = 0; row < Size(m); row++) {
        at = row * Size(m) - row * (row - 1) / 2 - row;
        for (u32 column = row; column < Size(m); column++) {
            VecAddScaled(&At(out, row), &At(out, row), &At(in, row), m->mData[at + column]);
            if (row != column) VecAddScaled(&At(out, column), &At(out, column), &At(in, row), m->mData[at + column]);
        }
    }
    return true;
}
