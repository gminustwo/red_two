#include "Game/Voice.hpp"

#include "Game/AudioFade.hpp"
#include "Game/Game.hpp"
#include "Game/Loading.hpp"
#include "Game/ObjectRegistry.hpp"
#include "Game/Overlay.hpp"
#include "Game/Packages.hpp"
#include "Game/Progress.hpp"
#include "Game/SoundGroups.hpp"
#include "Game/Sounds.hpp"
#include "Musyx/Sound.hpp"
#include "Sdk/DVD.hpp"
#include "Sdk/OS.hpp"
#include "System/Heap.hpp"
#include "System/Memory.hpp"
#include "System/VM.hpp"

VoiceManager gVoices;
VoiceQueue gVoiceQueue;

extern const char* gVoiceFileName;

static inline void Lock(VoiceManager* voices) {
    if (voices->mLocks++ == 0) voices->mInterrupts = OSDisableInterrupts();
}

static inline void Unlock(VoiceManager* voices) {
    if (voices->mLocks && --voices->mLocks == 0) OSRestoreInterrupts(voices->mInterrupts);
}

static inline void SetVolume(VoiceStream* stream) {
    sndStreamMixParameterEx(stream->mSound, u8(stream->mVolume * VolumeOfVoices()), stream->mPan, 0, 0, 0);
}

// The disc couldn't keep up or failed: plays silence and gives the stream up.
static inline void GiveUp(VoiceStream* stream) {
    if (stream->mSecondHalf) {
        DCZeroRange(stream->mBuffer, stream->mBufferSize / 2);
        DCFlushRange(stream->mBuffer, stream->mBufferSize / 2);
    } else {
        DCZeroRange(stream->mBuffer + stream->mBufferSize / 2, stream->mBufferSize / 2);
        DCFlushRange(stream->mBuffer + stream->mBufferSize / 2, stream->mBufferSize / 2);
    }
    sndStreamARAMUpdate(stream->mSound, stream->mSecondHalf ? 0 : stream->mSamples / 2, stream->mSamples / 2, 0, 0);
    if (stream->mState == VoiceStream::kPlaying) sndStreamDeactivate(stream->mSound);
    stream->mState = VoiceStream::kFree;
}

static inline bool IsPlaying(VoiceManager* voices, u32 id) {
    bool playing = false;
    Lock(voices);
    const u32 index = VoiceFind(voices, id);
    if (index != ~0u) playing = voices->mStreams[index].mState != VoiceStream::kFree;
    Unlock(voices);
    return playing;
}

// Takes a free stream; returns its new id, or -1.
static inline s32 TakeStream(VoiceManager* voices, VoiceStream** stream) {
    for (int i = 0; i < VoiceManager::kNumStreams; i++) {
        if (voices->mStreams[i].mState == VoiceStream::kFree) {
            u32 id, user;
            do {
                id = voices->mNextId++;
                if (id == ~0u) id = voices->mNextId++;
                for (user = 0; user < VoiceManager::kNumStreams; user++)
                    if (voices->mStreams[user].mState != VoiceStream::kFree && voices->mStreams[user].mId == id) break;
            } while (user != VoiceManager::kNumStreams);
            voices->mStreams[i].mState = VoiceStream::kTaken;
            voices->mStreams[i].mId = id;
            *stream = &voices->mStreams[i];
            return id;
        }
    }
    return ~0u;
}

static inline bool AnyPlaying(VoiceManager* voices) {
    Lock(voices);
    for (int i = 0; i < VoiceManager::kNumStreams; i++) {
        if (voices->mStreams[i].mState != VoiceStream::kFree) {
            Unlock(voices);
            return true;
        }
    }
    Unlock(voices);
    return false;
}

static inline bool AnyPlaying(VoiceManager* voices, s32 category) {
    Lock(voices);
    for (int i = 0; i < VoiceManager::kNumStreams; i++) {
        if (voices->mStreams[i].mState != VoiceStream::kFree && voices->mStreams[i].mCategory == category) {
            Unlock(voices);
            return true;
        }
    }
    Unlock(voices);
    return false;
}

static inline void StopAll(VoiceManager* voices) {
    Lock(voices);
    for (u32 i = 0; i < VoiceManager::kNumStreams; i++) VoiceStreamStop(voices, &voices->mStreams[i]);
    Unlock(voices);
}

