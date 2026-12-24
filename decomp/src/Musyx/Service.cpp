#include "Musyx/Service.hpp"

#include "Musyx/Synth.hpp"

extern const s16 kSines[1024];                                  // a quarter of a turn

// The game's compiler needs it defined here, the test runs have to find the game's.
#ifdef __MWERKS__
static u32 sRandomSeed = 1;
#else
extern u32 sRandomSeed;
#endif

u16 fn_800250A8() {
    sRandomSeed *= 0xA8351D63;
    return sRandomSeed >> 6;
}

s16 fn_800250C8(u16 angle) {
    const s16* sines = kSines;
    angle &= 0xFFF;
    if (angle < 1024) return sines[angle];
    if (angle < 2048) return sines[1023 - (angle & 1023)];
    if (angle < 3072) return -sines[angle & 1023];
    return -sines[1023 - (angle & 1023)];
}

void* fn_80025134(const void* key, const void* table, s32 count, s32 size, ServiceCompare compare) {
    if (count != 0) {
        s32 low = 1;
        s32 high = count;
        s32 middle;
        do {
            middle = (low + high) >> 1;
            const u8* entry = static_cast<const u8*>(table) + size * (middle - 1);
            const s32 order = compare(key, entry);
            if (order == 0) return const_cast<u8*>(entry);
            if (order < 0) high = middle - 1;
            else low = middle + 1;
        } while (low <= high);
    }
    return nullptr;
}

void fn_800251CC(u32* time) { *time <<= 8; }

void fn_800251DC(u32* time, SynthVoice* voice) { *time = (*time << 16) / SynthVoiceTicks(voice) * 1000 >> 5; }

u32 fn_80025224(u32 time) { return time >> 8; }
