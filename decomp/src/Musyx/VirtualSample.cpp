#include "Musyx/VirtualSample.hpp"

#include "Musyx/DspCtrl.hpp"
#include "Musyx/Hardware.hpp"
#include "Musyx/Synth.hpp"

VirtualSamples gVirtualSamples;

enum { kPacketSamples = 14, kPacketBytes = 8 };         // of ADPCM

static inline u32 WholePackets(u32 samples) { return samples / kPacketSamples * kPacketSamples; }

void VirtualSamplesInit() {
    gVirtualSamples.mCount = 0;
    for (u32 i = 0; i < VirtualSamples::kMost; i++) gVirtualSamples.mOfVoice[i] = VirtualSamples::kNone;
    gVirtualSamples.mNextInstance = 0;
    gVirtualSamples.mCallback = nullptr;
}

static inline void Free(u8 i) {
    gVirtualSamples.mBuffers[i].mState = VirtualBuffer::kFree;
    gVirtualSamples.mOfVoice[gVirtualSamples.mBuffers[i].mVoice] = VirtualSamples::kNone;
}

static inline u8 Take() {
    for (u8 i = 0; i < gVirtualSamples.mCount; i++) {
        if (gVirtualSamples.mBuffers[i].mState == VirtualBuffer::kFree) {
            gVirtualSamples.mBuffers[i].mState = VirtualBuffer::kPlays;
            gVirtualSamples.mBuffers[i].mLast = 0;
            return i;
        }
    }
    return VirtualSamples::kNone;
}

static inline u16 NewInstance() {
    u16 instance;
    u8 i;
    do {
        instance = gVirtualSamples.mNextInstance++;
        for (i = 0; i < gVirtualSamples.mCount; i++) {
            if (gVirtualSamples.mBuffers[i].mState != VirtualBuffer::kFree &&
                gVirtualSamples.mBuffers[i].mInfo.mInstance == instance) break;
        }
    } while (i != gVirtualSamples.mCount);
    return instance;
}

u32 VirtualSampleStart(u8 voice) {
    for (u8 i = 0; i < gVirtualSamples.mCount; i++) {
        if (gVirtualSamples.mBuffers[i].mState != VirtualBuffer::kFree &&
            gVirtualSamples.mBuffers[i].mVoice == voice) Free(i);
    }
    const u8 buffer = gVirtualSamples.mOfVoice[voice] = Take();
    if (buffer != VirtualSamples::kNone) {
        // the number of ours, not mBuffer: the same as long as all buffers were made at once
        const u32 address = fn_8002688C(gVirtualSamples.mOfVoice[voice], nullptr);
        fn_8002582C(voice, address, gVirtualSamples.mSamples);
        gVirtualSamples.mBuffers[buffer].mInfo.mSample = fn_80025874(voice);
        gVirtualSamples.mBuffers[buffer].mInfo.mInstance = NewInstance();
        gVirtualSamples.mBuffers[buffer].mFormat = fn_80025860(voice);
        gVirtualSamples.mBuffers[buffer].mVoice = voice;
        if (gVirtualSamples.mCallback) {
            gVirtualSamples.mCallback(kVirtualSampleNew, &gVirtualSamples.mBuffers[buffer].mInfo);
            return gVirtualSamples.mBuffers[buffer].mInfo.mInstance << 8 | voice;
        }
        fn_8002582C(voice, 0, 0);
    } else {
        fn_8002582C(voice, 0, 0);
    }
    return 0xFFFFFFFF;
}

void VirtualSampleStop(u32 sample) {
    if (sample == 0xFFFFFFFF) return;
    const u8 buffer = gVirtualSamples.mOfVoice[u8(sample)];
    if (buffer == VirtualSamples::kNone) return;
    if (gVirtualSamples.mBuffers[buffer].mInfo.mInstance != u16(sample >> 8)) return;
    if (gVirtualSamples.mCallback) {
        gVirtualSamples.mCallback(kVirtualSampleStopped, &gVirtualSamples.mBuffers[buffer].mInfo);
    }
    Free(buffer);
}

