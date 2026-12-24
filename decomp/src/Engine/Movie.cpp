#include "Engine/Movie.hpp"

#include "Engine/Renderer.hpp"
#include "Engine/TevColors.hpp"
#include "Engine/TextureCache.hpp"
#include "Sdk/DVD.hpp"
#include "Sdk/OS.hpp"
#include "System/Heap.hpp"
#include "System/Memory.hpp"

#ifdef __MWERKS__
#define EXPANDS
#define CALLED
#else
#define EXPANDS [[clang::always_inline]]        // the game's compiler expands these calls,
#define CALLED [[clang::noinline]]      // but not these
#endif

const u8 kMoviePans[2] = {0, 127};

Movie* gMovies;

// The reader
void MovieReadNext(Movie* movie);

static inline Movie* MovieOf(const DVDFileInfo* file) {
    Movie* movie;
    for (movie = gMovies; movie; movie = movie->mNext)
        if (&movie->mFile == file) break;
    return movie;
}

void MovieBlockRead(s32, DVDFileInfo* file) {
    Movie* const movie = MovieOf(file);
    if (movie) {
        movie->mReading = false;
        if (movie->mReadsOn) {
            if (fn_8003AF74(&movie->mFile) == 0) {
                movie->mBlock++;
                if (movie->mBlock < movie->mInfo->mNumPictures) {
                    movie->mOffset += movie->mSize;
                    movie->mSize = movie->mBuffers[movie->mWrite]->mNextSize;
                } else {
                    movie->mOffset = movie->mInfo->mFirstOffset;
                    movie->mSize = movie->mInfo->mFirstSize;
                    movie->mBlock = 0;
                }
                movie->mWrite = (movie->mWrite + 1) % movie->mNumBuffers;
                if (movie->mReadsOn) MovieReadNext(movie);
            } else {
                movie->mFailed = true;
            }
        }
    }
}

void MovieReadNext(Movie* movie) {
    if (movie->mReadsOn && !movie->mReading && !movie->mFailed &&
        movie->mPicture != (movie->mWrite + 1) % movie->mNumBuffers) {
        movie->mReading = true;
        DVDReadAsyncPrio(&movie->mFile, movie->mBuffers[movie->mWrite], movie->mSize, movie->mOffset, MovieBlockRead, 2);
    }
}

void MovieReaderClear(Movie* movie) {
    movie->mWrite = 0;
    movie->mPicture = 0;
    movie->mSound = 0;
    movie->mBuffers = nullptr;
    movie->mInfo = nullptr;
    movie->mReading = false;
    movie->mFailed = false;
    movie->mReadsOn = false;
    movie->mOpen = false;
}

void MovieReaderOpen(Movie* movie, u32 buffers) {
    movie->mOpen = true;
    movie->mNumBuffers = buffers;
    movie->mBuffers = static_cast<MovieBlock**>(movie->mTable->Alloc(movie, movie->mNumBuffers * 4));
    for (u32 i = 0; i < movie->mNumBuffers; i++) {
        movie->mBuffers[i] = static_cast<MovieBlock*>(movie->mTable->Alloc(movie, movie->mInfo->mBufferSize));
        DCInvalidateRange(reinterpret_cast<u32>(movie->mBuffers[i]), movie->mInfo->mBufferSize);
    }
    movie->mOffset = movie->mInfo->mFirstOffset;
    movie->mSize = movie->mInfo->mFirstSize;
    movie->mBlock = 0;
    movie->mReadsOn = true;
    MovieReadNext(movie);
}

void MovieDiscError(s32 status);

static inline bool DiscIsDone(const Movie* movie) {
    bool done = true;
    if (movie->mReading && !movie->mFailed) done = false;
    return done;
}

void MovieReaderClose(Movie* movie) {
    if (movie->mOpen) {
        movie->mReadsOn = false;
        movie->mOpen = false;
        while (!DiscIsDone(movie)) {
            const s32 status = fn_8003AFC0();
            switch (status) {
            case -1:
            case 4:
            case 5:
            case 6:
            case 11: MovieDiscError(status); break;
            }
        }
        fn_80038ED8(&movie->mFile);
        if (movie->mBuffers) {
            for (u32 i = 0; i < movie->mNumBuffers; i++)
                if (movie->mBuffers[i]) movie->mTable->Free(movie, movie->mBuffers[i]);
            movie->mTable->Free(movie, movie->mBuffers);
        }
        if (movie->mOwnsInfo) {
            if (movie->mAdpcm) movie->mTable->Free(movie, movie->mAdpcm);
            if (movie->mInfo) movie->mTable->Free(movie, movie->mInfo);
        }
        MovieReaderClear(movie);
    }
}

