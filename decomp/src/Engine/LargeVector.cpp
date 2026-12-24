#include "Engine/Physics.hpp"
#include "Game/CraftParts.hpp"
#include "System/Heap.hpp"
#include "System/Memory.hpp"

extern const u32 lbl_7FDBE224[];    // the table of virtual functions

LargeVector::LargeVector(u32 count) {
#ifndef __MWERKS__          // that one does it by itself
    SetTable(this, 0, lbl_7FDBE224);
#endif
    mCount = count;
    mData = static_cast<Vec3*>(MemNewArray(mCount * sizeof(Vec3)));
    LargeVectorClear(this);
}

// The compiler's form of a destructor: kind says whether to free the memory as well.
LargeVector* fn_7FC2BC10(LargeVector* v, s16 kind) {
    if (v) {
        SetTable(v, 0, lbl_7FDBE224);
        MemDeleteArray(v->mData);
        if (kind > 0) MemDelete(v);
    }
    return v;
}

void LargeVectorClear(LargeVector* v) { MemSet(v->mData, 0, Count(v) * sizeof(Vec3)); }

static inline Vec3* Data(LargeVector* v) {
    Vec3* const data = v->mData;
    return data;
}

static inline u32 Size(const LargeVector* v) {
    const u32 count = v->mCount;
    return count * sizeof(Vec3);
}

static inline void Resize(LargeVector* v, u32 count) {
    MemDeleteArray(Data(v));
    v->mData = static_cast<Vec3*>(MemNewArray(count * sizeof(Vec3)));
    v->mCount = count;
}

static inline void CopyData(LargeVector* to, const LargeVector* from) {
    if (to != from) MemCopy(Data(to), from->mData, Size(to));
}

LargeVector* LargeVectorCopy(LargeVector* to, const LargeVector* from) {
    if (to == from) return to;
    if (Count(to) != Count(from)) Resize(to, Count(from));
    CopyData(to, from);
    return to;
}

bool LargeVectorSumScaled(LargeVector* out, const LargeVector* a, const LargeVector* b, const LargeVector* scale, s32 part) {
    if (Count(out) != Count(a) || Count(out) != Count(b) || Count(out) != Count(scale)) return false;
    switch (part) {
    case kPartX:
        for (u32 i = 0; i < Count(out); i++) VecScaledSum(&At(out, i), &At(a, i), &At(b, i), At(scale, i).x);
        break;
    case kPartY:
        for (u32 i = 0; i < Count(out); i++) VecScaledSum(&At(out, i), &At(a, i), &At(b, i), At(scale, i).y);
        break;
    case kPartZ:
        for (u32 i = 0; i < Count(out); i++) VecScaledSum(&At(out, i), &At(a, i), &At(b, i), At(scale, i).z);
        break;
    }
    return true;
}

bool LargeVectorDiffScaled(LargeVector* out, const LargeVector* a, const LargeVector* b, f32 scale) {
    if (Count(out) != Count(a) || Count(out) != Count(b)) return false;
    for (u32 i = 0; i < Count(out); i++) VecScaledDiff(&At(out, i), &At(a, i), &At(b, i), scale);
    return true;
}

void LargeVectorAddScaled(LargeVector* out, const LargeVector* a, const LargeVector* b, f32 scale) {
    if (Count(out) != Count(a) && Count(out) != Count(b)) return;
    for (u32 i = 0; i < Count(out); i++) VecAddScaled(&At(out, i), &At(a, i), &At(b, i), scale);
}
