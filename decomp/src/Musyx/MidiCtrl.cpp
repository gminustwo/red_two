#include "Musyx/MidiCtrl.hpp"

#include "Musyx/Macro.hpp"
#include "Sdk/Mem.hpp"
#include "System/Runtime.hpp"

#ifdef __MWERKS__
#pragma bool off                        // the library was C: a comparison is an int
#endif

enum { kSongs = 8, kChannels = 16, kMostVoices = 64 };
enum { kCombineBits = 0xF, kFromVariable = 0x10 };
enum { kSet, kAdd, kMultiply, kSubtract };
enum { kMostPitchBend = 24 };

// In the order of the game's memory; the game's compiler needs them defined here, the test runs have to find the game's.
#ifdef __MWERKS__
#define OWN static
#else
#define OWN extern
#endif

OWN u8 sLastKeys[kSongs][kChannels];
OWN u8 sSoundLastKeys[kMostVoices];
OWN u8 sControls[kSongs][kChannels][kControllers];
OWN u8 sSoundControls[kMostVoices][kControllers];
OWN u8 sGlides[kSongs][kChannels];
OWN u8 sSoundGlides[kMostVoices];
OWN u32 sStudioDirty[kSongs][kChannels];
OWN MidiChannelDefaults sDefaults[kSongs][kChannels];
OWN MidiChannelDefaults sSoundDefaults[kMostVoices];

#ifdef __MWERKS__
#define SHIFT_RIGHT(x, n) ((x) >> (n))
#else
#define SHIFT_RIGHT(x, n) fn_8004FA70(x, n)
#endif

extern const u32 kStudioDirtyA[kStudioInputs];
extern const u32 kStudioDirtyB[kStudioInputs];
extern const u8 kFirstControls[kControllers];
extern const u8 kResetControls[kControllers];       // 0xFF: keeps its value

void fn_800234FC(u8 midi, u8 midiSet, s32 flags) { sStudioDirty[midiSet][midi] |= flags; }

// Registered parameter 0 is the range of the pitch bend: it is set, or changed by one.
static inline void SetBendRange(u8 midi, u8 midiSet, u8 range) {
    for (u32 i = 0; i < gSynthInfo.mVoices; i++) {
        if (midiSet == gSynthVoice[i].mMidiSet && midi == gSynthVoice[i].mMidi)
            gSynthVoice[i].mPitchBendLower = gSynthVoice[i].mPitchBendUpper = range;
    }
}

// The parameters that MIDI registers: number 0 is the range of the pitch bend. A sound has no song (midiSet 0xFF), but the
// game takes it for one here, so that it reads and writes far behind the tables. Another mistake of the game: MIDI's data
// increment lowers the range, and the decrement raises it.
#define SET_PARAMETER \
    switch (control) {                                                                                                 \
    case kCtrlDataEntry:                                                                                               \
        switch (u16(sControls[midiSet][midi][kCtrlParameterLow] | sControls[midiSet][midi][kCtrlParameterHigh] << 8)) {\
        case 0:                                                                                                        \
            range = value > kMostPitchBend ? kMostPitchBend : value;                                                   \
            sDefaults[midiSet][midi].mPitchBendRange = range;                                                          \
            SetBendRange(midi, midiSet, range);                                                                        \
            break;                                                                                                     \
        }                                                                                                              \
        break;                                                                                                         \
    case kCtrlDataEntryLow: break;                                                                                     \
    case kCtrlDataIncrement:                                                                                           \
        switch (u16(sControls[midiSet][midi][kCtrlParameterLow] | sControls[midiSet][midi][kCtrlParameterHigh] << 8)) {\
        case 0:                                                                                                        \
            range = sDefaults[midiSet][midi].mPitchBendRange;                                                          \
            if (range != 0) range--;                                                                                   \
            sDefaults[midiSet][midi].mPitchBendRange = range;                                                          \
            SetBendRange(midi, midiSet, range);                                                                        \
            break;                                                                                                     \
        }                                                                                                              \
        break;                                                                                                         \
    case kCtrlDataDecrement:                                                                                           \
        switch (u16(sControls[midiSet][midi][kCtrlParameterLow] | sControls[midiSet][midi][kCtrlParameterHigh] << 8)) {\
        case 0:                                                                                                        \
            range = sDefaults[midiSet][midi].mPitchBendRange;                                                          \
            if (range < kMostPitchBend) range++;                                                                       \
            sDefaults[midiSet][midi].mPitchBendRange = range;                                                          \
            SetBendRange(midi, midiSet, range);                                                                        \
            break;                                                                                                     \
        }                                                                                                              \
        break;                                                                                                         \
    }