static inline u32 Next(const VirtualBuffer* buffer, u32 got) { return (buffer->mLast + got) % gVirtualSamples.mSamples; }

// Asks the game to fill what has been played since the last time, up to the sample at.
void VirtualBufferUpdate(VirtualBuffer* buffer, u32 at) {
    u32 got;
    if (buffer->mLast == at) return;
    if (buffer->mLast < at) {
        switch (buffer->mFormat) {
        case SampleInfo::kAdpcmVirtual:
            buffer->mInfo.mOffset1 = buffer->mLast / kPacketSamples * kPacketBytes;
            buffer->mInfo.mLength1 = at - buffer->mLast;
            buffer->mInfo.mOffset2 = 0;
            buffer->mInfo.mLength2 = 0;
            if ((got = gVirtualSamples.mCallback(kVirtualSampleUpdate, &buffer->mInfo)) != 0) {
                buffer->mLast = Next(buffer, got);
            }
            break;
        }
    } else if (at == 0) {
        switch (buffer->mFormat) {
        case SampleInfo::kAdpcmVirtual:
            buffer->mInfo.mOffset1 = buffer->mLast / kPacketSamples * kPacketBytes;
            buffer->mInfo.mLength1 = gVirtualSamples.mSamples - buffer->mLast;
            buffer->mInfo.mOffset2 = 0;
            buffer->mInfo.mLength2 = 0;
            if ((got = gVirtualSamples.mCallback(kVirtualSampleUpdate, &buffer->mInfo)) != 0) {
                buffer->mLast = Next(buffer, got);
            }
            break;
        }
    } else {
        switch (buffer->mFormat) {
        case SampleInfo::kAdpcmVirtual:
            buffer->mInfo.mOffset1 = buffer->mLast / kPacketSamples * kPacketBytes;
            buffer->mInfo.mLength1 = gVirtualSamples.mSamples - buffer->mLast;
            buffer->mInfo.mOffset2 = 0;
            buffer->mInfo.mLength2 = at;
            if ((got = gVirtualSamples.mCallback(kVirtualSampleUpdate, &buffer->mInfo)) != 0) {
                buffer->mLast = Next(buffer, got);
            }
            break;
        }
    }
}

static inline void End(VirtualBuffer* buffer) {
    buffer->mState = VirtualBuffer::kFree;
    gVirtualSamples.mOfVoice[buffer->mVoice] = VirtualSamples::kNone;
}

void VirtualSamplesUpdate() {
    if (!gVirtualSamples.mCallback) return;
    for (u32 i = 0; i < VirtualSamples::kMost; i++) {
        if (gVirtualSamples.mOfVoice[i] != VirtualSamples::kNone && fn_8002584C(i)) {
            u32 now;
            VirtualBuffer* const buffer = &gVirtualSamples.mBuffers[gVirtualSamples.mOfVoice[i]];
            u32 at;
            now = fn_80025E24(i);
            if (buffer->mFormat == SampleInfo::kAdpcmVirtual) {
                at = WholePackets(now);
            } else {
                at = now;
            }
            switch (buffer->mState) {
            case VirtualBuffer::kPlays:
                VirtualBufferUpdate(buffer, at);
                break;
            case VirtualBuffer::kEnds:
                if (u32(buffer->mInfo.mInstance << 8 | buffer->mVoice) == fn_80026194(buffer->mVoice)) {
                    VirtualBufferUpdate(buffer, at);
                    if (now >= buffer->mLastEnd) {
                        buffer->mLeft -= now - buffer->mLastEnd;
                    } else {
                        buffer->mLeft -= gVirtualSamples.mSamples - (buffer->mLastEnd - now);
                    }
                    buffer->mLastEnd = now;
                    // as many as the next 5 milliseconds take
                    if ((gSynthVoice[buffer->mVoice].mPitch * 160 + 0xFFF) / 0x1000 > buffer->mLeft) {
                        if (!fn_800261BC(buffer->mVoice)) fn_80025654(buffer->mVoice);
                        End(buffer);
                    }
                } else {
                    End(buffer);
                }
                break;
            }
        }
    }
}

