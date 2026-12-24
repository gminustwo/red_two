#include "Sdk/Signal.hpp"

#include "Sdk/Stdlib.hpp"

enum { kNumSignals = 6, kAbort = 1 };
#define USUAL reinterpret_cast<SignalHandler>(0)        // what the library does by itself: ends the program
#define IGNORED reinterpret_cast<SignalHandler>(1)

SignalHandler gSignalHandlers[kNumSignals];

int fn_80052EC8(int signal) {
    if (signal < 1 || signal > kNumSignals) return -1;
    const SignalHandler handler = gSignalHandlers[signal - 1];
    if (handler != IGNORED) gSignalHandlers[signal - 1] = USUAL;
    if (handler == IGNORED || (handler == USUAL && signal == kAbort)) return 0;
    if (handler == USUAL) fn_8004FD38(0);
    handler(signal);
    return 0;
}
