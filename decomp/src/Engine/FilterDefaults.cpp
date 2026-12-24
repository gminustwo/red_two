#include "Engine/FilterDefaults.hpp"
#include "System/Memory.hpp"

// How the materials' textures are filtered when nothing else is asked for.

ImageFilter gImageFilters[2];

void fn_7FD2BC68(const void* filters) { MemCopy(gImageFilters, filters, sizeof(gImageFilters)); }

void fn_7FD2BC98(void* filters) { MemCopy(filters, gImageFilters, sizeof(gImageFilters)); }

const ImageFilter* fn_7FD2BCC4() { return gImageFilters; }