bool sndVirtualSampleAllocateBuffers(u8 count, u32 samples, u32 flags) {
    fn_80026DD8();
    gVirtualSamples.mCount = count;
    s32 i;
    const u32 bytes = sndStreamAllocLength(samples, 1);
    gVirtualSamples.mSamples = bytes / kPacketBytes * kPacketSamples;
    for (i = 0; i < gVirtualSamples.mCount; i++) {
        if ((gVirtualSamples.mBuffers[i].mBuffer = fn_80026780(bytes)) == 0xFF) {
            for (i--; i > 0; i--) fn_800268C4(gVirtualSamples.mBuffers[i].mBuffer);     // all but the first
            fn_80026DA0();
            return false;
        }
        gVirtualSamples.mBuffers[i].mState = VirtualBuffer::kFree;
        gVirtualSamples.mOfVoice[gVirtualSamples.mBuffers[i].mVoice] = VirtualSamples::kNone;
    }
    fn_80026DA0();
    return true;
}

void sndVirtualSampleSetCallback(VirtualSampleCallback callback) { gVirtualSamples.mCallback = callback; }

void VirtualBufferCopied(u32 user) {
    if (gVirtualSamples.mCallback) {
        gVirtualSamples.mCallback(kVirtualSampleReleased, &reinterpret_cast<VirtualBuffer*>(user)->mInfo);
    }
}

void sndVirtualSampleARAMUpdate(u16 instance, void* data, u32 offset1, u32 length1, u32 offset2, u32 length2) {
    fn_80026DD8();
    for (u8 i = 0; i < gVirtualSamples.mCount; i++) {
        if (gVirtualSamples.mBuffers[i].mState != VirtualBuffer::kFree &&
            gVirtualSamples.mBuffers[i].mInfo.mInstance == instance) {
            switch (gVirtualSamples.mBuffers[i].mFormat) {
            case SampleInfo::kAdpcmVirtual:
                offset1 = offset1 / kPacketSamples * kPacketBytes;
                length1 = (length1 + (kPacketSamples - 1)) / kPacketSamples * kPacketBytes;
                offset2 = offset2 / kPacketSamples * kPacketBytes;
                length2 = (length2 + (kPacketSamples - 1)) / kPacketSamples * kPacketBytes;
                break;
            }
            if (length1) {
                fn_80025EC8(data, offset1, length1, gVirtualSamples.mBuffers[i].mBuffer, VirtualBufferCopied,
                            u32(&gVirtualSamples.mBuffers[i]));
            }
            if (length2) {
                fn_80025EC8(data, offset2, length2, gVirtualSamples.mBuffers[i].mBuffer, VirtualBufferCopied,
                            u32(&gVirtualSamples.mBuffers[i]));
            }
            if (gVirtualSamples.mBuffers[i].mFormat == SampleInfo::kAdpcmVirtual) {
                // the first byte of the first packet, past the cache
                fn_80025888(gVirtualSamples.mBuffers[i].mVoice,
                            *reinterpret_cast<u32*>(static_cast<u8*>(data) + 0x40000000) >> 24);
            }
            break;
        }
    }
    fn_80026DA0();
}

void sndVirtualSampleEndPlayback(u16 instance) {
    fn_80026DD8();
    for (u8 i = 0; i < gVirtualSamples.mCount; i++) {
        if (gVirtualSamples.mBuffers[i].mState != VirtualBuffer::kFree &&
            gVirtualSamples.mBuffers[i].mInfo.mInstance == instance) {
            VirtualBuffer* buffer = &gVirtualSamples.mBuffers[i];
            const u32 at = fn_80025E24(i);          // the buffer's number, not the voice's: the game's own mistake
            if (buffer->mLast < at) {
                buffer->mLeft = gVirtualSamples.mSamples - (at - buffer->mLast);
            } else {
                buffer->mLeft = buffer->mLast - at;
            }
            buffer->mLastEnd = at;
            buffer->mState = VirtualBuffer::kEnds;
            break;
        }
    }
    fn_80026DA0();
}
