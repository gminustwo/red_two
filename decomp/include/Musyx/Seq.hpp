#pragma once

// The part of MusyX that plays songs: src/Musyx/Seq.cpp, 0x8000ACA8 up to the voice code at 0x8000E2B8.

#include "Musyx/Sound.hpp"
#include "types.h"

struct MidiSetup;

enum { kSongTracks = 64, kSongChannels = 16, kMostSongs = 8, kMostNotes = 256 };
const u32 kNoTime = 0xFFFFFFFF;                 // ends a list of times
const u32 kFarAway = 0x7FFFFFFF;                // a time that never comes

// A song's data. All offsets are from its start; times are in ticks.
struct SongTempo {                              // from mTime on it goes this fast
    u32 mTime;
    u32 mBpm;                                   // in 1/1024 where SongData::kFineTempo is set
};

struct SongEntry {                              // one line of a track: when to play which pattern
    enum { kEnd = 0xFFFF, kLoop = 0xFFFE };     // mPattern

    u32 mTime;
    u8 mProgram;                                // +0x04: 0xFF: leave it
    u8 mVelocity;                               // the channel's volume, 0xFF: leave it
    u8 x06_[2];
    u16 mPattern;                               // +0x08
    union {
        struct {
            s8 mTranspose;                      // +0x0A
            s8 mVolume;                         // added to the notes' own
        } mNotes;
        u16 mLoopTo;                            // +0x0A: the line to go on with
    };
};
CHECK_SIZEOF(SongEntry, 0xC);

struct SongPattern {
    u32 mHeaderSize;                            // a guess
    u32 mPitchBends;                            // offsets of streams of changes, 0: none
    u32 mModulations;
    // +0x0C: the notes
};
CHECK_SIZEOF(SongPattern, 0xC);

// Something in a pattern. A note has 6 bytes, everything else 4.
struct SongNote {
    u16 mTime;                                  // since the last one
    u8 mKey;                                    // 0x80: not a note but a program or a controller; 0xFF, 0xFF: the end
    u8 mVelocity;
    u16 mLength;                                // +0x04
};

struct SongData {
    enum { kFineTempo = 0x40000000, kLoopsPerSection = 0x80000000 };
    enum { kBpm = 0x0FFFFFFF };

    u32 mTracks;                                // offsets of kSongTracks offsets
    u32 mPatterns;                              // +0x04
    u32 mChannels;                              // +0x08: a byte for each track
    u32 mTempos;                                // +0x0C: 0: always the same
    u32 mInfo;                                  // +0x10: the tempo and the flags above
    u32 mLoopTicks[16];                         // +0x14: for each section
    u32 mSections;                              // +0x54: a byte for each track
};
CHECK_OFFSETOF(SongData, mSections, 0x54);

struct SongPage {                               // an instrument
    u16 mMacro;                                 // 0xFFFF: none
    u8 mPriority;
    u8 mMostVoices;
    u8 mProgram;                                // +0x04: 0xFF: the end
    u8 x05_;
};
CHECK_SIZEOF(SongPage, 6);

// A song's state while it plays
struct SeqNote {                                // a note that sounds
    SeqNote* mNext;
    SeqNote* mPrev;
    VoiceId mVoice;
    s32 mEnd;                                   // +0x0C: the time to let it go
    u8 mSection;                                // +0x10
    u8 mTimeIndex;                              // which of the two clocks
};
CHECK_SIZEOF(SeqNote, 0x14);

struct SeqTrack {
    SongEntry* mFirst;
    SongEntry* mNow;                            // null: it is over
};

struct SeqStream {                              // the changes of the pitch or the modulation
    u8* mNext;                                  // null: there are none
    u16 mValue;                                 // +0x04
    s16 mDelta;
    u32 mTime;                                  // +0x08: when mDelta is to be added
};
CHECK_SIZEOF(SeqStream, 0xC);

struct SeqPattern {                             // what a track is playing
    u32 mTime;                                  // since the pattern began
    u32 mStart;                                 // +0x04
    SongNote* mNote;                            // +0x08: null: it is over
    SongEntry* mEntry;
    SeqStream mPitchBend;                       // +0x10
    SeqStream mModulation;                      // +0x1C
    u8 mChannel;                                // +0x28
};
CHECK_SIZEOF(SeqPattern, 0x2C);

struct SeqEvent {                               // the next thing that a track does
    enum { kNote, kModulation, kPitchBend, kLoop, kPattern };

    SeqEvent* mNext;
    SeqEvent* mPrev;
    u32 mTime;
    union {                                     // +0x0C
        SongNote* mNote;
        SongEntry* mEntry;
    };
    SeqPattern* mPattern;                       // +0x10
    u8 mKind;                                   // +0x14
    u8 mTrack;
};
CHECK_SIZEOF(SeqEvent, 0x18);

