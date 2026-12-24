#include "Musyx/Seq.hpp"

#include "Musyx/Groups.hpp"
#include "Musyx/MidiCtrl.hpp"
#include "Musyx/Synth.hpp"
#include "Musyx/Voices.hpp"
#include "Sdk/MathF.hpp"
#include "System/Runtime.hpp"

SeqNote gSeqNotes[kMostNotes];
Seq gSeqs[kMostSongs];
u16 gSeqPriorities[kMostSongs][kSongChannels];
Seq* gSeqsPlaying;
Seq* gSeqsPaused;
Seq* gSeqsFree;
u32 gSeqNextId;
u8 gSeqFadesOut;
u32 gSeqIndex;
SeqNote* gSeqNotesFree;
Seq* gSeq;

void SeqFreeNotes(Seq* seq) {
    SeqNote* note;
    SeqNote* next;
    for (u32 i = 0; i < 2; i++) {
        if ((note = seq->mNotes[i]) != nullptr) {
            while ((next = note->mNext) != nullptr) note = next;
            if (gSeqNotesFree) {
                note->mNext = gSeqNotesFree;
                gSeqNotesFree->mPrev = note;
            }
            gSeqNotesFree = seq->mNotes[i];
            seq->mNotes[i] = nullptr;
        }
    }
    if ((note = seq->mReleased) != nullptr) {
        while ((next = note->mNext) != nullptr) note = next;
        if (gSeqNotesFree) {
            note->mNext = gSeqNotesFree;
            gSeqNotesFree->mPrev = note;
        }
        gSeqNotesFree = seq->mReleased;
        seq->mReleased = nullptr;
    }
}

SeqNote* SeqNewNote(s32 end, u8 section) {
    SeqNote* note;
    if ((note = gSeqNotesFree) != nullptr) {
        if ((gSeqNotesFree = note->mNext) != nullptr) gSeqNotesFree->mPrev = nullptr;
        note->mEnd = end;
        note->mSection = section;
        note->mTimeIndex = gSeq->mSections[section].mTimeIndex;
        SeqNote* other;
        SeqNote* last = nullptr;
        for (other = gSeq->mNotes[note->mTimeIndex]; other; other = other->mNext) {
            if (other->mEnd > note->mEnd) {
                note->mNext = other;
                if ((note->mPrev = last) != nullptr) {
                    last->mNext = note;
                } else {
                    gSeq->mNotes[note->mTimeIndex] = note;
                }
                other->mPrev = note;
                return note;
            }
            last = other;
        }
        if ((note->mPrev = last) != nullptr) {
            last->mNext = note;
        } else {
            gSeq->mNotes[note->mTimeIndex] = note;
        }
        note->mNext = nullptr;
    }
    return note;
}

u32 SeqEndNotes() {
    SeqNote* note;
    for (u32 i = 0; i < 2; i++) {
        if ((note = gSeq->mNotes[i]) != nullptr) {
            while (note->mEnd <= gSeq->mSections[note->mSection].mTime[i].mTicks) {
                SynthKeyOff(note->mVoice);
                if ((gSeq->mNotes[i] = note->mNext) != nullptr) gSeq->mNotes[i]->mPrev = nullptr;
                if ((note->mNext = gSeq->mReleased) != nullptr) gSeq->mReleased->mPrev = note;
                gSeq->mReleased = note;
                if ((note = gSeq->mNotes[i]) == nullptr) break;
            }
        }
    }
    u32 any = true;
    if (!gSeq->mNotes[0] && !gSeq->mNotes[1]) any = false;
    return any;
}

void SeqEndAllNotes() {
    SeqNote* note;
    SeqNote* next;
    for (u32 i = 0; i < 2; i++) {
        for (note = gSeq->mNotes[i]; note; note = next) {
            next = note->mNext;
            SynthKeyOff(note->mVoice);
            if ((gSeq->mNotes[i] = note->mNext) != nullptr) gSeq->mNotes[i]->mPrev = nullptr;
            if ((note->mNext = gSeq->mReleased) != nullptr) gSeq->mReleased->mPrev = note;
            gSeq->mReleased = note;
        }
    }
}

void SeqFreeNote(SeqNote* note) {
    if (note->mNext) note->mNext->mPrev = note->mPrev;
    if (note->mPrev) {
        note->mPrev->mNext = note->mNext;
    } else {
        gSeq->mReleased = note->mNext;
    }
    if ((note->mNext = gSeqNotesFree) != nullptr) gSeqNotesFree->mPrev = note;
    note->mPrev = nullptr;
    gSeqNotesFree = note;
}

SeqId SeqNewId(u32 index) {
    u32 id;
    do {
        Seq* seq;
        id = gSeqNextId++;
        gSeqNextId &= ~kSeqWaits;
        for (seq = gSeqsPlaying; seq; seq = seq->mNext) {
            if (seq->mId == id) {
                id = kNoSeq;
                break;
            }
        }
        for (seq = gSeqsPaused; seq; seq = seq->mNext) {
            if (seq->mId == id) {
                id = kNoSeq;
                break;
            }
        }
    } while (id == kNoSeq);
    gSeqs[index].mId = id;
    return id;
}

