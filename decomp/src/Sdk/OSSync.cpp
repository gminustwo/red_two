#include "Sdk/Mem.hpp"
#include "Sdk/OS.hpp"

// The handler of `sc`, which waits until every write has reached the memory. It is copied to where the processor looks for
// it. The test runs cannot run it: only the game's compiler's version was compared, byte by byte.
#ifdef __MWERKS__
asm void OSSystemCallVector() {
    nofralloc
    mfspr r9, HID0
    ori r10, r9, 8
    mtspr HID0, r10
    isync
    sync
    mtspr HID0, r9
    rfi
}
asm void OSSystemCallVectorEnd() {
    nofralloc
    nop
}
#else
static inline void __sync() { __builtin_ppc_sync(); }
void OSSystemCallVector() {
    const u32 hid0 = __builtin_ppc_mfspr(1008);
    __builtin_ppc_mtspr(1008, hid0 | 8);
    __builtin_ppc_isync();
    __builtin_ppc_sync();
    __builtin_ppc_mtspr(1008, hid0);
}
void OSSystemCallVectorEnd() {}
#endif

void OSInitSystemCall() {
    u8* vector = reinterpret_cast<u8*>(0x80000C00);
    fn_8000538C(vector, reinterpret_cast<void*>(OSSystemCallVector),
                reinterpret_cast<u32>(OSSystemCallVectorEnd) - reinterpret_cast<u32>(OSSystemCallVector));
    DCFlushRangeNoSync(vector, 0x100);
    __sync();
    ICInvalidateRange(reinterpret_cast<u32>(vector), 0x100);
}
