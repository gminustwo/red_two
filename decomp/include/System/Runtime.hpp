#pragma once

#include "types.h"

// The compiler's entry in the list of destructors to run at the end, and what adds one.
struct DestructorEntry {
    DestructorEntry* mNext;
    void* mDestructor;
    void* mObject;
};
void fn_8004D65C(void* object, void* destructor, DestructorEntry* entry);
void fn_8004D614();                             // runs them all, the last one added first

// The compiler's dynamic_cast. tableOffset: where the object has the pointer to its table; reference: whether it is a cast
// to a reference, which can't give null.
void* fn_8004DDF8(void* object, s32 tableOffset, const void* to, const void* from, s16 reference);

// Pointers to member functions
s32 fn_8004DD64(const void* method);            // whether it isn't null
s32 fn_8004DD94(const void* a, const void* b);  // whether they differ

// Arithmetic the processor doesn't have (src/Sdk/CompilerMath.cpp)
u32 fn_8004F5DC(f64 x);                         // without its fraction, 0 to 0xFFFFFFFF: u32(x) in the source calls it
#ifdef __MWERKS__                               // clang has instructions of its own for u32(x)
#define WHOLE(x) u32(x)
#else
#define WHOLE(x) fn_8004F5DC(x)
#endif
s64 fn_8004FB70(f64 x);                         // the same for s64(x)
f32 fn_8004FABC(s64 x);                         // and f32(x)
u64 fn_8004F638(u64 a, u64 b);                  // a / b
s64 fn_8004F724(s64 a, s64 b);
u64 fn_8004F85C(u64 a, u64 b);                  // a % b
s64 fn_8004F940(s64 a, s64 b);
u64 fn_8004FA4C(u64 x, s32 by);                 // x << by
u64 fn_8004FA70(u64 x, s32 by);                 // x >> by
s64 fn_8004FA94(s64 x, s32 by);
