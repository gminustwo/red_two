#pragma once

#include "Musyx/Sound.hpp"
#include "Sdk/DVD.hpp"
#include "Sdk/GX.hpp"
#include "Sdk/THP.hpp"
#include "types.h"

// Movies from the disc: pictures packed like photographs (the SDK's THP) with sound for one or two voices. The game's own
// classes are MOVDataReader (from the disc into a ring of buffers), MOVDataDecoder and MOVDataDisplay, each made from the
// one before; the last one has a part of its own, MOVYUVHelper, for the textures.

// What is known of a movie before it is read: "minfo_..." in the packages.
struct MovieInfo {
    u16 mWidth;
    u16 mHeight;
    f32 mRate;                      // +0x04: pictures a second
    u32 mBufferSize;                // +0x08: of the largest block
    u32 mNumPictures;               // +0x0C
    u16 mNumVoices;                 // +0x10: 0 for no sound
    u16 mSampleRate;                // +0x12: a guess; it is always played at 31970
    u32 mFirstSize;                 // +0x14: of the first block
    u32 mFirstOffset;               // +0x18
    u8 x1c_[4];
    SoundAdpcm mAdpcm[2];           // +0x20: one for each voice
};
CHECK_OFFSETOF(MovieInfo, mAdpcm, 0x20);

// One picture and its part of the sound, as they lie on the disc.
struct MovieBlock {
    u32 mNextSize;                  // of the block behind this one
    u32 mPictureSize;
    u32 mSoundSize;                 // for all voices
    u8 x0c_[0x14];
    u8 mPicture[4];                 // +0x20: as many as there are, then the sound
};
CHECK_OFFSETOF(MovieBlock, mPicture, 0x20);

struct Movie;
struct TypeInfo;
struct MovieTable {
    const TypeInfo* mType;
    s32 mOffset;
    void* (*Alloc)(Movie*, u32 size);       // +0x08: where a movie gets its memory
    void (*Free)(Movie*, void* memory);
};

struct MovieFrame {                 // a finished picture; the colors have half its width and height
    u8* mY;
    u8* mU;
    u8* mV;
};

struct MovieVoice {
    enum { kFrame = 8, kFrames = 0x400 };       // bytes of 14 samples, and how many of them fit into the ring

    Movie* mMovie;
    void* mBuffer;                  // +0x04: MusyX plays this one
    u32 mStream;
    u32 mIndex;                     // +0x0C
    SoundAdpcm mAdpcm;              // +0x10
    volatile u32 mRead;             // +0x30: these two count frames in the ring
    volatile u32 mWrite;
    u8* mRing;                      // +0x38
};
CHECK_OFFSETOF(MovieVoice, mRead, 0x30);
CHECK_SIZEOF(MovieVoice, 0x3C);

struct Movie {
    enum { kMostPictures = 4, kNoPicture = 0xFF };

    // The reader. The buffers are a ring: the disc fills mWrite, the picture and the sound are taken from places behind it.
    Movie* mNext;                   // in the list of all movies, for the disc's callback
    Movie* mPrev;
    DVDFileInfo mFile;              // +0x08
    bool mReading;                  // +0x44
    bool mReadsOn;                  // +0x45: more is read as soon as there is room
    bool mOpen;                     // +0x46
    u32 mOffset;                    // +0x48: these three are of the block that is read next
    u32 mSize;
    u32 mBlock;                     // +0x50: its number
    MovieBlock** mBuffers;          // +0x54
    u32 mNumBuffers;
    u32 mPicture;                   // +0x5C
    u32 mSound;                     // +0x60
    u32 mWrite;                     // +0x64
    SoundAdpcm* mAdpcm;             // +0x68: of mInfo, null without sound
    bool mOwnsInfo;                 // +0x6C: that one and mInfo are freed at the end; never here
    MovieInfo* mInfo;               // +0x70
    volatile bool mFailed;          // +0x74: the disc did
    MovieTable* mTable;             // +0x78

    // The decoder
    ThpInfo mThp;                   // +0x7C
    ThpPicture mThpPicture;         // +0x88
    void* mWork;                    // +0xA4
    MovieFrame mFrames[kMostPictures];      // +0xA8
    u8 mFrame;                      // +0xD8: the one that was decoded last
    f32 mTime;                      // +0xDC: since the last picture
    f32 mPictureTime;               // +0xE0
    u32 mNumber;                    // +0xE4: how many pictures there have been
    bool mLoop;                     // +0xE8
    bool mStopping;                 // +0xE9
    u8 mStopWait;                   // +0xEA: updates until its memory can go
    bool mStarted;                  // +0xEB: there was a picture, the sound may begin
    u32 mNumVoices;                 // +0xEC
    u32 mSampleRate;
    u32 mStreamBytes;               // +0xF4: of each MovieVoice::mBuffer
    u32 mStreamSamples;             // +0xF8
    u32 mOldCallbackTime;           // +0xFC: MusyX's, from before
    MovieVoice mVoices[2];          // +0x100
    u8 mShown;                      // +0x178: the picture to draw

    // What is drawn
    GXTexObj mTextures[kMostPictures][3];   // +0x17C: brightness and the two colors
    u8 mTexturesOf;                 // +0x2FC: the picture they were made for last

    void* Alloc(u32 size) { return mTable->Alloc(this, size); }
    void Free(void* memory) { mTable->Free(this, memory); }
};
CHECK_OFFSETOF(Movie, mReading, 0x44);
CHECK_OFFSETOF(Movie, mBuffers, 0x54);
CHECK_OFFSETOF(Movie, mTable, 0x78);
CHECK_OFFSETOF(Movie, mFrames, 0xA8);
CHECK_OFFSETOF(Movie, mVoices, 0x100);
CHECK_OFFSETOF(Movie, mTextures, 0x17C);
CHECK_SIZEOF(Movie, 0x300);

// And as constructors and destructors see one: they set the table.
struct MovieHead {
    u8 x00_[0x78];
    const u32* mTable;
};
// The same through a pointer of its own: two stores of one destructor look like this.
inline void SetMovieTable(void* movie, const u32* table) {
    *reinterpret_cast<const u32**>(static_cast<u8*>(movie) + 0x78) = table;
}

Movie* fn_7FD82670(Movie* movie, s16 kind);                     // the destructor of the decoder; kind 0: the memory stays
void fn_7FD82CE0(Movie* movie, const char* file, const void* info, bool loop, s32 buffers);     // opens and starts it
void fn_7FD82D80(Movie* movie);                                 // makes it stop, which takes a while
Movie* fn_7FD835A8(Movie* movie);                               // the constructor of the display
bool fn_7FD83578(const Movie* movie);                           // whether it is over: all pictures have been shown
bool fn_7FD83650(Movie* movie);                                 // whether it has stopped; then its memory is free
bool fn_7FD839D4(Movie* movie, GXTexObj** textures);            // its picture: brightness and the two of colors; false: none yet
void fn_7FD836E4();                                             // sets up the first stages of drawing with its picture, a guess
void MovieEndDraw();
bool MovieUpdate(Movie* movie, f32 delta);                      // true: there is a new picture
