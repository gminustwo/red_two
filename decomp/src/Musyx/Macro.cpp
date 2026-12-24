#include "Musyx/Macro.hpp"

#include "Musyx/Adsr.hpp"
#include "Musyx/Hardware.hpp"
#include "Musyx/MacroCommands.hpp"
#include "Musyx/MidiCtrl.hpp"
#include "Musyx/Seq.hpp"
#include "Musyx/Service.hpp"
#include "Musyx/SoundData.hpp"
#include "Musyx/Voices.hpp"
#include "Musyx/Volume.hpp"
#include "System/Runtime.hpp"

#pragma bool off                        // MusyX was C: a comparison is an int

#ifdef __MWERKS__                       // they belong to this file; the contents stay in the game's data
#define GAME_DATA = {0}
extern const u16 kHalfTones[13] GAME_DATA;              // MacroCommands.cpp has its own copy
#else
#define GAME_DATA
#endif
extern const u32 kEnvelopeTimes[129] GAME_DATA;         // for a controller's value
extern const u64 kAuxAFlags[kStudios] GAME_DATA;        // for SynthVoice::mFlags
extern const u32 kAuxADirty[kStudios] GAME_DATA;
extern const u64 kAuxBFlags[kStudios] GAME_DATA;
extern const u32 kAuxBDirty[kStudios] GAME_DATA;

extern void (*gSynthMessageCallback)(u32 id, s32 message);

const u32 kNoId = 0xFFFFFFFF;
const u32 kFullVolume = 0x7F0000;
const u64 kForever = 0xFFFFFFFFFFFFFFFFULL;
const u32 kMostAge = 0x75300000;
enum { kNoMidi = 0xFF, kNoMacro = 0xFFFF, kHighestKey = 0x7F, kKeySound = 0x80 };
enum { kCommandWait = 4, kMostCommands = 32 };
enum { kReturns = 4, kMessages = 4 };
const u64 kVoiceOwnEnvelope = 0x100;    // not the sample's

u8 sCommandCount;                       // in this turn of the voice
SynthVoice* sFirstActive;
SynthVoice* sFirstTimed;
u64 gMacroTime;
SynthCommand sCommand;                  // the one that is carried out; some change it

// The arguments of a command
#define ARG1 u8(sCommand.mWords[0] >> 8)
#define ARG2 u8(sCommand.mWords[0] >> 16)
#define ARG3 u8(sCommand.mWords[0] >> 24)
#define ARG4 u8(sCommand.mWords[1])
#define ARG5 u8(sCommand.mWords[1] >> 8)
#define ARG7 u8(sCommand.mWords[1] >> 24)
#define ARG23 u16(sCommand.mWords[0] >> 16)

// An input gets a controller, alone for the first time and otherwise next to those it has.
void MacroSelectSource(SynthVoice* voice, SynthCtrlDest* input, SynthCommand* command, u64 flag, u32 dirty) {
    u8 combine;
    if (!(voice->mFlags & flag)) {
        voice->mFlags |= flag;
        combine = 0;
    } else {
        combine = command->mWords[1];
    }
    s32 scale = s32(command->mWords[0] & 0xFFFF0000) / 100;
    if (scale < 0) {
        scale -= (s8(command->mWords[1] >> 16) << 8) / 100;
    } else {
        scale += (s8(command->mWords[1] >> 16) << 8) / 100;
    }
    fn_8002402C(input, command->mWords[0] >> 8, scale, combine, u8(command->mWords[1] >> 8) != 0);
    if (dirty & 0x80000000) {
        fn_800234FC(voice->mMidi, voice->mMidiSet, dirty);
    } else {
        voice->mMidiDirty |= dirty;
    }
}

void MacroPortamento(SynthVoice* voice, SynthCommand* command) {
    voice->mPortamentoType = command->mWords[0] >> 16;
    u32 time = command->mWords[1] >> 16;
    if (command->mWords[1] >> 8 & 1) {
        fn_800251CC(&time);
    } else {
        fn_800251DC(&time, voice);
    }
    voice->mPortamentoTime = time;
    switch (u8(command->mWords[0] >> 8)) {
    case 0:
        voice->mFlags &= ~kVoiceGlides;
        voice->mFlags |= kVoiceNoPortamento;
        if (voice->mMidi != kNoMidi) fn_8002426C(voice->mMidi, voice->mMidiSet, 0);
        break;
    case 1:
        if (!(voice->mFlags & kVoiceGlides)) SynthStartPortamento(voice);
        voice->mFlags |= kVoiceGlides | kVoiceNoPortamento;
        break;
    }
}

static inline s32 GetVariable(SynthVoice* voice, u8 index) {
    index &= 0x1F;
    if (index < 16) return voice->mVariables[index];
    return gSynthVariables[index - 16];
}

static inline s32 Get(SynthVoice* voice, u32 isControl, u8 index) {
    if (isControl) return u16(fn_80024F70(voice, index));
    index &= 0x1F;
    if (index < 16) return voice->mVariables[index];
    return gSynthVariables[index - 16];
}

