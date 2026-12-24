#pragma once

#include "Musyx/Synth.hpp"

// Which voice plays what: the numbers that the game knows voices by, their priorities, and the search for a free one.
// Where a voice is a u32 it is its place in gSynthVoice.

extern u8 lbl_800964A0;                                 // not 0: no voice may be started; nothing sets it so far

void SynthIdsInit();
SynthIdNode* SynthIdFind(u32 id);
void SynthIdsRemove(SynthVoice* voice);                 // its number goes on to the voice that it started, if any
u32 SynthIdMakeFirst(SynthVoice* voice);
u32 SynthIdNew(SynthVoice* voice, u32 isFirst);         // isFirst: the result is for the game; -1: none is left
u32 SynthIdVoice(u32 id);                               // the mId of the voice that has it, or -1

void SynthVoiceNoPriority(SynthVoice* voice);
void SynthVoiceSetPriority(SynthVoice* voice, u8 priority);
u32 SynthVoiceAllocate(u8 priority, u8 most, u16 sound, u8 isSound);    // most: of the same sound; -1: none can be had
void SynthVoiceFree(SynthVoice* voice);
void SynthVoicesInit();
u32 SynthVoiceLock(u8 priority);                        // takes one for a stream, or -1
void SynthVoiceUnlock(u32 voice);
void SynthVoiceKill(u32 voice);
s32 SynthVoiceKillId(u32 id);                           // and all it started; -1: there was none
void SynthVoicesKillMacros(const u16* macros);          // those that play one of a list, and what is left of finished ones

// The voice that a channel started last
u32 SynthVoiceIsLast(const SynthVoice* voice);
void SynthVoiceSetLast(const SynthVoice* voice);
void SynthVoiceResetLast(const SynthVoice* voice);
void SynthVoiceLastInit();
