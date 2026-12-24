#include "Game/Music.hpp"

#include "Game/SoundGroups.hpp"
#include "Sdk/OS.hpp"

MusicPlayer gMusic;

// Functions of the header that the game also expanded in others of this file.
#ifdef __MWERKS__
#define EXPANDED inline
#else
#define EXPANDED
#endif

static inline bool HasSong(const MusicTrack* track) { return track->mSeq != kNoSeq; }
static inline SeqId* Seq(MusicTrack* track) { return &track->mSeq; }

static inline void Hear(MusicTrack* track, u16 fade) {
    if (!track->mHeard) {
        track->mHeard = true;
        MusicTrackResume(track, fade);
    }
}

static inline MusicTrack* Track(MusicPlayer* player, int number) { return &player->mTracks[number]; }

// Makes another track the one that is heard.
static inline void SwitchTo(MusicPlayer* player, u8 number, u16 fadeOut, u16 fadeIn) {
    if (player->mCurrent == number) return;
    MusicTrack* const old = &player->mTracks[player->mCurrent];
    if (old->mHeard) {
        MusicTrackPause(old, fadeOut);
        old->mHeard = false;
    }
    if (!player->mTracks[number].mHeard) {
        player->mTracks[number].mHeard = true;
        MusicTrackResume(&player->mTracks[number], fadeIn);
    }
    player->mCurrent = number;
}

// The same after a track has ended. Only a pointer is found in another way, as the game did.
static inline void SwitchBelow(MusicPlayer* player, u8 number, u16 fadeOut, u16 fadeIn) {
    if (player->mCurrent == number) return;
    MusicTrack* const old = &player->mTracks[player->mCurrent];
    if (old->mHeard) {
        MusicTrackPause(old, fadeOut);
        old->mHeard = false;
    }
    if (!player->mTracks[number].mHeard) {
        player->mTracks[number].mHeard = true;
        MusicTrackResume(Track(player, number), fadeIn);
    }
    player->mCurrent = number;
}

static inline bool IsValid(SeqId seq) { return sndSeqGetValid(seq); }

static inline bool CrossFade(MusicTrack* track, u16 group, u16 song, u8 volume, u16 fadeOut, u16 fadeIn) {
    const BOOL interrupts = OSDisableInterrupts();
    const bool valid = IsValid(track->mSeq);
    if (valid) SongCrossFade(&track->mSeq, track->mSeq, fadeOut, fadeIn, volume, group, song);
    OSRestoreInterrupts(interrupts);
    return valid;
}

void MusicTrackPlay(MusicTrack* track, u16 group, u16 song, u8 volume, u16 fadeOut, u16 fadeIn, f32 least) {
    if (HasSong(track) && track->mTime < track->mLeast) {
        track->mNextGroup = group;
        track->mNextSong = song;
        track->mNextVolume = volume;
        track->mNextFade = fadeIn;
        track->mNextLeast = least;
        return;
    }

    SeqPlayPara para;
    if (track->mHeard) {
    heard:
        if (!HasSong(track) || track->mPaused || !CrossFade(track, group, song, volume, fadeOut, fadeIn)) {
            if (HasSong(track)) sndSeqStop(track->mSeq);
            para.mFlags = SeqPlayPara::kVolume;
            para.mVolume = volume;
            para.mTime = fadeIn;
            para.mNumFaded = 0;
            track->mSeq = SongStart(group, song, &para);
        }
    } else {
        MusicPlayer* const player = track->mPlayer;
        const u8 number = track->mNumber;
        if (player->mCurrent > number) {
            if (HasSong(track)) sndSeqStop(*Seq(track));
            para.mFlags = SeqPlayPara::kVolume | SeqPlayPara::kPaused;
            para.mVolume = volume;
            para.mTime = 0;
            para.mNumFaded = 0;
            track->mSeq = SongStart(group, song, &para);
        } else {
            SwitchTo(track->mPlayer, track->mNumber, fadeOut, fadeIn);
            goto heard;
        }
    }
    track->mGroup = group;
    track->mSong = song;
    track->mVolume = volume;
    track->mLeast = least;
    track->mFadeIn = fadeIn;
    track->mNextSong = kNoSong;
    track->mTime = 0.0f;
}

