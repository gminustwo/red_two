#include "Sdk/DebuggerPort.hpp"

#include "Sdk/Hardware.hpp"
#include "Sdk/OS.hpp"

// gExiRegs of the third channel
enum { kSelect = 10, kControl = 13, kData = 14 };
enum { kSelected = 0xC0, kSelectKept = 0x405 };                     // device 1 at 16 MHz; the bits that stay
enum { kDebugger = 25, kDebuggerMask = 0x40, kChannelMask = 0x18000 };
// The numbers passed to and from the chip
enum { kMail = 0x1F000000, kMailMask = 0x1FFFFFFF, kMailSecondBuffer = 0x10000, kMailSize = 0x7FFF };
enum { kMailWaits = 1, kMailNotTaken = 2 };                         // the chip's status
enum { kBufferOut = 0x1C000, kBufferIn = 0x1E000, kBufferSize = 0x1000 };

DbgInterruptFn gDbgOnMessage;                    // the debugger's
DbgInterruptFn gDbgOnInterrupt;                    // what the interrupt calls: DbgPortReceived
u32 gDbgMail;                               // the last number from the chip
s32 gDbgWaiting;                               // how many bytes wait
volatile u8* gDbgPending;
volatile u8 gDbgHasMail;                       // whether something waits
#ifdef __MWERKS__
u8 gDbgMessages = 0x80;                         // counts the messages, so that the buffers take turns
#else
extern u8 gDbgMessages;
#endif

s32 DbgPortIsStub() { return 0; }

static inline void Select() {
    u32 value = gExiRegs[kSelect];
    value &= kSelectKept;
    value |= kSelected;
    gExiRegs[kSelect] = value;
}
static inline BOOL Deselect() {
    gExiRegs[kSelect] &= kSelectKept;
    return true;
}
static inline BOOL Wait() {
    while (gExiRegs[kControl] & 1) {}
    return true;
}

BOOL DbgPortTransfer(void* data, s32 size, u32 write) {
    if (write) {
        u32 value = 0;
        for (int i = 0; i < size; i++) value |= static_cast<u8*>(data)[i] << ((3 - i) * 8);
        gExiRegs[kData] = value;
    }
    gExiRegs[kControl] = 1 | write << 2 | (size - 1) << 4;
    Wait();
    if (!write) {
        u8* to = static_cast<u8*>(data);
        const u32 value = gExiRegs[kData];
        for (int i = 0; i < size; i++) *to++ = value >> ((3 - i) * 8);
    }
    return true;
}

BOOL DbgPortReadMail(u32* mail) {
    BOOL failed;
    Select();
    u32 command = 0x60000000;
    failed = !DbgPortTransfer(&command, 2, true);
    failed |= !Wait();
    failed |= !DbgPortTransfer(mail, 4, false);
    failed |= !Wait();
    failed |= !Deselect();
    return !failed;
}

BOOL DbgPortReadBuffer(u32 address, void* data, s32 size) {
    BOOL failed;
    u32* to = static_cast<u32*>(data);
    Select();
    u32 command = (address << 8 & 0x1FFFC00) | 0x20000000;
    failed = !DbgPortTransfer(&command, 4, true);
    failed |= !Wait();
    while (size) {
        u32 value;
        failed |= !DbgPortTransfer(&value, 4, false);
        failed |= !Wait();
        *to++ = value;
        size -= 4;
        if (size < 0) size = 0;
    }
    failed |= !Deselect();
    return !failed;
}

BOOL DbgPortWriteBuffer(u32 address, const void* data, s32 size) {
    BOOL failed;
    const u32* from = static_cast<const u32*>(data);
    Select();
    u32 command = (address << 8 & 0x1FFFC00) | 0xA0000000;
    failed = !DbgPortTransfer(&command, 4, true);
    failed |= !Wait();
    while (size) {
        u32 value = *from++;
        failed |= !DbgPortTransfer(&value, 4, true);
        failed |= !Wait();
        size -= 4;
        if (size < 0) size = 0;
    }
    failed |= !Deselect();
    return !failed;
}

