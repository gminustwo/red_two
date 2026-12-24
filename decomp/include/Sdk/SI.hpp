#pragma once

#include "Sdk/OS.hpp"

// The serial interface: four channels, one for each controller.

typedef void (*SICallback)(s32 channel, u32 status, OSContext* context);

BOOL SIBusy();
void SIInit();
u32 SIGetStatus();
void SISetCommand(s32 channel, u32 command);                // what is sent to it for every picture,
void SITransferCommands();                                  // from now on
u32 SISetXY(u32 lines, u32 times);                          // how often they are asked; both return the setting
u32 SIEnablePolling(u32 channels);
u32 SIDisablePolling(u32 channels);
void SIGetResponse(s32 channel, u32* data);
BOOL SITransfer(s32 channel, void* output, u32 outputBytes, void* input, u32 inputBytes, SICallback done, s64 time);   // time: 0 for now
