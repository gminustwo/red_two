#pragma once

#include "System/Thread.hpp"
#include "types.h"

extern bool gLogReady;
extern Mutex* gLogLock;

u32 LogInit();
int LogPrintf(const char* format, ...);
