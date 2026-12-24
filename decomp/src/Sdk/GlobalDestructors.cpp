#include "System/Runtime.hpp"

extern DestructorEntry* lbl_800968C0;           // the last one added

void fn_8004D614() {
    while (lbl_800968C0) {
        DestructorEntry* const entry = lbl_800968C0;
        lbl_800968C0 = entry->mNext;
        typedef void (*Destructor)(void* object, s16 how);
        reinterpret_cast<Destructor>(entry->mDestructor)(entry->mObject, -1);
    }
}

void fn_8004D65C(void* object, void* destructor, DestructorEntry* entry) {
    entry->mNext = lbl_800968C0;
    entry->mDestructor = destructor;
    entry->mObject = object;
    lbl_800968C0 = entry;
}