u32 SeqFind(SeqId id) {
    Seq* seq;
    for (seq = gSeqsPlaying; seq; seq = seq->mNext) {
        if (seq->mId == (id & ~kSeqWaits)) return seq->mIndex | (id & kSeqWaits);
    }
    for (seq = gSeqsPaused; seq; seq = seq->mNext) {
        if (seq->mId == (id & ~kSeqWaits)) return seq->mIndex | (id & kSeqWaits);
    }
    return kNoSeq;
}

static inline void SetControl14(u8 control, u8 channel, u16 value) {
    fn_80023AF4(control, channel, gSeqIndex, value);
}

static inline void SetProgram(Seq* seq, u32 program, u8 channel) {
    gSeqPriorities[gSeqIndex][channel] = 0xFFFF;
    if (channel != 9) {
        if ((program = seq->mPageOf[program]) != 0xFF) {
            seq->mPrograms[channel].mMacro = seq->mPages[program].mMacro;
            seq->mPrograms[channel].mPriority = seq->mPages[program].mPriority;
            seq->mPrograms[channel].mMostVoices = seq->mPages[program].mMostVoices;
        }
    } else {
        if ((program = seq->mDrumPageOf[program]) != 0xFF) {
            seq->mPrograms[channel].mMacro = seq->mDrumPages[program].mMacro;
            seq->mPrograms[channel].mPriority = seq->mDrumPages[program].mPriority;
            seq->mPrograms[channel].mMostVoices = seq->mDrumPages[program].mMostVoices;
        }
    }
}

void SeqMoveToPaused(Seq* seq);
void SeqStartTracks();

static inline void MapPages(Seq* seq, SongPage* page) {
    u8 number;
    for (number = 0; number < 128; number++) seq->mPageOf[number] = 0xFF;
    for (number = 0; page->mProgram != 0xFF; number++, page++) seq->mPageOf[page->mProgram] = number;
}

static inline void MapDrums(Seq* seq, SongPage* page) {
    u8 number;
    for (number = 0; number < 128; number++) seq->mDrumPageOf[number] = 0xFF;
    for (number = 0; page->mProgram != 0xFF; number++, page++) seq->mDrumPageOf[page->mProgram] = number;
}

SeqId SeqStart(SongPage* pages, SongPage* drumPages, MidiSetup* setup, SongData* data, SeqPlayPara* para, u8 studio,
               u16 group) {
    long i;
    Seq* seq;
    Seq* now;
    if ((seq = gSeqsFree) == nullptr) return kNoSeq;
    if ((gSeqsFree = seq->mNext) != nullptr) gSeqsFree->mPrev = nullptr;
    if ((seq->mNext = gSeqsPlaying) != nullptr) gSeqsPlaying->mPrev = seq;
    seq->mPrev = nullptr;
    gSeqsPlaying = seq;
    seq->mState = Seq::kPlays;
    for (i = 0; i < 16; i++) seq->mSections[i].mEvents = nullptr;
    const u32 index = seq->mIndex;
    seq->mFadeWaits = 0;
    seq->mPages = pages;
    seq->mDrumPages = drumPages;
    seq->mData = data;
    seq->mGroup = group;

    MapPages(seq, seq->mPages);
    MapDrums(seq, seq->mDrumPages);
    seq->mVolGroup = index + 23;
    for (i = 0; i < kSongTracks; i++) seq->mTrackVolGroup[i] = seq->mVolGroup;
    seq->mStudio = studio;
    if (!para) {
        seq->mTrackMute[0] = 0xFFFFFFFF;
        seq->mTrackMute[1] = 0xFFFFFFFF;
        for (i = 0; i < 16; i++) seq->mSections[i].mSpeed = 0x100;
        SynthVolume(127, 0, seq->mVolGroup, 0, kNoSeq);
    } else {
        if (para->mFlags & SeqPlayPara::kTrackMute) {
            seq->mTrackMute[0] = para->mTrackMute[0];
            seq->mTrackMute[1] = para->mTrackMute[1];
        } else {
            seq->mTrackMute[0] = 0xFFFFFFFF;
            seq->mTrackMute[1] = 0xFFFFFFFF;
        }
        if (para->mFlags & SeqPlayPara::kSpeed) {
            for (i = 0; i < 16; i++) seq->mSections[i].mSpeed = para->mSpeed;
        } else {
            for (i = 0; i < 16; i++) seq->mSections[i].mSpeed = 0x100;
        }
        if (para->mFlags & SeqPlayPara::kSeqVolDef) {
            for (i = 0; i < para->mNumSeqVolDefs; i++) {
                seq->mTrackVolGroup[para->mSeqVolDefs[i * 2]] = para->mSeqVolDefs[i * 2 + 1];
                SynthSetGroupKind(para->mSeqVolDefs[i * 2 + 1], 0);
            }
        }
        if (para->mFlags & SeqPlayPara::kVolume) {
            SynthVolume(para->mVolume, para->mTime, seq->mVolGroup, 0, kNoSeq);
            for (i = 0; i < para->mNumFaded; i++) {
                SynthVolume(para->mVolume, para->mTime, para->mFaded[i], 0, kNoSeq);
            }
        }
    }

    if (data->mInfo & SongData::kLoopsPerSection) {
        seq->mSectionOf = reinterpret_cast<u8*>(data->mSections + u32(data));
    } else {
        seq->mSectionOf = nullptr;
    }
    u32 bpm = data->mInfo & SongData::kBpm;
    if (!(data->mInfo & SongData::kFineTempo)) bpm <<= 10;
    for (i = 0; i < 16; i++) {
        seq->mSections[i].mBpm = bpm;
        SynthSetTempo(bpm >> 10, index, i);
        if (data->mTempos) {
            seq->mSections[i].mTempos = reinterpret_cast<SongTempo*>(data->mTempos + u32(data));
            seq->mSections[i].mTempo = seq->mSections[i].mTempos;
        } else {
            seq->mSections[i].mTempos = nullptr;
        }
        seq->mSections[i].mNoLoop = false;
        seq->mSections[i].mLoops = 0;
    }

    const u32* const tracks = reinterpret_cast<u32*>(data->mTracks + u32(data));
    for (i = 0; i < kSongTracks; i++) {
        gSynthTrackVolume[i] = 127;
        seq->mPatterns[i].mNote = nullptr;
        if (tracks[i]) {
            seq->mTracks[i].mNow = seq->mTracks[i].mFirst = reinterpret_cast<SongEntry*>(u32(data) + tracks[i]);
        } else {
            seq->mTracks[i].mNow = seq->mTracks[i].mFirst = nullptr;
        }
    }
    seq->mNotes[0] = nullptr;
    seq->mNotes[1] = nullptr;
    seq->mReleased = nullptr;

    for (i = 0; i < kSongChannels; i++) fn_80023C1C(i, index, 1);
    for (i = 0; i < kSongChannels; i++) seq->mPrograms[i].mMacro = 0xFFFF;
    for (i = 0; i < kSongChannels; i++) fn_80023FE8(i, index);
    if (setup) {
        for (i = 0; i < kSongChannels; i++) {
            SetProgram(seq, setup->mChannels[i][0], i);
            fn_80023524(7, i, index, setup->mChannels[i][1]);
            fn_80023524(10, i, index, setup->mChannels[i][2]);
            fn_80023524(0x5B, i, index, setup->mChannels[i][3]);
            fn_80023524(0x5D, i, index, setup->mChannels[i][4]);
        }
    }
    for (i = 0; i < kSongChannels; i++) gSeqPriorities[index][i] = 0xFFFF;
    for (i = 0; i < 16; i++) {
        seq->mSections[i].mTime[0].mTicks = 0;
        seq->mSections[i].mTime[0].mPart = 0;
        seq->mSections[i].mTime[1].mTicks = 0;
        seq->mSections[i].mTime[1].mPart = 0;
        seq->mSections[i].mTimeIndex = 0;
    }
    seq->mReleasedCheck = 0;
    if (para && para->mFlags & SeqPlayPara::kPaused) SeqMoveToPaused(seq);

    now = gSeq;
    gSeq = seq;
    SeqStartTracks();
    gSeq = now;
    return SeqNewId(index);
}