void MovieDiscError(s32 status) {
    OSReport("*** Temporary DVD error handler envoked (%d) ***\n", status);
    PPCHalt();
}

// The picture that is next; null while the disc has not brought it.
static inline u8* NextPicture(Movie* movie) {
    if (movie->mPicture == movie->mWrite) {
        EXPANDS MovieReadNext(movie);
        return nullptr;
    }
    return movie->mBuffers[movie->mPicture]->mPicture;
}
static inline void PictureDone(Movie* movie) {
    if (movie->mPicture != movie->mWrite) {
        movie->mPicture = (movie->mPicture + 1) % movie->mNumBuffers;
        EXPANDS MovieReadNext(movie);
    }
}
static inline u8* TakeSound(Movie* movie, u32* size) {
    if (movie->mInfo->mNumVoices == 0 || movie->mSound == movie->mWrite) {
        *size = 0;
        return nullptr;
    }
    const u32 at = movie->mSound;
    movie->mSound = (at + 1) % movie->mNumBuffers;
    MovieBlock* const block = movie->mBuffers[at];
    *size = block->mSoundSize;
    return &block->mPicture[block->mPictureSize];
}

// The decoder
extern const u32 lbl_7FDE6C0C[];    // the tables of virtual functions: MOVDataReader,
extern const u32 lbl_7FDE6BFC[];    // MOVDataDecoder
extern const u32 lbl_7FDD8DC4[];    // and MOVDataDisplay

bool MovieDecoderClose(Movie* movie);

static inline void ReaderDtor(Movie* movie) {
    if (movie) {
        SetMovieTable(movie, lbl_7FDE6C0C);
        if (movie->mPrev)
            movie->mPrev->mNext = movie->mNext;
        else
            gMovies = movie->mNext;
        if (movie->mNext) movie->mNext->mPrev = movie->mPrev;
        MovieReaderClose(movie);
    }
}

Movie* fn_7FD82670(Movie* movie, s16 kind) {
    if (movie) {
        reinterpret_cast<MovieHead*>(movie)->mTable = lbl_7FDE6BFC;
        MovieDecoderClose(movie);
        ReaderDtor(movie);
        if (kind > 0) MemDelete(movie);
    }
    return movie;
}

void MovieDecoderClear(Movie* movie) {
    movie->mFrames[0].mY = nullptr;
    movie->mFrames[1].mY = nullptr;
    movie->mFrames[2].mY = nullptr;
    movie->mFrames[3].mY = nullptr;
    movie->mWork = nullptr;
    movie->mShown = Movie::kNoPicture;
    movie->mNumVoices = 0;
    movie->mStarted = false;
    movie->mStopping = false;
}

CALLED void MovieSoundPut(MovieVoice* voice, const void* data, u32 frames) {
    const u8* from = static_cast<const u8*>(data);
    for (u32 i = 0; i < frames; i++) {
        const u32 next = (voice->mWrite + 1) % MovieVoice::kFrames;
        if (next == voice->mRead) break;
        MemCopy(voice->mRing + voice->mWrite * MovieVoice::kFrame, from, MovieVoice::kFrame);
        voice->mWrite = next;
        from += MovieVoice::kFrame;
    }
}

u32 MovieSoundTake(MovieVoice* voice, void* data, u32 frames) {
    u8* to = static_cast<u8*>(data);
    u32 i;
    for (i = 0; i < frames; i++) {
        if (voice->mRead == voice->mWrite) break;
        MemCopy(to, voice->mRing + voice->mRead * MovieVoice::kFrame, MovieVoice::kFrame);
        to += MovieVoice::kFrame;
        voice->mRead = (voice->mRead + 1) % MovieVoice::kFrames;
    }
    return i;
}