struct SeqTime {
    u32 mPart;                                  // 1/65536 ticks
    s32 mTicks;
};

struct SeqSection {                             // tracks with a clock of their own
    SongTempo* mTempos;                         // null: there are none
    SongTempo* mTempo;                          // the next one
    u32 mBpm;                                   // +0x08: in 1/1024
    SeqTime mStep[2];                           // +0x0C: what the clocks advance this time
    SeqEvent* mEvents;                          // +0x1C: sorted by time
    SeqTime mTime[2];                           // +0x20
    u8 mTimeIndex;                              // +0x30: the clock that runs; the other one is of the last turn
    u16 mSpeed;                                 // +0x32: 0x100 is normal
    u16 mLoops;                                 // +0x34: the turns so far
    u8 mNoLoop;                                 // +0x36
};
CHECK_OFFSETOF(SeqSection, mTime, 0x20);
CHECK_SIZEOF(SeqSection, 0x38);

struct SeqProgram {                             // a channel's instrument
    u16 mMacro;                                 // 0xFFFF: none
    u8 mPriority;
    u8 mMostVoices;
};

struct Seq {
    enum { kFree, kPlays, kPaused };            // mState

    Seq* mNext;
    Seq* mPrev;
    u8 mState;
    u8 mIndex;                                  // +0x09: in gSeqs
    u16 mGroup;
    u32 mId;                                    // +0x0C: what the game knows it by
    SongPage* mPages;                           // +0x10
    u8 mPageOf[128];                            // of each program, 0xFF: none
    SongPage* mDrumPages;                       // +0x94
    u8 mDrumPageOf[128];
    SongData* mData;                            // +0x118
    u32 mTrackMute[2];                          // +0x11C: a bit for each track that is heard
    SeqTrack mTracks[kSongTracks];              // +0x124
    u8 mTrackVolGroup[kSongTracks];             // +0x324
    SeqPattern mPatterns[kSongTracks];          // +0x364
    SeqNote* mNotes[2];                         // +0xE64: sorted by the time they end, for each clock
    SeqNote* mReleased;                         // +0xE6C: let go, but still to be heard
    SeqProgram mPrograms[kSongChannels];        // +0xE70
    u8 mVolGroup;                               // +0xEB0: its own one
    SeqCrossFade mFade;                         // +0xEB4: waits for a mark in the song
    SeqId* mFadeId;                             // +0xEDC
    u8 mFadeWaits;                              // +0xEE0
    u8 mStudio;                                 // +0xEE1
    u8 mReleasedCheck;                          // +0xEE2: counts to 5
    SeqEvent mEvents[kSongTracks];              // +0xEE4
    u8* mSectionOf;                             // +0x14E4: for each track; null: all in the first one
    SeqSection mSections[16];                   // +0x14E8
};
CHECK_OFFSETOF(Seq, mPatterns, 0x364);
CHECK_OFFSETOF(Seq, mFade, 0xEB4);
CHECK_OFFSETOF(Seq, mEvents, 0xEE4);
CHECK_OFFSETOF(Seq, mSections, 0x14E8);
CHECK_SIZEOF(Seq, 0x1868);

extern SeqNote gSeqNotes[kMostNotes];
extern Seq gSeqs[kMostSongs];
extern u16 gSeqPriorities[kMostSongs][kSongChannels];           // set by the song, 0xFFFF: the program's own
extern Seq* gSeqsPlaying;
extern Seq* gSeqsPaused;
extern Seq* gSeqsFree;

// Bits that an index has where a song is meant that waits for its turn in a cross fade
const u32 kSeqWaits = 0x80000000;

u32 SeqFind(SeqId id);                                          // its index, kNoSeq: it is over
SeqId SeqStart(SongPage* pages, SongPage* drumPages, MidiSetup* setup, SongData* data, SeqPlayPara* para, u8 studio,
               u16 group);
void SeqPause(SeqId id);
void SeqStop(SeqId id);
void SeqStopGroup(u16 group);
void SeqSetSpeed(SeqId id, u16 speed);
void SeqContinue(SeqId id);
void SeqSetTrackMute(SeqId id, u32 low, u32 high);
void SeqSetVolume(u8 volume, u16 time, SeqId id, u8 mode);
void SeqCrossFadeNow(SeqCrossFade* fade, SeqId* id, u8 inside);  // inside: from the sound system's own thread
void SeqUpdate(u32 step);
void SeqInit();
u16 SeqGetPriority(u8 midiSet, u8 midi);                         // of the voices of a channel; 0xFFFF: none of its own