static inline void StopCategory(VoiceManager* voices, s32 category) {
    Lock(voices);
    for (u32 i = 0; i < VoiceManager::kNumStreams; i++)
        if (category == voices->mStreams[i].mCategory) VoiceStreamStop(voices, &voices->mStreams[i]);
    Unlock(voices);
}

u32 VoicePlay(VoiceManager* voices, u16 voice, u8 volume, u8 pan, s32 category) {
    Lock(voices);
    u32 id;
    VoiceStream* stream;
    if ((id = TakeStream(voices, &stream)) != ~0u) {
        switch (gVoiceDir->mTables[0][voice].mFormat) {
        case kVoiceFormat0:
            break;
        case kVoiceAdpcm: {
            stream->mVoice = voice;
            stream->mVolume = volume;
            stream->mPan = pan;
            stream->mCategory = category;
            stream->mTail = true;
            stream->mStopped = false;
            stream->mFreeWhenRead = false;
            stream->mReading = true;
            stream->mSecondHalf = true;
            stream->mBufferSize = VoiceStream::kBufferSize;
            stream->mSamples = stream->mBufferSize / 8 * 14;
            if (stream->mBufferSize > VoiceStream::kBufferSize) stream->mBufferSize = VoiceStream::kBufferSize;
            const u32 half = stream->mBufferSize / 2;
            stream->mRead = half;
            stream->mLength = gVoiceDir->mTables[0][voice].mLength;
            u32 size;
            if (stream->mLength < half) {
                size = stream->mLength;
                MemSet(stream->mBuffer + stream->mLength, 0, half - stream->mLength);
            } else {
                size = half;
            }
            stream->mState = VoiceStream::kLoading;
            Unlock(voices);

            if (stream->mOpen) fn_80038ED8(&stream->mFile);
            fn_80038E10(gVoiceFileName, &stream->mFile);
            stream->mOpen = true;
            stream->mFile.mUserData = stream->mId;
            DVDReadAsyncPrio(&stream->mFile, stream->mBuffer, size, gVoiceDir->mTables[0][voice].mOffset,
                             VoiceStreamRead, 2);
            return id;
        }
        case kVoiceFormat2:
            break;
        }
    }
    Unlock(voices);
    return id;
}

void VoiceStreamStop(VoiceManager*, VoiceStream* stream) {
    if (stream->mState == VoiceStream::kFree) return;
    switch (gVoiceDir->mTables[0][stream->mVoice].mFormat) {
    case kVoiceFormat0:
        break;
    case kVoiceAdpcm:
        if (stream->mStopped) break;
        if (stream->mState == VoiceStream::kLoading)
            stream->mFreeWhenRead = true;
        else
            sndStreamMixParameterEx(stream->mSound, 0, stream->mPan, 0, 0, 0);
        stream->mStopped = true;
        break;
    case kVoiceFormat2:
        break;
    }
}

bool VoiceStreamsBusy(VoiceManager* voices) { return AnyPlaying(voices); }

// Reads the next part of the line into the half that has been played.
void VoiceStreamFill(VoiceStream* stream) {
    u32 size, half;
    size = half = stream->mBufferSize / 2;
    u8* to = stream->mSecondHalf ? stream->mBuffer + half : stream->mBuffer;
    if (stream->mRead + size > stream->mLength) {
        if (stream->mLength > stream->mRead) {
            size = stream->mLength - stream->mRead;
            MemSet(to + size, 0, half - size);
        } else {
            MemSet(to, 0, half);
            sndStreamARAMUpdate(stream->mSound, stream->mSecondHalf ? stream->mSamples / 2 : 0, stream->mSamples / 2, 0, 0);
            size = 0;
        }
    }

    if (size) {
        DVDReadAsyncPrio(&stream->mFile, to, size, stream->mRead + gVoiceDir->mTables[0][stream->mVoice].mOffset,
                         VoiceStreamRead, 2);
        stream->mReading = true;
        stream->mRead += size;
    } else if (stream->mTail) {
        stream->mTail = false;
    } else {
        sndStreamDeactivate(stream->mSound);
        if (!stream->mReading)
            stream->mState = VoiceStream::kFree;
        else
            stream->mFreeWhenRead = true;
    }
    stream->mSecondHalf ^= 1;
}

