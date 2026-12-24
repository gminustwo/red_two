#include "System/ZlibInflate.hpp"
#include "Sdk/Stdlib.hpp"

// zutil.c of zlib 1.1.3, altered. The license is in ZlibInflate.hpp. The game brings its own two functions instead.

void* zcalloc(void* opaque, u32 items, u32 size) {
    if (opaque) items += size - size;
    return fn_8004FFA4(items, size);
}

void zcfree(void* opaque, void* ptr) {
    fn_80050054(ptr);
    if (opaque) return;
}