#pragma auto_inline off                 // the later functions call them
s32 MacroGet(SynthVoice* voice, u32 isControl, u8 index) { return Get(voice, isControl, index); }

s16 MacroGet16(SynthVoice* voice, u32 isControl, u8 index) { return Get(voice, isControl, index); }

void MacroSet(SynthVoice* voice, u32 isControl, u8 index, s32 value) {
    if (isControl) {
        fn_80025010(voice, index, value);
    } else {
        index &= 0x1F;
        if (index < 16) {
            voice->mVariables[index] = value;
        } else {
            gSynthVariables[index - 16] = value;
        }
    }
}

#pragma auto_inline on

static inline s16 Get16(SynthVoice* voice, u32 isControl, u8 index) { return MacroGet(voice, isControl, index); }

static inline void SetClamped(SynthVoice* voice, u32 isControl, u8 index, s32 value) {
    MacroSet(voice, isControl, index, s16(value < -0x8000 ? -0x8000 : value > 0x7FFF ? 0x7FFF : value));
}

void MacroArithmetic(SynthVoice* voice, SynthCommand* command, u8 operation) {
    s32 result;
    s16 b;
    const s16 a = Get16(voice, u8(command->mWords[0] >> 24), u8(command->mWords[1]));
    if (operation == kMacroAddNumber) {
        b = command->mWords[1] >> 8;
    } else {
        b = Get16(voice, u8(command->mWords[1] >> 8), command->mWords[1] >> 16);
    }
    switch (operation) {
    case kMacroAdd:
    case kMacroAddNumber: result = a + b; break;
    case kMacroSubtract: result = a - b; break;
    case kMacroMultiply: result = a * b; break;
    case kMacroDivide: result = b ? a / b : 0; break;
    }
    SetClamped(voice, u8(command->mWords[0] >> 8), command->mWords[0] >> 16, result);
}

static inline u32 HasTrap(SynthVoice* voice, u8 trap) {
    return voice->mHasTraps ? voice->mTrapMacro[trap] != nullptr : 0;
}

// The macro goes on where it wants to when that happens.
static inline u32 Spring(SynthVoice* voice, u8 trap) {
    if (voice->mHasTraps && voice->mTrapMacro[trap]) {
        voice->mNext = voice->mTrapNext[trap];
        voice->mMacro = voice->mTrapMacro[trap];
        voice->mTrapMacro[trap] = nullptr;
        MacroActivate(voice);
        return 1;
    }
    return 0;
}

static inline void Send(u32 id, s32 message) {
    u32 number = SynthIdVoice(id);
    if (number != kNoId) {
        SynthVoice* voice = &gSynthVoice[number & 0xFF];
        if (voice->mMessageCount < kMessages) {
            voice->mMessageCount++;
            voice->mMessages[voice->mMessageWrite] = message;
            voice->mMessageWrite = (voice->mMessageWrite + 1) & (kMessages - 1);
            if (Spring(voice, kTrapMessage)) return;
        }
    }
}

void MacroSendMessage(SynthVoice* voice, SynthCommand* command) {
    const s32 message = GetVariable(voice, u8(command->mWords[1] >> 8));
    if (u8(command->mWords[0] >> 8) == 0) {
        const u16 macro = command->mWords[0] >> 16;
        if (macro != kNoMacro) {
            for (u8 i = 0; i < gSynthInfo.mVoices; i++) {
                if (gSynthVoice[i].mMacro && macro == gSynthVoice[i].mMacroId) Send(gSynthVoice[i].mIdNode->mId, message);
            }
        } else if (gSynthMessageCallback) {
            gSynthMessageCallback(voice->mIdNode->mId, message);
        }
    } else {
        Send(GetVariable(voice, u8(command->mWords[1])), message);
    }
}

// A voice of a key group ends the others of the group.
void MacroSetKeyGroup(SynthVoice* voice, SynthCommand* command) {
    u32 i;
    voice->mKeyGroup = 0;
    const u8 group = command->mWords[0] >> 8;
    const u32 kill = u8(command->mWords[0] >> 16) != 0;
    if (group) {
        for (i = 0; i < gSynthInfo.mVoices; i++) {
            if (gSynthVoice[i].mMacro && !(gSynthVoice[i].mFlags & kVoiceIsNew) && group == gSynthVoice[i].mKeyGroup) {
                if (!kill) {
                    MacroKeyOff(&gSynthVoice[i]);
                } else {
                    SynthVoiceKill(i);
                }
            }
        }
        voice->mKeyGroup = group;
    }
}

static inline void End(SynthVoice* voice) {
    SynthIdsRemove(voice);
    SynthVoiceFree(voice);
}

static inline void Jump(SynthVoice* voice) {
    SynthCommand* const macro = DataMacro(ARG23);
    if (macro) {
        voice->mMacro = macro;
        voice->mNext = macro + u16(sCommand.mWords[1]);
    }
}

static inline u32 JumpOrEnd(SynthVoice* voice) {
    SynthCommand* const macro = DataMacro(ARG23);
    if (macro) {
        voice->mMacro = macro;
        voice->mNext = macro + u16(sCommand.mWords[1]);
        return 0;
    }
    End(voice);
    return 1;
}