// MusyX asks for more samples; returns how many it got.
u32 VoiceStreamPlayed(void* first, u32 firstLength, void* second, u32 secondLength, VoiceStream* stream) {
    SetVolume(stream);
    if (stream->mStopped || (!first && !second)) {
        sndStreamDeactivate(stream->mSound);
        if (!stream->mReading)
            stream->mState = VoiceStream::kFree;
        else
            stream->mFreeWhenRead = true;
        return 0;
    }
    if (firstLength + secondLength < stream->mSamples / 2) return 0;
    if (!stream->mReading) {
        VoiceStreamFill(stream);
        return stream->mSamples / 2;
    }
    GiveUp(stream);
    return 0;
}

// The disc has read a half.
void VoiceStreamRead(s32, DVDFileInfo* file) {
    // for any other file this looks at what follows the streams
    u32 index;
    for (index = 0; index < VoiceManager::kNumStreams; index++)
        if (&gVoices.mStreams[index].mFile == file) break;
    VoiceStream* stream = &gVoices.mStreams[index];
    if (stream->mState == VoiceStream::kFree) return;
    if (file->mUserData != stream->mId) return;

    // The game takes the state for the voice's index here. All lines on the disc have the same
    // format, so it never shows.
    switch (gVoiceDir->mTables[0][stream->mState].mFormat) {
    case kVoiceFormat0:
        break;
    case kVoiceAdpcm:
        stream->mReading = false;
        if (stream->mFreeWhenRead) {
            stream->mFreeWhenRead = false;
            stream->mState = VoiceStream::kFree;
            break;
        }
        if (fn_8003AF74(file) == 0) {
            switch (stream->mState) {
            case VoiceStream::kLoading:
                SetVolume(stream);
                sndStreamADPCMParameter(stream->mSound, &gVoiceDir->mTables[0][stream->mVoice].mAdpcm);
                sndStreamFrq(stream->mSound, gVoiceDir->mTables[0][stream->mVoice].mRate);
                sndStreamARAMUpdate(stream->mSound, 0, stream->mSamples / 2, 0, 0);
                if (u8(sndStreamActivate(stream->mSound))) {
                    stream->mState = VoiceStream::kPlaying;
                    VoiceStreamFill(stream);
                } else {
                    stream->mState = VoiceStream::kFree;
                }
                break;
            case VoiceStream::kPlaying:
                sndStreamARAMUpdate(stream->mSound, stream->mSecondHalf ? 0 : stream->mSamples / 2, stream->mSamples / 2, 0, 0);
                break;
            default:
                break;
            }
        } else {
            GiveUp(stream);
        }
        break;
    case kVoiceFormat2:
        break;
    }
}

static inline u32 AllocSound(VoiceStream* stream) {
    return sndStreamAllocEx(0xFF, stream->mBuffer, stream->mSamples, 16000, 0, 0x40, 0, 0, 0, 0, 0x30001,
                            SoundStreamCallback(VoiceStreamPlayed), stream, nullptr);
}

static inline void AllocStreams(VoiceManager* voices) {
    for (u32 i = 0; i < VoiceManager::kNumStreams; i++) {
        VoiceStream* stream = &voices->mStreams[i];
        stream->mState = VoiceStream::kFree;
        stream->mBuffer = (u8*)HeapAlloc(VoiceStream::kBufferSize, 0);
        stream->mBufferSize = VoiceStream::kBufferSize;
        stream->mSamples = stream->mBufferSize / 8 * 14;
        stream->mSound = AllocSound(stream);
        stream->mOpen = false;
    }
    voices->mNextId = 0;
    voices->mLocks = 0;
}

void VoiceDirLoaded(VoiceDir* dir, u32 size) {
    for (u32 i = 0; i < gVoiceDir->mCount; i++)
        gVoiceDir->mTables[i] = reinterpret_cast<VoiceEntry*>(u32(gVoiceDir->mTables[i]) + u32(gVoiceDir));

    AllocStreams(&gVoices);
    VMPageOutRange(dir, size);
}

void VoiceInit() { gVoiceDir = static_cast<VoiceDir*>(fn_7FD59D30("audio/voiceDir", 0, 0, 1, 8, reinterpret_cast<FileLoaded>(VoiceDirLoaded), 0)); }