// Silence follows where the ring has nothing left.
u32 MovieSoundFill(void* buffer1, u32 samples1, void* buffer2, u32 samples2, void* user) {
    u32 frames = samples1 / 14;
    MovieVoice* const voice = static_cast<MovieVoice*>(user);
    Movie* const movie = voice->mMovie;
    u32 done = movie->mStarted ? MovieSoundTake(voice, buffer1, frames) : 0;
    if (done < samples1)            // the game compares frames with samples; it does no harm
        MemSet(static_cast<u8*>(buffer1) + done * MovieVoice::kFrame, 0, (frames - done) * MovieVoice::kFrame);
    if (buffer2) {
        const u32 more = samples2 / 14;
        done = movie->mStarted ? MovieSoundTake(voice, buffer2, more) : 0;
        if (done < more)
            MemSet(static_cast<u8*>(buffer2) + done * MovieVoice::kFrame, 0, (more - done) * MovieVoice::kFrame);
        frames += more;
    }
    return frames * 14;
}

static inline bool FindSound(Movie* movie) {
    if (movie->mInfo->mNumVoices == 0) return false;
    movie->mNumVoices = movie->mInfo->mNumVoices;
    movie->mSampleRate = movie->mInfo->mSampleRate;
    return true;
}

void MovieDecoderOpen(Movie* movie, bool loop) {
    THPInit();
    u32 bright, blue, red;
    u32 i;
    bright = movie->mInfo->mWidth * movie->mInfo->mHeight;
    blue = movie->mInfo->mWidth * movie->mInfo->mHeight / 4;
    red = movie->mInfo->mWidth * movie->mInfo->mHeight / 4;
    movie->mThp.mWidth = movie->mInfo->mWidth;
    movie->mThp.mHeight = movie->mInfo->mHeight;
    movie->mThp.mSampling = 4;
    movie->mThp.mMostBytes = 0;
    const u32 workSize = fn_800547A4(&movie->mThp, movie->mInfo->mHeight);
    movie->mThpPicture.mWidth = movie->mInfo->mWidth;
    movie->mThpPicture.mHeight = movie->mInfo->mHeight;
    movie->mThpPicture.x04_ = 0;
    movie->mWork = movie->mTable->Alloc(movie, workSize);
    DCInvalidateRange(reinterpret_cast<u32>(movie->mWork), workSize);
    for (u8 i = 0; i < Movie::kMostPictures; i++) {
        movie->mFrames[i].mY = static_cast<u8*>(movie->mTable->Alloc(movie, bright + blue + red));
        if (i) DCInvalidateRange(reinterpret_cast<u32>(movie->mFrames[i].mY), bright + blue + red);
        movie->mFrames[i].mU = movie->mFrames[i].mY + bright;
        movie->mFrames[i].mV = movie->mFrames[i].mU + blue;
    }
    // The first one is black.
    MemSet(movie->mFrames[0].mY, 16, bright);
    DCFlushRangeNoSync(movie->mFrames[0].mY, bright);
    MemSet(movie->mFrames[0].mU, 128, blue);
    DCFlushRangeNoSync(movie->mFrames[0].mU, blue);
    MemSet(movie->mFrames[0].mV, 128, red);
    DCFlushRange(movie->mFrames[0].mV, red);
    movie->mLoop = loop;
    movie->mNumber = 0;
    movie->mFrame = 0;
    movie->mShown = 0;
    movie->mPictureTime = 1.0f / movie->mInfo->mRate;
    movie->mTime = movie->mPictureTime;
    if (FindSound(movie)) {
        movie->mStreamBytes = sndStreamAllocLength(movie->mSampleRate / 66, 1);
        movie->mStreamSamples = movie->mStreamBytes / MovieVoice::kFrame * 14;
        const BOOL enabled = OSDisableInterrupts();
        movie->mOldCallbackTime = sndStreamCallbackFrq(5);
        for (i = 0; i < movie->mNumVoices; i++) {
            movie->mVoices[i].mBuffer = movie->mTable->Alloc(movie, movie->mStreamBytes);
            MemSet(movie->mVoices[i].mBuffer, 0, movie->mStreamBytes);
            DCFlushRange(movie->mVoices[i].mBuffer, movie->mStreamBytes);
            MemCopy(&movie->mVoices[i].mAdpcm, movie->mAdpcm + i, sizeof(SoundAdpcm));
            DCFlushRange(&movie->mVoices[i].mAdpcm, sizeof(SoundAdpcm));
            movie->mVoices[i].mMovie = movie;
            movie->mVoices[i].mIndex = i;
            movie->mVoices[i].mRing =
                static_cast<u8*>(movie->mTable->Alloc(movie, MovieVoice::kFrames * MovieVoice::kFrame));
            movie->mVoices[i].mRead = 0;
            movie->mVoices[i].mWrite = 0;
            movie->mVoices[i].mStream =
                sndStreamAllocEx(255, movie->mVoices[i].mBuffer, movie->mStreamSamples, 31970, 127, movie->mNumVoices != 2 ? 64 : kMoviePans[i], 0, 0, 0, 0, 1,
                                 MovieSoundFill, &movie->mVoices[i], &movie->mVoices[i].mAdpcm);
        }
        OSRestoreInterrupts(enabled);
    }
}