static inline u32 Call(SynthVoice* voice) {
    SynthCommand* const macro = DataMacro(ARG23);
    if (macro) {
        voice->mReturnNext = (voice->mReturnNext + 1) & (kReturns - 1);
        voice->mReturns[voice->mReturnNext].mMacro = voice->mMacro;
        voice->mReturns[voice->mReturnNext].mNext = voice->mNext;
        if (++voice->mReturnCount > kReturns) voice->mReturnCount = kReturns;
        voice->mMacro = macro;
        voice->mNext = macro + u16(sCommand.mWords[1]);
        return 0;
    }
    End(voice);
    return 1;
}

static inline void Return(SynthVoice* voice) {
    if (voice->mReturnCount) {
        voice->mMacro = voice->mReturns[voice->mReturnNext].mMacro;
        voice->mNext = voice->mReturns[voice->mReturnNext].mNext;
        voice->mReturnNext = (voice->mReturnNext - 1) & (kReturns - 1);
        voice->mReturnCount--;
    }
}

static inline void KeyOffId(u32 id) {
    if (id != kNoId) {
        const u32 number = u8(id);
        if (id == gSynthVoice[number].mId) MacroKeyOff(&gSynthVoice[number]);
    }
}

static inline void KeyOffMacro(SynthVoice* voice) {
    const u32 key = voice->mOrgKey + ARG1;
    u32 id = key << 8;
    id |= ARG23 << 16;
    for (u32 i = 0; i < gSynthInfo.mVoices; i++) {
        if (gSynthVoice[i].mId == (id | i)) KeyOffId(id | i);
    }
}

static inline void PanByKey(SynthVoice* voice) {
    s32 pan = (voice->mKey - ARG2) << 16;
    const s8 scale = ARG1;
    pan *= scale;
    pan >>= 7;
    pan += ARG3 << 16;
    if (pan < 0) {
        pan = 0;
    } else if (pan > s32(kFullVolume)) {
        pan = kFullVolume;
    }
    voice->mPan[0] = voice->mPanTarget[0] = pan;
}

static inline void ScaleVolume(SynthVoice* voice) {
    const u16 scale = ARG1;
    if (ARG5 == 0) {
        voice->mCurVolume = voice->mCurVolume * scale >> 7;
    } else {
        voice->mCurVolume = voice->mVolume * scale >> 7;
    }
    voice->mCurVolume += sCommand.mWords[0] & 0xFF0000;
    if (voice->mCurVolume > kFullVolume) voice->mCurVolume = kFullVolume;
    u16 curve = ARG3;
    curve |= u16(ARG4 << 8);
    voice->mCurVolume = MacroBendVolume(voice->mCurVolume, curve);
    voice->mFlags |= kVoiceNewVolume;
}

static inline void ScaleVolumeFine(SynthVoice* voice) {
    const u16 scale = sCommand.mWords[0] >> 8;
    if (ARG3 == 0) {
        voice->mCurVolume = (voice->mCurVolume >> 5) * scale >> 7;
    } else {
        voice->mCurVolume = (voice->mVolume >> 5) * scale >> 7;
    }
    if (voice->mCurVolume > kFullVolume) voice->mCurVolume = kFullVolume;
    voice->mFlags |= kVoiceNewVolume;
}

static inline void EnvelopeByControls(SynthVoice* voice) {
    EnvelopeTimes envelope;
    const f32 sustain = lbl_80063104[fn_80023D20(ARG3, voice->mMidi, voice->mMidiSet) >> 7];
    envelope.mAttack = kEnvelopeTimes[fn_80023D20(ARG1, voice->mMidi, voice->mMidiSet) >> 7];
    envelope.mDecay = kEnvelopeTimes[fn_80023D20(ARG2, voice->mMidi, voice->mMidiSet) >> 7];
    envelope.mSustain = 193 - lbl_80062D04[fn_8004F5DC(1023.0f * sustain)];
    envelope.mRelease = kEnvelopeTimes[fn_80023D20(ARG4, voice->mMidi, voice->mMidiSet) >> 7];
    envelope.mAttackByVolume = 0x80000000;
    envelope.mDecayByKey = 0x80000000;
    fn_8002567C(u8(voice->mId), &envelope, 2);
    voice->mFlags |= kVoiceOwnEnvelope;
}

#define CLAMP_KEY(x) (s16(x) < 0 ? 0 : (x) > kHighestKey ? kHighestKey : (x))

// Commands that change the key then wait for the time in their second word.
static inline u32 AddKey(SynthVoice* voice) {
    if (ARG3 == 0) {
        voice->mKey += s8(ARG1);
    } else {
        voice->mKey = voice->mOrgKey + s8(ARG1);
    }
    voice->mKey = CLAMP_KEY(voice->mKey);
    voice->mDetune = sCommand.mWords[0] >> 16;
    if (SynthVoiceIsLast(voice)) fn_800241E4(voice->mMidi, voice->mMidiSet, voice->mKey);
    sCommand.mWords[0] = kCommandWait;
    return MacroWait(voice, &sCommand);
}

