#include "System/Runtime.hpp"

// Pointers to member functions, assembly in the game. The test runs check the C++ of the first two; there is none for
// the third, which is called with the object in r3 and the pointer in r12, and passes everything else on.
struct MemberPointer {
    s32 mThisOffset;                            // what to add to the object
    s32 mTableIndex;                            // below 0: mFunction is the function itself
    s32 mFunction;                              // else where the object has the pointer to its table
};

#ifdef __MWERKS__

asm s32 fn_8004DD64(const void* method) {
    nofralloc
    lwz r5, 0(r3)
    lwz r6, 4(r3)
    lwz r7, 8(r3)
    li r3, 1
    cmpwi r5, 0
    cmpwi cr6, r6, 0
    cmpwi cr7, r7, 0
    bnelr
    bnelr cr6
    bnelr cr7
    li r3, 0
    blr
}

asm s32 fn_8004DD94(const void* a, const void* b) {
    nofralloc
    lwz r5, 0(r3)
    lwz r6, 0(r4)
    lwz r7, 4(r3)
    lwz r8, 4(r4)
    lwz r9, 8(r3)
    lwz r10, 8(r4)
    li r3, 1
    cmpw r5, r6
    cmpw cr6, r7, r8
    cmpw cr7, r9, r10
    bnelr
    bnelr cr6
    bnelr cr7
    li r3, 0
    blr
}

asm void fn_8004DDD0() {
    nofralloc
    lwz r0, MemberPointer.mThisOffset(r12)
    lwz r11, MemberPointer.mTableIndex(r12)
    lwz r12, MemberPointer.mFunction(r12)
    add r3, r3, r0
    cmpwi r11, 0
    blt jump
    lwzx r12, r3, r12
    lwzx r12, r12, r11
jump:
    mtctr r12
    bctr
}

#else

s32 fn_8004DD64(const void* method) {
    const MemberPointer* const pointer = static_cast<const MemberPointer*>(method);
    return pointer->mThisOffset != 0 || pointer->mTableIndex != 0 || pointer->mFunction != 0;
}

s32 fn_8004DD94(const void* a, const void* b) {
    const MemberPointer* const left = static_cast<const MemberPointer*>(a);
    const MemberPointer* const right = static_cast<const MemberPointer*>(b);
    return left->mThisOffset != right->mThisOffset || left->mTableIndex != right->mTableIndex || left->mFunction != right->mFunction;
}

#endif
