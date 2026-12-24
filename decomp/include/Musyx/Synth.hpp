#pragma once

#include "Musyx/Adsr.hpp"
#include "Musyx/Sound.hpp"
#include "types.h"

// What the parts of MusyX's synthesizer share: the voices, the numbers sndInit was given, the lists of controllers.
// Fields are known from the code that uses them; replace padding here when you learn more.

// One input of a voice (its volume, its panning, ...): up to four controllers, added or multiplied.
struct SynthCtrlSource {
    u8 mCtrl;
    u8 mCombine;                    // the low 4 bits: 0 set, 1 add, 2 multiply, 3 subtract; 0x10: mCtrl is a variable
    s32 mScale;                     // +0x04: 0x10000 is 1
};
CHECK_SIZEOF(SynthCtrlSource, 8);

struct SynthCtrlDest {
    SynthCtrlSource mSources[4];
    u16 mOldValue;                  // +0x20
    u8 mCount;                      // +0x22
};
CHECK_OFFSETOF(SynthCtrlDest, mCount, 0x22);
CHECK_SIZEOF(SynthCtrlDest, 0x24);

struct SynthLfo {
    u32 mTime;
    u32 mPeriod;
    s16 mValue;                     // +0x08
    s16 mLastValue;
};
CHECK_SIZEOF(SynthLfo, 0xC);

// The commands of a sound macro are 8 bytes; the lowest byte of the first word is the number of the command.
struct SynthCommand {
    u32 mWords[2];
};
CHECK_SIZEOF(SynthCommand, 8);

struct SynthIdNode {                // one of the numbers that voices are known by outside
    SynthIdNode* mNext;
    SynthIdNode* mPrev;
    u32 mId;                        // +0x08: what the game got
    u32 mVoice;                     // the mId of the voice that has it
};
CHECK_OFFSETOF(SynthIdNode, mId, 8);
CHECK_SIZEOF(SynthIdNode, 0x10);

struct SynthReturn {
    SynthCommand* mMacro;
    SynthCommand* mNext;
};

// Bits of SynthVoice::mFlags
const u64 kVoiceSounds = 1;                         // the hardware's voice still plays what it did before
const u64 kVoiceIsNew = 2;                          // its macro has not run yet
const u64 kVoiceWaitsForKeyOff = 4;
const u64 kVoiceKeyOff = 8;                         // the key was let go
const u64 kVoicePlays = 0x10;                       // its sample was started
const u64 kVoiceHasSample = 0x20;
const u64 kVoiceEnds = 0x80;                        // the envelope's release is to come
const u64 kVoiceGlides = 0x400;                     // the portamento is on,
const u64 kVoiceNoPortamento = 0x800;               // must not be,
const u64 kVoicePortamentoKnown = 0x1000;           // has been looked at
const u64 kVoiceVibrato = 0x2000;
const u64 kVoiceVibratoByWheel = 0x4000;            // as strong as the modulation wheel says
const u64 kVoiceFades = 0x8000;                     // mFadeVolume is on its way
const u64 kVoicePitchBends = 0x10000;
const u64 kVoiceNewKey = 0x20000;                   // took over the next key without starting again
const u64 kVoiceWaitsForSampleEnd = 0x40000;
const u64 kVoicePedal = 0x10000000000ULL;           // the pedal is down
const u64 kVoicePitchEnvelope = 0x20000000000ULL;
const u64 kVoiceNewVolume = 0x100000000000ULL;
const u64 kVoiceNewPan = 0x200000000000ULL;
const u64 kVoiceKeyOffLater = 0x40000000000ULL;     // the key was let go while it was

enum { kVoiceRuns, kVoiceWaits, kVoiceStopped };    // SynthVoice::mState
enum { kTrapKeyOff, kTrapSampleEnd, kTrapMessage, kTraps };     // what can send a macro somewhere else

// A voice's place in one of the lists of what is to be done; see gSynthJobs.
struct SynthJob {
    SynthJob* mNext;
    SynthJob* mPrev;
    u8 mVoice;                      // +0x08
    u8 mSlot;                       // +0x09: 0xFF: in no list
};
CHECK_SIZEOF(SynthJob, 0xC);