void SeqUpdateTempo(u8 section) {
    SeqSection* const its = &gSeq->mSections[section];
    if (its->mTempos) {
        const SongTempo* tempo;
        while ((tempo = its->mTempo)->mTime != kNoTime) {
            if (tempo->mTime > its->mTime[its->mTimeIndex].mTicks) break;
            if (gSeq->mData->mInfo & SongData::kFineTempo) {
                SynthSetTempo((its->mBpm = its->mTempo->mBpm) >> 10, gSeqIndex, section);
            } else {
                SynthSetTempo(its->mTempo->mBpm, gSeqIndex, section);
                its->mBpm = its->mTempo->mBpm << 10;
            }
            its->mTempo++;
        }
    }
}

void SeqMoveToPaused(Seq* seq) {
    if (seq->mPrev) {
        seq->mPrev->mNext = seq->mNext;
    } else {
        gSeqsPlaying = seq->mNext;
    }
    if (seq->mNext) seq->mNext->mPrev = seq->mPrev;
    if ((seq->mNext = gSeqsPaused) != nullptr) gSeqsPaused->mPrev = seq;
    seq->mPrev = nullptr;
    gSeqsPaused = seq;
    seq->mState = Seq::kPaused;
}

static void StopNotes(Seq* seq) {
    SeqNote* note;
    u32 i;
    for (i = 0; i < 2; i++) {
        for (note = seq->mNotes[i]; note; note = note->mNext) SynthVoiceKillId(note->mVoice);
    }
    for (note = seq->mReleased; note; note = note->mNext) SynthVoiceKillId(note->mVoice);
}

void SeqPause(SeqId id) {
    id = SeqFind(id);
    if (id == kNoSeq) return;
    if (!(id & kSeqWaits)) {
        Seq* const seq = &gSeqs[id];
        if (seq->mState == Seq::kPlays) {
            SeqMoveToPaused(seq);
            StopNotes(seq);
            SeqFreeNotes(seq);
        }
    } else {
        Seq* const seq = &gSeqs[id & ~kSeqWaits];
        if (seq->mState != Seq::kFree) seq->mFade.mFlags |= 8;
    }
}

