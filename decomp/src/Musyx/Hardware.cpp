#include "Musyx/Hardware.hpp"

#include "Musyx/Aram.hpp"
#include "Musyx/DspCtrl.hpp"
#include "Musyx/Emitters.hpp"
#include "Musyx/HwDolphin.hpp"
#include "Musyx/Seq.hpp"
#include "Musyx/SoundData.hpp"
#include "Musyx/Stream.hpp"
#include "Musyx/Synth.hpp"
#include "Musyx/VirtualSample.hpp"
#include "Musyx/Volume.hpp"
#include "Sdk/OS.hpp"
#include "System/Runtime.hpp"

#ifdef __MWERKS__
#pragma bool off                        // the library was C: a comparison is an int
#endif

enum { kMilliseconds = 5, kNotSet = 0xFF, kMostPitch = 0x3FFF, kDecibelSteps = 193 };

extern const u16 kEarDelays[128];       // samples for each place between left and right

SoundHooks gSoundHooks;
// The game's compiler needs it defined here, the test runs have to find the game's.
#ifdef __MWERKS__
static u8 sMillisecond;                 // of the five that a turn makes: the one that is worked out now
#else
extern u8 sMillisecond;
#endif
extern u16 sSrcTypes[4];
extern u16 sSrcCoefs[4];

// The sound processor asks for the next 5 milliseconds.
void fn_8002522C() {
    u8 k;
    u8 i;

    if (gSndActive) {
        fn_80012D04();
        fn_80026E10();
        salCtrlDsp(fn_80026BC8());
        fn_80026E30();

        fn_80026E10();
        DspRunAuxCallbacks();
        fn_80026E30();

        fn_80026E10();
        gDspAuxFrame ^= 1;
        gDspFrame = (gDspFrame + 1) % 3;
        for (i = 0; i < gDspVoiceCount; i++) {
            for (k = 0; k < kMilliseconds; k++) gDspVoices[i].mChanged[k] = 0;
        }
        fn_80026E30();

        for (k = 0; k < kMilliseconds; k++) {
            fn_80026E10();
            fn_8002545C(k);
            SeqUpdate(0x100);
            SynthHandle(0x100);
            fn_80026E30();
        }

        fn_80026E10();
        fn_8002545C(0);
        fn_80022BFC();
        fn_80026E30();

        fn_80026E10();
        StreamsHandle();
        fn_80026E30();

        fn_80026E10();
        VirtualSamplesUpdate();
        fn_80026E30();
    }
}

s32 fn_80025398(u32* mixFrequency, u16 voices, u16 studios, u32 flags) {
    fn_80026D74();
    gDspAuxFrame = 0;
    gDspFrame = 0;
    gDspMessageCallback = nullptr;
    if (fn_80026ADC(fn_8002522C, flags, mixFrequency) && DspInit(voices, studios, (flags & 1) != 0) && fn_80026BF4(flags)) {
        fn_80026DA0();
        fn_80026BA8();
        return 0;
    }
    return -1;
}

void fn_8002545C(u8 millisecond) { sMillisecond = millisecond; }

u8 fn_80025464() { return sMillisecond; }

u32 fn_8002546C(u32 voice) { return gDspVoices[voice].mState != DspVoice::kFree; }

void fn_8002548C(u32 (*callback)(u32, u32)) { gDspMessageCallback = callback; }

void fn_80025494(u32 voice, u32 priority) { gDspVoices[voice].mPriority = priority; }

void fn_800254A8(u32 voice, u16 number, const SampleInfo* sample, u32 resetEnvelope, u32 priority, u32 id, u32 resample,
                 u8 itd) {
    u8 k;
    u32 breaks;
    breaks = 0;
    for (k = 0; k <= sMillisecond; k++) {
        breaks |= gDspVoices[voice].mChanged[k] & DspVoice::kBreak;
        gDspVoices[voice].mChanged[k] = 0;
    }
    gDspVoices[voice].mChanged[0] = breaks;
    gDspVoices[voice].mPriority = priority;
    gDspVoices[voice].mMessageArg = id;
    gDspVoices[voice].mFlags = 0;
    gDspVoices[voice].mSample = number;
    gDspVoices[voice].mInfo = *sample;
    if (resetEnvelope) {
        gDspVoices[voice].mAdsr.mMode = Adsr::kLinear;
        gDspVoices[voice].mAdsr.mAttackTime = 0;
        gDspVoices[voice].mAdsr.mDecayTime = 0;
        gDspVoices[voice].mAdsr.mSustainLevel = 0x7FFF;
        gDspVoices[voice].mAdsr.mReleaseTime = 0;
    }
    gDspVoices[voice].mSetPitch = kNotSet;
    gDspVoices[voice].mSetVolumes = kNotSet;
    gDspVoices[voice].mSetAuxA = kNotSet;
    gDspVoices[voice].mSetAuxB = kNotSet;
    if (resample) {
        fn_80025978(voice, 0);
        fn_800259A4(voice, 1);
    }
    fn_800259D0(voice, itd);
}