#pragma pack(push, 4)               // mFlags is not at a multiple of 8
struct SynthVoice {
    SynthJob mSlowJob;              // +0x000: volume, panning and pitch, by and by
    SynthJob mFastJob;
    SynthJob mKeyJob;               // +0x018: the pedal, the end of the key
    u64 mSlowTime;                  // +0x024: when they last ran
    u64 mFastTime;
    SynthCommand* mMacro;           // +0x034: the macro's first command
    SynthCommand* mNext;            // +0x038: the next one
    SynthVoice* mNextActive;        // +0x03C: the voices whose macros run
    SynthVoice* mPrevActive;
    SynthVoice* mNextTimed;         // +0x044: those that wait for a time, sorted by it
    SynthVoice* mPrevTimed;
    s32 mState;                     // +0x04C
    SynthCommand* mTrapMacro[kTraps];       // +0x050
    SynthCommand* mTrapNext[kTraps];        // +0x05C
    u8 mHasTraps;                   // +0x068
    SynthReturn mReturns[4];        // +0x06C
    u8 mReturnCount;                // +0x08C
    u8 mReturnNext;
    u64 mStartTime;                 // +0x090: in gSynthRealTime's unit
    u64 mWait;                      // +0x098: until when, 0: not waiting, all ones: for something else than time
    u64 mWaitStart;
    u8 mTimeUsedByInput;            // +0x0A8
    u16 mLoop;                      // +0x0AA: the turns that are left, 0xFFFF: endless
    s32 mVariables[16];             // +0x0AC
    u32 mChild;                     // +0x0EC: the voices it has started and was started by, 0xFFFFFFFF: none
    u32 mParent;
    u32 mId;                        // +0x0F4: the low byte is its place in gSynthVoice; 0xFFFFFFFF: free
    SynthIdNode* mIdNode;
    SynthIdNode* mFirstIdNode;      // +0x0FC: the one the sound was started with
    u16 mSound;                     // +0x100: what it was started for
    u16 mMacroId;
    u8 mKeyGroup;                   // +0x104: a new voice of the same group ends this one
    u32 mLastStarted;               // +0x108: the outer number of the voice it started last
    u8 mPriority;                   // +0x10C
    u16 mAgeSpeed;                  // +0x10E
    u32 mAge;                       // +0x110
    u64 mFlags;                     // +0x114
    u8 mLocked;                     // +0x11C: while it starts another one
    u8 mIsSound;                    // +0x11D: not a song's
    u8 mVolGroup;
    u8 mStudio;
    u8 mTrack;                      // +0x120
    u8 mMidi;                       // +0x121: the channel, 0xFF: none
    u8 mMidiSet;                    // +0x122: the song, 0xFF: a sound
    u8 mSection;
    u32 mSampleRate;                // +0x124: the sample's own: Hz, and its key in the highest byte
    u32 mPlayRate;                  // +0x128: another one that is asked for, 0xFFFFFFFF: none
    u16 mKey;                       // +0x12C
    s8 mDetune;                     // +0x12E: cents
    u8 mOrgKey;                     // +0x12F: the one it was started with
    u8 mLastKey;                    // +0x130
    u8 mPortamentoType;             // +0x131: 1: only from a key that is still held
    u32 mPortamentoTime;            // +0x134
    u32 mCurKey;                    // +0x138: on the way to mKey, 16.16
    u32 mPortamentoPos;
    u8 mVibratoKeys;                // +0x140
    u8 mVibratoCents;
    u32 mVibratoPeriod;             // +0x144
    u32 mVibratoTime;
    s32 mVibratoValue;              // +0x14C
    s16 mVibratoModKeys;            // +0x150: what the modulation wheel adds, 0x100 is a half tone
    u32 mCurVolume;                 // +0x154: 16.16
    u32 mVolume;                    // +0x158: 16.16
    f32 mOutLevel;                  // +0x15C: the volume with all faders
    u32 mOutPan;                    // +0x160
    u32 mOutSurroundPan;
    f32 mTremolo;                   // +0x168: 1: none
    u16 mTremoloDepth;              // +0x16C
    u16 mTremoloModDepth;
    u32 mPan[2];                    // +0x170: left to right and front to back, 16.16
    s32 mPanStep[2];
    s32 mPanTarget[2];              // +0x180
    s32 mPanTime[2];
    u8 mReverbScale;                // +0x190
    u8 mReverbOffset;
    u8 mVolumeTable;                // +0x192
    u8 mItd;                        // +0x193: a delay between the ears
    s32 mFadeStep;                  // +0x194
    s32 mFadeTarget;
    s32 mFadeVolume;                // +0x19C
    u32 mSweep[2];                  // +0x1A0: added to the pitch
    s32 mSweepStep[2];
    s32 mSweepLeft[2];              // +0x1B0
    u8 mSweepSteps[2];              // +0x1B8: 0: off
    SynthLfo mLfo[2];               // +0x1BC
    u8 mLfoUsedByInput[2];          // +0x1D4
    u8 mPitchBendLower;             // +0x1D6: ranges in half tones
    u8 mPitchBendUpper;
    u16 mPitchBend;                 // +0x1D8: 0x2000 is the middle
    Adsr mPitchEnvelope;            // +0x1DC
    s16 mPitchEnvelopeRange;        // +0x204: 0x100 is a half tone
    u16 mPitch;                     // +0x206
    u8 mSetupVolume;                // +0x208: what it was started with, until its macro begins
    u8 mSetupPan;
    u8 mSetupMidi;
    u8 mSetupMidiSet;               // +0x20B
    u8 mSetupSection;
    u8 mSetupTrack;
    u8 mSetupVolGroup;
    u8 mSetupStudio;                // +0x20F
    u8 mSetupItd;
    u8 x211_[3];
    u32 mMidiDirty;                 // +0x214: a bit for each of the inputs that follow
    SynthCtrlDest mInpVolume;       // +0x218
    SynthCtrlDest mInpPanning;
    SynthCtrlDest mInpSurroundPanning;  // +0x260
    SynthCtrlDest mInpPitchBend;
    SynthCtrlDest mInpDoppler;      // +0x2A8
    SynthCtrlDest mInpModulation;
    SynthCtrlDest mInpPedal;        // +0x2F0
    SynthCtrlDest mInpPortamento;
    SynthCtrlDest mInpPreAuxA;      // +0x338
    SynthCtrlDest mInpReverb;
    SynthCtrlDest mInpPreAuxB;      // +0x380
    SynthCtrlDest mInpPostAuxB;
    SynthCtrlDest mInpTremolo;      // +0x3C8
    u8 mMessageCount;               // +0x3EC
    u8 mMessageRead;
    u8 mMessageWrite;               // +0x3EE
    s32 mMessages[4];               // +0x3F0