void MusicTrackStop(MusicTrack* track, u16 fade, bool now) {
    if (!HasSong(track)) return;
    if (!now && track->mTime < track->mLeast) {
        track->mNextSong = kStopSong;
        track->mNextFade = fade;
        return;
    }
    if (track->mHeard) {
        sndSeqVolume(0, fade, *Seq(track), kSeqVolumeStop);
        track->mSeq = kNoSeq;
        track->mPaused = false;
        SwitchBelow(track->mPlayer, MusicHighestBelow(track->mPlayer, track->mNumber), fade, 500);
    } else {
        sndSeqStop(*Seq(track));
        track->mSeq = kNoSeq;
        track->mPaused = false;
    }
}

u8 MusicHighestBelow(MusicPlayer* player, u8 number) {
    u8 found = player->mLowest;
    while (number != player->mLowest) {
        if (MusicTrackWaits(&player->mTracks[number - 1])) {
            found = number - 1;
            break;
        }
        number--;
    }
    return found;
}

EXPANDED void MusicTrackPause(MusicTrack* track, u16 fade) {
    if (HasSong(track) && !track->mPaused) {
        if (track->mHeard && fade)
            sndSeqVolume(0, fade, track->mSeq, kSeqVolumeStop);
        else
            sndSeqStop(*Seq(track));
        track->mPaused = true;
    }
}

EXPANDED void MusicTrackResume(MusicTrack* track, u16 fade) {
    if (HasSong(track) && track->mHeard) {
        sndSeqStop(track->mSeq);
        SeqPlayPara para;
        para.mFlags = SeqPlayPara::kVolume;
        para.mVolume = track->mVolume;
        para.mTime = fade;
        para.mNumFaded = 0;
        track->mSeq = SongStart(track->mGroup, track->mSong, &para);
        track->mPaused = false;
    }
}

bool MusicTrackSong(const MusicTrack* track, u16* group, u16* song) {
    int last = -1;
    bool stops = false;
    for (int i = 0; i < track->mNumRequests; i++) {
        switch (track->mRequests[i].mKind) {
        case MusicRequest::kPlay:
            last = i;
            stops = false;
            break;
        case MusicRequest::kStop:
            last = -1;
            stops = true;
            break;
        }
    }
    if (last != -1 && (track->mSeq == kNoSeq || track->mTime >= track->mLeast)) {
        *group = track->mRequests[last].mPlay.mGroup;
        *song = track->mRequests[last].mPlay.mSong;
        return true;
    }
    if (stops || track->mSeq == kNoSeq) return false;
    *group = track->mGroup;
    *song = track->mSong;
    return true;
}

#pragma auto_inline off
void MusicTrackAsk(MusicTrack* track, u16 group, u16 song, u8 volume, u16 fadeOut, u16 fadeIn, f32 least) {
    if (track->mNumRequests < MusicTrack::kMostRequests) {
        MusicRequest* const request = &track->mRequests[track->mNumRequests++];
        request->mKind = MusicRequest::kPlay;
        request->mPlay.mGroup = group;
        request->mPlay.mSong = song;
        request->mPlay.mVolume = volume;
        request->mPlay.mFadeOut = fadeOut;
        request->mPlay.mFadeIn = fadeIn;
        request->mPlay.mLeast = least;
    }
}

#pragma auto_inline on

static inline void AskStop(MusicTrack* track, u16 fade, bool now) {
    if (track->mNumRequests < MusicTrack::kMostRequests) {
        MusicRequest* const request = &track->mRequests[track->mNumRequests++];
        request->mKind = MusicRequest::kStop;
        request->mStop.mFade = fade;
        request->mStop.mNow = now;
    }
}

