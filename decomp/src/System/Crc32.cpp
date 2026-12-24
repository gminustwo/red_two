#include "System/Crc32.hpp"

u32 sCrcTable[256];
bool sCrcReady;

const u32 kPolynomial = 0xEDB88320;

void Crc32Init() {
    u32 crc;
    for (u32 i = 0; i < 256; i++) {
        crc = i;
        for (s32 bit = 0; bit < 8; bit++) {
            if (crc & 1)
                crc = crc >> 1 ^ kPolynomial;
            else
                crc >>= 1;
        }
        sCrcTable[i] = crc;
    }
    sCrcReady = true;
}

u32 Crc32(u32 crc, const void* data, u32 size) {
    const u8* bytes = static_cast<const u8*>(data);
    if (!sCrcReady) Crc32Init();
    for (u32 i = 0; i < size; i++) crc = crc >> 8 ^ sCrcTable[(crc ^ bytes[i]) & 0xFF];
    return crc;
}
