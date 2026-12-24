#include "Musyx/MacroCommands.hpp"

#include "Musyx/Adsr.hpp"
#include "Musyx/DspCtrl.hpp"
#include "Musyx/Hardware.hpp"
#include "Musyx/Macro.hpp"
#include "Musyx/MidiCtrl.hpp"
#include "Musyx/Service.hpp"
#include "Musyx/SoundData.hpp"
#include "Musyx/Voices.hpp"
#include "Musyx/Volume.hpp"

#pragma bool off                                                // MusyX was C, where a comparison is an int


// An octave's half tones as ratios, 0x1000 is 1.
static const u16 kHalfTones[13] = {0x1000, 0x10F3, 0x11F5, 0x1307, 0x1428, 0x155B, 0x16A0,
                                   0x17F9, 0x1966, 0x1AE8, 0x1C82, 0x1E34, 0x2000};

enum { kStateWaits = 1 };
enum { kLowestKey = 0, kHighestKey = 127, kKeySound = 0x80 };
enum { kCommandWait = 4, kCommandSetKey = 0x19 };
const u32 kFullVolume = 0x7F0000;
// More bits of SynthVoice::mFlags
const u64 kOwnEnvelope = 0x100;                                 // the envelope is a macro's, not the sample's
const u64 kNotResampled = 0x80000000000ULL;

union Envelope {                                                // what fn_8002567C takes
    u16 mLevels[4];                                             // kind 0
    EnvelopeTimes mTimes;                                       // kind 1
};

// Envelopes in the project's data are little endian.
struct EnvelopeData {
    u8 mAttack[4];
    u8 mDecay[4];
    u16 mSustain;                                               // +0x08
    u16 mRelease;
    u8 mAttackByVolume[4];                                      // +0x0C: 0x80000000: not at all
    u8 mDecayByKey[4];
};
#define SWAP16(x) (u16((x) << 8 | (x) >> 8))
#define FROM_LE32(b) s32((b)[0] | (b)[1] << 8 | (b)[2] << 16 | (b)[3] << 24)
// Reads its argument again: a function would do that only once.
#define CLAMP_KEY(x) ((x) < kLowestKey ? kLowestKey : (x) > kHighestKey ? kHighestKey : (x))
const s32 kNotAtAll = s32(0x80000000);

u32 MacroWait(SynthVoice* voice, SynthCommand* command) {
    u32 time;
    if ((time = u16(command->mWords[1] >> 16)) != 0) {
        if (command->mWords[0] >> 8 & 1) {                      // ends with the key
            if (voice->mFlags & kVoiceKeyOff) {
                if (!(voice->mFlags & kVoicePedal)) return 0;
                voice->mFlags |= kVoiceKeyOffLater;
            }
            voice->mFlags |= kVoiceWaitsForKeyOff;
        } else {
            voice->mFlags &= ~kVoiceWaitsForKeyOff;
        }
        if (command->mWords[0] >> 24 & 1) {                     // ends with the sample
            if (!(voice->mFlags & kVoiceHasSample) && !fn_8002546C(u8(voice->mId))) return 0;
            voice->mFlags |= kVoiceWaitsForSampleEnd;
        } else {
            voice->mFlags &= ~kVoiceWaitsForSampleEnd;
        }
        if (command->mWords[0] >> 16 & 1) time = fn_800250A8() % time;
        if (time != 0xFFFF) {
            u32 inMilliseconds;
            if ((inMilliseconds = (command->mWords[1] >> 8 & 1) != 0) != 0) fn_800251CC(&time);
            else fn_800251DC(&time, voice);
            if (inMilliseconds) {
                if (command->mWords[1] & 1) voice->mWait = voice->mStartTime + time;
                else voice->mWait = gMacroTime + time;
            } else {
                if (command->mWords[1] & 1) voice->mWait = time;
                else voice->mWait = voice->mWaitStart + time;
            }
            if (voice->mWait <= gMacroTime) {
                voice->mWaitStart = voice->mWait;
                voice->mWait = 0;
            }
        } else {
            voice->mWait = 0xFFFFFFFFFFFFFFFFULL;
        }
        if (voice->mWait != 0) {
            if (voice->mWait != 0xFFFFFFFFFFFFFFFFULL) MacroAddTimed(voice);
            MacroDeactivate(voice, kStateWaits);
            return 1;
        }
    }
    return 0;
}