void MusicTrackDoRequests(MusicTrack* track) {
    for (u8 i = 0; i < track->mNumRequests; i++) {
        const MusicRequest* const request = &track->mRequests[i];
        switch (request->mKind) {
        case MusicRequest::kPlay:
            MusicTrackPlay(track, request->mPlay.mGroup, request->mPlay.mSong, request->mPlay.mVolume,
                           request->mPlay.mFadeOut, request->mPlay.mFadeIn, request->mPlay.mLeast);
            break;
        case MusicRequest::kStop:
            MusicTrackStop(track, request->mStop.mFade, request->mStop.mNow);
            break;
        case MusicRequest::kPause:
            MusicTrackPause(track, request->mStop.mFade);
            break;
        case MusicRequest::kResume:
            MusicTrackResume(track, request->mStop.mFade);
            break;
        }
    }
    track->mNumRequests = 0;
}

bool MusicTrackWaits(const MusicTrack* track) {
    return track->mSeq != kNoSeq && track->mPaused;
}

void MusicTrackUpdate(MusicTrack* track, f32 dt) {
    if (!HasSong(track)) return;
    if (!track->mPaused && !sndSeqGetValid(track->mSeq)) {      // it has ended
        track->mSeq = kNoSeq;
        track->mPaused = false;
        if (track->mHeard) {
            if (track->mNextSong != kNoSong) {
                if (track->mNextSong != kStopSong) {
                    MusicTrackPlay(track, track->mNextGroup, track->mNextSong, track->mNextVolume, 0, track->mNextFade, 0.0f);
                } else {
                    MusicTrackStop(track, track->mNextFade, true);
                    track->mNextSong = kNoSong;
                }
            } else {
                SwitchBelow(track->mPlayer, MusicHighestBelow(track->mPlayer, track->mNumber), 0, 1);
            }
        }
    } else if (track->mTime >= track->mLeast) {
        if (track->mNextSong != kNoSong) {
            if (track->mNextSong != kStopSong) {
                MusicTrackPlay(track, track->mNextGroup, track->mNextSong, track->mNextVolume, track->mNextFade,
                               track->mNextFade, 0.0f);
            } else {
                MusicTrackStop(track, track->mNextFade, true);
                track->mNextSong = kNoSong;
            }
        } else {
            track->mTime += dt;
        }
    } else {
        track->mTime += dt;
    }
}

static inline void Init(MusicTrack* track, MusicPlayer* player, u8 number) {
    track->mPlayer = player;
    track->mNumber = number;
    track->mSeq = kNoSeq;
    track->mNextSong = kNoSong;
    track->mPaused = false;
    track->mHeard = false;
    track->mNumRequests = 0;
}

static inline void InitPlayer(MusicPlayer* player) {
    for (u8 i = 0; i < kNumMusicTracks; i++) Init(&player->mTracks[i], player, i);
    player->mKeepMusic = false;
    player->mCurrent = 0;
    player->mLowest = 0;
    Hear(&player->mTracks[0], 0);
}

void MusicInit() { InitPlayer(&gMusic); }

static inline bool Plays(const MusicTrack* track) {
    bool plays = false;
    if (sndSeqGetValid(track->mSeq) && !track->mPaused) plays = true;
    return plays;
}

static inline void StopTracks(MusicPlayer* player) {
    for (u8 i = 0; i < kNumMusicTracks; i++) {
        if (player->mKeepMusic && i == kTrackMusic) continue;
        player->mTracks[i].mNumRequests = 0;
        MusicTrackStop(&player->mTracks[i], 0, true);
    }
}

static inline bool TrackPlays(const MusicPlayer* player, u8 number) {
    bool plays = false;
    if (sndSeqGetValid(player->mTracks[number].mSeq) && !player->mTracks[number].mPaused) plays = true;
    return plays;
}

void MusicStopAll() {
    if (!gMusicOff) StopTracks(&gMusic);
    gMusic.mKeepMusic = false;
    u8 lowest = 0;
    const u8 old = gMusic.mLowest;
    if (old != lowest) {
        gMusic.mLowest = lowest;
        if (gMusic.mCurrent < lowest)
            SwitchTo(&gMusic, 0, 300, 0);
        else if (old > lowest && !TrackPlays(&gMusic, gMusic.mCurrent))
            SwitchTo(&gMusic, MusicHighestBelow(&gMusic, gMusic.mCurrent - 1), 0, 0);
    }
}

void MusicKeep() { gMusic.mKeepMusic = true; }