static inline u32 SetKey(SynthVoice* voice) {
    voice->mKey = sCommand.mWords[0] >> 8 & kHighestKey;
    voice->mDetune = sCommand.mWords[0] >> 16;
    if (SynthVoiceIsLast(voice)) fn_800241E4(voice->mMidi, voice->mMidiSet, voice->mKey);
    sCommand.mWords[0] = kCommandWait;
    return MacroWait(voice, &sCommand);
}

static inline u32 AddLastKey(SynthVoice* voice) {
    voice->mKey = voice->mLastKey + s8(ARG1);
    voice->mKey = CLAMP_KEY(voice->mKey);
    voice->mDetune = sCommand.mWords[0] >> 16;
    if (voice->mMidi != kNoMidi) fn_800241E4(voice->mMidi, voice->mMidiSet, voice->mKey);
    sCommand.mWords[0] = kCommandWait;
    return MacroWait(voice, &sCommand);
}

static inline u32 Sweep(SynthVoice* voice, u8 which) {
    voice->mSweep[which] = 0;
    voice->mSweepSteps[which] = sCommand.mWords[0] >> 8;
    voice->mSweepLeft[which] = voice->mSweepSteps[which] << 16;
    const s16 cents = sCommand.mWords[0] >> 16;
    const s32 speed = cents;
    voice->mSweepStep[which] = (speed >= 0 ? fn_80025FB8(speed) : -fn_80025FB8(-speed)) << 16;
    sCommand.mWords[0] = 0;
    return MacroWait(voice, &sCommand);
}

static inline void SetRate(SynthVoice* voice) {
    voice->mPlayRate = sCommand.mWords[0] >> 8;
    voice->mPlayRate |= ARG4;
    if (voice->mSampleRate != kNoId) MacroKeyFromRate(voice);
}

static inline void SetVibratoRange(SynthVoice* voice) {
    voice->mVibratoModKeys = s8(sCommand.mWords[0] >> 8) << 8;
    if (voice->mVibratoModKeys >= 0) {
        voice->mVibratoModKeys += (s16(s8(sCommand.mWords[0] >> 16)) << 8) / 100;
    } else {
        voice->mVibratoModKeys -= (s16(s8(sCommand.mWords[0] >> 16)) << 8) / 100;
    }
}

static inline void SetTrap(SynthVoice* voice) {
    SynthCommand* const macro = DataMacro(ARG23);
    if (macro) {
        const u8 trap = ARG1;
        voice->mTrapMacro[trap] = macro;
        voice->mTrapNext[trap] = macro + u16(sCommand.mWords[1]);
        voice->mHasTraps = 1;
        if (trap == kTrapKeyOff && (voice->mFlags & (kVoicePedal | kVoiceKeyOff)) == (kVoicePedal | kVoiceKeyOff)) {
            voice->mFlags |= kVoiceKeyOffLater;
        }
    }
}

static inline void ClearTrap(SynthVoice* voice) {
    voice->mTrapMacro[ARG1] = nullptr;
    for (u8 i = 0; i < kTraps; i++) {
        if (voice->mTrapMacro[i]) return;
    }
    voice->mHasTraps = 0;
}

static inline void GetMessage(SynthVoice* voice) {
    s32 message = 0;
    if (voice->mMessageCount) {
        message = voice->mMessages[voice->mMessageRead];
        voice->mMessageRead = (voice->mMessageRead + 1) & (kMessages - 1);
        voice->mMessageCount--;
    }
    MacroSet(voice, 0, ARG1, message);
}

static inline void GetId(SynthVoice* voice) {
    if (ARG2 == 0) {
        MacroSet(voice, 0, ARG1, voice->mIdNode->mId);
    } else {
        MacroSet(voice, 0, ARG1, voice->mLastStarted);
    }
}

static inline void TellPriority(SynthVoice* voice, u32 age) {
    voice->mAge = age;
    fn_80025494(voice->mId & 0xFF, voice->mPriority << 24 | voice->mAge >> 15);
}

static inline void AddAge(SynthVoice* voice) {
    const s32 age = (voice->mAge >> 15) + s16(sCommand.mWords[0] >> 16);
    if (age < 0) {
        voice->mAge = 0;
    } else if (age > 0xFFFF) {
        voice->mAge = 0xFFFF << 15;
    } else {
        voice->mAge = age << 15;
    }
    TellPriority(voice, voice->mAge);
}

static inline void SetAge(SynthVoice* voice) {
    TellPriority(voice, ARG23 << 15);
}

static inline void AddPriority(SynthVoice* voice) {
    s16 priority = voice->mPriority + s16(sCommand.mWords[0] >> 16);
    SynthVoiceSetPriority(voice, u8(s16(priority < 0 ? 0 : priority > 0xFF ? 0xFF : priority)));
}

static inline void SetAgeSpeed(SynthVoice* voice) {
    if (sCommand.mWords[1] != 0) {
        voice->mAgeSpeed = (voice->mAge >> 8) / sCommand.mWords[1];
    } else {
        voice->mAgeSpeed = 0;
    }
}