void SeqStop(SeqId id) {
    id = SeqFind(id);
    if (id == kNoSeq) return;
    if (!(id & kSeqWaits)) {
        Seq* const seq = &gSeqs[id];
        switch (seq->mState) {
        case Seq::kPlays:
            if (seq->mPrev) {
                seq->mPrev->mNext = seq->mNext;
            } else {
                gSeqsPlaying = seq->mNext;
            }
            StopNotes(&gSeqs[id]);
            SeqFreeNotes(seq);
            break;
        case Seq::kPaused:
            if (seq->mPrev) {
                seq->mPrev->mNext = seq->mNext;
            } else {
                gSeqsPaused = seq->mNext;
            }
            break;
        }
        if (seq->mNext) seq->mNext->mPrev = seq->mPrev;
        seq->mState = Seq::kFree;
        if (gSeqsFree) gSeqsFree->mPrev = seq;
        seq->mNext = gSeqsFree;
        seq->mPrev = nullptr;
        gSeqsFree = seq;
    } else {
        Seq* const seq = &gSeqs[id & ~kSeqWaits];
        if (seq->mState != Seq::kFree) seq->mFadeId = nullptr;
    }
}

// Goes on with the next one of a song that SeqStop has just put among the free ones: when a group has two songs, the
// second one keeps playing.
void SeqStopGroup(u16 group) {
    Seq* seq;
    for (seq = gSeqsPlaying; seq; seq = seq->mNext) {
        if (seq->mGroup == group) SeqStop(seq->mId);
    }
    for (seq = gSeqsPaused; seq; seq = seq->mNext) {
        if (seq->mGroup == group) SeqStop(seq->mId);
    }
}

void SeqSetSpeed(SeqId id, u16 speed) {
    id = SeqFind(id);                           // is not looked at: a song that is over writes far outside of gSeqs
    if (!(id & kSeqWaits)) {
        for (u32 i = 0; i < 16; i++) gSeqs[id].mSections[i].mSpeed = speed;
    } else {
        id &= ~kSeqWaits;
        gSeqs[id].mFade.mFlags |= 0x20;
        gSeqs[id].mFade.mSpeed = speed;
    }
}

void SeqContinue(SeqId id) {
    id = SeqFind(id);                           // the same here
    if (!(id & kSeqWaits)) {
        Seq* const seq = &gSeqs[id];
        if (seq->mState == Seq::kPaused) {
            if (seq->mPrev) {
                seq->mPrev->mNext = seq->mNext;
            } else {
                gSeqsPaused = seq->mNext;
            }
            if (seq->mNext) seq->mNext->mPrev = seq->mPrev;
            if ((seq->mNext = gSeqsPlaying) != nullptr) gSeqsPlaying->mPrev = seq;
            seq->mPrev = nullptr;
            gSeqsPlaying = seq;
            seq->mState = Seq::kPlays;
        }
    } else {
        id &= ~kSeqWaits;
        gSeqs[id].mFade.mFlags &= ~8;
    }
}

void SeqSetTrackMute(SeqId id, u32 low, u32 high) {
    id = SeqFind(id);
    if (id == kNoSeq) return;
    if (!(id & kSeqWaits)) {
        gSeqs[id].mTrackMute[0] = low;
        gSeqs[id].mTrackMute[1] = high;
    } else {
        id &= ~kSeqWaits;
        gSeqs[id].mFade.mFlags |= 0x10;
        gSeqs[id].mFade.mTrackMute[0] = low;
        gSeqs[id].mFade.mTrackMute[1] = high;
    }
}

void SeqSetVolume(u8 volume, u16 time, SeqId id, u8 mode) {
    const SeqId given = id;
    id = SeqFind(id);
    if (id == kNoSeq) return;
    if (!(id & kSeqWaits)) {
        SynthVolume(volume, time, gSeqs[id].mVolGroup, mode, given);
        for (u32 i = 0; i < kSongTracks; i++) {
            if (gSeqs[id].mTrackVolGroup[i] != gSeqs[id].mVolGroup) {
                SynthVolume(volume, time, gSeqs[id].mTrackVolGroup[i], 0, kNoSeq);
            }
        }
    } else {
        id &= ~kSeqWaits;
        switch (mode & 0xF) {
        case kSeqVolumeContinue:
            gSeqs[id].mFade.mVolume = volume;
            break;
        case kSeqVolumeStop:
            gSeqs[id].mFadeId = nullptr;
            break;
        case kSeqVolumePause:
            gSeqs[id].mFade.mFlags |= 8;
            gSeqs[id].mFade.mVolume = volume;
            break;
        case 3:
            gSeqs[id].mFade.mFlags |= 0x80;
            gSeqs[id].mFade.mVolume = volume;
            break;
        }
    }
}