static inline void DoRequests(MusicPlayer* player) {
    for (s8 i = kNumMusicTracks - 1; i >= 0; i--) MusicTrackDoRequests(&player->mTracks[i]);
}

static inline void UpdateTracks(MusicPlayer* player, f32 dt) {
    for (s8 i = 0; i < kNumMusicTracks; i++) MusicTrackUpdate(&player->mTracks[i], dt);
}

void MusicUpdate(f32 dt) {
    DoRequests(&gMusic);
    UpdateTracks(&gMusic, dt);
}

void MusicPlay(u16 group, u16 song, u8 volume, u16 fadeOut, f32 least) {
    u16 oldSong, oldGroup;
    gMusicAsked = true;
    if (MusicTrackSong(&gMusic.mTracks[kTrackMusic], &oldGroup, &oldSong) && oldSong == song && oldGroup == group) return;
    if (gMusicOff) return;
    MusicTrackAsk(&gMusic.mTracks[kTrackMusic], group, song, volume, fadeOut == 0 ? 300 : fadeOut, fadeOut, least);
}

void MusicPlayPause(u16 group, u16 song, u8 volume, u16 fadeOut) {
    if (!gMusicOff) MusicTrackAsk(&gMusic.mTracks[kTrackPause], group, song, volume, fadeOut, 0, 0.0f);
}

void MusicStopMission(u16 fade) {
    if (!gMusicOff) AskStop(&gMusic.mTracks[kTrackMission], fade, true);
}

void MusicStop(u16 fade) {
    if (!gMusicOff) AskStop(&gMusic.mTracks[kTrackMusic], fade, false);
}

void MusicStopEvent() {
    if (!gMusicOff) AskStop(&gMusic.mTracks[kTrackEvent], 0, true);
}

void MusicStopPause(u16 fade) {
    if (!gMusicOff) AskStop(&gMusic.mTracks[kTrackPause], fade, true);
}

f32 MusicTime() {
    return gMusic.mTracks[kTrackMusic].mSeq != kNoSeq ? gMusic.mTracks[kTrackMusic].mTime : 0.0f;
}

bool MusicPlays() { return Plays(&gMusic.mTracks[kTrackMusic]); }

void MusicPlayScene(u16 group, u16 song, u8 volume, u16 fade, f32 least) {
    MusicTrack* const track = &gMusic.mTracks[kTrackScene];
    u16 oldSong, oldGroup;
    if (MusicTrackSong(track, &oldGroup, &oldSong) && oldSong == song && oldGroup == group) return;
    if (gMusicOff) return;
    MusicTrackAsk(track, group, song, volume, fade, fade, least);
}

void MusicStopScene(u16 fade) {
    if (!gMusicOff) AskStop(&gMusic.mTracks[kTrackScene], fade, false);
}

extern const SongName gScriptSongs[];

void MusicSongName(u16 number, u16* group, u16* song) {
    *group = gScriptSongs[number].mGroup;
    *song = gScriptSongs[number].mSong;
}

static inline void PlayMission(u16 group, u16 song, u8 volume, u16 fade) {
    if (!gMusicOff) MusicTrackAsk(&gMusic.mTracks[kTrackMission], group, song, volume, fade, fade, 0.0f);
}

void MusicScriptMission(u16 number, u8 volume, f32 fade) {
    u16 song, group;
    MusicSongName(number, &group, &song);
    PlayMission(group, song, volume, u16(1000.0f * fade));
}

static inline void PlayEvent(u16 group, u16 song, u8 volume) {
    if (!gMusicOff) MusicTrackAsk(&gMusic.mTracks[kTrackEvent], group, song, volume, 500, 0, 0.0f);
}

void MusicScriptEvent(u16 number, u8 volume) {
    u16 song, group;
    MusicSongName(number, &group, &song);
    PlayEvent(group, song, volume);
}

void MusicScriptPlay(u16 number, u8 volume, f32 fade, f32 least) {
    u16 group, song;
    MusicSongName(number, &group, &song);
    MusicPlay(group, song, volume, u16(1000.0f * fade), least);
}

void MusicScriptStop(f32 fade) { MusicStop(u16(1000.0f * fade)); }
