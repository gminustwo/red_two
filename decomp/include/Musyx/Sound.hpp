#pragma once

#include "Engine/Vec.hpp"
#include "types.h"

// MusyX, the sound system: what the game calls of it. The names are those of its public interface; handles are -1 when
// nothing plays.

typedef u32 SeqId;                  // a song that plays
typedef u32 VoiceId;                // a sound that plays

const u32 kNoSeq = 0xFFFFFFFF;
const u32 kNoVoiceId = 0xFFFFFFFF;

// Songs
struct SeqPlayPara {
    enum { kTrackMute = 1, kSpeed = 2, kVolume = 4, kSeqVolDef = 8, kPaused = 0x10 };

    u32 mFlags;                     // which of the fields count
    u32 mTrackMute[2];
    u16 mSpeed;                     // +0x0C
    u16 mTime;                      // +0x0E: milliseconds to reach the volume
    u8 mVolume;                     // +0x10
    u8 x11_;
    u8 mNumSeqVolDefs;
    u8* mSeqVolDefs;
    u8 mNumFaded;                   // +0x18
    u8* mFaded;
};
CHECK_OFFSETOF(SeqPlayPara, mNumSeqVolDefs, 0x12);
CHECK_OFFSETOF(SeqPlayPara, mNumFaded, 0x18);
CHECK_SIZEOF(SeqPlayPara, 0x20);

enum { kSeqVolumeContinue, kSeqVolumeStop, kSeqVolumePause };

bool sndSeqGetValid(SeqId seq);     // whether it still plays
void sndSeqStop(SeqId seq);
void sndSeqSpeed(SeqId seq, u16 speed);
void sndSeqContinue(SeqId seq);
void sndSeqMute(SeqId seq, u32 tracks1, u32 tracks2);           // a bit for each track that is heard
void sndSeqVolume(u8 volume, u16 time, SeqId seq, u8 mode);     // mode: what happens at the end
SeqId sndSeqPlayEx(u16 group, u16 song, void* data, SeqPlayPara* para, u8 studio);

struct SeqCrossFade {
    SeqId mOld;
    u16 mOldTime;                   // +0x04: milliseconds
    SeqId mNew;                     // +0x08: one that is paused; see mFlags
    u16 mNewTime;
    void* mData;                    // +0x10
    u16 mGroup;
    u16 mSong;
    u8 mVolume;                     // +0x18
    u8 mStudio;
    u32 mTrackMute[2];              // +0x1C
    u16 mSpeed;                     // +0x24
    u8 mFlags;                      // +0x26: 0: the old one ends and the new one starts from its beginning
};
CHECK_OFFSETOF(SeqCrossFade, mFlags, 0x26);
CHECK_SIZEOF(SeqCrossFade, 0x28);

void sndSeqCrossFade(SeqCrossFade* fade, SeqId* seq);

// Sounds
struct SoundParameter {             // a controller of MusyX and its value
    u8 mControl;
    union {
        u8 mValue7;                 // for most controllers
        u16 mValue14;               // +0x02: 0 to 0x3FFF for 0 to 0x40, 0x80 and 0x84
    };
};
CHECK_SIZEOF(SoundParameter, 4);

struct SoundParameters {
    u8 mCount;
    SoundParameter* mList;          // +0x04
};
CHECK_SIZEOF(SoundParameters, 8);

enum { kControlVolume = 0xB, kControlPitch = 0x80, kControlSpan = 0x83 };

VoiceId sndFXStartEx(u16 sound, u8 volume, u8 pan, u8 studio);
VoiceId sndFXStartPara(u16 sound, u8 volume, u8 pan, u8 studio, u8 count, ...);    // controllers and their values
VoiceId sndFXCheck(VoiceId voice);                              // the same number, or -1 when it is over
u32 sndFXCtrl(VoiceId voice, u8 control, u8 value);
u32 sndFXCtrl14(VoiceId voice, u8 control, u16 value);         // for controls below 0x40, 0x80 and 0x84
u32 sndFXKeyOff(VoiceId voice);

// Starting it, its memory and its volumes
struct SoundHooks {
    void* (*mAlloc)(u32 size);
    void (*mFree)(void* memory);
};

