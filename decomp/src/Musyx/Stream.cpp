#include "Musyx/Stream.hpp"

#include "Musyx/DspCtrl.hpp"
#include "Musyx/Hardware.hpp"
#include "Musyx/Synth.hpp"
#include "Musyx/Voices.hpp"
#include "Sdk/OS.hpp"

struct Stream {
    enum { kFree, kStarting, kPlaying, kStopped };              // mState
    enum { kPcm16, kAdpcm };                                    // mType

    u32 mId;
    u32 mFlags;
    u8 mState;                      // +0x08
    u8 mType;
    SoundStreamCallback mCallback;
    s16* mBuffer;                   // +0x10
    u32 mSamples;
    u32 mBytes;                     // +0x18
    u32 mFilled;                    // the sample up to which the buffer is new
    u16 mCoefCount;                 // +0x20: from here on the head of an AdpcmInfo
    u8 mPredScale;
    u8 mLoopPredScale;
    u16 mLoopHistory2;
    u16 mLoopHistory1;
    s16 mCoefs[8][2];               // +0x28
    u32 mVoice;                     // +0x48
    void* mUser;
    u32 mRate;                      // +0x50
    u8 mPriority;
    u8 mVolume;
    u8 mPan;
    u8 mSpan;
    u8 mAuxA;                       // +0x58
    u8 mAuxB;
    u8 mStudio;
    u8 mHardwareBuffer;
    u32 mSecond;                    // +0x5C: another one that does the same (the other ear)
};
CHECK_OFFSETOF(Stream, mCoefs, 0x28);
CHECK_SIZEOF(Stream, 0x60);

enum { kMostStreams = 64 };

// In the order of the game's memory; the game's compiler needs them defined here, the test runs have to find the game's.
#ifdef __MWERKS__
#define OWN static
#else
#define OWN extern
#endif

OWN Stream sStreams[kMostStreams];
OWN u8 sStreamWait;
OWN u8 sStreamPeriod;
OWN u32 sStreamNextId;

// ADPCM: 14 samples in 8 bytes
#define ADPCM_BYTES(samples) ((samples) / 14 * 8)
#define ADPCM_BYTES_UP(samples) (((samples) + 13) / 14 * 8)

void StreamsInit() {
    sStreamWait = 0;
    sStreamPeriod = 3;
    for (s32 i = 0; i < gSynthInfo.mVoices; i++) sStreams[i].mState = Stream::kFree;
    sStreamNextId = 0;
}