void MacroLoop(SynthVoice* voice, SynthCommand* command) {
    if (voice->mLoop == 0) {
        if (command->mWords[0] >> 16 & 1) voice->mLoop = fn_800250A8() % u16(command->mWords[1] >> 16);
        else voice->mLoop = command->mWords[1] >> 16;
        if (voice->mLoop == 0xFFFF) goto again;
        voice->mLoop++;
    } else if (voice->mLoop == 0xFFFF) {
        goto again;
    }
    if (--voice->mLoop == 0) return;
again:
    if ((command->mWords[0] >> 8 & 1) && (voice->mFlags & (kVoiceKeyOff | kVoicePedal)) == kVoiceKeyOff) {
        voice->mLoop = 0;
        return;
    }
    if ((command->mWords[0] >> 24 & 1) && !(voice->mFlags & kVoiceHasSample) && !fn_8002546C(u8(voice->mId))) {
        voice->mLoop = 0;
        return;
    }
    voice->mNext = voice->mMacro + u16(command->mWords[1]);
}

void MacroStartVoice(SynthVoice* voice, SynthCommand* command) {
    const s32 sum = voice->mOrgKey + s8(u8(command->mWords[0] >> 8));
    u32 key = CLAMP_KEY(sum);
    if (voice->mIsSound) key |= kKeySound;
    voice->mLocked = 1;
    const u32 child = MacroStart(command->mWords[0] >> 16, command->mWords[1] >> 16, command->mWords[1] >> 24, voice->mSound, key,
                                 voice->mCurVolume >> 16, voice->mPan[0] >> 16, voice->mMidi, voice->mMidiSet, voice->mSection,
                                 command->mWords[1], voice->mTrack, 0, voice->mVolGroup, voice->mStudio, voice->mItd == 0);
    voice->mLocked = 0;
    if (child != 0xFFFFFFFFUL) {
        voice->mLastStarted = gSynthVoice[u8(child)].mIdNode->mId;
        gSynthVoice[u8(child)].mParent = voice->mId;
        if (voice->mChild != 0xFFFFFFFFUL) {
            gSynthVoice[u8(child)].mChild = voice->mChild;
            gSynthVoice[u8(voice->mChild)].mParent = child;
        }
        voice->mChild = child;
        if (voice->mIsSound) SynthCopyControls(&gSynthVoice[u8(child)], voice);
    } else {
        voice->mLastStarted = 0xFFFFFFFF;
    }
}

void MacroStartSample(SynthVoice* voice, SynthCommand* command) {
    static SampleInfo sSample;
    const u16 id = command->mWords[0] >> 8;
    if (DataSample(id, &sSample) == 0) {
        switch (u8(command->mWords[0] >> 24)) {
        case 0:
            sSample.mOffset = command->mWords[1];
            break;
        case 1:                                                 // the louder, the earlier
            sSample.mOffset = u8(127 - (voice->mCurVolume >> 16)) * command->mWords[1] / 127;
            break;
        case 2:
            sSample.mOffset = u8(voice->mCurVolume >> 16) * command->mWords[1] / 127;
            break;
        default:
            sSample.mOffset = 0;
            break;
        }
        if (sSample.mOffset >= sSample.mLength) sSample.mOffset = sSample.mLength - 1;
        fn_800254A8(voice->mId & 0xFF, id, &sSample, (voice->mFlags & kOwnEnvelope) == 0, voice->mPriority << 24 | voice->mAge >> 15,
                    voice->mId, (voice->mFlags & kNotResampled) == 0, voice->mItd);
        voice->mSampleRate = sSample.mInfo;
        if (voice->mPlayRate != 0xFFFFFFFFUL) MacroKeyFromRate(voice);
        voice->mFlags |= kVoiceHasSample;
        SynthKeyChanged(voice);
    }
}

void MacroVibrato(SynthVoice* voice, SynthCommand* command) {
    if (command->mWords[0] >> 24 & 3) voice->mFlags |= kVoiceVibratoByWheel;
    else voice->mFlags &= ~kVoiceVibratoByWheel;
    u32 period = command->mWords[1] >> 16;
    if (command->mWords[1] >> 8 & 1) fn_800251CC(&period);
    else fn_800251DC(&period, voice);
    if (period != 0) {
        voice->mFlags |= kVoiceVibrato;
        voice->mVibratoPeriod = period;
        s8 keys = command->mWords[0] >> 8;
        s8 cents = command->mWords[0] >> 16;
        if (keys < 0) {
            if (cents < 0) voice->mVibratoCents = -cents;
            else voice->mVibratoCents = cents;
            voice->mVibratoKeys = -keys;
            voice->mVibratoTime = voice->mVibratoPeriod / 2;
        } else {
            if (cents < 0) {
                if (keys == 0) {
                    voice->mVibratoCents = -cents;
                    voice->mVibratoTime = voice->mVibratoPeriod / 2;
                } else {
                    voice->mVibratoCents = 100 - cents;
                    keys--;
                    voice->mVibratoTime = 0;
                }
            } else {
                voice->mVibratoCents = cents;
                voice->mVibratoTime = 0;
            }
            voice->mVibratoKeys = keys;
        }
    } else {
        voice->mFlags &= ~kVoiceVibrato;
    }
}