void SeqCrossFadeNow(SeqCrossFade* fade, SeqId* id, u8 inside) {
    SeqPlayPara para;
    const u32 old = SeqFind(fade->mOld);
    if (fade->mFlags & 4) {
        Seq* const seq = &gSeqs[old];
        seq->mFade = *fade;
        seq->mFadeWaits = true;
        seq->mFadeId = id;
        seq->mFade.mFlags &= ~4;
        *id = fade->mOld | kSeqWaits;
        return;
    }

    if (inside) {
        const u16 time = fade->mOldTime < 5 ? 5 : fade->mOldTime;
        if (fade->mFlags & 1) {
            SeqSetVolume(0, time, fade->mOld, kSeqVolumePause);
        } else if (fade->mFlags & 0x40) {
            SeqSetVolume(0, time, fade->mOld, 3);
        } else {
            SeqSetVolume(0, time, fade->mOld, kSeqVolumeStop);
        }
    } else {
        if (fade->mFlags & 1) {
            sndSeqVolume(0, fade->mOldTime, fade->mOld, kSeqVolumePause);
        } else if (fade->mFlags & 0x40) {
            sndSeqVolume(0, fade->mOldTime, fade->mOld, 3);
        } else {
            sndSeqVolume(0, fade->mOldTime, fade->mOld, kSeqVolumeStop);
        }
    }
    if (!id) return;

    if (fade->mFlags & 2) {
        if (SeqFind(fade->mNew) != kNoSeq) {
            if (inside) {
                SeqContinue(fade->mNew);
                SeqSetVolume(fade->mVolume, fade->mNewTime, fade->mNew, kSeqVolumeContinue);
                if (fade->mFlags & 0x10) SeqSetTrackMute(fade->mNew, fade->mTrackMute[0], fade->mTrackMute[1]);
                if (fade->mFlags & 0x20) SeqSetSpeed(fade->mNew, fade->mSpeed);
            } else {
                sndSeqContinue(fade->mNew);
                sndSeqVolume(fade->mVolume, fade->mNewTime, fade->mNew, kSeqVolumeContinue);
                if (fade->mFlags & 0x10) sndSeqMute(fade->mNew, fade->mTrackMute[0], fade->mTrackMute[1]);
                if (fade->mFlags & 0x20) sndSeqSpeed(fade->mNew, fade->mSpeed);
            }
            *id = fade->mNew;
        } else {
            *id = kNoSeq;
        }
    } else {
        para.mFlags = SeqPlayPara::kVolume;
        if (fade->mFlags & 8) para.mFlags |= SeqPlayPara::kPaused;
        if (fade->mFlags & 0x20) {
            para.mFlags |= SeqPlayPara::kSpeed;
            para.mSpeed = fade->mSpeed;
        }
        if (fade->mFlags & 0x10) {
            para.mFlags |= SeqPlayPara::kTrackMute;
            para.mTrackMute[0] = fade->mTrackMute[0];
            para.mTrackMute[1] = fade->mTrackMute[1];
        }
        para.mTime = fade->mNewTime;
        para.mVolume = fade->mVolume;
        para.mNumFaded = 0;
        if (inside) {
            if ((*id = GroupPlaySong(fade->mGroup, fade->mSong, fade->mData, &para, true, fade->mStudio)) != kNoSeq) {
                if (fade->mFlags & 0x80) SeqSetTrackMute(*id, 0, 0);
            }
        } else {
            if ((*id = sndSeqPlayEx(fade->mGroup, fade->mSong, fade->mData, &para, fade->mStudio)) != kNoSeq) {
                if (fade->mFlags & 0x80) sndSeqMute(*id, 0, 0);
            }
        }
    }
}

// Two numbers, of 7 or 15 bits: the time to the next change and how large it is.
u8* SeqReadStream(u8* data, u16* time, s16* delta) {
    u8 first = data[0];
    u8 second = data[1];
    if (first == 0x80 && second == 0) return nullptr;
    if (first & 0x80) {
        *time = (first & 0x7F) << 8 | second;
        data += 2;
    } else {
        *time = first;
        data++;
    }
    first = data[0];
    second = data[1];
    s16 value;
    if (first & 0x80) {
        value = (first & 0x7F) << 8 | second;
        value <<= 1;
        value >>= 1;
        *delta = value;
        data += 2;
    } else {
        value = first;
        value <<= 9;
        value >>= 9;
        *delta = value;
        data++;
    }
    return data;
}

SeqEvent* SeqNextEvent(u8 number) {
    SeqTrack* const track = &gSeq->mTracks[number];
    SeqPattern* const pattern = &gSeq->mPatterns[number];
    if (track->mNow) {
        SeqEvent* const event = &gSeq->mEvents[number];
        event->mTrack = number;
        event->mPattern = pattern;
        {
            if (!pattern->mNote) {
            nextEntry:
                if (track->mNow->mPattern == SongEntry::kEnd) {
                    track->mNow = nullptr;
                    return nullptr;
                }
                if (track->mNow->mPattern == SongEntry::kLoop) {
                    if (!gSeq->mSectionOf) {
                        if (gSeq->mSections[0].mNoLoop) {
                            track->mNow = nullptr;
                            return nullptr;
                        }
                    } else if (gSeq->mSections[gSeq->mSectionOf[number]].mNoLoop) {
                        track->mNow = nullptr;
                        return nullptr;
                    }
                    event->mKind = SeqEvent::kLoop;
                    event->mTime = track->mNow->mTime;
                    track->mNow = &track->mFirst[track->mNow->mLoopTo];
                    return event;
                }
                event->mKind = SeqEvent::kPattern;
                event->mTime = track->mNow->mTime;
                event->mEntry = track->mNow;
                track->mNow++;
                return event;
            }

            const u32 pitchBend = pattern->mPitchBend.mTime;
            const u32 modulation = pattern->mModulation.mTime;
            for (;;) {
                const u32 time = pattern->mNote->mTime + pattern->mTime;
                if (time < pitchBend) {
                    if (time >= modulation) goto modulate;
                    if (pattern->mNote->mKey == 0xFF && pattern->mNote->mVelocity == 0xFF) {
                        pattern->mNote = nullptr;
                        goto nextEntry;
                    }
                    event->mNote = pattern->mNote;
                    pattern->mTime = time;
                    if (pattern->mNote->mKey & 0x80) {
                        pattern->mNote = reinterpret_cast<SongNote*>(&pattern->mNote->mLength);
                    } else if ((pattern->mNote->mKey | pattern->mNote->mVelocity) == 0) {
                        pattern->mNote = reinterpret_cast<SongNote*>(&pattern->mNote->mLength);
                        continue;
                    } else {
                        pattern->mNote++;
                    }
                    event->mKind = SeqEvent::kNote;
                    event->mTime = time + pattern->mStart;
                } else if (pitchBend < modulation) {
                    event->mTime = pitchBend + pattern->mStart;
                    event->mKind = SeqEvent::kPitchBend;
                } else {
                modulate:
                    event->mTime = modulation + pattern->mStart;
                    event->mKind = SeqEvent::kModulation;
                }
                return event;
            }
        }
    }
    return nullptr;
}

