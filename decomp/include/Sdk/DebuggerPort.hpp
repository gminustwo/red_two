#pragma once

#include "types.h"

// The two drivers that the debugger's part can talk to the other computer with. TrkGlue.cpp picks one of them.

typedef void (*DbgInterruptFn)(s32 interrupt, void* context);

// src/Sdk/DebuggerPort.cpp, 0x80048310 up to 0x80048D98: a chip on the third channel of the serial bus. It has two
// buffers of 4 KB for each direction and passes on a number, which holds the size of what is in a buffer.
s32 DbgPortIsStub();                                                    // 0
void DbgPortInit(volatile u8** pending, DbgInterruptFn interrupt);
void DbgPortEnableInterrupts();
s32 DbgPortPoll();                                                      // how many bytes wait
s32 DbgPortRead(void* data, u32 size);
s32 DbgPortWrite(const void* data, u32 size);
void DbgPortReserve();
void DbgPortUnreserve();

// src/Sdk/DebuggerPortStub.cpp, up to 0x80048DC8: the same for the development hardware, all of it empty in the game
void DbgStubInit(volatile u8** pending, DbgInterruptFn interrupt);
void DbgStubEnableInterrupts();
s32 DbgStubPoll();
s32 DbgStubRead(void* data, u32 size);
s32 DbgStubWrite(const void* data, u32 size);
void DbgStubReserve();
void DbgStubUnreserve();
s32 DbgStubIsStub();                                                    // 1
