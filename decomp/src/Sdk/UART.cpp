#include "Sdk/UART.hpp"

#include "Sdk/EXI.hpp"

// The console that printed text goes to on the development hardware, a serial line behind the clock's chip.

enum { kNoError, kNotReady = 2, kNoInput = 4 };
enum { kDevice = 1, kFrequency = 3, kRoom = 16 };
const u32 kReady = 0xA5FF005A;

u32 gUartReady;

u32 InitializeUART(u32 baud) {
    if (!(OSGetConsoleType() & kConsoleDevelopment)) {
        gUartReady = 0;
        return kNotReady;
    }
    gUartReady = kReady;
    return kNoError;
}

u32 ReadUARTN(void* to, u32 size) { return kNoInput; }

// How many bytes it takes now, or -1
static inline s32 UartRoom() {
    if (!EXISelect(0, kDevice, kFrequency)) return -1;
    u32 word = 0x20010000;
    EXIImm(0, &word, 4, kEXIWrite, nullptr);
    EXISync(0);
    EXIImm(0, &word, 1, kEXIRead, nullptr);
    EXISync(0);
    EXIDeselect(0);
    return kRoom - (word >> 24);
}

s32 WriteUARTN(void* text, u32 size) {
    if (gUartReady != kReady) return kNotReady;
    if (!EXILock(0, kDevice, nullptr)) return kNoError;
    for (u8* p = static_cast<u8*>(text); p - static_cast<u8*>(text) < size; p++) {
        if (*p == u32('\n')) *p = '\r';
    }
    s32 part;
    s32 room;
    s32 result;
    u32 command = 0xA0010000;
    result = kNoError;
    while (size != 0) {
        room = UartRoom();
        if (room < 0) {
            result = -1;
            break;
        }
        if (room < 12 && room < size) continue;
        if (!EXISelect(0, kDevice, kFrequency)) {
            result = -1;
            break;
        }
        EXIImm(0, &command, 4, kEXIWrite, nullptr);
        EXISync(0);
        while (room != 0 && size != 0) {
            if (room < 4 && room < size) break;
            part = size < 4 ? s32(size) : 4;
            EXIImm(0, text, part, kEXIWrite, nullptr);
            text = static_cast<u8*>(text) + part;
            size -= part;
            room -= part;
            EXISync(0);
        }
        EXIDeselect(0);
    }
    EXIUnlock(0);
    return result;
}
