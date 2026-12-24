#pragma once

#include "Musyx/Synth.hpp"

// Commands of the sound macros that take more than a few lines; Macro.cpp runs the macros. A command has its number in the
// lowest byte of the first word.

extern u64 gMacroTime;                                                  // what the voices' mWait is compared with

u32 MacroWait(SynthVoice* voice, SynthCommand* command);                // true: the voice waits now
void MacroLoop(SynthVoice* voice, SynthCommand* command);
void MacroStartVoice(SynthVoice* voice, SynthCommand* command);         // another macro, in a voice of its own
void MacroStartSample(SynthVoice* voice, SynthCommand* command);
void MacroVibrato(SynthVoice* voice, SynthCommand* command);
void MacroKeyFromRate(SynthVoice* voice);                               // the key at which the sample has the rate mPlayRate
void MacroSetEnvelope(SynthVoice* voice, SynthCommand* command);
void MacroSetPitchEnvelope(SynthVoice* voice, SynthCommand* command);
void MacroMovePan(SynthVoice* voice, SynthCommand* command, u8 which);  // SynthVoice::mPan
u32 MacroBendVolume(u32 volume, u16 curve);                             // through a curve; 0xFFFF: none
void MacroFade(SynthVoice* voice, SynthCommand* command, u32 start);
void MacroRandomKey(SynthVoice* voice, SynthCommand* command);
