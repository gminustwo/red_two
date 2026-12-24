#include "Game/SampleStream.hpp"

#include "Game/SoundGroups.hpp"
#include "Sdk/DVD.hpp"
#include "Sdk/OS.hpp"
#include "System/Heap.hpp"


SampleStream gSampleStreams[SampleStream::kMost];

#define ROUND_UP(size) (((size) + 31) & ~31)

static inline void Clear(void* data, u32 size) {
    DCZeroRange(data, size);
    DCFlushRange(data, size);
}

static inline void Copy(SampleStream* stream, u8 half) {
    stream->mCopied = true;
    if (half == 0)
        sndVirtualSampleARAMUpdate(stream->mInstance, stream->mBuffer, 0, SampleStream::kHalfSamples, 0, 0);
    else
        sndVirtualSampleARAMUpdate(stream->mInstance, stream->mBuffer, SampleStream::kHalfSamples, SampleStream::kHalfSamples,
                                   0, 0);
}

static inline void Close(SampleStream* stream) {
    fn_80038ED8(&stream->mFile);
    if (!stream->mCopied)
        stream->mState = SampleStream::kFree;
    else
        stream->mState = SampleStream::kOver;
}

static inline void End(SampleStream* stream) {
    if (!stream->mEnded) {
        sndVirtualSampleEndPlayback(stream->mInstance);
        stream->mEnded = true;
    }
    if (!stream->mReading) {
        fn_80038ED8(&stream->mFile);
        if (!stream->mCopied)
            stream->mState = SampleStream::kFree;
        else
            stream->mState = SampleStream::kOver;
    }
}

// The disc didn't deliver: silence for the last half; the sound ends.
static inline void Silence(SampleStream* stream) {
    if (stream->mHalf == 1) {
        DCZeroRange(stream->mBuffer, SampleStream::kHalfBytes);
        DCFlushRange(stream->mBuffer, SampleStream::kHalfBytes);
    } else {
        DCZeroRange(stream->mBuffer + SampleStream::kHalfBytes, SampleStream::kHalfBytes);
        DCFlushRange(stream->mBuffer + SampleStream::kHalfBytes, SampleStream::kHalfBytes);
    }
    Copy(stream, stream->mHalf ^ 1);
}

void SampleStreamRead(s32, DVDFileInfo* file) {
    u32 i;
    for (i = 0; i < SampleStream::kMost; i++)
        if (&gSampleStreams[i].mFile == file) break;
    if (i != SampleStream::kMost) {
        SampleStream* stream;
        if ((stream = &gSampleStreams[i])->mState != SampleStream::kFree && u16(file->mUserData) == stream->mInstance) {
            stream->mReading = false;
            if (stream->mEnded) {
                Close(stream);
            } else if (fn_8003AF74(file) == 0) {
                Copy(stream, stream->mHalf ^ 1);
            } else {
                Silence(stream);
                End(stream);
            }
        }
    }
}

static inline SampleStream* Take(u16 instance) {
    for (u32 i = 0; i < SampleStream::kMost; i++) {
        if (gSampleStreams[i].mState == SampleStream::kFree) {
            gSampleStreams[i].mState = SampleStream::kPlays;
            gSampleStreams[i].mInstance = instance;
            return &gSampleStreams[i];
        }
    }
    return nullptr;
}

static inline SampleStream* Find(u16 instance) {
    for (u32 i = 0; i < SampleStream::kMost; i++)
        if (gSampleStreams[i].mState != SampleStream::kFree && gSampleStreams[i].mInstance == instance)
            return &gSampleStreams[i];
    return nullptr;
}

u32 SampleStreamCallback(u8 reason, const VirtualSampleInfo* info) {
    SampleStream* stream;
    switch (reason) {
    case kVirtualSampleNew: {
        SampleStream* const stream = Take(info->mInstance);
        const SoundStreamFile* const file = SoundFindStream(info->mSample);
        stream->mOffset = file->mStream->mOffset;
        stream->mLength = file->mStream->mLength;
        u32 size;
        if (stream->mLength < SampleStream::kHalfBytes) {
            u8* const buffer = stream->mBuffer;
            size = ROUND_UP(stream->mLength);
            // The game's own mistake: the rest is behind what will be read, not in front.
            Clear(buffer, SampleStream::kHalfBytes - size);
        } else {
            size = SampleStream::kHalfBytes;
        }
        stream->mRead = size;
        stream->mHalf = 1;
        stream->mReading = true;
        stream->mCopied = false;
        stream->mEnded = false;
        stream->mFirst = true;
        fn_80038E10(file->mFile, &stream->mFile);
        stream->mFile.mUserData = stream->mInstance;
        DVDReadAsyncPrio(&stream->mFile, stream->mBuffer, size, stream->mOffset, SampleStreamRead, 2);
        break;
    }
    case kVirtualSampleStopped: {
        stream = Find(info->mInstance);
        if (stream && stream->mState == SampleStream::kPlays) {
            stream->mEnded = true;
            if (!stream->mReading) Close(stream);
        }
        break;
    }
    case kVirtualSampleUpdate: {
        stream = Find(info->mInstance);
        if (stream && stream->mState == SampleStream::kPlays) {
            if (stream->mFirst || info->mLength1 + info->mLength2 >= SampleStream::kHalfSamples) {
                if (!stream->mReading) {
                    u8* const buffer = stream->mHalf == 1 ? stream->mBuffer + SampleStream::kHalfBytes : stream->mBuffer;
                    u32 size = SampleStream::kHalfBytes;
                    if (stream->mRead + SampleStream::kHalfBytes > stream->mLength) {
                        if (stream->mRead < stream->mLength)
                            size = ROUND_UP(stream->mLength - stream->mRead);
                        else
                            size = 0;
                        Clear(buffer + size, SampleStream::kHalfBytes - size);
                    }
                    if (size) {
                        stream->mReading = true;
                        DVDReadAsyncPrio(&stream->mFile, buffer, size, stream->mOffset + stream->mRead, SampleStreamRead, 2);
                    } else {
                        Copy(stream, stream->mHalf);
                        if (!stream->mEnded) End(stream);
                    }
                    stream->mRead += SampleStream::kHalfBytes;
                    stream->mHalf ^= 1;
                    if (stream->mFirst) {
                        stream->mFirst = false;
                        break;
                    }
                    return SampleStream::kHalfSamples;
                } else {
                    Silence(stream);
                    End(stream);
                }
            }
        }
        break;
    }
    case kVirtualSampleReleased: {
        stream = Find(info->mInstance);
        if (stream) {
            stream->mCopied = false;
            if (stream->mEnded && !stream->mReading) stream->mState = SampleStream::kFree;
        }
        break;
    }
    }
    return 0;
}

bool SampleStreamInit() {
    if (sndVirtualSampleAllocateBuffers(SampleStream::kMost, 2 * SampleStream::kHalfSamples, 0)) {
        for (u32 i = 0; i < SampleStream::kMost; i++) {
            gSampleStreams[i].mState = SampleStream::kFree;
            gSampleStreams[i].mBuffer = static_cast<u8*>(HeapAlloc(2 * SampleStream::kHalfBytes, 0));
            if (!gSampleStreams[i].mBuffer) return false;
            DCInvalidateRange(u32(gSampleStreams[i].mBuffer), 2 * SampleStream::kHalfBytes);
        }
        sndVirtualSampleSetCallback(SampleStreamCallback);
        return true;
    }
    return false;
}
