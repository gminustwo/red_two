#include "Musyx/Hardware.hpp"
#include "Musyx/Seq.hpp"
#include "Musyx/Sound.hpp"

// What the game calls to play songs: the functions of Seq.cpp with interrupts off.

void sndSeqCrossFade(SeqCrossFade* fade, SeqId* seq) {
    fn_80026DD8();
    SeqCrossFadeNow(fade, seq, false);
    fn_80026DA0();
}

bool sndSeqGetValid(SeqId seq) { return SeqFind(seq) != kNoSeq; }

void sndSeqStop(SeqId seq) {
    fn_80026DD8();
    SeqStop(seq);
    fn_80026DA0();
}

void sndSeqSpeed(SeqId seq, u16 speed) {
    fn_80026DD8();
    SeqSetSpeed(seq, speed);
    fn_80026DA0();
}

void sndSeqContinue(SeqId seq) {
    fn_80026DD8();
    SeqContinue(seq);
    fn_80026DA0();
}

void sndSeqMute(SeqId seq, u32 tracks1, u32 tracks2) {
    fn_80026DD8();
    SeqSetTrackMute(seq, tracks1, tracks2);
    fn_80026DA0();
}

void sndSeqVolume(u8 volume, u16 time, SeqId seq, u8 mode) {
    fn_80026DD8();
    SeqSetVolume(volume, time, seq, mode);
    fn_80026DA0();
}

u16 SeqGetPriority(u8 midiSet, u8 midi) { return gSeqPriorities[midiSet][midi]; }