void fn_80023524(u8 control, u8 midi, u8 midiSet, u8 value) {
    u32 i;
    u8 range;

    if (midi == 0xFF) return;
    if (midiSet != 0xFF) {
        SET_PARAMETER
        sControls[midiSet][midi][control] = value & 0x7F;
        for (i = 0; i < gSynthInfo.mVoices; i++) {
            if (midiSet == gSynthVoice[i].mMidiSet && midi == gSynthVoice[i].mMidi) {
                gSynthVoice[i].mMidiDirty = 0x1FFF;
                SynthKeyChanged(&gSynthVoice[i]);
            }
        }
        sStudioDirty[midiSet][midi] = 0xFF;
    } else {
        SET_PARAMETER
        sSoundControls[midi][control] = value & 0x7F;
        for (i = 0; i < gSynthInfo.mVoices; i++) {
            if (midiSet == gSynthVoice[i].mMidiSet && midi == gSynthVoice[i].mMidi) {
                gSynthVoice[i].mMidiDirty = 0x1FFF;
                SynthKeyChanged(&gSynthVoice[i]);
            }
        }
    }
}

void fn_80023AF4(u8 control, u8 midi, u8 midiSet, u16 value) {
    if (midi == 0xFF) return;
    if (control < 0x40) {
        fn_80023524(control & 0x1F, midi, midiSet, value >> 7);
        fn_80023524((control & 0x1F) + 0x20, midi, midiSet, value & 0x7F);
    } else if (control == kCtrlPitchBend || control == kCtrlPitchBend + 1) {
        fn_80023524(control & 0xFE, midi, midiSet, value >> 7);
        fn_80023524((control & 0xFE) + 1, midi, midiSet, value & 0x7F);
    } else if (control == kCtrlDoppler || control == kCtrlDoppler + 1) {
        fn_80023524(control & 0xFE, midi, midiSet, value >> 7);
        fn_80023524((control & 0xFE) + 1, midi, midiSet, value & 0x7F);
    } else {
        fn_80023524(control, midi, midiSet, value >> 7);
    }
}

void fn_80023C1C(u8 midi, u8 midiSet, u32 all) {
    const u8* from = all ? kFirstControls : kResetControls;
    u8* to;
    if (midiSet != 0xFF) to = sControls[midiSet][midi];
    else to = sSoundControls[midi];
    if (all) {
        fn_8000538C(to, from, kControllers);
    } else {
        for (u32 i = 0; i < kControllers; i++) {
            if (from[i] != 0xFF) to[i] = from[i];
        }
    }
    fn_800241E4(midi, midiSet, 0xFF);
    fn_8002426C(midi, midiSet, 0);
}