void StreamsHandle() {
    if (sStreamWait) {
        sStreamWait--;
        return;
    }
    sStreamWait = sStreamPeriod;
    SampleInfo sample;
    u32 i;
    Stream* s;
    u32 next;
    for (i = 0, s = sStreams; i < gSynthInfo.mVoices; i++, s++) {
        switch (s->mState) {
        case Stream::kStarting:
            sample.mInfo = s->mRate | 0x40000000;
            sample.mAddress = fn_80025F90(s->mHardwareBuffer);
            sample.mOffset = 0;
            sample.mLength = s->mSamples;
            sample.mLoop = 0;
            sample.mLoopLength = s->mSamples;
            s->mLoopPredScale = s->mPredScale = *reinterpret_cast<u8*>(s->mBuffer);
            DCInvalidateRange(u32(s->mBuffer), 1);
            switch (s->mType) {
            case Stream::kPcm16:
                sample.mFormat = SampleInfo::kPcm16;
                break;
            case Stream::kAdpcm:
                sample.mAdpcm = reinterpret_cast<AdpcmInfo*>(&s->mCoefCount);
                sample.mFormat = SampleInfo::kAdpcmStream;
                break;
            }
            fn_800254A8(s->mVoice, 0xFFFF, &sample, 1, 0xFFFFFFFF, 0xFFFFFFFF, 1, 1);
            f32 rate;
            rate = f32(s->mRate) / f32(gSynthInfo.mMixFrequency);
            fn_80025900(s->mVoice, u16(4096.0f * rate));
            fn_80025A2C(s->mVoice, 0, s->mVolume * 0.007874016f, s->mPan << 16, s->mSpan << 16, s->mAuxA * 0.007874016f,
                        s->mAuxB * 0.007874016f);
            fn_8002589C(s->mVoice, s->mStudio);
            s->mState = Stream::kPlaying;
            if (!(s->mFlags & kStreamManual)) fn_80025EC8(s->mBuffer, 0, s->mBytes, s->mHardwareBuffer, nullptr, 0);
            break;
        case Stream::kPlaying: {
            u32 now = fn_80025E24(s->mVoice);
            if (s->mType == Stream::kAdpcm) now = now / 14 * 14;
            if (s->mFilled != now) {
                if (s->mFilled < now) {
                    switch (s->mType) {
                    case Stream::kPcm16: {
                        u32 got;
                        if ((got = s->mCallback(s->mBuffer + s->mFilled, now - s->mFilled, nullptr, 0, s->mUser)) &&
                            s->mState == Stream::kPlaying) {
                            next = (s->mFilled + got) % s->mSamples;
                            if (!(s->mFlags & kStreamManual)) {
                                if (next != 0) {
                                    fn_80025EC8(s->mBuffer, s->mFilled * 2, (next - s->mFilled) * 2, s->mHardwareBuffer, nullptr, 0);
                                } else {
                                    fn_80025EC8(s->mBuffer, s->mFilled * 2, (s->mSamples - s->mFilled) * 2, s->mHardwareBuffer,
                                                nullptr, 0);
                                }
                            }
                            s->mFilled = next;
                        }
                        break;
                    }
                    case Stream::kAdpcm: {
                        u32 got;
                        const u32 at = ADPCM_BYTES(s->mFilled);
                        if ((got = s->mCallback(reinterpret_cast<u8*>(s->mBuffer) + at, now - s->mFilled, nullptr, 0, s->mUser)) &&
                            s->mState == Stream::kPlaying) {
                            next = (s->mFilled + got) % s->mSamples;
                            if (!(s->mFlags & kStreamManual)) {
                                if (next != 0) {
                                    fn_80025EC8(s->mBuffer, at, ADPCM_BYTES_UP(next) - at, s->mHardwareBuffer, nullptr, 0);
                                } else {
                                    fn_80025EC8(s->mBuffer, at, s->mBytes - at, s->mHardwareBuffer, nullptr, 0);
                                }
                            }
                            s->mFilled = next;
                        }
                        break;
                    }
                    }
                } else if (now == 0) {
                    switch (s->mType) {
                    case Stream::kPcm16: {
                        u32 got;
                        if ((got = s->mCallback(s->mBuffer + s->mFilled, s->mSamples - s->mFilled, nullptr, 0, s->mUser)) &&
                            s->mState == Stream::kPlaying) {
                            next = (s->mFilled + got) % s->mSamples;
                            if (!(s->mFlags & kStreamManual)) {
                                if (next == 0) {
                                    fn_80025EC8(s->mBuffer, s->mFilled * 2, s->mBytes - s->mFilled * 2, s->mHardwareBuffer, nullptr, 0);
                                } else {
                                    fn_80025EC8(s->mBuffer, s->mFilled * 2, (next - s->mFilled) * 2, s->mHardwareBuffer, nullptr, 0);
                                }
                            }
                            s->mFilled = next;
                        }
                        break;
                    }
                    case Stream::kAdpcm: {
                        u32 got;
                        const u32 at = ADPCM_BYTES(s->mFilled);
                        if ((got = s->mCallback(reinterpret_cast<u8*>(s->mBuffer) + at, s->mSamples - s->mFilled, nullptr, 0,
                                                s->mUser)) &&
                            s->mState == Stream::kPlaying) {
                            next = (s->mFilled + got) % s->mSamples;
                            if (!(s->mFlags & kStreamManual)) {
                                if (next == 0) {
                                    fn_80025EC8(s->mBuffer, at, s->mBytes - at, s->mHardwareBuffer, nullptr, 0);
                                } else {
                                    fn_80025EC8(s->mBuffer, at, ADPCM_BYTES_UP(next) - at, s->mHardwareBuffer, nullptr, 0);
                                }
                            }
                            s->mFilled = next;
                        }
                        break;
                    }
                    }
                } else {
                    switch (s->mType) {
                    case Stream::kPcm16: {
                        u32 got;
                        if ((got = s->mCallback(s->mBuffer + s->mFilled, s->mSamples - s->mFilled, s->mBuffer, now, s->mUser)) &&
                            s->mState == Stream::kPlaying) {
                            next = (s->mFilled + got) % s->mSamples;
                            if (!(s->mFlags & kStreamManual)) {
                                if (got > s->mSamples - s->mFilled) {
                                    fn_80025EC8(s->mBuffer, s->mFilled * 2, s->mBytes - s->mFilled * 2, s->mHardwareBuffer, nullptr, 0);
                                    fn_80025EC8(s->mBuffer, 0, next * 2, s->mHardwareBuffer, nullptr, 0);
                                } else if (next == 0) {
                                    fn_80025EC8(s->mBuffer, s->mFilled * 2, s->mBytes - s->mFilled * 2, s->mHardwareBuffer, nullptr, 0);
                                } else {
                                    fn_80025EC8(s->mBuffer, s->mFilled * 2, (next - s->mFilled) * 2, s->mHardwareBuffer, nullptr, 0);
                                }
                            }
                            s->mFilled = next;
                        }
                        break;
                    }
                    case Stream::kAdpcm: {
                        u32 got;
                        const u32 at = ADPCM_BYTES(s->mFilled);
                        if ((got = s->mCallback(reinterpret_cast<u8*>(s->mBuffer) + at, s->mSamples - s->mFilled, s->mBuffer, now,
                                                s->mUser)) &&
                            s->mState == Stream::kPlaying) {
                            next = (s->mFilled + got) % s->mSamples;
                            if (!(s->mFlags & kStreamManual)) {
                                if (got > s->mSamples - s->mFilled) {
                                    fn_80025EC8(s->mBuffer, at, s->mBytes - at, s->mHardwareBuffer, nullptr, 0);
                                    fn_80025EC8(s->mBuffer, 0, ADPCM_BYTES(next), s->mHardwareBuffer, nullptr, 0);
                                } else if (next == 0) {
                                    fn_80025EC8(s->mBuffer, at, s->mBytes - at, s->mHardwareBuffer, nullptr, 0);
                                } else {
                                    fn_80025EC8(s->mBuffer, at, ADPCM_BYTES_UP(next) - at, s->mHardwareBuffer, nullptr, 0);
                                }
                            }
                            s->mFilled = next;
                        }
                        break;
                    }
                    }
                }
                // The first byte through the uncached addresses: the game may have written it just now.
                if (s->mState == Stream::kPlaying && !(s->mFlags & kStreamManual) && s->mType == Stream::kAdpcm) {
                    fn_80025888(s->mVoice, *reinterpret_cast<u32*>(u32(s->mBuffer) + 0x40000000) >> 24);
                }
            }
            break;
        }
        }
    }
}

