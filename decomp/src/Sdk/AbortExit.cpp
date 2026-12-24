#include "Sdk/Stdlib.hpp"

#include "System/Runtime.hpp"

typedef void (*ExitCall)();

extern int gAborting;                           // Abort.cpp
extern ExitCall lbl_8005C3A0[];                 // the destructors the linker collected, up to a null

ExitCall gAtExit[64];                           // nobody adds any
ExitCall gAtExitLast[64];
int gAtExitCount;
int gAtExitLastCount;
ExitCall gCloseFiles;
ExitCall gCloseConsole;

void fn_8004FD38(int status) {
    if (!gAborting) {
        while (gAtExitCount > 0) gAtExit[--gAtExitCount]();
        fn_8004D614();
        for (ExitCall* call = lbl_8005C3A0; *call; call++) (*call)();
        if (gCloseFiles) {
            gCloseFiles();
            gCloseFiles = nullptr;
        }
    }
    fn_8004FCB8(status);
}

void fn_8004FCB8(int status) {
    while (gAtExitLastCount > 0) gAtExitLast[--gAtExitLastCount]();
    fn_80050D28();
    if (gCloseConsole) {
        gCloseConsole();
        gCloseConsole = nullptr;
    }
    ExitProcess();
}