void fn_80025654(u32 voice) { gDspVoices[voice].mChanged[sMillisecond] |= DspVoice::kBreak; }

void fn_8002567C(u32 voice, const void* envelope, u8 kind) {
    switch (kind) {
    case 0: {
        const LevelEnvelope* levels = static_cast<const LevelEnvelope*>(envelope);
        gDspVoices[voice].mAdsr.mMode = Adsr::kLinear;
        gDspVoices[voice].mAdsr.mAttackTime = levels->mAttack;
        gDspVoices[voice].mAdsr.mDecayTime = levels->mDecay;
        u32 sustain;
        if ((sustain = levels->mSustain << 3) > 0x7FFF) sustain = 0x7FFF;
        gDspVoices[voice].mAdsr.mSustainLevel = sustain;
        gDspVoices[voice].mAdsr.mReleaseTime = levels->mRelease;
        break;
    }
    case 1:
    case 2: {
        const EnvelopeTimes* decibels = static_cast<const EnvelopeTimes*>(envelope);
        gDspVoices[voice].mAdsr.mMode = Adsr::kDecibel;
        gDspVoices[voice].mAdsr.x26_ = 0;
        if (kind == 1) {
            gDspVoices[voice].mAdsr.mAttackTime = u16(fn_8001B6AC(decibels->mAttack));
            gDspVoices[voice].mAdsr.mDecayTime = u16(fn_8001B6AC(decibels->mDecay));
            u32 sustain;
            if ((sustain = decibels->mSustain >> 2) > 0x3FF) sustain = 0x3FF;
            gDspVoices[voice].mAdsr.mSustainLevel = kDecibelSteps - lbl_80062D04[sustain];
        } else {
            gDspVoices[voice].mAdsr.mAttackTime = u16(decibels->mAttack);
            gDspVoices[voice].mAdsr.mDecayTime = u16(decibels->mDecay);
            gDspVoices[voice].mAdsr.mSustainLevel = decibels->mSustain;
        }
        gDspVoices[voice].mAdsr.mReleaseTime = decibels->mRelease;
        break;
    }
    }
    gDspVoices[voice].mChanged[0] |= DspVoice::kEnvelope;
}

void fn_8002582C(u32 voice, u32 address, u32 length) {
    gDspVoices[voice].mStreamAddress = address;
    gDspVoices[voice].mStreamLength = length;
}

u32 fn_8002584C(u32 voice) { return gDspVoices[voice].mInStream; }

u8 fn_80025860(u32 voice) { return gDspVoices[voice].mInfo.mFormat; }

u16 fn_80025874(u32 voice) { return gDspVoices[voice].mSample; }

void fn_80025888(u32 voice, u8 predScale) { gDspVoices[voice].mStreamPredScale = predScale; }

void fn_8002589C(u32 voice, u8 studio) {
    gDspVoices[voice].mStart = sMillisecond;
    DspVoiceActivate(&gDspVoices[voice], studio);
}

void fn_800258D8(u32 voice) { gDspVoices[voice].mChanged[sMillisecond] |= DspVoice::kKeyOff; }

void fn_80025900(u32 voice, u16 pitch) {
    DspVoice* dsp = &gDspVoices[voice];
    if (pitch >= kMostPitch + 1) pitch = kMostPitch;
    if (dsp->mSetPitch != kNotSet && dsp->mPitch[dsp->mSetPitch] == pitch << 4) return;
    dsp->mPitch[sMillisecond] = pitch << 4;
    dsp->mChanged[sMillisecond] |= DspVoice::kPitch;
    dsp->mSetPitch = sMillisecond;
}

