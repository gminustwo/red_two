#pragma once

// The C library's signals. Nothing in the game sets a handler.
typedef void (*SignalHandler)(int signal);
int fn_80052EC8(int signal);            // raise: 0, or -1 if there is no such signal