void SeqInsertEvent(SeqSection* section, SeqEvent* event) {
    SeqEvent* other;
    SeqEvent* last = nullptr;
    for (other = section->mEvents; other; other = other->mNext) {
        if (other->mTime > event->mTime) {
            event->mNext = other;
            if ((event->mPrev = last) != nullptr) {
                last->mNext = event;
            } else {
                section->mEvents = event;
            }
            other->mPrev = event;
            return;
        }
        last = other;
    }
    if ((event->mPrev = last) != nullptr) {
        last->mNext = event;
    } else {
        section->mEvents = event;
    }
    event->mNext = nullptr;
}

SeqEvent* SeqDoEvent(SeqEvent* event, u8 section, u32* loops) {
    u8 channel;
    u16 macro;
    SongEntry* entry;
    SeqPattern* pattern;
    switch (event->mKind) {
    case SeqEvent::kPattern: {
        entry = event->mEntry;
        pattern = &gSeq->mPatterns[event->mTrack];
        const u32* const patterns = reinterpret_cast<u32*>(gSeq->mData->mPatterns + u32(gSeq->mData));
        SongPattern* const from = reinterpret_cast<SongPattern*>(u32(gSeq->mData) + patterns[entry->mPattern]);
        pattern->mNote = reinterpret_cast<SongNote*>(from + 1);
        pattern->mTime = 0;
        pattern->mStart = entry->mTime;
        pattern->mEntry = entry;

        if (from->mPitchBends) {
            u16 time;
            u8* const changes = reinterpret_cast<u8*>(from->mPitchBends + u32(gSeq->mData));
            pattern->mPitchBend.mNext = SeqReadStream(changes, &time, &pattern->mPitchBend.mDelta);
            pattern->mPitchBend.mTime = time;
        } else {
            pattern->mPitchBend.mTime = kFarAway;
        }
        pattern->mPitchBend.mValue = 0x2000;
        if (from->mModulations) {
            u16 time;
            u8* const changes = reinterpret_cast<u8*>(from->mModulations + u32(gSeq->mData));
            pattern->mModulation.mNext = SeqReadStream(changes, &time, &pattern->mModulation.mDelta);
            pattern->mModulation.mTime = time;
        } else {
            pattern->mModulation.mTime = kFarAway;
        }
        pattern->mModulation.mValue = 0;

        pattern->mChannel = reinterpret_cast<u8*>(gSeq->mData->mChannels + u32(gSeq->mData))[event->mTrack];
        if (entry->mProgram != 0xFF) SetProgram(gSeq, entry->mProgram, pattern->mChannel);
        if (entry->mVelocity != 0xFF) fn_80023524(7, pattern->mChannel, gSeqIndex, entry->mVelocity);
        break;
    }
    case SeqEvent::kNote: {
        SongNote* const note = event->mNote;
        s32 key = note->mKey;
        s32 velocity = note->mVelocity;
        pattern = event->mPattern;
        channel = pattern->mChannel;
        if (key & 0x80) {
            switch (velocity) {
            case 0:
                SetProgram(gSeq, key & 0x7F, channel);
                break;
            case 1:
                fn_80023524(0x82, channel, gSeqIndex, key & 0x7F);
                break;
            default:
                if ((velocity & 0x80) == 0x80) {
                    switch (velocity & 0x7F) {
                    case 0x68:
                        if (gSeq->mFadeWaits) {
                            SeqCrossFadeNow(&gSeq->mFade, gSeq->mFadeId, true);
                            gSeq->mFadeWaits = false;
                        }
                        break;
                    case 0x69:
                        gSeqPriorities[gSeqIndex][channel] = key & 0x7F;
                        break;
                    case 0x6A:
                        gSeqPriorities[gSeqIndex][channel] = (key & 0x7F) + 0x80;
                        break;
                    case 0x79:
                        fn_80023C1C(channel, gSeqIndex, 0);
                        break;
                    case 0x7B:
                        SeqEndAllNotes();
                        break;
                    default:
                        fn_80023524(velocity & 0x7F, channel, gSeqIndex, key & 0x7F);
                        break;
                    }
                }
                break;
            }
            break;
        }
        if (!(gSeq->mTrackMute[event->mTrack / 32] & 1 << (event->mTrack & 31))) break;
        if ((macro = gSeq->mPrograms[channel].mMacro) == 0xFFFF) break;
        key += pattern->mEntry->mNotes.mTranspose;
        key = key > 127 ? 127 : key < 0 ? 0 : key;
        velocity += pattern->mEntry->mNotes.mVolume;
        velocity = velocity > 127 ? 127 : velocity < 0 ? 0 : velocity;
        SeqNote* const its = SeqNewNote(event->mTime + note->mLength, section);
        if (!its) break;
        if ((its->mVoice = SynthStart(macro, gSeq->mPrograms[channel].mPriority, gSeq->mPrograms[channel].mMostVoices,
                                      key, velocity, 0x40, channel, gSeqIndex, section, 0, event->mTrack,
                                      gSeq->mTrackVolGroup[event->mTrack], gSeqFadesOut ? -1 : 0, gSeq->mStudio,
                                      gSynthItdDefault[gSeq->mStudio].mMusic)) != kNoVoiceId) {
            break;
        }
        if (its->mNext) its->mNext->mPrev = its->mPrev;
        if (its->mPrev) {
            its->mPrev->mNext = its->mNext;
        } else {
            gSeq->mNotes[its->mTimeIndex] = its->mNext;
        }
        if ((its->mNext = gSeqNotesFree) != nullptr) gSeqNotesFree->mPrev = its;
        its->mPrev = nullptr;
        gSeqNotesFree = its;
        break;
    }
    case SeqEvent::kPitchBend:
        pattern = event->mPattern;
        pattern->mPitchBend.mValue += pattern->mPitchBend.mDelta;
        if (pattern->mPitchBend.mNext) {
            u16 time;
            pattern->mPitchBend.mNext = SeqReadStream(pattern->mPitchBend.mNext, &time, &pattern->mPitchBend.mDelta);
            pattern->mPitchBend.mTime += time;
        } else {
            pattern->mPitchBend.mTime = kFarAway;
        }
        SetControl14(0x80, pattern->mChannel, pattern->mPitchBend.mValue);
        break;
    case SeqEvent::kModulation:
        pattern = event->mPattern;
        pattern->mModulation.mValue += pattern->mModulation.mDelta;
        if (pattern->mModulation.mNext) {
            u16 time;
            pattern->mModulation.mNext = SeqReadStream(pattern->mModulation.mNext, &time, &pattern->mModulation.mDelta);
            pattern->mModulation.mTime += time;
        } else {
            pattern->mModulation.mTime = kFarAway;
        }
        SetControl14(1, pattern->mChannel, pattern->mModulation.mValue);
        break;
    case SeqEvent::kLoop:
        *loops |= 1;
        return nullptr;
    }
    return SeqNextEvent(event->mTrack);
}