static inline void SetAgeByVolume(SynthVoice* voice) {
    const u32 age = ARG23 + (u8(voice->mCurVolume >> 16) * u16(sCommand.mWords[1]) >> 7);
    TellPriority(voice, age > 60000 ? 60000 << 15 : age << 15);
}

static inline void SetLfo(SynthVoice* voice) {
    u32 period = sCommand.mWords[0] >> 16;
    u32 time;
    const u8 which = ARG1;
    fn_800251CC(&period);
    if (voice->mLfo[which].mPeriod != 0) {
        time = u16(sCommand.mWords[1]);
        fn_800251CC(&time);
        voice->mLfo[which].mTime = time;
    }
    voice->mLfo[which].mPeriod = period;
}

static inline void Skip(SynthVoice* voice, u16 commands) { voice->mNext = voice->mMacro + commands; }

static inline void JumpIfEqual(SynthVoice* voice) {
    const s32 a = Get(voice, ARG1, ARG2);
    const s32 b = Get(voice, ARG3, ARG4);
    u8 yes = a == b;
    if (ARG5) yes = !yes;
    if (yes) Skip(voice, u16(sCommand.mWords[1] >> 16));
}

static inline void JumpIfLess(SynthVoice* voice) {
    const s32 a = Get(voice, ARG1, ARG2);
    const s32 b = Get(voice, ARG3, ARG4);
    u8 yes = a < b;
    if (ARG5) yes = !yes;
    if (yes) Skip(voice, sCommand.mWords[1] >> 16);
}

static inline void Set16(SynthVoice* voice, u32 isControl, u8 index, s16 value) { MacroSet(voice, isControl, index, value); }

// What a voice needs before its macro's first command.
static inline void Begin(SynthVoice* voice) {
    if (voice->mFlags & kVoiceSounds) {
        voice->mFlags &= ~kVoiceSounds;
        fn_80025654(u8(voice->mId));
    }
    voice->mPan[0] = voice->mPanTarget[0] = voice->mSetupPan << 16;
    voice->mPan[1] = voice->mPanTarget[1] = 0;
    voice->mCurVolume = voice->mSetupVolume << 16;
    voice->mVolumeTable = 0;
    voice->mVolume = voice->mCurVolume;
    voice->mMidi = voice->mSetupMidi;
    voice->mMidiSet = voice->mSetupMidiSet;
    voice->mSection = voice->mSetupSection;
    voice->mTrack = voice->mSetupTrack;
    voice->mItd = voice->mSetupItd;
    voice->mKeyGroup = 0;
    voice->mVibratoModKeys = 0;
    voice->mTremoloDepth = 0;
    fn_80024C9C(voice);
    const u8 last = fn_80024228(voice->mMidi, voice->mMidiSet);
    if (last != 0xFF) {
        voice->mLastKey = last;
    } else {
        voice->mLastKey = voice->mOrgKey;
    }
    fn_800241E4(voice->mMidi, voice->mMidiSet, voice->mOrgKey);
    SynthVoiceSetLast(voice);
    voice->mVolGroup = voice->mSetupVolGroup;
    voice->mStudio = voice->mSetupStudio;
    voice->mPortamentoPos = 0;
    voice->mPortamentoTime = 100;
    voice->mPortamentoType = 0;
    const MidiChannelDefaults* const defaults = fn_80023FAC(voice->mMidi, voice->mMidiSet);
    voice->mPitchBendLower = defaults->mPitchBendRange;
    voice->mPitchBendUpper = defaults->mPitchBendRange;
    voice->mReverbScale = 0x80;
    voice->mReverbOffset = 0;
    voice->mLoop = 0;
    voice->mSweepSteps[0] = 0;
    voice->mSweepSteps[1] = 0;
    voice->mSweep[0] = 0;
    voice->mSweep[1] = 0;
    voice->mLfo[0].mPeriod = 0;
    voice->mLfo[0].mValue = 0;
    voice->mLfo[0].mLastValue = 0x7FFF;
    voice->mLfo[1].mPeriod = 0;
    voice->mLfo[1].mValue = 0;
    voice->mLfo[1].mLastValue = 0x7FFF;
    voice->mTrapMacro[0] = nullptr;
    voice->mTrapMacro[1] = nullptr;
    voice->mTrapMacro[2] = nullptr;
    voice->mHasTraps = 0;
    voice->mSampleRate = kNoId;
    voice->mPlayRate = kNoId;
    voice->mPitchBend = 0x2000;
    voice->mOutVolume = 0;
    voice->mFlags &= kVoiceKeyOff;
    voice->mFlags |= kVoiceNewVolume | kVoiceNewPan;
    fn_80005298(voice->mVariables, 0, sizeof(voice->mVariables));
    voice->mWaitStart = gMacroTime;
    voice->mStartTime = gMacroTime;
    SynthStartJobs(voice);
}

