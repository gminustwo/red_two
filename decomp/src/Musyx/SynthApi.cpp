#include "Musyx/Groups.hpp"
#include "Musyx/Hardware.hpp"
#include "Musyx/Seq.hpp"
#include "Musyx/Sound.hpp"
#include "Musyx/SoundData.hpp"
#include "Musyx/Synth.hpp"
#include "Musyx/Voices.hpp"
#include "Sdk/VaList.hpp"

// What the game calls to play sounds, to set volumes and the effects: the functions of Synth.cpp with interrupts off.

u32 sndFXCtrl(VoiceId voice, u8 control, u8 value) {
    fn_80026DD8();
    const u32 found = SynthSetControl(voice, control, value);
    fn_80026DA0();
    return found;
}

u32 sndFXCtrl14(VoiceId voice, u8 control, u16 value) {
    fn_80026DD8();
    const u32 found = SynthSetControl14(voice, control, value);
    fn_80026DA0();
    return found;
}

u32 sndFXKeyOff(VoiceId voice) {
    fn_80026DD8();
    const u32 found = SynthKeyOff(voice);
    fn_80026DA0();
    return found;
}

VoiceId sndFXStartEx(u16 sound, u8 volume, u8 pan, u8 studio) {
    fn_80026DD8();
    const VoiceId voice = SynthStartFX(sound, volume, pan, studio, gSynthItdDefault[studio].mSounds);
    fn_80026DA0();
    return voice;
}

VoiceId sndFXStartPara(u16 sound, u8 volume, u8 pan, u8 studio, u8 count, ...) {
    fn_80026DD8();
    const VoiceId voice = SynthStartFX(sound, volume, pan, studio, gSynthItdDefault[studio].mSounds);
    if (voice != kNoVoiceId && count != 0) {
        va_list list;
        va_start(list, count);
        for (u8 i = 0; i < count; i++) {
            const u8 control = VA_WORD(list, u32);
            const u32 value = VA_WORD(list, u32);
            if (control < 0x40 || control == 0x80 || control == 0x84) SynthSetControl14(voice, control, value);
            else SynthSetControl(voice, control, value);
        }
        va_end(list);
    }
    fn_80026DA0();
    return voice;
}

VoiceId sndFXCheck(VoiceId voice) {
    if (SynthIdVoice(voice) != kNoVoiceId) return voice;
    return kNoVoiceId;
}

bool sndAssignVolGroup2FXID(u16 sound, u8 group) {
    bool found = false;
    fn_80026DD8();
    FXEntry* fx = DataSound(sound);
    if (fx) {
        if (group != kUserSoundGroups) {
            fx->mVolGroup = group;
            SynthSetGroupKind(group, SynthFader::kSounds);
        } else {
            fx->mVolGroup = kFaderSounds;
        }
        found = true;
    }
    fn_80026DA0();
    return found;
}

void sndPauseVolume(u8 volume, u16 time, u8 group) {
    fn_80026DD8();
    SynthPauseVolume(volume, time, group);
    fn_80026DA0();
}

void sndVolume(u8 volume, u16 time, u8 group) {
    fn_80026DD8();
    SynthVolume(volume, time, group, kSeqVolumeContinue, kNoSeq);
    fn_80026DA0();
}

void sndOutputMode(s32 mode) {
    switch (mode) {
    case kOutputMono:
        gSynthMono = true;
        gSynthSurround = false;
        fn_80026188();
        break;
    case kOutputStereo:
        gSynthMono = false;
        gSynthSurround = false;
        fn_80026188();
        break;
    case kOutputSurround:
        gSynthMono = false;
        gSynthSurround = true;
        fn_80026188();
        break;
    }
}

void sndSetAuxProcessingCallbacks(u8 studio, SoundAuxCallback a, void* userA, u8 midiA, SeqId seqA, SoundAuxCallback b,
                                  void* userB, u8 midiB, SeqId seqB) {
    fn_80026DD8();
    if (a) {
        gSynthAuxAMidi[studio] = midiA;
        if (midiA != 0xFF) {
            gSynthAuxAMidiSet[studio] = SeqFind(seqA);
            gSynthAuxACallback[studio] = a;
            gSynthAuxAUser[studio] = userA;
        }
    } else {
        gSynthAuxACallback[studio] = nullptr;
        gSynthAuxAMidi[studio] = 0xFF;
    }
    if (b) {
        gSynthAuxBMidi[studio] = midiB;
        if (midiB != 0xFF) {
            gSynthAuxBMidiSet[studio] = SeqFind(seqB);
            gSynthAuxBCallback[studio] = b;
            gSynthAuxBUser[studio] = userB;
        }
    } else {
        gSynthAuxBCallback[studio] = nullptr;
        gSynthAuxBMidi[studio] = 0xFF;
    }
    fn_80025D28(studio, a, userA, b, userB);
    fn_80026DA0();
}

void sndSetITDDefault(u8 studio, bool music, bool sounds) {
    gSynthItdDefault[studio].mMusic = music;
    gSynthItdDefault[studio].mSounds = sounds;
}

void SynthStartStudio(u8 studio, u32 isMaster, u32 mode) {
    fn_80026DD8();
    gSynthAuxACallback[studio] = nullptr;
    gSynthAuxBCallback[studio] = nullptr;
    gSynthAuxAMidi[studio] = 0xFF;
    gSynthAuxBMidi[studio] = 0xFF;
    gSynthItdDefault[studio].mSounds = false;
    gSynthItdDefault[studio].mMusic = false;
    fn_80026DA0();
    fn_80025D50(studio, isMaster, mode);
}

void SynthStopStudio(u8 studio) {
    for (u32 i = 0; i < gSynthInfo.mVoices; i++) {
        if (studio == gSynthVoice[i].mStudio) {
            if (gSynthVoice[i].mId != 0xFFFFFFFFUL) SynthVoiceKillId(gSynthVoice[i].mIdNode->mId);
            else if (fn_8002546C(i)) fn_80025CFC(i);
        }
    }
    fn_80026DD8();
    gSynthAuxACallback[studio] = nullptr;
    gSynthAuxBCallback[studio] = nullptr;
    gSynthAuxAMidi[studio] = 0xFF;
    gSynthAuxBMidi[studio] = 0xFF;
    fn_80026DA0();
    fn_80025D70(studio);
}

u32 SynthAddStudioInput(u8 studio, const StudioInput* input) { return fn_80025D90(studio, input); }

u32 SynthRemoveStudioInput(u8 studio, const StudioInput* input) { return fn_80025DC4(studio, input); }
