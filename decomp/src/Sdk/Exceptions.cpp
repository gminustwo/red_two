#include "Sdk/Exceptions.hpp"

#include "Sdk/Stdlib.hpp"
#include "System/Arrays.hpp"
#include "System/Heap.hpp"

Handler gTerminateHandler = fn_8004DD44;
Handler gUnexpectedHandler = fn_8004DD1C;

void fn_8004DD44() { fn_8004FE44(); }

void fn_8004DD1C() { gTerminateHandler(); }

void fn_8004DCF4() { gTerminateHandler(); }

void fn_8004DCCC() { gUnexpectedHandler(); }

char fn_8004DAA0(const char* thrown, const char* caught, s32* offset) {
    const char* want;
    *offset = 0;
    if ((want = caught) == nullptr) return 1;       // catch (...)

    if (*want == 'P') {
        if (*++want == 'C') want++;
        if (*want == 'V') want++;
        if (*want == 'v') {                         // void* takes every pointer
            if (*thrown == 'P' || *thrown == '*') return 1;
        }
        want = caught;
    }

    switch (*thrown) {
    case '*':
    case '!':                                       // a class: its bases follow, each with its offset
        if (*thrown++ != *want++) return 0;
        while (true) {
            if (*thrown == *want++) {
                if (*thrown++ == '!') {
                    s32 at = 0;
                    while (*thrown != '!') at = at * 10 + *thrown++ - '0';
                    *offset = at;
                    return 1;
                }
            } else {
                while (*thrown++ != '!') {}
                while (*thrown++ != '!') {}
                if (*thrown == '\0') return 0;
                want = caught + 1;
            }
        }
    }

    while ((*thrown == 'P' || *thrown == 'R') && *thrown == *want) {
        thrown++;
        if (*++want == 'C') {
            if (*thrown == 'C') thrown++;
            want++;
        }
        if (*thrown == 'C') return 0;
        if (*want == 'V') {
            if (*thrown == 'V') thrown++;
            want++;
        }
        if (*thrown == 'V') return 0;
    }

    for (; *thrown == *want; thrown++, want++) {
        if (*thrown == '\0') return 1;
    }
    return 0;
}

// The objects of an array that were made so far: if one's constructor throws, its destructor takes them back.
class PartialArray {
public:
    void* mArray;
    u32 mSize;
    u32 mCount;
    DestructFn mDestruct;
    u32 mMade;

    PartialArray(void* array, u32 size, u32 count, DestructFn destruct) {
        mArray = array;
        mSize = size;
        mCount = count;
        mDestruct = destruct;
        mMade = mCount;
    }
    ~PartialArray() {
        if (mMade < mCount && mDestruct) {
            char* one = static_cast<char*>(mArray) + mSize * mMade;
            while (mMade > 0) {
                one -= mSize;
                mDestruct(one, -1);
                mMade--;
            }
        }
    }
};

typedef void* (*ConstructOneFn)(void* one, s16 how);

void* fn_8004D998(void* memory, ConstructFn construct, DestructFn destruct, u32 size, u32 count) {
    char* array;
    if ((array = static_cast<char*>(memory)) != nullptr) {
        reinterpret_cast<u32*>(array)[0] = size;
        reinterpret_cast<u32*>(array)[1] = count;
        array += 2 * sizeof(u32);
        if (construct) {
            PartialArray made(array, size, count, destruct);
            char* one = array;
            for (made.mMade = 0; made.mMade < count; made.mMade++) {
                reinterpret_cast<ConstructOneFn>(construct)(one, 1);
                one += size;
            }
        }
    }
    return array;
}

void fn_8004D7E0(void* array, ConstructFn construct, DestructFn destruct, u32 size, u32 count) {
    PartialArray made(array, size, count, destruct);
    char* one = static_cast<char*>(array);
    for (made.mMade = 0; made.mMade < count; made.mMade++) {
        reinterpret_cast<ConstructOneFn>(construct)(one, 1);
        one += size;
    }
}

void fn_8004D768(void* array, DestructFn destruct, u32 size, u32 count) {
    char* one = static_cast<char*>(array) + size * count;
    for (; count > 0; count--) {
        one -= size;
        destruct(one, -1);
    }
}

void fn_8004D6EC(void* array, DestructFn destruct) {
    if (array) {
        if (destruct) {
            const u32 size = static_cast<u32*>(array)[-2];
            const u32 count = static_cast<u32*>(array)[-1];
            u32 i;
            char* one = static_cast<char*>(array) + size * count;
            for (i = 0; i < count; i++) {
                one -= size;
                destruct(one, -1);
            }
        }
        MemDeleteArray(static_cast<u32*>(array) - 2);
    }
}

#ifndef __MWERKS__
// What the game's compiler makes of the exceptions' classes and of ~PartialArray
struct ExceptionObject {
    const void* mTable;
};
extern const u32 lbl_800674B8[];         // std::exception::__vt

static inline void* Destroy(ExceptionObject* exception, const u32* table, s16 how) {
    if (exception) {
        exception->mTable = table;
        if (how > 0) MemDelete(exception);
    }
    return exception;
}
// The derived ones set their own table first, but nothing reads it before the base's takes its place
void* ExceptionDelete(ExceptionObject* exception, s16 how) { return Destroy(exception, lbl_800674B8, how); }
void* BadCastDelete(ExceptionObject* exception, s16 how) { return Destroy(exception, lbl_800674B8, how); }
void* BadTypeidDelete(ExceptionObject* exception, s16 how) { return Destroy(exception, lbl_800674B8, how); }
void* BadExceptionDelete(ExceptionObject* exception, s16 how) { return Destroy(exception, lbl_800674B8, how); }
const char* ExceptionWhat(const ExceptionObject*) { return "exception"; }
const char* BadCastWhat(const ExceptionObject*) { return "bad_cast"; }
const char* BadTypeidWhat(const ExceptionObject*) { return "bad_typeid"; }
const char* BadExceptionWhat(const ExceptionObject*) { return "bad_exception"; }

PartialArray* PartialArrayDtor(PartialArray* made, s16 how) {
    if (made) {
        made->~PartialArray();
        if (how > 0) MemDelete(made);
    }
    return made;
}
#endif
