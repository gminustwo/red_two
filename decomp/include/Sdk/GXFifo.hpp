#pragma once

#include "Sdk/GX.hpp"
#include "Sdk/OS.hpp"

// Inside the library only

void GXCommandInterrupt(s16 interrupt, OSContext* context);
void GXInitFifoPtrs(GXFifoObj* fifo, void* read, void* write);
void GXFifoInit();
void GXSaveCpuFifo(GXFifoObj* fifo);
void GXFifoReadEnable();
void GXFifoReadDisable();
void GXFifoLink(u8 linked);
void GXWriteGatherInterruptEnable(u8 overHigh, u8 underLow);
void GXInterruptStatusReset(u8 overHigh, u8 underLow);
void GXCleanGPFifo();