    u16 mOutVolume;                 // +0x400: 0 to 0x7FFF
};
#pragma pack(pop)
CHECK_OFFSETOF(SynthVoice, mStartTime, 0x90);
CHECK_OFFSETOF(SynthVoice, mSlowTime, 0x24);
CHECK_OFFSETOF(SynthVoice, mLoop, 0xAA);
CHECK_OFFSETOF(SynthVoice, mPortamentoTime, 0x134);
CHECK_OFFSETOF(SynthVoice, mVibratoModKeys, 0x150);
CHECK_OFFSETOF(SynthVoice, mPan, 0x170);
CHECK_OFFSETOF(SynthVoice, mItd, 0x193);
CHECK_OFFSETOF(SynthVoice, mPitchBend, 0x1D8);
CHECK_OFFSETOF(SynthVoice, mPitchEnvelope, 0x1DC);
CHECK_OFFSETOF(SynthVoice, mMidiDirty, 0x214);
CHECK_OFFSETOF(SynthVoice, mOutVolume, 0x400);
CHECK_OFFSETOF(SynthVoice, mChild, 0xEC);
CHECK_OFFSETOF(SynthVoice, mLastStarted, 0x108);
CHECK_OFFSETOF(SynthVoice, mAge, 0x110);
CHECK_OFFSETOF(SynthVoice, mMessages, 0x3F0);
CHECK_OFFSETOF(SynthVoice, mFlags, 0x114);
CHECK_OFFSETOF(SynthVoice, mMidi, 0x121);
CHECK_OFFSETOF(SynthVoice, mCurVolume, 0x154);
CHECK_OFFSETOF(SynthVoice, mPitchEnvelopeRange, 0x204);
CHECK_OFFSETOF(SynthVoice, mVolume, 0x158);
CHECK_OFFSETOF(SynthVoice, mLfo, 0x1BC);
CHECK_OFFSETOF(SynthVoice, mInpVolume, 0x218);
CHECK_SIZEOF(SynthVoice, 0x404);

struct SynthInfo {
    u32 mMixFrequency;              // 32000
    u32 mSamples;                   // +0x004: 32, made at a time
    u8 x008_[0x208];
    u8 mVoices;                     // +0x210
    u8 mMaxMusic;
    u8 mMaxSounds;
    u8 mStudios;
};
CHECK_OFFSETOF(SynthInfo, mVoices, 0x210);
CHECK_SIZEOF(SynthInfo, 0x214);

extern SynthInfo gSynthInfo;
extern SynthVoice* gSynthVoice;     // [gSynthInfo.mVoices]
extern u64 gSynthRealTime;
extern u8 gSndActive;               // sndInit has succeeded
extern u8 gSynthSurround;            // sndOutputMode
extern u8 gSynthMono;

// Volume groups: master volumes on their way to somewhere. 0 to 20 and 31: sounds, 21: all music, 22: all sounds,
// 23 to 30: songs.
struct SynthFader {
    enum { kMusic1, kSounds1, kMusic, kSounds, kNoKind };

