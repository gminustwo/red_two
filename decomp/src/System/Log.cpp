#include "System/Log.hpp"

#include "Sdk/Printf.hpp"
#include "Sdk/VaList.hpp"

bool gLogReady;
Mutex* gLogLock;

u32 LogInit() {
    gLogLock = MutexCreate(false);
    gLogReady = true;
    return 1;
}

int LogPrintf(const char* format, ...) {
    va_list arguments;
    char text[0x800];
    va_start(arguments, format);
    const int length = fn_8005156C(text, format, arguments);
    va_end(arguments);
    if (gLogReady) {
        MutexLock(gLogLock);
        OSReport(text);
        MutexUnlock(gLogLock);
    } else {
        OSReport(text);
    }
    return length;
}