void MacroKeyFromRate(SynthVoice* voice) {
    const u32 wanted = voice->mPlayRate & 0xFFFFFF;
    const u32 own = voice->mSampleRate & 0xFFFFFF;
    if (own == wanted) {
        voice->mKey = voice->mSampleRate >> 24;
        voice->mDetune = 0;
    } else if (own < wanted) {
        const u32 ratio = (wanted << 12) / own;
        const u32 whole = ratio >> 12;
        s32 octave;
        for (octave = 0; octave < 11; octave++) {
            if (whole < u32(1 << (octave + 1))) break;
        }
        const u32 rest = ratio / (1 << octave);
        s32 i;
        for (i = 11;; i--) {
            if (rest > kHalfTones[i]) break;
        }
        voice->mKey = (voice->mSampleRate >> 24) + 12 * octave + i;
        voice->mDetune = (rest - kHalfTones[i]) * 100 / (kHalfTones[i + 1] - kHalfTones[i]);
    } else {
        const u32 ratio = (own << 12) / wanted;
        const u32 whole = ratio >> 12;
        s32 octave;
        for (octave = 0; octave < 11; octave++) {
            if (whole < u32(1 << (octave + 1))) break;
        }
        const u32 rest = ratio / (1 << octave);
        s32 i;
        for (i = 11;; i--) {
            if (rest > kHalfTones[i]) break;
        }
        const s32 down = octave * 12 + i;
        if (down > s32(voice->mSampleRate >> 24)) {
            voice->mDetune = 0;
            voice->mKey = 0;
        } else {
            voice->mKey = (voice->mSampleRate >> 24) - down;
            voice->mDetune = (kHalfTones[i] - rest) * 100 / (kHalfTones[i + 1] - kHalfTones[i]);
        }
    }
}

void MacroSetEnvelope(SynthVoice* voice, SynthCommand* command) {
    const void* curve = DataCurve(command->mWords[0] >> 8);
    if (curve) {
        Envelope envelope;
        if (u8(command->mWords[0] >> 24) == 0) {
            const u16* levels = static_cast<const u16*>(curve);
            envelope.mLevels[0] = SWAP16(levels[0]);
            envelope.mLevels[1] = SWAP16(levels[1]);
            envelope.mLevels[2] = SWAP16(levels[2]);
            envelope.mLevels[3] = SWAP16(levels[3]);
            fn_8002567C(voice->mId & 0xFF, &envelope, 0);
        } else {
            const EnvelopeData* data = static_cast<const EnvelopeData*>(curve);
            const f32 sustain = lbl_80063104[SWAP16(data->mSustain) >> 5];
            envelope.mTimes.mAttack = FROM_LE32(data->mAttack);
            envelope.mTimes.mDecay = FROM_LE32(data->mDecay);
            envelope.mTimes.mSustain = 4096.0f * sustain;
            envelope.mTimes.mRelease = SWAP16(data->mRelease);
            const s32 byVolume = FROM_LE32(data->mAttackByVolume);
            const s32 byKey = FROM_LE32(data->mDecayByKey);
            if (byVolume != kNotAtAll) envelope.mTimes.mAttack += s32(1.1920929e-07f * f32(voice->mVolume) * f32(byVolume));
            if (byKey != kNotAtAll) envelope.mTimes.mDecay += s32(0.0078125f * f32(voice->mOrgKey) * f32(byKey));
            fn_8002567C(voice->mId & 0xFF, &envelope, 1);
        }
        voice->mFlags |= kOwnEnvelope;
    }
}

