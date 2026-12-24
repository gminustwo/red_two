#include "Musyx/Emitters.hpp"
#include "Musyx/Groups.hpp"
#include "Musyx/Hardware.hpp"
#include "Musyx/Seq.hpp"
#include "Musyx/Sound.hpp"
#include "Musyx/SoundData.hpp"
#include "Musyx/Stream.hpp"
#include "Musyx/Synth.hpp"
#include "Musyx/VirtualSample.hpp"
#include "Musyx/Voices.hpp"

enum { kMixFrequency = 32000 };

static inline void Start(u32 mixFrequency, u32 voices, u32 aramSize) {
    GroupsInit();
    DataInit(0, aramSize);
    SeqInit();
    lbl_800964A0 = 0;
    SynthInit(mixFrequency, voices);
    StreamsInit();
    VirtualSamplesInit();
}

s32 sndInit(u8 voices, u8 music, u8 sounds, u8 studios, u32 flags, u32 aramSize) {
    gSndActive = 0;
    if (voices <= 64) gSynthInfo.mVoices = voices;
    else gSynthInfo.mVoices = 64;
    if (studios <= 8) gSynthInfo.mStudios = studios;
    else gSynthInfo.mStudios = 8;
    gSynthInfo.mMaxMusic = music;
    gSynthInfo.mMaxSounds = sounds;
    u32 mixFrequency = kMixFrequency;
    s32 result = fn_80025398(&mixFrequency, gSynthInfo.mVoices, gSynthInfo.mStudios, flags);
    if (result == 0) {
        Start(kMixFrequency, gSynthInfo.mVoices, aramSize);
        fn_80022FC8(flags);
        gSndActive = 1;
        result = 0;
    }
    return result;
}

void sndSetMaxVoices(u8 music, u8 sounds) {
    gSynthInfo.mMaxMusic = music;
    gSynthInfo.mMaxSounds = sounds;
}
