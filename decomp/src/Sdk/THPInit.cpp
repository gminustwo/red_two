#include "Sdk/THP.hpp"

#include "Sdk/OS.hpp"

struct CachePart {
    u32 mNumber;
    u32 mSize;
};

// In the order of the game's memory. The game's compiler needs them defined here, the test runs have to find the game's.
#ifdef __MWERKS__
#define STATIC static
#else
#define STATIC extern
#endif

STATIC u8* gThpParts512[2][5];     // two buffers in the locked cache, one behind the other: Y and four pieces of color
STATIC u8* gThpParts640[2][9];
u8* gThpLines512[3];            // Y, U and V of a row of macroblocks
u8* gThpLines640[3];

static const u32 kLockedCache = 0xE0000000;

#ifdef __MWERKS__
#define SET_GQR(number, value) { asm { li r3, value; oris r3, r3, value; mtspr number, r3 } }
#else
#define SET_GQR(number, value) __builtin_ppc_mtspr(number, (value) << 16 | (value))
#endif

static CachePart sParts512[5] = {{0, 0x1000}, {1, 0x400}, {2, 0x400}, {3, 0x400}, {4, 0x400}};
static CachePart sParts640[9] = {{0, 0x1000}, {1, 0x200}, {2, 0x200}, {3, 0x200}, {4, 0x200},
                                 {5, 0x200}, {6, 0x200}, {7, 0x200}, {8, 0x200}};

void THPInit() {
    if ((PPCMfhid2() & 0x10000000) == 0) {
        DCInvalidateRange(kLockedCache, 0x4000);
        LCEnable();
    }

    u8* at = reinterpret_cast<u8*>(kLockedCache);
    int bank, part;
    for (bank = 0; bank < 2; bank++) {
        for (part = 0; part < 5; part++) {
            gThpParts512[bank][part] = at;
            at += sParts512[part].mSize;
        }
    }
    at = reinterpret_cast<u8*>(kLockedCache);
    for (bank = 0; bank < 2; bank++) {
        for (part = 0; part < 9; part++) {
            gThpParts640[bank][part] = at;
            at += sParts640[part].mSize;
        }
    }

    at = reinterpret_cast<u8*>(kLockedCache);
    gThpLines512[0] = at;
    at += 0x2000;
    gThpLines512[1] = at;
    at += 0x800;
    gThpLines512[2] = at;
    at = reinterpret_cast<u8*>(kLockedCache);
    gThpLines640[0] = at;
    at += 0x2800;
    gThpLines640[1] = at;
    at += 0xA00;
    gThpLines640[2] = at;

    SET_GQR(914, 4);        // GQR2: bytes, GQR3: 16 bits; GQR4 and GQR5 the same with a sign
    SET_GQR(915, 5);
    SET_GQR(916, 6);
    SET_GQR(917, 7);
}
