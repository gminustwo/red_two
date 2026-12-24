#pragma once

#include "Engine/ShadingImage.hpp"

// (0x7FD2BC68 to 0x7FD2BCD0) The filters that fn_7FD2C54C uses when it gets none: two of them.

void fn_7FD2BC68(const void* filters);          // sets them
void fn_7FD2BC98(void* filters);                // copies them out
const ImageFilter* fn_7FD2BCC4();