void MacroSetPitchEnvelope(SynthVoice* voice, SynthCommand* command) {
    const EnvelopeData* data = static_cast<const EnvelopeData*>(DataCurve(command->mWords[0] >> 8));
    if (data) {
        voice->mPitchEnvelopeRange = s8(command->mWords[1]) << 8;
        if (voice->mPitchEnvelopeRange >= 0) {
            voice->mPitchEnvelopeRange += (s16(s8(command->mWords[1] >> 8)) << 8) / 100;
        } else {
            voice->mPitchEnvelopeRange -= (s16(s8(command->mWords[1] >> 8)) << 8) / 100;
        }
        EnvelopeTimes times;
        times.mAttack = FROM_LE32(data->mAttack);
        times.mDecay = FROM_LE32(data->mDecay);
        times.mSustain = SWAP16(data->mSustain);
        times.mRelease = SWAP16(data->mRelease);
        const s32 byVolume = FROM_LE32(data->mAttackByVolume);
        const s32 byKey = FROM_LE32(data->mDecayByKey);
        if (byVolume != kNotAtAll) times.mAttack += s32(1.1920929e-07f * f32(voice->mVolume) * f32(byVolume));
        if (byKey != kNotAtAll) times.mDecay += s32(0.0078125f * f32(voice->mOrgKey) * f32(byKey));
        voice->mPitchEnvelope.mMode = Adsr::kDecibel;
        voice->mPitchEnvelope.x26_ = 0;
        voice->mPitchEnvelope.mAttackTime = fn_8001B6AC(times.mAttack);
        voice->mPitchEnvelope.mDecayTime = fn_8001B6AC(times.mDecay);
        const u32 level = times.mSustain >> 2 > 0x3FFU ? 0x3FF : times.mSustain >> 2;
        voice->mPitchEnvelope.mSustainLevel = 193 - lbl_80062D04[level];
        voice->mPitchEnvelope.mReleaseTime = times.mRelease;
        fn_8001B974(&voice->mPitchEnvelope);
        voice->mFlags |= kVoicePitchEnvelope;
    }
}

void MacroMovePan(SynthVoice* voice, SynthCommand* command, u8 which) {
    const s32 time = voice->mPanTime[which] = command->mWords[0] >> 16;
    fn_800251CC(reinterpret_cast<u32*>(&voice->mPanTime[which]));
    const s32 change = s8(command->mWords[1]) << 16;
    voice->mPan[which] = (command->mWords[0] >> 8 & 0xFF) << 16;
    voice->mPanTarget[which] = voice->mPan[which] + change;
    // divided by the milliseconds, not by the time in mPanTime
    if (u32(voice->mPanTime[which]) != 0) voice->mPanStep[which] = change / time;
    else voice->mPanStep[which] = change;
    voice->mFlags |= kVoiceNewPan;
}

u32 MacroBendVolume(u32 volume, u16 curve) {
    if (curve != 0xFFFF) {
        const u8* levels = static_cast<const u8*>(DataCurve(curve));
        if (levels) {
            const u32 at = volume >> 16;
            const u32 between = volume & 0xFFFF;
            if (at < 127) {
                const u32 more = between * (levels[at + 1] - levels[at]);
                volume = (levels[at] << 16) + more;
            }
            else volume = levels[at] << 16;
        }
    }
    return volume;
}

void MacroFade(SynthVoice* voice, SynthCommand* command, u32 start) {
    u32 time = command->mWords[1] >> 16;
    if (command->mWords[1] >> 8 & 1) fn_800251CC(&time);
    else fn_800251DC(&time, voice);
    s32 steps = fn_80025224(time);
    if (steps == 0) steps = 1;
    u32 target = voice->mCurVolume * u8(command->mWords[0] >> 8) >> 7;
    target += command->mWords[0] & 0xFF0000;
    if (target > kFullVolume) target = kFullVolume;
    u16 curve = u8(command->mWords[0] >> 24);
    curve |= u8(command->mWords[1]) << 8;
    target = MacroBendVolume(target, curve);
    voice->mFadeTarget = target;
    voice->mFadeVolume = start;
    voice->mFadeStep = s32(target - start) / steps;
    voice->mCurVolume = start;
    voice->mFlags |= kVoiceFades;
}

void MacroRandomKey(SynthVoice* voice, SynthCommand* command) {
    u8 low, high;
    s8 detune;
    if (u8(command->mWords[1] >> 8) == 0) {
        low = command->mWords[0] >> 8;
        high = command->mWords[0] >> 24;
        if (low > high) {
            const u8 other = low;
            low = high;
            high = other;
        }
    } else {
        long highest, lowest;
        lowest = voice->mKey - u8(command->mWords[0] >> 8);
        highest = voice->mKey + u8(command->mWords[0] >> 24);
        low = CLAMP_KEY(lowest);
        high = CLAMP_KEY(highest);
    }
    if (u8(command->mWords[1]) != 0) detune = fn_800250A8() % 201 - 100;
    else detune = u8(command->mWords[0] >> 16);
    // the command becomes the one that sets the key, and then a wait for nothing
    command->mWords[0] = (low + fn_800250A8() % (high - low + 1)) << 8 | (u8(detune) << 16 | kCommandSetKey);
    command->mWords[1] = 0;
    voice->mKey = command->mWords[0] >> 8 & 0x7F;
    voice->mDetune = command->mWords[0] >> 16;
    if (SynthVoiceIsLast(voice)) fn_800241E4(voice->mMidi, voice->mMidiSet, voice->mKey);
    command->mWords[0] = kCommandWait;
    MacroWait(voice, command);
}