void MacroRun(SynthVoice* voice) {
    if (voice->mFlags & (kVoiceSounds | kVoiceIsNew)) Begin(voice);
    sCommandCount = 0;
    u32 done;
    do {
        if (++sCommandCount > kMostCommands) break;
        done = 0;
        sCommand.mWords[0] = voice->mNext->mWords[0];
        sCommand.mWords[1] = voice->mNext->mWords[1];
        voice->mNext++;
        switch (sCommand.mWords[0] & 0x7F) {
        case 0x00:
            End(voice);
            done = 1;
            break;
        case 0x01:
            End(voice);
            done = 1;
            break;
        case 0x02:
            if (voice->mKey >= ARG1) Jump(voice);
            break;
        case 0x03:
            if (u8(voice->mCurVolume >> 16) >= ARG1) Jump(voice);
            break;
        case 0x04: done = MacroWait(voice, &sCommand); break;
        case 0x05: MacroLoop(voice, &sCommand); break;
        case 0x06: done = JumpOrEnd(voice); break;
        case 0x07:                      // a wait in milliseconds
            reinterpret_cast<u8*>(&sCommand.mWords[1])[2] = 1;
            done = MacroWait(voice, &sCommand);
            break;
        case 0x08: MacroStartVoice(voice, &sCommand); break;
        case 0x09: KeyOffMacro(voice); break;
        case 0x0A:
            if (voice->mMidi != kNoMidi && u8(fn_800248E4(voice) >> 7) >= ARG1) Jump(voice);
            break;
        case 0x0B: PanByKey(voice); break;
        case 0x0C: MacroSetEnvelope(voice, &sCommand); break;
        case 0x0D: ScaleVolume(voice); break;
        case 0x0E: MacroMovePan(voice, &sCommand, 0); break;
        case 0x0F: MacroFade(voice, &sCommand, voice->mCurVolume); break;
        case 0x10: MacroStartSample(voice, &sCommand); break;
        case 0x11: fn_80025654(u8(voice->mId)); break;
        case 0x12:
            voice->mFlags |= kVoiceEnds;
            SynthKeyChanged(voice);
            break;
        case 0x13:
            if (u8(fn_800250A8()) >= ARG1) Jump(voice);
            break;
        case 0x14: MacroFade(voice, &sCommand, 0); break;
        case 0x15: MacroMovePan(voice, &sCommand, 1); break;
        case 0x16: EnvelopeByControls(voice); break;
        case 0x17: MacroRandomKey(voice, &sCommand); break;
        case 0x18: done = AddKey(voice); break;
        case 0x19: done = SetKey(voice); break;
        case 0x1A: done = AddLastKey(voice); break;
        case 0x1B: MacroPortamento(voice, &sCommand); break;
        case 0x1C: MacroVibrato(voice, &sCommand); break;
        case 0x1D: done = Sweep(voice, 0); break;
        case 0x1E: done = Sweep(voice, 1); break;
        case 0x1F: SetRate(voice); break;
        case 0x20: MacroSetPitchEnvelope(voice, &sCommand); break;
        case 0x21: ScaleVolumeFine(voice); break;
        case 0x22: SetVibratoRange(voice); break;
        case 0x23:
            voice->mTremoloDepth = sCommand.mWords[0] >> 8;
            voice->mTremoloModDepth = sCommand.mWords[1];
            voice->mTremolo = 1.0f;
            break;
        case 0x24: Return(voice); break;
        case 0x25: done = Call(voice); break;
        case 0x28: SetTrap(voice); break;
        case 0x29: ClearTrap(voice); break;
        case 0x2A: MacroSendMessage(voice, &sCommand); break;
        case 0x2B: GetMessage(voice); break;
        case 0x2C: GetId(voice); break;
        case 0x30: AddAge(voice); break;
        case 0x31: SetAge(voice); break;
        case 0x32: gSynthVariables[ARG1] = ARG2; break;
        case 0x33:
            voice->mPitchBendLower = ARG2;
            voice->mPitchBendUpper = ARG1;
            break;
        case 0x34:
            voice->mReverbScale = ARG1;
            voice->mReverbOffset = ARG2;
            break;
        case 0x35: voice->mFlags |= kVoicePitchBends; break;
        case 0x36: SynthVoiceSetPriority(voice, ARG1); break;
        case 0x37: AddPriority(voice); break;
        case 0x38: SetAgeSpeed(voice); break;
        case 0x39: SetAgeByVolume(voice); break;
        case 0x40: MacroSelectSource(voice, &voice->mInpVolume, &sCommand, 0x80000, 1); break;
        case 0x41: MacroSelectSource(voice, &voice->mInpPanning, &sCommand, 0x100000, 2); break;
        case 0x42: MacroSelectSource(voice, &voice->mInpPitchBend, &sCommand, 0x200000, 8); break;
        case 0x43: MacroSelectSource(voice, &voice->mInpModulation, &sCommand, 0x400000, 0x20); break;
        case 0x44: MacroSelectSource(voice, &voice->mInpPedal, &sCommand, 0x2000000, 0x40); break;
        case 0x45: MacroSelectSource(voice, &voice->mInpPortamento, &sCommand, 0x1000000, 0x80); break;
        case 0x46: MacroSelectSource(voice, &voice->mInpReverb, &sCommand, 0x800000, 0x200); break;
        case 0x47: MacroSelectSource(voice, &voice->mInpSurroundPanning, &sCommand, 0x4000000, 4); break;
        case 0x48: MacroSelectSource(voice, &voice->mInpDoppler, &sCommand, 0x8000000, 0x10); break;
        case 0x49: MacroSelectSource(voice, &voice->mInpTremolo, &sCommand, 0x10000000, 0x1000); break;
        case 0x4A: MacroSelectSource(voice, &voice->mInpPreAuxA, &sCommand, 0x20000000, 0x100); break;
        case 0x4B: MacroSelectSource(voice, &voice->mInpPreAuxB, &sCommand, 0x40000000, 0x400); break;
        case 0x4C: MacroSelectSource(voice, &voice->mInpPostAuxB, &sCommand, 0x80000000ULL, 0x800); break;
        case 0x4D: {
            const u8 which = ARG7;
            MacroSelectSource(voice, &gStudioInputsA[voice->mStudio][which], &sCommand, kAuxAFlags[which],
                              kAuxADirty[which]);
            break;
        }
        case 0x4E: {
            const u8 which = ARG7;
            MacroSelectSource(voice, &gStudioInputsB[voice->mStudio][which], &sCommand, kAuxBFlags[which],
                              kAuxBDirty[which]);
            break;
        }
        case 0x50: SetLfo(voice); break;
        case 0x58:
            voice->mVolumeTable = ARG1 ? 1 : 0;
            voice->mItd = ARG2 ? 0 : 1;
            break;
        case 0x59: MacroSetKeyGroup(voice, &sCommand); break;
        case 0x5A:
            fn_80025978(u8(voice->mId), ARG1);
            fn_800259A4(voice->mId & 0xFF, ARG2);
            voice->mFlags |= 0x80000000000ULL;
            break;
        case 0x60: MacroArithmetic(voice, &sCommand, kMacroAdd); break;
        case 0x61: MacroArithmetic(voice, &sCommand, kMacroSubtract); break;
        case 0x62: MacroArithmetic(voice, &sCommand, kMacroMultiply); break;
        case 0x63: MacroArithmetic(voice, &sCommand, kMacroDivide); break;
        case 0x64: MacroArithmetic(voice, &sCommand, kMacroAddNumber); break;
        case 0x65: Set16(voice, ARG1, ARG2, sCommand.mWords[1]); break;
        case 0x70: JumpIfEqual(voice); break;
        case 0x71: JumpIfLess(voice); break;
        }
    } while (!done);
}