void fn_80025978(u32 voice, u8 type) {
    DspVoice* dsp = &gDspVoices[voice];
    dsp->mSrcType = sSrcTypes[type];
    dsp->mChanged[0] |= DspVoice::kSrcType;
}

void fn_800259A4(u32 voice, u8 filter) {
    DspVoice* dsp = &gDspVoices[voice];
    dsp->mSrcCoef = sSrcCoefs[filter];
    dsp->mChanged[0] |= DspVoice::kSrcCoef;
}

void fn_800259D0(u32 voice, u8 itd) {
    if (itd == 0) {
        gDspVoices[voice].mFlags |= 0x80000000;
        gDspVoices[voice].mItdLeft = 16;
        gDspVoices[voice].mItdRight = 16;
    } else {
        gDspVoices[voice].mFlags &= ~0x80000000;
    }
}

void fn_80025A2C(u32 voice, u8 table, f32 volume, u32 pan, u32 span, f32 auxA, f32 auxB) {
    f32 volumes[9];
    DspVoice* dsp = &gDspVoices[voice];
    if (volume >= 1.0f) volume = 1.0f;
    if (auxA >= 1.0f) auxA = 1.0f;
    if (auxB >= 1.0f) auxB = 1.0f;
    CalcVolumes(table, volumes, volume, pan, span, auxA, auxB, (dsp->mFlags & 0x80000000) != 0,
                gDspStudios[dsp->mStudio].mType == 1);

    s32 left = s32(32767.0f * volumes[0]);
    s32 right = s32(32767.0f * volumes[1]);
    s32 surround = s32(32767.0f * volumes[2]);
    if (dsp->mSetVolumes == kNotSet || dsp->mVolumeLeft != u16(left) || dsp->mVolumeRight != u16(right) ||
        dsp->mVolumeSurround != u16(surround)) {
        dsp->mVolumeLeft = left;
        dsp->mVolumeRight = right;
        dsp->mVolumeSurround = surround;
        dsp->mChanged[0] |= DspVoice::kVolumes;
        dsp->mSetVolumes = 0;
    }

    left = s32(32767.0f * volumes[3]);
    right = s32(32767.0f * volumes[4]);
    surround = s32(32767.0f * volumes[5]);
    if (dsp->mSetAuxA == kNotSet || dsp->mAuxALeft != u16(left) || dsp->mAuxARight != u16(right) || dsp->mAuxASurround != u16(surround)) {
        dsp->mAuxALeft = left;
        dsp->mAuxARight = right;
        dsp->mAuxASurround = surround;
        dsp->mChanged[0] |= DspVoice::kAuxAVolumes;
        dsp->mSetAuxA = 0;
    }

    left = s32(32767.0f * volumes[6]);
    right = s32(32767.0f * volumes[7]);
    surround = s32(32767.0f * volumes[8]);
    if (dsp->mSetAuxB == kNotSet || dsp->mAuxBLeft != u16(left) || dsp->mAuxBRight != u16(right) || dsp->mAuxBSurround != u16(surround)) {
        dsp->mAuxBLeft = left;
        dsp->mAuxBRight = right;
        dsp->mAuxBSurround = surround;
        dsp->mChanged[0] |= DspVoice::kAuxBVolumes;
        dsp->mSetAuxB = 0;
    }

    if (dsp->mFlags & 0x80000000) {
        dsp->mItdLeft = kEarDelays[pan >> 16 & 0xFF];
        dsp->mItdRight = 32 - kEarDelays[pan >> 16 & 0xFF];
        dsp->mChanged[0] |= DspVoice::kItdShifts;
    }
}

void fn_80025CFC(u32 voice) { DspVoiceDeactivate(&gDspVoices[voice]); }

void fn_80025D28(u8 studio, SoundAuxCallback a, void* userA, SoundAuxCallback b, void* userB) {
    DspStudio* s = &gDspStudios[studio];
    s->mCallbackA = reinterpret_cast<DspAuxCallback>(a);
    s->mUserA = userA;
    s->mCallbackB = reinterpret_cast<DspAuxCallback>(b);
    s->mUserB = userB;
}