void fn_80012D04() {}

void StreamKill(u32 number) {
    Stream* const s = &sStreams[number];
    switch (s->mState) {
    case Stream::kStarting:
    case Stream::kPlaying:
        if (s->mState == Stream::kPlaying) SynthVoiceUnlock(s->mVoice);
        s->mState = Stream::kStopped;
        s->mCallback(nullptr, 0, nullptr, 0, s->mUser);
        break;
    }
}

u32 StreamFind(u32 stream) {
    for (u32 i = 0; i < kMostStreams; i++) {
        if (sStreams[i].mState != Stream::kFree && stream == sStreams[i].mId) return i;
    }
    return 0xFFFFFFFF;
}

u32 sndStreamCallbackFrq(u32 milliseconds) {
    s32 period;
    if ((period = (milliseconds * 2 + 5) / 10 - 1) < 0) period = 0;
    sStreamPeriod = period;
    return (sStreamPeriod + 1) * 5;
}

void sndStreamARAMUpdate(u32 stream, u32 offset1, u32 length1, u32 offset2, u32 length2) {
    fn_80026DD8();
    const u32 i = StreamFind(stream);
    if (i != 0xFFFFFFFFUL) {
        switch (sStreams[i].mType) {
        case Stream::kPcm16:
            offset1 *= 2;
            length1 *= 2;
            offset2 *= 2;
            length2 *= 2;
            break;
        case Stream::kAdpcm:
            offset1 = ADPCM_BYTES(offset1);
            length1 = ADPCM_BYTES_UP(length1);
            offset2 = ADPCM_BYTES(offset2);
            length2 = ADPCM_BYTES_UP(length2);
            break;
        }
        if (length1 != 0) fn_80025EC8(sStreams[i].mBuffer, offset1, length1, sStreams[i].mHardwareBuffer, nullptr, 0);
        if (length2 != 0) fn_80025EC8(sStreams[i].mBuffer, offset2, length2, sStreams[i].mHardwareBuffer, nullptr, 0);
        if (sStreams[i].mType == Stream::kAdpcm) {
            fn_80025888(sStreams[i].mVoice, *reinterpret_cast<u32*>(u32(sStreams[i].mBuffer) + 0x40000000) >> 24);
        }
    }
    fn_80026DA0();
}

