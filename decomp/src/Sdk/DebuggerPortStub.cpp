#include "Sdk/DebuggerPort.hpp"

void DbgStubInit(volatile u8**, DbgInterruptFn) {}
void DbgStubEnableInterrupts() {}
s32 DbgStubPoll() { return 0; }
s32 DbgStubRead(void*, u32) { return 0; }
s32 DbgStubWrite(const void*, u32) { return 0; }
void DbgStubReserve() {}
void DbgStubUnreserve() {}
s32 DbgStubIsStub() { return 1; }