struct SoundReverb {
    u8 x000_[0x1C4];
    bool mOff;                      // +0x1C4
    f32 mColoration;                // +0x1C8
    f32 mMix;
    f32 mTime;                      // +0x1D0
    f32 mDamping;
    f32 mPreDelay;                  // +0x1D8
    f32 mCrosstalk;
};
CHECK_OFFSETOF(SoundReverb, mColoration, 0x1C8);
CHECK_SIZEOF(SoundReverb, 0x1E0);

typedef void (*SoundAuxCallback)(u8 reason, void* info, void* user);
enum { kOutputMono, kOutputStereo, kOutputSurround };

// Every sound belongs to a volume group; these stand for more than one.
enum { kUserMusicGroups = 0xFD, kUserSoundGroups = 0xFE, kAllVolumeGroups = 0xFF };

void sndSetHooks(const SoundHooks* hooks);
s32 sndInit(u8 voices, u8 music, u8 sounds, u8 studios, u32 flags, u32 aramSize);
void sndSetMaxVoices(u8 music, u8 sounds);
void sndOutputMode(s32 mode);
bool sndAuxCallbackPrepareReverbHI(SoundReverb* reverb);
void sndAuxCallbackReverbHI(u8 reason, void* info, void* reverb);
void sndSetAuxProcessingCallbacks(u8 studio, SoundAuxCallback a, void* userA, u8 midiA, SeqId seqA, SoundAuxCallback b,
                                  void* userB, u8 midiB, SeqId seqB);
void sndSetITDDefault(u8 studio, bool music, bool sounds);
bool sndPushGroup(void* project, u16 group, void* samples, void* directory, void* pool);
bool sndPopGroup();                 // the last one that was pushed
void sndVolume(u8 volume, u16 time, u8 group);
void sndPauseVolume(u8 volume, u16 time, u8 group);             // is multiplied with that one
bool sndAssignVolGroup2FXID(u16 sound, u8 group);

// Sound that the game brings itself, bit by bit
struct SoundAdpcm {
    s16 mCoefs[8][2];
};
CHECK_SIZEOF(SoundAdpcm, 0x20);

// Fills both parts of a buffer that have been played (bytes); the result is how many samples there are.
typedef u32 (*SoundStreamCallback)(void* buffer1, u32 length1, void* buffer2, u32 length2, void* user);

u32 sndStreamAllocLength(u32 samples, u32 flags);               // bytes; flags 1: packed as ADPCM
u32 sndStreamCallbackFrq(u32 milliseconds);                     // how often they are called; the old one
u32 sndStreamAllocEx(u8 priority, void* buffer, u32 samples, u32 rate, u8 volume, u8 pan, u8 span, u8 auxA, u8 auxB,
                     u8 studio, u32 flags, SoundStreamCallback callback, void* user, SoundAdpcm* adpcm);
void sndStreamFree(u32 stream);
void sndStreamARAMUpdate(u32 stream, u32 offset1, u32 length1, u32 offset2, u32 length2);     // samples: they are new
void sndStreamADPCMParameter(u32 stream, const SoundAdpcm* adpcm);
void sndStreamMixParameterEx(u32 stream, u8 volume, u8 pan, u8 span, u8 auxA, u8 auxB);
void sndStreamFrq(u32 stream, u32 rate);
u32 sndStreamActivate(u32 stream);                              // starts
void sndStreamDeactivate(u32 stream);                           // stops

// Sounds that are somewhere
struct SoundRoom;

struct SoundEmitter {
    SoundEmitter* mNext;
    SoundEmitter* mPrev;
    SoundRoom* mRoom;               // +0x08
    SoundParameters* mParameters;
    u32 mFlags;                     // +0x10: kEmitter...
    Vec3 mPos;
    Vec3 mVelocity;                 // +0x20
    f32 mFarthest;                  // +0x2C: where it can't be heard anymore
    f32 mVolume;                    // +0x30: 0 to 1
    f32 mLeast;                     // and that at mFarthest
    f32 mCurve;                     // +0x38: 0: even; to 1: falls late, to -1: at once
    VoiceId mVoice;                 // +0x3C
    u32 mGroup;                     // +0x40: those with the same number share the voices that the sound may have
    u16 mSound;                     // +0x44
    u8 mStudio;
    u8 mMostVoices;                 // +0x47
    u16 mWaited;                    // +0x48: how often it was only a little louder than what plays
    f32 mFade;                      // +0x4C
};
CHECK_OFFSETOF(SoundEmitter, mVoice, 0x3C);
CHECK_SIZEOF(SoundEmitter, 0x50);