static inline BOOL ReadStatus(u32* status) {
    BOOL failed;
    Select();
    u32 command = 0x40000000;
    failed = !DbgPortTransfer(&command, 2, true);
    failed |= !Wait();
    failed |= !DbgPortTransfer(status, 4, false);
    failed |= !Wait();
    failed |= !Deselect();
    return !failed;
}

BOOL DbgPortReadStatus(u32* status) { return ReadStatus(status); }

static inline BOOL WriteMail(u32 mail) {
    BOOL failed;
    u32 command;
    Select();
    const u32 number = mail & kMailMask;
    mail = number | 0xC0000000;
    command = mail;
    failed = !DbgPortTransfer(&command, 4, true);
    failed |= !Wait();
    failed |= !Deselect();
    return !failed;
}

void DbgPortReceived(s32, void* context) {
    gDbgHasMail = 1;
    if (gDbgOnMessage) gDbgOnMessage(0, context);
}

void DbgPortInterrupt(s16 interrupt, OSContext* context) {
    gPiRegs[0] = 0x1000;
    if (gDbgOnInterrupt) gDbgOnInterrupt(interrupt, context);
}

void DbgPortInit(volatile u8** pending, DbgInterruptFn interrupt) {
    const BOOL enabled = OSDisableInterrupts();
    gDbgPending = &gDbgHasMail;
    *pending = gDbgPending;
    gDbgOnMessage = interrupt;
    OSMaskInterrupts(kChannelMask);
    gExiRegs[kSelect] = 0;
    OSRestoreInterrupts(enabled);
}

void DbgPortEnableInterrupts() {
    OSMaskInterrupts(kChannelMask);
    OSMaskInterrupts(kDebuggerMask);
    gDbgOnInterrupt = DbgPortReceived;
    OSSetInterruptHandler(kDebugger, DbgPortInterrupt);
    OSUnmaskInterrupts(kDebuggerMask);
}

s32 DbgPortPoll() {
    BOOL enabled;
    gDbgHasMail = 0;
    if (gDbgWaiting == 0) {
        enabled = OSDisableInterrupts();
        u32 mail;
        DbgPortReadStatus(&mail);
        if (mail & kMailWaits) {
            DbgPortReadMail(&mail);
            mail &= kMailMask;
            if ((mail & kMail) == kMail) {
                gDbgMail = mail;
                gDbgWaiting = mail & kMailSize;
                gDbgHasMail = 1;
            }
        }
    }
    OSRestoreInterrupts(enabled);           // nothing was turned off if something already waited: whatever is in the register
    return gDbgWaiting;
}

s32 DbgPortRead(void* data, u32 size) {
    const BOOL enabled = OSDisableInterrupts();
    const u32 buffer = gDbgMail & kMailSecondBuffer ? kBufferSize : 0;
    DbgPortReadBuffer(buffer + kBufferIn, data, (size + 3) & ~3);
    gDbgWaiting = 0;
    gDbgHasMail = 0;
    OSRestoreInterrupts(enabled);
    return 0;
}

s32 DbgPortWrite(const void* data, u32 size) {
    u32 status;
    const BOOL enabled = OSDisableInterrupts();
    do {
        ReadStatus(&status);
    } while (status & kMailNotTaken);

    gDbgMessages++;
    const u32 buffer = gDbgMessages & 1 ? kBufferSize : 0;
    while (!DbgPortWriteBuffer(buffer | kBufferOut, data, (size + 3) & ~3)) {}
    do {
        ReadStatus(&status);
    } while (status & kMailNotTaken);

    const u32 mail = gDbgMessages << 16 | kMail | size;
    while (!WriteMail(mail)) {}
    do {
        while (!ReadStatus(&status)) {}
    } while (status & kMailNotTaken);
    OSRestoreInterrupts(enabled);
    return 0;
}

void DbgPortReserve() {}

void DbgPortUnreserve() {}
