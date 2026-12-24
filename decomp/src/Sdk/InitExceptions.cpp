#include "Sdk/Fragments.hpp"

extern ExceptionTable lbl_80006A1C[];           // the game's functions; the compiler and linker made it

s32 gFragment = -2;                      // not known yet

#ifdef __MWERKS__
// Assembly in the game: the test runs know nothing of this one.
asm void* fn_8004FC3C() {
    nofralloc
    mr r3, r2
    blr
}
#endif

void fn_8004FC44() {
    if (gFragment != -2) {
        fn_8004F560(gFragment);
        gFragment = -2;
    }
}

void fn_8004FC78() {
    if (gFragment == -2) gFragment = fn_8004F594(lbl_80006A1C, fn_8004FC3C());
}