static inline void OpenFile(Movie* movie, const char* file, const void* info, u32 buffers) {
    fn_80038E10(file, &movie->mFile);
    movie->mInfo = static_cast<MovieInfo*>(const_cast<void*>(info));
    if (movie->mInfo->mNumVoices != 0)
        movie->mAdpcm = movie->mInfo->mAdpcm;
    else
        movie->mAdpcm = nullptr;
    movie->mOwnsInfo = false;
    MovieReaderOpen(movie, buffers);
}

void fn_7FD82CE0(Movie* movie, const char* file, const void* info, bool loop, s32 buffers) {
    OpenFile(movie, file, info, buffers);
    MovieDecoderOpen(movie, loop);
}

static inline void SoundClose(Movie* movie) {
    if (movie->mNumVoices != 0) {
        for (u32 i = 0; i < movie->mNumVoices; i++) {
            sndStreamFree(movie->mVoices[i].mStream);
            movie->mTable->Free(movie, movie->mVoices[i].mBuffer);
            movie->mTable->Free(movie, movie->mVoices[i].mRing);
        }
        sndStreamCallbackFrq(movie->mOldCallbackTime);
        movie->mNumVoices = 0;
    }
}

void fn_7FD82D80(Movie* movie) {
    if (!movie->mStopping) {
        movie->mStopping = true;
        movie->mStopWait = 5;
        movie->mReadsOn = false;
        SoundClose(movie);
        if (movie->mWork) movie->mTable->Free(movie, movie->mWork);
    }
}

static inline void FrameFree(Movie* movie, MovieFrame* frame) {
    if (frame) movie->mTable->Free(movie, frame->mY);
}

bool MovieDecoderClose(Movie* movie) {
    if (movie->mStopping) {
        if (movie->mStopWait) return false;
        if (!DiscIsDone(movie)) return false;
    } else {
        movie->mReadsOn = false;
        SoundClose(movie);
        if (movie->mWork) movie->mTable->Free(movie, movie->mWork);
    }
    for (u8 i = 0; i < Movie::kMostPictures; i++) FrameFree(movie, &movie->mFrames[i]);
    MovieDecoderClear(movie);
    MovieReaderClose(movie);
    return true;
}

// One piece of sound, a part of as many bytes for each voice
static inline void PutSound(Movie* movie, const u8* sound, u32 size) {
    size /= movie->mNumVoices;
    const u32 frames = size / MovieVoice::kFrame;
    const BOOL enabled = OSDisableInterrupts();
    for (u32 i = 0; i < movie->mNumVoices; i++) {
        MovieSoundPut(&movie->mVoices[i], sound, frames);
        sound += size;
    }
    OSRestoreInterrupts(enabled);
}