void SeqStartTracks() {
    u32 i;
    SeqEvent* event;
    if (!gSeq->mSectionOf) {
        for (i = 0; i < kSongTracks; i++) {
            if ((event = SeqNextEvent(i)) != nullptr) SeqInsertEvent(&gSeq->mSections[0], event);
        }
    } else {
        for (i = 0; i < kSongTracks; i++) {
            if ((event = SeqNextEvent(i)) != nullptr) SeqInsertEvent(&gSeq->mSections[gSeq->mSectionOf[i]], event);
        }
    }
}

void SeqRestartTracks(u8 section) {
    u32 i;
    SeqEvent* event;
    if (!gSeq->mSectionOf) {
        for (i = 0; i < kSongTracks; i++) {
            if ((event = SeqNextEvent(i)) != nullptr) SeqInsertEvent(&gSeq->mSections[0], event);
        }
    } else {
        for (i = 0; i < kSongTracks; i++) {
            if (section == gSeq->mSectionOf[i]) {
                if ((event = SeqNextEvent(i)) != nullptr) SeqInsertEvent(&gSeq->mSections[section], event);
            }
        }
    }
}

// Both compilers go through the game's functions for this.
#ifdef __MWERKS__
#define CUT(x) f32(s64(x))
#else
#define CUT(x) fn_8004FABC(fn_8004FB70(x))
#define __fabs __builtin_fabsf
#endif

static inline f32 Remainder(f32 x, f32 whole) {
    f32 y = whole;
    if (__fabs(y) > __fabs(x)) return x;
    return x - y * CUT(x / y);
}

// How many ticks the milliseconds are, in 1/65536
static inline void SetStep(SeqSection* section, u32 step) {
    const f32 now = f32(section->mBpm) * f32(step);
    f32 ticks = 2.4414062e-8f * now;
    ticks *= 0.00390625f * f32(section->mSpeed);
    f32 part = Remainder(65536.0f * ticks, 65536.0f);
    section->mStep[section->mTimeIndex].mPart = WHOLE(part);
    section->mStep[section->mTimeIndex].mTicks = s32(floorf(ticks));
}

static inline void RestartTempo(u8 section, u32 step) {
    if (gSeq->mSections[section].mTempos) {
        gSeq->mSections[section].mTempo = gSeq->mSections[section].mTempos;
        SeqUpdateTempo(section);
        SetStep(&gSeq->mSections[section], step);
    }
}

static inline SeqEvent* TakeEvent(SeqSection* section) {
    SeqEvent* event;
    if ((event = section->mEvents) != nullptr) {
        if ((section->mEvents = event->mNext) != nullptr) section->mEvents->mPrev = nullptr;
    }
    return event;
}

