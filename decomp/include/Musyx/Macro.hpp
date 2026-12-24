#pragma once

#include "Musyx/Synth.hpp"

// The macros that make sounds: little programs, one in each voice.

enum { kMacroAdd, kMacroSubtract, kMacroMultiply, kMacroDivide, kMacroAddNumber };

void MacroSelectSource(SynthVoice* voice, SynthCtrlDest* input, SynthCommand* command, u64 flag, u32 dirty);
void MacroPortamento(SynthVoice* voice, SynthCommand* command);
s32 MacroGet(SynthVoice* voice, u32 isControl, u8 index);       // a controller's value or a variable: 0 to 15 are the
s16 MacroGet16(SynthVoice* voice, u32 isControl, u8 index);     // voice's own, 16 to 31 shared by all
void MacroSet(SynthVoice* voice, u32 isControl, u8 index, s32 value);
void MacroArithmetic(SynthVoice* voice, SynthCommand* command, u8 operation);
void MacroSendMessage(SynthVoice* voice, SynthCommand* command);
void MacroSetKeyGroup(SynthVoice* voice, SynthCommand* command);
void MacroRun(SynthVoice* voice);
void MacroHandle(u32 ticks);                            // runs all voices' macros
void MacroSampleEnded(SynthVoice* voice);
void MacroKeyOff(SynthVoice* voice);
void MacroSetPedal(SynthVoice* voice, u32 down);
void MacroAddTimed(SynthVoice* voice);
void MacroRemoveTimed(SynthVoice* voice, u32 quiet);    // quiet: does not update the voice's jobs
void MacroActivate(SynthVoice* voice);
void MacroDeactivate(SynthVoice* voice, s32 state);
u32 MacroStart(u16 macro, u8 priority, u8 most, u16 sound, u8 key, u8 volume, u8 pan, u8 midi, u8 midiSet, u8 section,
               u16 step, u16 track, u8 isFirst, u8 volGroup, u8 studio, u32 itd);
void MacrosInit();