static u32 StreamNewId() {
    u32 id, i;
    do {
        id = sStreamNextId++;
        if (id == kNoStream) id = sStreamNextId++;
        for (i = 0; i < kMostStreams; i++) {
            if (sStreams[i].mState != Stream::kFree && id == sStreams[i].mId) break;
        }
    } while (i != kMostStreams);
    return id;
}

u32 sndStreamAllocEx(u8 priority, void* buffer, u32 samples, u32 rate, u8 volume, u8 pan, u8 span, u8 auxA, u8 auxB,
                     u8 studio, u32 flags, SoundStreamCallback callback, void* user, SoundAdpcm* adpcm) {
    u32 id;
    fn_80026DD8();
    u32 i;
    for (i = 0; i < kMostStreams; i++) {
        if (sStreams[i].mState == Stream::kFree) break;
    }
    if (i != kMostStreams) {
        id = StreamNewId();
        sStreams[i].mId = id;
        sStreams[i].mFlags = flags;
        const u32 bytes = sndStreamAllocLength(samples, flags);
        sStreams[i].mBuffer = static_cast<s16*>(buffer);
        sStreams[i].mSamples = samples;
        sStreams[i].mBytes = bytes;
        sStreams[i].mCallback = callback;
        sStreams[i].mVoice = 0xFFFFFFFF;
        if (flags & kStreamAdpcm) {
            if (adpcm) {
                for (int k = 0; k < 8; k++) {
                    sStreams[i].mCoefs[k][0] = adpcm->mCoefs[k][0];
                    sStreams[i].mCoefs[k][1] = adpcm->mCoefs[k][1];
                }
                sStreams[i].mCoefCount = 8;
            }
            sStreams[i].mType = Stream::kAdpcm;
        } else {
            sStreams[i].mType = Stream::kPcm16;
        }
        sStreams[i].mRate = rate;
        sStreams[i].mStudio = studio;
        sStreams[i].mPriority = priority;
        if (gSynthMono) {
            pan = 64;
            span = 0;
        } else if (!gSynthSurround) {
            span = 0;
        }
        sStreams[i].mVolume = volume;
        sStreams[i].mPan = pan;
        sStreams[i].mSpan = span;
        sStreams[i].mAuxA = auxA;
        sStreams[i].mAuxB = auxB;
        sStreams[i].mUser = user;
        sStreams[i].mSecond = kNoStream;
        sStreams[i].mState = Stream::kStopped;
        if ((sStreams[i].mHardwareBuffer = fn_80025F50(bytes)) != 0xFF) {
            if (!(flags & kStreamStopped)) {
                if (!sndStreamActivate(id)) id = kNoStream;
            }
        } else {
            id = kNoStream;
        }
        if (id == kNoStream) sStreams[i].mState = Stream::kFree;
    } else {
        id = kNoStream;
    }
    fn_80026DA0();
    return id;
}

u32 sndStreamAllocLength(u32 samples, u32 flags) {
    if (flags & kStreamAdpcm) return (ADPCM_BYTES_UP(samples) + 31) & ~31;
    return (samples * 2 + 31) & ~31;
}

