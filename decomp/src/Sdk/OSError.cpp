#include "Sdk/OS.hpp"
#include "Sdk/Printf.hpp"
#include "Sdk/VaList.hpp"

enum { kNumErrors = 16, kDecrementer = 8 };

OSErrorHandler gOSErrorHandlers[kNumErrors];

void OSReport(const char* format, ...) {
    va_list arguments;
    va_start(arguments, format);
    fn_800515E4(format, arguments);
    va_end(arguments);
}

void OSPanic(const char* file, s32 line, const char* format, ...) {
    va_list arguments;
    OSDisableInterrupts();
    va_start(arguments, format);
    fn_800515E4(format, arguments);
    va_end(arguments);
    OSReport(" in \"%s\" on line %d.\n", file, line);

    OSReport("\nAddress:      Back Chain    LR Save\n");
    u32 i = 0;
    const u32* frame = reinterpret_cast<const u32*>(OSGetStackPointer());
    for (; frame && u32(frame) != 0xFFFFFFFF && i++ < 16; frame = reinterpret_cast<const u32*>(*frame))
        OSReport("0x%08x:   0x%08x    0x%08x\n", frame, frame[0], frame[1]);
    PPCHalt();
}

OSErrorHandler OSSetErrorHandler(u16 error, OSErrorHandler handler) {
    const OSErrorHandler old = gOSErrorHandlers[error];
    gOSErrorHandlers[error] = handler;
    return old;
}

void OSUnhandledException(u8 exception, OSContext* context, u32 dsisr, u32 dar) {
    if (!(context->mSrr1 & 2)) {
        OSReport("Non-recoverable Exception %d", exception);
    } else {
        if (gOSErrorHandlers[exception]) {
            gOSErrorHandlers[exception](exception, context, dsisr, dar);
            OSLoadContext(context);
        }
        if (exception == kDecrementer) OSLoadContext(context);
        OSReport("Unhandled Exception %d", exception);
    }
    OSReport("\n");
    OSDumpContext(context);
    OSReport("\nDSISR= 0x%08x                   DAR  = 0x%08x\n", dsisr, dar);
    switch (exception) {
    case 2:
        OSReport("\nInstruction at 0x%x (read from SRR0) attempted to access invalid address 0x%x (read from DAR)\n",
                 context->mSrr0, dar);
        break;
    case 3:
        OSReport("\nAttempted to fetch instruction from invalid address 0x%x (read from SRR0)\n", context->mSrr0);
        break;
    case 5:
        OSReport("\nInstruction at 0x%x (read from SRR0) attempted to access unaligned address 0x%x (read from DAR)\n",
                 context->mSrr0, dar);
        break;
    case 6:
        OSReport("\nProgram exception : Possible illegal instruction/operation at or around 0x%x (read from SRR0)\n",
                 context->mSrr0, dar);
        break;
    }
    PPCHalt();
}