bool MovieUpdate(Movie* movie, f32 delta) {
    if (!movie->mStopping) {
        if (movie->mNumVoices != 0) {
            u8* sound;
            u32 size;
            while ((sound = TakeSound(movie, &size)) != nullptr)
                PutSound(movie, sound, size);
        }
        movie->mTime += delta;
        if (movie->mTime >= movie->mPictureTime && (movie->mLoop || movie->mNumber < movie->mInfo->mNumPictures)) {
            u8* picture;
            if ((picture = NextPicture(movie)) != nullptr) {
                movie->mTime -= movie->mPictureTime;
                movie->mNumber++;
                while (!movie->mFailed && movie->mTime >= movie->mPictureTime) {        // too late for these
                    if (!movie->mLoop && movie->mNumber >= movie->mInfo->mNumPictures) break;
                    PictureDone(movie);
                    if (!(picture = NextPicture(movie))) return false;
                    movie->mTime -= movie->mPictureTime;
                    movie->mNumber++;
                }
                if (!movie->mFailed) {
                    u8 error;
                    movie->mFrame = (movie->mFrame + 1) % Movie::kMostPictures;
                    const BOOL enabled = OSDisableInterrupts();
                    THPDecoder* const packed = fn_8005481C(&movie->mThpPicture, &error, movie->mWork, picture, &movie->mThp);
                    OSRestoreInterrupts(enabled);
                    const u16 width = movie->mInfo->mWidth;
                    if (width == 512)
                        fn_80055DA0(packed, movie->mFrames[movie->mFrame].mY, movie->mFrames[movie->mFrame].mU,
                                    movie->mFrames[movie->mFrame].mV);
                    else if (width == 640)
                        fn_80055E30(packed, movie->mFrames[movie->mFrame].mY, movie->mFrames[movie->mFrame].mU,
                                    movie->mFrames[movie->mFrame].mV);
                    else
                        fn_80055EC0(packed, movie->mFrames[movie->mFrame].mY, movie->mFrames[movie->mFrame].mU,
                                    movie->mFrames[movie->mFrame].mV, width);
                    PictureDone(movie);
                    movie->mShown = movie->mFrame;
                    movie->mStarted = true;
                }
            }
            return !movie->mFailed;
        }
    } else {
        if (movie->mStopWait) movie->mStopWait--;
    }
    return false;
}

bool fn_7FD83578(const Movie* movie) {
    bool over = false;
    if (!movie->mLoop && movie->mNumber >= movie->mInfo->mNumPictures) over = true;
    return over;
}

// The display. The game's compiler sets the tables by itself.
#ifdef __MWERKS__
#define MOVIE_TABLE virtual void* Alloc(u32 size); virtual void Free(void* memory);
#define SET_MOVIE_TABLE(table)
struct NewMovieBase {
    u8 x00_[0x78];
};
#else
#define MOVIE_TABLE
#define SET_MOVIE_TABLE(table) mTable = table
struct NewMovieBase {
    u8 x00_[0x78];
    const u32* mTable;
};
#endif

#define THIS reinterpret_cast<Movie*>(this)

struct NewMovieReader : NewMovieBase {
    MOVIE_TABLE

    NewMovieReader() {
        SET_MOVIE_TABLE(lbl_7FDE6C0C);
        MovieReaderClear(THIS);
        if ((THIS->mNext = gMovies) != nullptr) THIS->mNext->mPrev = THIS;
        THIS->mPrev = nullptr;
        gMovies = THIS;
    }
    ~NewMovieReader();
};
struct NewMovieDecoder : NewMovieReader {
    MOVIE_TABLE
    u8 x7c_[0x100];

    NewMovieDecoder() {
        SET_MOVIE_TABLE(lbl_7FDE6BFC);
        Clear();
    }
    ~NewMovieDecoder();
    void Clear() { MovieDecoderClear(THIS); }
};
struct NewMovieDisplay : NewMovieDecoder {
    MOVIE_TABLE
    u8 x17c_[0x184];

    NewMovieDisplay();
    ~NewMovieDisplay();
};
CHECK_SIZEOF(NewMovieDisplay, sizeof(Movie));

NewMovieDisplay::NewMovieDisplay() {
    SET_MOVIE_TABLE(lbl_7FDD8DC4);
    THIS->mTexturesOf = Movie::kNoPicture;
    MemClear(THIS->mTextures, sizeof(THIS->mTextures));
}

bool fn_7FD83650(Movie* movie) {
    const bool closed = MovieDecoderClose(movie);
    if (closed) {
        for (s32 i = 0; i < Movie::kMostPictures; i++) {
            GXTexObj* const textures = movie->mTextures[i];
            fn_7FD34584(lbl_80096200, &textures[0]);
            fn_7FD34584(lbl_80096200, &textures[1]);
            fn_7FD34584(lbl_80096200, &textures[2]);
        }
    }
    return closed;
}

static const GXColorS10 kPictureOffset = {-90, 0, -114, 135};

