#pragma once

#include "Musyx/Sound.hpp"
#include "types.h"

// The music: seven tracks with one song each, of which only the highest one that has a song is heard. The others are
// paused and go on when it ends. What the game asks for waits in its track until the next MusicUpdate.

enum { kNoSong = 0xFFFF, kStopSong = 0xFFFE };

// What the tracks are for, by who uses them.
enum MusicTrackNumber {
    kTrackMission,                  // from scripts
    kTrackMusic,                    // the menus, the hangar and scripts
    kTrackEvent,                    // from scripts
    kTrack3,
    kTrackScene,
    kTrack5,
    kTrackPause,
    kNumMusicTracks
};

struct SongName {
    u16 mGroup;                     // MusyX's
    u16 mSong;
};

struct MusicRequest {
    enum Kind { kPlay, kStop, kPause, kResume };

    s32 mKind;                      // a Kind
    union {
        struct {
            u16 mGroup;             // +0x04
            u16 mSong;              // +0x06
            u8 mVolume;             // +0x08
            u16 mFadeOut;           // +0x0A: milliseconds, for the song that plays now
            u16 mFadeIn;            // +0x0C
            f32 mLeast;             // +0x10: seconds it plays before another one may take its place
        } mPlay;
        struct {
            u16 mFade;              // +0x04: milliseconds
            bool mNow;              // +0x06: don't wait for MusicTrack::mLeast. Only for kStop
        } mStop;
    };
};
CHECK_SIZEOF(MusicRequest, 0x14);

struct MusicPlayer;

struct MusicTrack {
    enum { kMostRequests = 4 };

    SeqId mSeq;
    f32 mTime;                      // +0x04: seconds it has played
    bool mHeard;                    // +0x08: it is the player's current one
    bool mPaused;                   // +0x09
    u8 x0a_[2];
    u16 mGroup;                     // +0x0C
    u16 mSong;                      // +0x0E
    f32 mLeast;                     // +0x10
    u8 mVolume;                     // +0x14
    u16 mFadeIn;                    // +0x16
    u16 mNextGroup;                 // +0x18: what comes after mLeast
    u16 mNextSong;                  // +0x1A: kNoSong, or kStopSong to end
    f32 mNextLeast;                 // +0x1C
    u8 mNextVolume;                 // +0x20
    u16 mNextFade;                  // +0x22
    u8 mNumber;                     // +0x24
    MusicPlayer* mPlayer;           // +0x28
    MusicRequest mRequests[kMostRequests];  // +0x2C
    u8 mNumRequests;                // +0x7C
};
CHECK_OFFSETOF(MusicTrack, mRequests, 0x2C);
CHECK_SIZEOF(MusicTrack, 0x80);

struct MusicPlayer {
    MusicTrack mTracks[kNumMusicTracks];
    u8 mCurrent;                    // +0x380: the track that is heard
    u8 mLowest;                     // +0x381: only tracks from here on are; always 0
    bool mKeepMusic;                // +0x382: the next MusicStopAll leaves kTrackMusic alone
};
CHECK_SIZEOF(MusicPlayer, 0x384);

extern MusicPlayer gMusic;
extern bool gMusicOff;              // nothing new is played
extern bool gMusicAsked;            // set with kTrackMusic, never read

void MusicTrackPlay(MusicTrack* track, u16 group, u16 song, u8 volume, u16 fadeOut, u16 fadeIn, f32 least);
void MusicTrackStop(MusicTrack* track, u16 fade, bool now);
u8 MusicHighestBelow(MusicPlayer* player, u8 number);   // the highest paused track below that one, or the lowest one
void MusicTrackPause(MusicTrack* track, u16 fade);
void MusicTrackResume(MusicTrack* track, u16 fade);
bool MusicTrackSong(const MusicTrack* track, u16* group, u16* song);    // what it plays once the requests are done
void MusicTrackAsk(MusicTrack* track, u16 group, u16 song, u8 volume, u16 fadeOut, u16 fadeIn, f32 least);
void MusicTrackDoRequests(MusicTrack* track);
bool MusicTrackWaits(const MusicTrack* track);          // it has a song and is paused
void MusicTrackUpdate(MusicTrack* track, f32 dt);

void MusicInit();
void MusicStopAll();
void MusicKeep();
void MusicUpdate(f32 dt);
void MusicPlay(u16 group, u16 song, u8 volume, u16 fadeOut, f32 least);     // unless it is that one already
void MusicPlayPause(u16 group, u16 song, u8 volume, u16 fadeOut);           // the pause menu's
void MusicStopMission(u16 fade);
void MusicStop(u16 fade);
void MusicStopEvent();
void MusicStopPause(u16 fade);
f32 MusicTime();
bool MusicPlays();
void MusicPlayScene(u16 group, u16 song, u8 volume, u16 fade, f32 least);
void MusicStopScene(u16 fade);

// For scripts, which give the song by its number and the times in seconds.
void MusicSongName(u16 number, u16* group, u16* song);
void MusicScriptMission(u16 number, u8 volume, f32 fade);
void MusicScriptEvent(u16 number, u8 volume);
void MusicScriptPlay(u16 number, u8 volume, f32 fade, f32 least);
void MusicScriptStop(f32 fade);