void fn_80025D50(u8 studio, u32 isMaster, u32 mode) { DspStudioActivate(studio, isMaster, mode); }

void fn_80025D70(u8 studio) { DspStudioDeactivate(studio); }

u32 fn_80025D90(u8 studio, const StudioInput* input) {
    return DspStudioAddInput(&gDspStudios[studio], reinterpret_cast<DspStudioInput*>(const_cast<StudioInput*>(input)));
}

u32 fn_80025DC4(u8 studio, const StudioInput* input) {
    return DspStudioRemoveInput(&gDspStudios[studio], reinterpret_cast<DspStudioInput*>(const_cast<StudioInput*>(input)));
}

void fn_80025DF8(u32 voice, u8 studio) { DspVoiceMove(&gDspVoices[voice], studio); }

u32 fn_80025E24(u32 voice) {
    u32 samples;
    u32 nibble;

    if (gDspVoices[voice].mState != DspVoice::kRuns) return 0;
    switch (gDspVoices[voice].mInfo.mFormat) {
    case SampleInfo::kAdpcm:
    case SampleInfo::kAdpcmPoints:
    case SampleInfo::kAdpcmStream:
    case SampleInfo::kAdpcmVirtual:
        samples = (gDspVoices[voice].mAddress - (gDspVoices[voice].mInfo.mAddress << 1) >> 4) * 14;
        nibble = gDspVoices[voice].mAddress & 0xF;
        if (nibble < 2) return samples;
        samples = nibble + samples;
        return samples - 2;
    case SampleInfo::kPcm8: return gDspVoices[voice].mAddress - gDspVoices[voice].mInfo.mAddress;
    case SampleInfo::kPcm16: return gDspVoices[voice].mAddress - (gDspVoices[voice].mInfo.mAddress >> 1);
    }
    return voice;                       // there are no others
}

void fn_80025EC8(void* data, u32 offset, u32 bytes, u8 buffer, SoundMemoryCallback callback, u32 user) {
    u32 room;
    const u32 address = fn_8002688C(buffer, &room);
    bytes += offset & 31;
    offset &= ~31;
    bytes = (bytes + 31) & ~31;
    const u32 from = reinterpret_cast<u32>(data) + offset;
    DCStoreRange(from, bytes);
    fn_8002625C(from, address + offset, bytes, 1, callback, user);
}

u8 fn_80025F50(u32 bytes) { return fn_80026780(bytes); }

void fn_80025F70(u8 buffer) { fn_800268C4(buffer); }

u32 fn_80025F90(u8 buffer) { return fn_8002688C(buffer, nullptr); }

u32 fn_80025FB4(void* samples) { return reinterpret_cast<u32>(samples); }

s32 fn_80025FB8(s32 cents) {
    return fn_8004F5DC(4096.0f * u32(cents) / gSynthInfo.mMixFrequency);
}

void fn_80026014(u32 start, u32 size) { fn_80026404(size); }

// The bytes of a sample, by the format in the length's highest byte
static inline u32 SampleBytes(const SampleHeader* header) {
    u32 length = header->mLength;
    const u8 format = length >> 24;
    length &= 0xFFFFFF;
    switch (format) {
    case SampleInfo::kAdpcm:
    case SampleInfo::kAdpcmPoints:
    case SampleInfo::kAdpcmStream:
    case SampleInfo::kAdpcmVirtual: return (length + 13) / 14 * 8;
    case SampleInfo::kPcm16: return length * 2;
    default: return length;
    }
}

void fn_80026038(SampleHeader** header, u32* samples) {
    const u32 bytes = SampleBytes(*header);
    *samples = fn_80026638(*samples, bytes);
}

void fn_800260CC(const SampleHeader* header, u32 samples) {
    fn_800266A0(samples, SampleBytes(header));
}

void fn_80026150() { fn_800263F4(); }

void fn_80026170() {}

void sndSetHooks(const SoundHooks* hooks) { gSoundHooks = *hooks; }

void fn_80026188() { gDspSurroundOn = 0; }

u32 fn_80026194(u32 voice) {
    if (gDspVoices[voice].mState == DspVoice::kFree) return 0xFFFFFFFF;
    return gDspVoices[voice].mVirtual;
}

u32 fn_800261BC(u32 voice) { return gDspVoices[voice].mState == DspVoice::kStarting; }
