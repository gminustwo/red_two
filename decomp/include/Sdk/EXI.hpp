#pragma once

#include "Sdk/OS.hpp"

// The serial bus of the memory cards, the clock's chip and the debugger's console.

typedef void (*EXICallback)(s32 channel, OSContext* context);

enum { kEXIRead, kEXIWrite };

BOOL EXILock(s32 channel, u32 device, EXICallback free);    // `free` is called when somebody else lets go of it
BOOL EXIUnlock(s32 channel);
BOOL EXISelect(s32 channel, u32 device, u32 frequency);
BOOL EXIDeselect(s32 channel);
BOOL EXIImm(s32 channel, void* data, s32 size, u32 type, EXICallback done);         // up to 4 bytes
BOOL EXIImmEx(s32 channel, void* data, s32 size, u32 type);                         // any number, and waits
BOOL EXIDma(s32 channel, void* data, s32 size, u32 type, EXICallback done);
BOOL EXISync(s32 channel);                                  // waits for the end of the transfer
s32 EXIProbeEx(s32 channel);                                // 1: a card is there, 0: only just, -1: none
BOOL EXIProbe(s32 channel);
BOOL EXIAttach(s32 channel, EXICallback pulledOut);         // claims the slot's interrupts
BOOL EXIDetach(s32 channel);
EXICallback EXISetExiCallback(s32 channel, EXICallback callback);       // for the device's own interrupts; returns the old one
enum { kEXIDma = 1, kEXIImmediate = 2, kEXIBusy = 3, kEXISelected = 4, kEXIAttached = 8, kEXILocked = 0x10 };
u32 EXIGetState(s32 channel);
BOOL EXIGetID(s32 channel, u32 device, u32* id);            // asks the device what it is
void EXIInit();