void MacroHandle(u32 ticks) {
    SynthVoice* voice = sFirstTimed;
    while (voice && voice->mWait <= gMacroTime) {
        SynthVoice* const next = voice->mNextTimed;
        const u64 wait = voice->mWait;
        MacroActivate(voice);
        voice->mWaitStart = wait;
        voice = next;
    }
    for (voice = sFirstActive; voice; voice = voice->mNextActive) {
        if (HasTrap(voice, kTrapSampleEnd) && !(voice->mFlags & kVoiceHasSample) && !fn_8002546C(u8(voice->mId))) {
            Spring(voice, kTrapSampleEnd);
        }
        MacroRun(voice);
    }
    gMacroTime += ticks;
}

void MacroSampleEnded(SynthVoice* voice) {
    if (voice->mState == kVoiceWaits) {
        if (!Spring(voice, kTrapSampleEnd)) {
            if (voice->mFlags & kVoiceWaitsForSampleEnd) MacroActivate(voice);
        }
    }
}

void MacroKeyOff(SynthVoice* voice) {
    voice->mFlags |= kVoiceKeyOff;
    if (voice->mMacro) {
        if (!(voice->mFlags & kVoicePedal)) {
            if (!Spring(voice, kTrapKeyOff)) {
                if (voice->mFlags & kVoiceWaitsForKeyOff) MacroActivate(voice);
            }
        } else {
            voice->mFlags |= kVoiceKeyOffLater;
        }
    }
}

void MacroSetPedal(SynthVoice* voice, u32 down) {
    if (down) {
        voice->mFlags |= kVoicePedal;
    } else {
        if (voice->mMacro && voice->mFlags & kVoiceKeyOffLater) {
            if (!Spring(voice, kTrapKeyOff)) {
                if (voice->mFlags & kVoiceWaitsForKeyOff) MacroActivate(voice);
            }
        }
        voice->mFlags &= ~(kVoicePedal | kVoiceKeyOffLater);
    }
}

void MacroAddTimed(SynthVoice* voice) {
    SynthVoice* next = sFirstTimed;
    SynthVoice* last = nullptr;
    while (next && next->mWait < voice->mWait) {
        last = next;
        next = next->mNextTimed;
    }
    if (next == nullptr) {
        if (last == nullptr) {
            sFirstTimed = voice;
            voice->mNextTimed = nullptr;
            voice->mPrevTimed = nullptr;
        } else {
            last->mNextTimed = voice;
            voice->mPrevTimed = last;
            voice->mNextTimed = nullptr;
        }
    } else {
        voice->mNextTimed = next;
        if ((voice->mPrevTimed = next->mPrevTimed) != nullptr) {
            next->mPrevTimed->mNextTimed = voice;
        } else {
            sFirstTimed = voice;
        }
        next->mPrevTimed = voice;
    }
}

