#pragma once

#include "Sdk/VaList.hpp"
#include "types.h"

// The C library's formatted output. The buffer's end is not checked.
int fn_80051498(char* out, const char* format, ...);                    // sprintf
int fn_800515E4(const char* format, va_list arguments);                 // vprintf
int fn_8005156C(char* out, const char* format, va_list arguments);      // vsprintf
