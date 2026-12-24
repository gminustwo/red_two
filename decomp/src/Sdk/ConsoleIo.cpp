#include "Sdk/Stdio.hpp"
#include "Sdk/UART.hpp"

enum { kBaudRate = 57600, kReturn = '\r' };

s32 gConsoleReady;

static inline int SetUp() {
    int trouble = 0;
    if (!gConsoleReady) {
        trouble = InitializeUART(kBaudRate);
        if (!trouble) gConsoleReady = 1;
    }
    return trouble;
}

int ConsoleRead(u32, u8* data, u32* count, void (*)()) {
    int trouble = SetUp();
    if (trouble) return 1;

    const u32 most = *count;
    *count = 0;
    trouble = 0;
    while (*count <= most && !trouble) {
        trouble = ReadUARTN(data, 1);
        ++*count;
        if (*data == kReturn) break;
        data++;
    }
    return u8(trouble == 0 ? 0 : 1);
}

int ConsoleWrite(u32, u8* data, u32* count, void (*)()) {
    const int trouble = SetUp();
    if (trouble) return 1;
    if (WriteUARTN(data, *count)) {
        *count = 0;
        return 1;
    }
    return 0;
}

int ConsoleClose(u32) { return 0; }