struct SoundListener {
    SoundListener* mNext;
    SoundListener* mPrev;
    SoundRoom* mRoom;               // +0x08
    u32 mFlags;                     // 1: Doppler effect for all
    Vec3 mPos;                      // +0x10
    f32 mOffset;                    // +0x1C: how far in front of mPos it hears
    Vec3 mVelocity;                 // +0x20
    Vec3 mHeading;                  // +0x2C
    Vec3 mRight;
    Vec3 mUp;                       // +0x44
    f32 mMatrix[12];                // +0x50: from the world to its own axes, a SndMatrix
    f32 mFront;                     // +0x80: distances from which on a sound is all in front or behind
    f32 mBack;
    f32 mSoundSpeed;                // +0x88
    f32 mVolume;                    // +0x8C
};
CHECK_OFFSETOF(SoundListener, mMatrix, 0x50);
CHECK_SIZEOF(SoundListener, 0x90);

enum {
    kEmitterContinuous = 1,         // its place counts after the start too; it shares its group's voices
    kEmitterRestarts = 2,           // it starts again when it has ended
    kEmitterPauses = 4,             // and stops while it can't be heard
    kEmitterDoppler = 8,
    kEmitterDelay = 0x10,           // a difference in time between the ears
    kEmitterHardStart = 0x20,       // without fading in
    kEmitterMustBeHeard = 0x40,     // one that can't be heard at the start is removed
    kEmitterOnce = kEmitterContinuous | kEmitterDoppler | kEmitterHardStart | kEmitterMustBeHeard    // as the game has it
};

VoiceId sndAddEmitter(SoundEmitter* emitter, const Vec3* pos, const Vec3* velocity, f32 farthest, f32 curve, u32 flags,
                      u16 sound, u8 volume, u8 least, u8 studio);
VoiceId sndAddEmitterPara(SoundEmitter* emitter, const Vec3* pos, const Vec3* velocity, f32 farthest, f32 curve,
                          u32 flags, u16 sound, u8 volume, u8 least, u8 studio, SoundParameters* parameters);
bool sndUpdateEmitter(SoundEmitter* emitter, const Vec3* pos, const Vec3* velocity, u8 volume, SoundRoom* room);
bool sndCheckEmitter(const SoundEmitter* emitter);              // whether it still sounds
bool sndRemoveEmitter(SoundEmitter* emitter);
bool sndAddListener(SoundListener* listener, const Vec3* pos, const Vec3* velocity, const Vec3* heading, const Vec3* up,
                    f32 front, f32 back, f32 soundSpeed, f32 offset, u32 flags, u8 volume, SoundRoom* room);
bool sndUpdateListener(SoundListener* listener, const Vec3* pos, const Vec3* velocity, const Vec3* heading,
                       const Vec3* up, u8 volume, SoundRoom* room);

// Samples too long for the sound memory: the game brings them in as they play.
struct VirtualSampleInfo {
    u16 mSample;
    u16 mInstance;
    u32 mOffset1;                   // +0x04: the parts of the buffer that have been played
    u32 mLength1;
    u32 mOffset2;
    u32 mLength2;
};
CHECK_SIZEOF(VirtualSampleInfo, 0x14);

typedef u32 (*VirtualSampleCallback)(u8 reason, const VirtualSampleInfo* info);
enum { kVirtualSampleNew, kVirtualSampleUpdate, kVirtualSampleStopped, kVirtualSampleReleased };

bool sndVirtualSampleAllocateBuffers(u8 count, u32 bytes, u32 flags);
void sndVirtualSampleSetCallback(VirtualSampleCallback callback);
void sndVirtualSampleARAMUpdate(u16 instance, void* data, u32 offset1, u32 length1, u32 offset2, u32 length2);
void sndVirtualSampleEndPlayback(u16 instance);