u16 fn_80023D20(u8 control, u8 midi, u8 midiSet) {
    if (midi != 0xFF) {
        if (midiSet != 0xFF) {
            if (control < 0x40)
                return sControls[midiSet][midi][control & 0x1F] << 7 | sControls[midiSet][midi][(control & 0x1F) + 0x20];
            if (control < 0x46) return sControls[midiSet][midi][control] < 0x40 ? 0 : 0x3FFF;
            if (control >= kCtrlDataIncrement && control < kCtrlParameterHigh + 1) return 0;
            if (control == kCtrlPitchBend || control == kCtrlPitchBend + 1)
                return sControls[midiSet][midi][control & 0xFE] << 7 | sControls[midiSet][midi][(control & 0xFE) + 1];
            if (control == kCtrlDoppler || control == kCtrlDoppler + 1)
                return sControls[midiSet][midi][control & 0xFE] << 7 | sControls[midiSet][midi][(control & 0xFE) + 1];
            return sControls[midiSet][midi][control] << 7;
        } else {
            if (control < 0x40) return sSoundControls[midi][control & 0x1F] << 7 | sSoundControls[midi][(control & 0x1F) + 0x20];
            if (control < 0x46) return sSoundControls[midi][control] < 0x40 ? 0 : 0x3FFF;
            if (control >= kCtrlDataIncrement && control < kCtrlParameterHigh + 1) return 0;
            if (control == kCtrlPitchBend || control == kCtrlPitchBend + 1)
                return sSoundControls[midi][control & 0xFE] << 7 | sSoundControls[midi][(control & 0xFE) + 1];
            if (control == kCtrlDoppler || control == kCtrlDoppler + 1)
                return sSoundControls[midi][control & 0xFE] << 7 | sSoundControls[midi][(control & 0xFE) + 1];
            return sSoundControls[midi][control] << 7;
        }
    }
    return 0;
}

MidiChannelDefaults* fn_80023FAC(u8 midi, u8 midiSet) {
    if (midiSet == 0xFF) return &sSoundDefaults[midi];
    return &sDefaults[midiSet][midi];
}

void fn_80023FE8(u8 midi, u8 midiSet) {
    MidiChannelDefaults* defaults = midiSet != 0xFF ? &sDefaults[midiSet][midi] : &sSoundDefaults[midi];
    defaults->mPitchBendRange = 2;
}

void fn_8002402C(SynthCtrlDest* input, u8 control, s32 scale, u8 combine, u32 isVariable) {
    if (combine == kSet) input->mCount = 0;
    if (input->mCount < 4) {
        const u8 n = input->mCount++;
        if (!isVariable) control = fn_80024F00(control);
        else combine |= kFromVariable;
        input->mSources[n].mCtrl = control;
        input->mSources[n].mCombine = combine;
        input->mSources[n].mScale = scale;
    }
}

void fn_800240C8(u8 control, SynthVoice* to, SynthVoice* from) {
    const u8 toMidi = to->mId;
    const u8 fromMidi = from->mId;
    if (control < 0x40) {
        sSoundControls[toMidi][control & 0x1F] = sSoundControls[fromMidi][control & 0x1F];
        sSoundControls[toMidi][(control & 0x1F) + 0x20] = sSoundControls[fromMidi][(control & 0x1F) + 0x20];
    } else if (control == kCtrlPitchBend || control == kCtrlPitchBend + 1) {
        sSoundControls[toMidi][control & 0xFE] = sSoundControls[fromMidi][control & 0xFE];
        sSoundControls[toMidi][(control & 0xFE) + 1] = sSoundControls[fromMidi][(control & 0xFE) + 1];
    } else if (control == kCtrlDoppler || control == kCtrlDoppler + 1) {
        sSoundControls[toMidi][control & 0xFE] = sSoundControls[fromMidi][control & 0xFE];
        sSoundControls[toMidi][(control & 0xFE) + 1] = sSoundControls[fromMidi][(control & 0xFE) + 1];
    } else {
        sSoundControls[toMidi][control] = sSoundControls[fromMidi][control];
    }
}

void fn_800241E4(u8 midi, u8 midiSet, u8 key) {
    if (midiSet != 0xFF) sLastKeys[midiSet][midi] = key;
    else sSoundLastKeys[midi] = key;
}

