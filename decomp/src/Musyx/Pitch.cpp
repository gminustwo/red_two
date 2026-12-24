#include "Musyx/Pitch.hpp"

#include "Musyx/Synth.hpp"
#include "System/Runtime.hpp"

extern const f32 lbl_80062780[128];             // 2 to the power n / 12,
extern const f32 lbl_80062980[128];             // and the other way

u16 PitchUpOne(u16 pitch) { return u16(pitch * 1.0594631f); }

u32 PitchOfKey(u8 key, u32 sample) {
    if (sample == 0xFFFFFFFF) sample = 0x40005622;              // key 64, 22050 Hz
    const u8 own = sample >> 24;
    f32 rate;
    if (key != own) {
        f32 ratio;
        if (own < key) {
            ratio = lbl_80062780[key - own];
        } else {
            ratio = lbl_80062980[own - key];
        }
        rate = f32(sample & 0xFFFFFF) * ratio;
    } else {
        rate = f32(sample & 0xFFFFFF);
    }
    return fn_8004F5DC(4096.0f * rate / f32(gSynthInfo.mMixFrequency));
}