u32 SeqUpdateSection(u8 section, u32 step) {
    SeqSection* const its = &gSeq->mSections[section];
    u32 loops = 0;
    while ((!its->mEvents ? 0 : its->mEvents->mTime) <= u32(its->mTime[its->mTimeIndex].mTicks)) {
        SeqEvent* event;
        if ((event = TakeEvent(its)) == nullptr) {
            if (!loops) return 0;
            loops = 0;
            its->mTimeIndex ^= 1;
            its->mTime[its->mTimeIndex].mTicks = gSeq->mData->mLoopTicks[section];
            its->mTime[its->mTimeIndex].mPart = its->mTime[its->mTimeIndex ^ 1].mPart;
            RestartTempo(section, step);
            its->mLoops++;
            SeqRestartTracks(section);
        } else {
            if ((event = SeqDoEvent(event, section, &loops)) != nullptr) SeqInsertEvent(its, event);
        }
    }
    return true;
}

// Every fifth time: the notes that nobody hears any more are free again.
static inline void CheckReleased() {
    if (gSeq->mReleasedCheck == 0) {
        SeqNote* note;
        SeqNote* next;
        for (note = gSeq->mReleased; note; note = next) {
            next = note->mNext;
            if (note->mVoice != kNoVoiceId && sndFXCheck(note->mVoice) == kNoVoiceId) SeqFreeNote(note);
        }
    }
    gSeq->mReleasedCheck = (gSeq->mReleasedCheck + 1) % 5;
}

static inline void AddStep(u32 section) {
    for (u32 i = 0; i < 2; i++) {
        u32 part = gSeq->mSections[section].mTime[i].mPart + gSeq->mSections[section].mStep[i].mPart;
        gSeq->mSections[section].mTime[i].mPart = part & 0xFFFF;
        part >>= 16;
        gSeq->mSections[section].mTime[i].mTicks += part + gSeq->mSections[section].mStep[i].mTicks;
    }
}

void SeqUpdate(u32 step) {
    if (!step) return;
    Seq* seq;
    Seq* next;
    for (seq = gSeqsPlaying; seq; seq = next) {
        next = seq->mNext;
        gSeq = seq;
        gSeqIndex = seq->mIndex;
        const u32 fades = SynthFadesOut(seq->mVolGroup);
        gSeqFadesOut = fades;
        u32 i;
        u32 goesOn;
        u32 sounds;
        if (!gSeq->mSectionOf) {
            SeqUpdateTempo(0);
            SetStep(&gSeq->mSections[0], step);
            goesOn = SeqUpdateSection(0, step);
            sounds = SeqEndNotes();
            CheckReleased();
            for (u32 j = 0; j < 2; j++) {
                u32 part = gSeq->mSections[0].mTime[j].mPart + gSeq->mSections[0].mStep[j].mPart;
                gSeq->mSections[0].mTime[j].mPart = part & 0xFFFF;
                part >>= 16;
                gSeq->mSections[0].mTime[j].mTicks += part + gSeq->mSections[0].mStep[j].mTicks;
            }
        } else {
            goesOn = false;
            for (i = 0; i < 16; i++) {
                SeqUpdateTempo(i);
                SetStep(&gSeq->mSections[i], step);
                goesOn |= SeqUpdateSection(i, step);
            }
            sounds = SeqEndNotes();
            CheckReleased();
            for (i = 0; i < 16; i++) {
                for (u32 j = 0; j < 2; j++) {
                    u32 part = gSeq->mSections[i].mTime[j].mPart + gSeq->mSections[i].mStep[j].mPart;
                    gSeq->mSections[i].mTime[j].mPart = part & 0xFFFF;
                    part >>= 16;
                    gSeq->mSections[i].mTime[j].mTicks += part + gSeq->mSections[i].mStep[j].mTicks;
                }
            }
        }
        if (!goesOn && !sounds) {
            if (seq->mPrev) {
                seq->mPrev->mNext = next;
            } else {
                gSeqsPlaying = next;
            }
            if (next) next->mPrev = seq->mPrev;
            SeqFreeNotes(seq);
            seq->mState = Seq::kFree;
            seq->mPrev = nullptr;
            if ((seq->mNext = gSeqsFree) != nullptr) gSeqsFree->mPrev = seq;
            gSeqsFree = seq;
        }
    }
}

static inline void InitNotes() {
    u32 k;
    SeqNote* last;
    gSeqNotesFree = gSeqNotes;
    last = nullptr;
    for (k = 0; k < kMostNotes; k++) {
        gSeqNotes[k].mPrev = last;
        if (last) last->mNext = &gSeqNotes[k];
        last = &gSeqNotes[k];
    }
    last->mNext = nullptr;
}

void SeqInit() {
    u32 i;
    gSeqsPlaying = nullptr;
    gSeqsPaused = nullptr;
    for (i = 0; i < kMostSongs; i++) {
        if (i == 0) {
            gSeqsFree = &gSeqs[i];
            gSeqs[i].mPrev = nullptr;
        } else {
            gSeqs[i - 1].mNext = &gSeqs[i];
            gSeqs[i].mPrev = &gSeqs[i - 1];
        }
        gSeqs[i].mIndex = i;
        gSeqs[i].mState = Seq::kFree;
        for (u32 j = 0; j < kSongChannels; j++) gSeqPriorities[i][j] = 0xFFFF;
    }
    gSeqs[i - 1].mNext = nullptr;

    InitNotes();
    gSeqNextId = 0;
}