u8 fn_80024228(u8 midi, u8 midiSet) {
    if (midiSet != 0xFF) return sLastKeys[midiSet][midi];
    return sSoundLastKeys[midi];
}

void fn_8002426C(u8 midi, u8 midiSet, u8 on) {
    if (midiSet != 0xFF) sGlides[midiSet][midi] = on;
    else sSoundGlides[midi] = on;
}

u8 fn_800242B0(u8 midi, u8 midiSet) {
    if (midiSet != 0xFF) return sGlides[midiSet][midi];
    return sSoundGlides[midi];
}

#define CLAMP_SIGNED(x) \
    if (x < -0x2000) x = -0x2000; \
    else if (x > 0x1FFF) x = 0x1FFF;

// The value of an input, 0 to 0x3FFF, from its controllers. Those that go both ways are taken from the middle, 0x2000.
u16 fn_800242F4(SynthVoice* voice, SynthCtrlDest* input, u8 midi, u8 midiSet) {
    u32 value;
    SynthCtrlSource* source;
    u32 isSigned;
    u32 i;
    s32 x;
    u32 raw;
    u8 control;

    source = input->mSources;
    value = 0;
    for (i = 0; i < input->mCount; i++, source++) {
        if (source->mCombine & kFromVariable) {
            x = voice ? MacroGet16(voice, 0, source->mCtrl) : 0;
            goto signedValue;
        }
        control = source->mCtrl;
        if (control == kCtrlPitchBend || control == kCtrlModulation ||
            control == kCtrlPan || control == kCtrlLfo1 ||
            control == kCtrlLfo2 || control == kCtrlSpan) {
            switch (control) {
            case kCtrlLfo1:
            case kCtrlLfo2:
                if (voice) {
                    x = voice->mLfo[control - kCtrlLfo1].mValue << 1;
                    voice->mLfoUsedByInput[control - kCtrlLfo1] = 1;
                } else {
                    x = 0;
                }
                break;
            default: x = fn_80023D20(control, midi, midiSet) - 0x2000; break;
            }
        signedValue:
            x = x * (source->mScale >> 1) >> 15;
            CLAMP_SIGNED(x)
            switch (source->mCombine & kCombineBits) {
            case kSet:
                value = x + 0x2000;
                isSigned = 1;
                break;
            case kAdd:
                if (isSigned) {
                    x += value - 0x2000;
                    CLAMP_SIGNED(x)
                    value = x + 0x2000;
                } else {
                    value += x;
                    if (s32(value) > 0x3FFF) value = 0x3FFF;
                    else if (s32(value) < 0) value = 0;
                }
                break;
            case kMultiply:
                if (isSigned) {
                    x = s32(value - 0x2000) * x >> 13;
                } else {
                    x = x * value >> 13;
                    isSigned = 1;
                }
                CLAMP_SIGNED(x)
                value = x + 0x2000;
                break;
            case kSubtract:
                if (isSigned) {
                    x = value - 0x2000 - x;
                    CLAMP_SIGNED(x)
                    value = x + 0x2000;
                } else {
                    value -= x;
                    if (s32(value) > 0x3FFF) value = 0x3FFF;
                    else if (s32(value) < 0) value = 0;
                }
                break;
            }
        } else {
            switch (control) {
            case kCtrlKey:
                if (voice) raw = voice->mOrgKey << 7;
                else raw = 0;
                break;
            case kCtrlVoiceVolume:
                if (voice) raw = voice->mVolume >> 9;
                else raw = 0;
                break;
            case kCtrlAge:
                if (voice) {
                    raw = SHIFT_RIGHT(gSynthRealTime - voice->mStartTime, 8);
                    if (s32(raw) > 0x3FFF) raw = 0x3FFF;
                    voice->mTimeUsedByInput = 1;
                } else {
                    raw = 0;
                }
                break;
            default: raw = fn_80023D20(control, midi, midiSet); break;
            }
            x = s32(raw * (source->mScale >> 1)) >> 15;
            if (x > 0x3FFF) x = 0x3FFF;
            switch (source->mCombine & kCombineBits) {
            case kSet:
                value = x;
                isSigned = 0;
                break;
            case kAdd:
                if (isSigned) {
                    x += value - 0x2000;
                    CLAMP_SIGNED(x)
                    value = x + 0x2000;
                } else {
                    value += x;
                    if (value > 0x3FFF) value = 0x3FFF;
                }
                break;
            case kMultiply:
                if (isSigned) {
                    x = x * s32(value - 0x2000) >> 14;
                    CLAMP_SIGNED(x)
                    value = x + 0x2000;
                } else {
                    raw = value * x >> 14;
                    if (raw > 0x3FFF) value = 0x3FFF;
                    else value = raw;
                }
                break;
            case kSubtract:
                if (isSigned) {
                    x = value - 0x2000 - x;
                    CLAMP_SIGNED(x)
                    value = x + 0x2000;
                } else {
                    value -= x;
                    if (s32(value) > 0x3FFF) value = 0x3FFF;
                    else if (s32(value) < 0) value = 0;
                }
                break;
            }
        }
    }
    return input->mOldValue = value;
}

