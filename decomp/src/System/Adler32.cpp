#include "System/ZlibInflate.hpp"

// adler32.c of zlib 1.1.3, altered. The license is in ZlibInflate.hpp.

enum {
    BASE = 65521,                   // the largest prime below 65536
    NMAX = 5552                     // the most bytes before the sums could overflow
};

#define DO1(buf, i) { s1 += buf[i]; s2 += s1; }
#define DO2(buf, i) DO1(buf, i); DO1(buf, i + 1);
#define DO4(buf, i) DO2(buf, i); DO2(buf, i + 2);
#define DO8(buf, i) DO4(buf, i); DO4(buf, i + 4);
#define DO16(buf) DO8(buf, 0); DO8(buf, 8);

u32 adler32(u32 adler, const void* data, u32 len) {
    const u8* buf = static_cast<const u8*>(data);
    u32 s1 = adler & 0xffff;
    u32 s2 = (adler >> 16) & 0xffff;
    int k;

    if (buf == nullptr) return 1L;

    while (len > 0) {
        k = len < NMAX ? len : NMAX;
        len -= k;
        while (k >= 16) {
            DO16(buf);
            buf += 16;
            k -= 16;
        }
        if (k != 0) do {
            s1 += *buf++;
            s2 += s1;
        } while (--k);
        s1 %= BASE;
        s2 %= BASE;
    }
    return (s2 << 16) | s1;
}