// The color stages 0 to 3: from brightness and two differences of color to red, green and blue. The coordinates of the
// textures are the first two.
void fn_7FD836E4() {
    fn_80036AEC(0, 1, 1, 0xFF);
    fn_80036468(0, 15, 8, 14, 2);
    fn_8003656C(0, 0, 0, 0, 0, 0);
    fn_800364E8(0, 7, 4, 6, 1);
    fn_8003662C(0, 1, 0, 0, 0, 0);
    fn_80036848(0, 12);
    fn_800368B4(0, 28);
    fn_80036AEC(1, 1, 2, 0xFF);
    fn_80036468(1, 15, 8, 14, 0);
    fn_8003656C(1, 0, 0, 1, 0, 0);
    fn_800364E8(1, 7, 4, 6, 0);
    fn_8003662C(1, 1, 0, 0, 0, 0);
    fn_80036848(1, 13);
    fn_800368B4(1, 29);
    fn_80036AEC(2, 0, 0, 0xFF);
    fn_80036468(2, 15, 8, 12, 0);
    fn_8003656C(2, 0, 0, 0, 1, 0);
    fn_800364E8(2, 4, 7, 7, 0);
    fn_8003662C(2, 0, 0, 0, 1, 0);
    fn_80036AEC(3, 0xFF, 0xFF, 0xFF);
    fn_80036468(3, 1, 0, 14, 15);
    fn_8003656C(3, 0, 0, 0, 1, 0);
    fn_800364E8(3, 7, 7, 7, 7);
    fn_8003662C(3, 0, 0, 0, 1, 0);
    fn_80036848(3, 14);
    const GXColorS10 offset = kPictureOffset;
    fn_80036760(1, GXColorS10(offset));
    TevColorSetParts(0, 0, 0, 226, 88);
    TevColorSetParts(1, 179, 0, 0, 182);
    TevColorSetParts(2, 255, 0, 255, 128);
}

void MovieEndDraw() {
    fn_800368B4(0, 0);
    fn_800368B4(1, 0);
}

static inline GXTexObj* TextureOf(Movie* movie, u32 i) { return &movie->mTextures[movie->mShown][i]; }

bool fn_7FD839D4(Movie* movie, GXTexObj** textures) {
    if (movie->mStopping) return false;
    if (movie->mTexturesOf != movie->mShown) {
        GXTexObj* const own = movie->mTextures[movie->mShown];
        fn_7FD40994(&own[0]);
        fn_7FD40994(&own[1]);
        fn_7FD40994(&own[2]);
        u8* const bright = movie->mFrames[movie->mShown].mY;
        fn_80034C34(&own[0], bright, movie->mInfo->mWidth, movie->mInfo->mHeight, 1, 0, 0, 0);
        fn_80034ED0(&own[0], 1, 1, 0.0f, 0.0f, 0.0f, 0, 0, 0);
        u8* const blue = movie->mFrames[movie->mShown].mU;
        fn_80034C34(&own[1], blue, movie->mInfo->mWidth >> 1, movie->mInfo->mHeight >> 1, 1, 0, 0, 0);
        fn_80034ED0(&own[1], 1, 1, 0.0f, 0.0f, 0.0f, 0, 0, 0);
        u8* const red = movie->mFrames[movie->mShown].mV;
        fn_80034C34(&own[2], red, movie->mInfo->mWidth >> 1, movie->mInfo->mHeight >> 1, 1, 0, 0, 0);
        fn_80034ED0(&own[2], 1, 1, 0.0f, 0.0f, 0.0f, 0, 0, 0);
        movie->mTexturesOf = movie->mShown;
    }
    if (!textures) {
        fn_80035284(TextureOf(movie, 0), 0);
        fn_80035284(TextureOf(movie, 1), 1);
        fn_80035284(TextureOf(movie, 2), 2);
        fn_7FD34560(lbl_80096200, TextureOf(movie, 0));
        fn_7FD34560(lbl_80096200, TextureOf(movie, 1));
        fn_7FD34560(lbl_80096200, TextureOf(movie, 2));
    } else {
        textures[0] = TextureOf(movie, 0);
        textures[1] = TextureOf(movie, 1);
        textures[2] = TextureOf(movie, 2);
    }
    return true;
}