#define INPUT_GETTER(name, bit, input) \
    u16 name(SynthVoice* voice) { \
        if (!(voice->mMidiDirty & bit)) return voice->input.mOldValue; \
        voice->mMidiDirty &= ~bit; \
        return fn_800242F4(voice, &voice->input, voice->mMidi, voice->mMidiSet); \
    }

INPUT_GETTER(fn_8002477C, 1, mInpVolume)
INPUT_GETTER(fn_800247C4, 2, mInpPanning)
INPUT_GETTER(fn_8002480C, 4, mInpSurroundPanning)
INPUT_GETTER(fn_80024854, 8, mInpPitchBend)
INPUT_GETTER(fn_8002489C, 0x10, mInpDoppler)
INPUT_GETTER(fn_800248E4, 0x20, mInpModulation)
INPUT_GETTER(fn_8002492C, 0x40, mInpPedal)
INPUT_GETTER(fn_80024974, 0x80, mInpPortamento)
INPUT_GETTER(fn_800249BC, 0x100, mInpPreAuxA)
INPUT_GETTER(fn_80024A04, 0x200, mInpReverb)
INPUT_GETTER(fn_80024A4C, 0x400, mInpPreAuxB)
INPUT_GETTER(fn_80024A94, 0x800, mInpPostAuxB)
INPUT_GETTER(fn_80024ADC, 0x1000, mInpTremolo)

// Whether a studio's input must be worked out again; asking clears it.
static inline u32 TakeDirty(u8 midi, u8 midiSet, u32 flags) {
    u32 dirty;
    if ((dirty = (sStudioDirty[midiSet][midi] & flags) != 0)) sStudioDirty[midiSet][midi] &= ~flags;
    return dirty;
}

u16 fn_80024B24(u8 studio, u8 which, u8 midi, u8 midiSet) {
    if (!TakeDirty(midi, midiSet, kStudioDirtyA[which])) return gStudioInputsA[studio][which].mOldValue;
    return fn_800242F4(nullptr, &gStudioInputsA[studio][which], midi, midiSet);
}

u16 fn_80024BE0(u8 studio, u8 which, u8 midi, u8 midiSet) {
    if (!TakeDirty(midi, midiSet, kStudioDirtyB[which])) return gStudioInputsB[studio][which].mOldValue;
    return fn_800242F4(nullptr, &gStudioInputsB[studio][which], midi, midiSet);
}

static inline void SetSource(SynthCtrlDest* input, u32 n, u8 control, u8 combine) {
    input->mSources[n].mCtrl = control;
    input->mSources[n].mCombine = combine;
    input->mSources[n].mScale = 0x10000;
}