void MacroRemoveTimed(SynthVoice* voice, u32 quiet) {
    if (voice->mWait != 0) {
        if (voice->mWait != kForever) {
            if (voice->mPrevTimed == nullptr) {
                sFirstTimed = voice->mNextTimed;
            } else {
                voice->mPrevTimed->mNextTimed = voice->mNextTimed;
            }
            if (voice->mNextTimed) voice->mNextTimed->mPrevTimed = voice->mPrevTimed;
        }
        if (!quiet) SynthUpdateNow(voice);
        voice->mWait = 0;
        voice->mWaitStart = gMacroTime;
        voice->mFlags &= ~(kVoiceWaitsForKeyOff | kVoiceWaitsForSampleEnd);
    }
}

void MacroActivate(SynthVoice* voice) {
    if (voice->mState != kVoiceRuns) {
        MacroRemoveTimed(voice, 0);
        if ((voice->mNextActive = sFirstActive) != nullptr) sFirstActive->mPrevActive = voice;
        voice->mPrevActive = nullptr;
        sFirstActive = voice;
        voice->mState = kVoiceRuns;
    }
}

void MacroDeactivate(SynthVoice* voice, s32 state) {
    if (voice->mState == state) return;
    if (voice->mState == kVoiceRuns) {
        if (voice->mPrevActive == nullptr) {
            sFirstActive = voice->mNextActive;
        } else {
            voice->mPrevActive->mNextActive = voice->mNextActive;
        }
        if (voice->mNextActive) voice->mNextActive->mPrevActive = voice->mPrevActive;
    }
    if (state == kVoiceStopped) MacroRemoveTimed(voice, 1);
    voice->mState = state;
}

u32 MacroStart(u16 macro, u8 priority, u8 most, u16 sound, u8 key, u8 volume, u8 pan, u8 midi, u8 midiSet, u8 section,
               u16 step, u16 track, u8 isFirst, u8 volGroup, u8 studio, u32 itd) {
    SynthCommand* const commands = DataMacro(macro);
    if (commands) {
        const s32 isSound = key & kKeySound;
        if (!isSound) {
            const u16 own = SeqGetPriority(midiSet, midi);
            if (own != 0xFFFF) priority = own;
        }
        const u32 number = SynthVoiceAllocate(priority, most, sound, isSound ? 1 : 0);
        if (number != kNoId) {
            SynthVoice* const voice = &gSynthVoice[number];
            SynthIdsRemove(voice);
            MacroDeactivate(voice, kVoiceStopped);
            voice->mFlags = (voice->mFlags & kVoicePlays) | kVoiceIsNew;
            if (fn_8002546C(number)) voice->mFlags |= kVoiceSounds;
            voice->mWait = 0;
            if (isSound) {
                voice->mIsSound = 1;
                key &= kHighestKey;
                fn_80023C1C(number, 0xFF, 1);
                fn_80023FE8(number, 0xFF);
                voice->mSetupMidi = number;
                voice->mSetupMidiSet = 0xFF;
                voice->mSetupSection = 0;
            } else {
                voice->mIsSound = 0;
                voice->mSetupMidi = midi;
                voice->mSetupMidiSet = midiSet;
                voice->mSetupSection = section;
            }
            voice->mMacroId = macro;
            voice->mSound = sound;
            voice->mAge = kMostAge;
            voice->mAgeSpeed = 0x400;
            voice->mMacro = commands;
            voice->mNext = commands + step;
            voice->mOrgKey = key;
            voice->mKey = key;
            voice->mDetune = 0;
            voice->mSetupVolume = volume;
            voice->mSetupPan = pan;
            voice->mSetupTrack = track;
            voice->mReturnCount = 0;
            voice->mReturnNext = 0;
            voice->mChild = kNoId;
            voice->mParent = kNoId;
            voice->mLastStarted = kNoId;
            voice->mSetupVolGroup = volGroup;
            voice->mSetupStudio = studio;
            voice->mSetupItd = itd ? 0 : 1;
            voice->mMessageWrite = 0;
            voice->mMessageRead = 0;
            voice->mMessageCount = 0;
            voice->mId = number | (macro << 16 | key << 8);
            SynthVoiceSetPriority(voice, priority);
            const u32 id = SynthIdNew(voice, isFirst);
            if (id != kNoId) {
                MacroActivate(voice);
                return id;
            }
            if (fn_8002546C(number)) fn_80025654(number);
            SynthVoiceFree(voice);
        }
    }
    return kNoId;
}

void MacrosInit() {
    sFirstTimed = sFirstActive = nullptr;
    gMacroTime = 0;
    for (u32 i = 0; i < gSynthInfo.mVoices; i++) {
        gSynthVoice[i].mMacro = nullptr;
        gSynthVoice[i].mState = kVoiceStopped;
        gSynthVoice[i].mLoop = 0;
    }
}