static inline void StartNext(VoiceQueue* queue) {
    if (queue->mCurrent != ~0u) {
        if (IsPlaying(&gVoices, queue->mCurrent)) return;
        queue->mCurrent = ~0u;
        VolumeFadeForSpeech(1.0f, 1.0f, 0.5f);
    }
    if (queue->mFirst == queue->mEnd) return;
    queue->mCurrent = VoiceStart(queue->mRequests[queue->mFirst].mVoice, queue->mRequests[queue->mFirst].mPan,
                                 queue->mRequests[queue->mFirst].mCategory);
    queue->mFirst = (queue->mFirst + 1) % VoiceQueue::kSize;
    if (!gCommentary)
        VolumeFadeForSpeech(0.6f, 0.7f, 0.3f);
    else
        VolumeFadeForSpeech(0.4f, 0.4f, 0.3f);
}

void VoiceUpdate() {
    StartNext(&gVoiceQueue);
    StreamFadeUpdate(gObjectDelta);
}

u32 VoiceFind(const VoiceManager* voices, u32 id) {
    for (u32 i = 0; i < VoiceManager::kNumStreams; i++)
        if (voices->mStreams[i].mState != VoiceStream::kFree && voices->mStreams[i].mId == id) return i;
    return ~0u;
}

u32 VoiceStart(u16 voice, u8 pan, s32 category) {
    if (voice > VoiceDir::kNumLines - 1) return ~0u;
    return VoicePlay(&gVoices, voice, 0x7F, pan, category);
}

void VoiceStopAll() { StopAll(&gVoices); }

void VoiceStopCategory(s32 category) { StopCategory(&gVoices, category); }

bool VoicePlaying() { return AnyPlaying(&gVoices); }

bool VoicePlayingCategory(s32 category) { return AnyPlaying(&gVoices, category); }

// Stops everything and waits until it has run out.
void VoiceShutdown() {
    VoiceClearQueue();
    StopAll(&gVoices);
    while (VoiceStreamsBusy(&gVoices)) {
        s32 none = 0;
        fn_8003C448();
        OverlayUpdate();
        LoadingWaitFor(&none);
    }
}

void VoiceBlockCategories(const s32* categories, u32 count) {
    if (count == 0 || !categories) {
        gVoiceQueue.mNumBlocked = 0;
        return;
    }
    gVoiceQueue.mNumBlocked = count;
    MemCopy(gVoiceQueue.mBlocked, categories, count * sizeof(s32));
}

static inline bool Add(VoiceQueue* queue, u16 voice, u8 pan, s32 category) {
    for (u8 i = 0; i < queue->mNumBlocked; i++)
        if (queue->mBlocked[i] == category) return false;
    const u8 end = (queue->mEnd + 1) % VoiceQueue::kSize;
    if (end == queue->mFirst) return false;
    queue->mRequests[queue->mEnd].mVoice = voice;
    queue->mRequests[queue->mEnd].mPan = pan;
    queue->mRequests[queue->mEnd].mCategory = category;
    queue->mEnd = end;
    return true;
}

// Returns whether the line was taken care of.
bool VoiceEnqueue(u16 voice, u8 pan, s32 category) {
    if ((gGame.mMode == 0 || gGame.mMode == 4) && gProgress.mUnlocks & 0x100 && category != 6) return true;
    return Add(&gVoiceQueue, voice, pan, category);
}

static inline void Remove(VoiceQueue* queue, s32 category) {
    u32 i, to;
    for (i = to = queue->mFirst; i != queue->mEnd; i = (i + 1) % VoiceQueue::kSize) {
        if (queue->mRequests[i].mCategory != category) {
            queue->mRequests[to] = queue->mRequests[i];
            to = (to + 1) % VoiceQueue::kSize;
        }
    }
    queue->mEnd = to;
}

void VoiceUnqueueCategory(s32 category) { Remove(&gVoiceQueue, category); }

void VoiceClearQueue() {
    gVoiceQueue.mEnd = 0;
    gVoiceQueue.mFirst = 0;
}

bool VoiceQueueEmpty() { return gVoiceQueue.mFirst == gVoiceQueue.mEnd; }

static inline bool Contains(const VoiceQueue* queue, s32 category) {
    for (u32 i = queue->mFirst; i != queue->mEnd; i = (i + 1) % VoiceQueue::kSize)
        if (queue->mRequests[i].mCategory == category) return true;
    return false;
}

bool VoiceQueuedCategory(s32 category) { return Contains(&gVoiceQueue, category); }