void fn_80024C9C(SynthVoice* voice) {
    if (voice) {
        SetSource(&voice->mInpVolume, 0, kCtrlVolume, kSet);
        SetSource(&voice->mInpVolume, 1, kCtrlExpression, kMultiply);
        voice->mInpVolume.mCount = 2;
        SetSource(&voice->mInpPanning, 0, kCtrlPan, kSet);
        voice->mInpPanning.mCount = 1;
        SetSource(&voice->mInpSurroundPanning, 0, kCtrlSpan, kSet);
        voice->mInpSurroundPanning.mCount = 1;
        SetSource(&voice->mInpPitchBend, 0, kCtrlPitchBend, kSet);
        voice->mInpPitchBend.mCount = 1;
        SetSource(&voice->mInpModulation, 0, kCtrlModulation, kSet);
        voice->mInpModulation.mCount = 1;
        SetSource(&voice->mInpPedal, 0, kCtrlPedal, kSet);
        voice->mInpPedal.mCount = 1;
        SetSource(&voice->mInpPortamento, 0, kCtrlPortamento, kSet);
        voice->mInpPortamento.mCount = 1;
        voice->mInpPreAuxA.mCount = 0;
        SetSource(&voice->mInpReverb, 0, kCtrlReverb, kSet);
        voice->mInpReverb.mCount = 1;
        voice->mInpPreAuxB.mCount = 0;
        SetSource(&voice->mInpPostAuxB, 0, kCtrlChorus, kSet);
        voice->mInpPostAuxB.mCount = 1;
        SetSource(&voice->mInpDoppler, 0, kCtrlDoppler, kSet);
        voice->mInpDoppler.mCount = 1;
        voice->mInpTremolo.mCount = 0;
        voice->mMidiDirty = 0x1FFF;
        voice->mLfoUsedByInput[0] = 0;
        voice->mLfoUsedByInput[1] = 0;
        voice->mTimeUsedByInput = 0;
    } else {
        u32 i;
        for (i = 0; i < kStudios; i++) {
            for (u32 j = 0; j < kStudioInputs; j++) {
                gStudioInputsA[i][j].mCount = 0;
                gStudioInputsB[i][j].mCount = 0;
            }
        }
        for (i = 0; i < kSongs; i++) {
            for (u32 j = 0; j < kChannels; j++) sStudioDirty[i][j] = 0xFF;
        }
    }
}

u8 fn_80024F00(u8 control) {
    switch (control) {
    case 0x80: control = kCtrlPitchBend; break;
    case 0x81: control = 0x82; break;
    case 0x82: control = kCtrlLfo1; break;
    case 0x83: control = kCtrlLfo2; break;
    case 0x84: control = kCtrlSpan; break;
    case 0x85: control = kCtrlDoppler; break;
    case 0x86: control = kCtrlKey; break;
    case 0x87: control = kCtrlVoiceVolume; break;
    case 0x88: control = kCtrlAge; break;
    }
    return control;
}

s32 fn_80024F70(SynthVoice* voice, u8 control) {
    switch (fn_80024F00(control)) {
    case kCtrlLfo1: return (voice->mLfo[0].mValue << 1) + 0x2000;
    case kCtrlLfo2: return (voice->mLfo[1].mValue << 1) + 0x2000;
    default: return u16(voice->mMidi != 0xFF ? fn_80023D20(control, voice->mMidi, voice->mMidiSet) : 0);
    }
}

void fn_80025010(SynthVoice* voice, u8 control, s16 value) {
    value = value < 0 ? 0 : value > 0x3FFF ? 0x3FFF : value;
    switch (fn_80024F00(control)) {
    case kCtrlLfo1:
    case kCtrlLfo2: break;
    default:
        if (voice->mMidi != 0xFF) fn_80023AF4(control, voice->mMidi, voice->mMidiSet, value);
        break;
    }
}