    f32 mVolume;
    f32 mTarget;                    // +0x04
    f32 mStart;
    f32 mLeft;                      // +0x0C: 1 to 0
    f32 mStep;
    f32 mPauseVolume;               // +0x14: a second one, both are multiplied
    f32 mPauseTarget;
    f32 mPauseStart;                // +0x1C
    f32 mPauseLeft;
    f32 mPauseStep;                 // +0x24
    SeqId mSeq;                     // the song that waits for the end,
    u8 mAction;                     // +0x2C: and what becomes of it, kSeqVolume...
    u8 mKind;
};
CHECK_OFFSETOF(SynthFader, mKind, 0x2D);
CHECK_SIZEOF(SynthFader, 0x30);

enum { kFaders = 32, kFaderAllMusic = 21, kFaderAllSounds = 22, kFaderSongs = 23, kFaderSounds = 31 };

struct SynthItd {
    u8 mMusic;
    u8 mSounds;
};

struct SynthJobs {                  // what is to be done in one step
    SynthJob* mSlow;
    SynthJob* mKey;
    SynthJob* mFast;
};
CHECK_SIZEOF(SynthJobs, 0xC);
enum { kJobSlow, kJobFast, kJobKey };
enum { kJobSteps = 32 };

enum { kStudios = 4 };

extern u32 gSynthTicks[9][16];      // per song and section, in the last row those of the sounds
extern SynthJobs gSynthJobs[kJobSteps];
extern SynthFader gSynthFaders[kFaders];
extern u8 gSynthTrackVolume[64];
extern void* gSynthAuxAUser[kStudios];
extern SoundAuxCallback gSynthAuxACallback[kStudios];
extern void* gSynthAuxBUser[kStudios];
extern SoundAuxCallback gSynthAuxBCallback[kStudios];
extern s32 gSynthVariables[16];     // those that all macros share
extern SynthItd gSynthItdDefault[kStudios];
extern u8 gSynthAuxAMidi[kStudios];
extern u8 gSynthAuxAMidiSet[kStudios];
extern u8 gSynthAuxBMidi[kStudios];
extern u8 gSynthAuxBMidiSet[kStudios];

void SynthSetTempo(u32 beats, u8 midiSet, u8 section);          // beats per minute
u32 SynthVoiceTicks(const SynthVoice* voice);                   // of the song it belongs to
void SynthStartPortamento(SynthVoice* voice);
u32 SynthGlide(u8 key, u8 midi, u8 midiSet);                    // the channel's voices go on to this key; -1: there are none
VoiceId SynthStartLayer(u16 layer, s16 priority, u8 most, u16 sound, u8 key, u8 volume, u8 pan, u8 midi, u8 midiSet,
                        u8 section, u16 step, u16 track, u8 volGroup, u8 studio, u32 itd);
VoiceId SynthStartKeymap(u16 keymap, s16 priority, u8 most, u16 sound, u8 key, u8 volume, u8 pan, u8 midi, u8 midiSet,
                         u8 section, u16 step, u16 track, u32 isNew, u8 volGroup, u8 studio, u32 itd);
VoiceId SynthStart(u16 object, u8 priority, u8 most, u8 key, u8 volume, u8 pan, u8 midi, u8 midiSet, u8 section,
                   u16 step, u16 track, u8 volGroup, s16 priorityChange, u8 studio, u32 itd);
void SynthUpdateSlow(u32 voice);
void SynthUpdateFast(u32 voice);
void SynthUpdateKey(u32 voice);
void SynthAddJob(SynthVoice* voice, s32 kind, u32 delay);       // delay: 0x100 is a step
void SynthStartJobs(SynthVoice* voice);
void SynthUpdateNow(SynthVoice* voice);
void SynthKeyChanged(SynthVoice* voice);
void SynthRunJobs(SynthJob** jobs, void (*update)(u32 voice));
void SynthFaderDone(SynthFader* fader);
void SynthHandle(u32 ticks);
u8 SynthMostVoices(u16 sound);
VoiceId SynthStartFX(u16 sound, u8 volume, u8 pan, u8 studio, u32 itd);
u32 SynthSetControl(VoiceId voice, u8 control, u8 value);
u32 SynthSetControl14(VoiceId voice, u8 control, u16 value);
void SynthCopyControls(SynthVoice* to, SynthVoice* from);
u32 SynthKeyOff(VoiceId voice);
void SynthVolume(u8 volume, u16 time, u8 group, u8 action, SeqId seq);
bool SynthFadesOut(u8 group);
void SynthPauseVolume(u8 volume, u16 time, u8 group);
void SynthSetGroupKind(u8 group, u8 kind);
u32 SynthHandleMessage(u32 message, u32 voice);
void SynthInit(u32 mixFrequency, u32 voices);
struct StudioInput;
void SynthStartStudio(u8 studio, u32 isMaster, u32 mode);
void SynthStopStudio(u8 studio);                                 // and all its voices
u32 SynthAddStudioInput(u8 studio, const StudioInput* input);    // sound that comes from another studio
u32 SynthRemoveStudioInput(u8 studio, const StudioInput* input);