#pragma auto_inline off
void sndStreamADPCMParameter(u32 stream, const SoundAdpcm* adpcm) {
    fn_80026DD8();
    const u32 i = StreamFind(stream);
    if (i != 0xFFFFFFFFUL) {
        for (int k = 0; k < 8; k++) {
            sStreams[i].mCoefs[k][0] = adpcm->mCoefs[k][0];
            sStreams[i].mCoefs[k][1] = adpcm->mCoefs[k][1];
        }
        sStreams[i].mCoefCount = 8;
        if (sStreams[i].mSecond != kNoStream) sndStreamADPCMParameter(sStreams[i].mSecond, adpcm);
    }
    fn_80026DA0();
}

void sndStreamMixParameterEx(u32 stream, u8 volume, u8 pan, u8 span, u8 auxA, u8 auxB) {
    fn_80026DD8();
    const u32 i = StreamFind(stream);
    if (i != 0xFFFFFFFFUL) {
        sStreams[i].mVolume = volume;
        sStreams[i].mPan = pan;
        sStreams[i].mSpan = span;
        sStreams[i].mAuxA = auxA;
        sStreams[i].mAuxB = auxB;
        if (sStreams[i].mState == Stream::kPlaying) {
            fn_80025A2C(sStreams[i].mVoice, 0, volume * 0.007874016f, pan << 16, span << 16, auxA * 0.007874016f, auxB * 0.007874016f);
        }
        if (sStreams[i].mSecond != kNoStream) sndStreamMixParameterEx(sStreams[i].mSecond, volume, pan, span, auxA, auxB);
    }
    fn_80026DA0();
}

#pragma auto_inline on
void sndStreamFrq(u32 stream, u32 rate) {
    fn_80026DD8();
    const u32 i = StreamFind(stream);
    if (i != 0xFFFFFFFFUL) {
        sStreams[i].mRate = rate;
        if (sStreams[i].mState == Stream::kPlaying) {
            const u16 pitch = u16(4096.0f * f32(rate) / f32(gSynthInfo.mMixFrequency));
            fn_80025900(sStreams[i].mVoice, pitch);
        }
        if (sStreams[i].mSecond != kNoStream) sndStreamFrq(sStreams[i].mSecond, rate);
    }
    fn_80026DA0();
}

void sndStreamFree(u32 stream) {
    fn_80026DD8();
    const u32 i = StreamFind(stream);
    if (i != 0xFFFFFFFFUL) {
        sndStreamDeactivate(stream);
        fn_80025F70(sStreams[i].mHardwareBuffer);
        if (sStreams[i].mSecond != kNoStream) sndStreamFree(sStreams[i].mSecond);
        sStreams[i].mState = Stream::kFree;
    }
    fn_80026DA0();
}

u32 sndStreamActivate(u32 stream) {
    u32 plays = 0;
    fn_80026DD8();
    const u32 i = StreamFind(stream);
    if (i != 0xFFFFFFFFUL) {
        if (sStreams[i].mState == Stream::kStopped) {
            if ((sStreams[i].mVoice = SynthVoiceLock(sStreams[i].mPriority)) == 0xFFFFFFFFUL) {
                fn_80026DA0();
                return 0;
            }
            sStreams[i].mFilled = 0;
            sStreams[i].mState = Stream::kStarting;
        }
        if (sStreams[i].mSecond != kNoStream) {
            plays = sndStreamActivate(sStreams[i].mSecond);
        } else {
            plays = 1;
        }
    }
    fn_80026DA0();
    return plays;
}

void sndStreamDeactivate(u32 stream) {
    fn_80026DD8();
    const u32 i = StreamFind(stream);
    if (i != 0xFFFFFFFFUL) {
        if (sStreams[i].mState == Stream::kStarting || sStreams[i].mState == Stream::kPlaying) {
            if (sStreams[i].mState == Stream::kPlaying) SynthVoiceUnlock(sStreams[i].mVoice);
            sStreams[i].mState = Stream::kStopped;
        }
        if (sStreams[i].mSecond != kNoStream) sndStreamDeactivate(sStreams[i].mSecond);
    }
    fn_80026DA0();
}
