#pragma once

#include "Musyx/Synth.hpp"
#include "types.h"

// The values of all MIDI controllers: a set for each of the 16 channels of each of the 8 songs, and one for each voice
// that plays a sound (midiSet 0xFF, midi is then the voice). Those above 0x7F are MusyX's own, some of 14 bits.
// midi 0xFF: none.

enum {
    kCtrlModulation = 1,
    kCtrlPortamentoTime = 5,
    kCtrlDataEntry = 6,
    kCtrlVolume = 7,
    kCtrlPan = 0xA,
    kCtrlExpression = 0xB,
    kCtrlDataEntryLow = 0x26,
    kCtrlPedal = 0x40,
    kCtrlPortamento = 0x41,
    kCtrlReverb = 0x5B,
    kCtrlChorus = 0x5D,
    kCtrlDataIncrement = 0x60,
    kCtrlDataDecrement = 0x61,
    kCtrlParameterLow = 0x64,
    kCtrlParameterHigh = 0x65,
    kCtrlPitchBend = 0x80,
    kCtrlSpan = 0x83,
    kCtrlDoppler = 0x84,
    kCtrlLfo1 = 0xA0,               // from here on not stored, but read from the voice
    kCtrlLfo2 = 0xA1,
    kCtrlKey = 0xA2,
    kCtrlVoiceVolume = 0xA3,
    kCtrlAge = 0xA4,
    kControllers = 0x86
};

struct MidiChannelDefaults {
    u8 mPitchBendRange;             // half tones
};

enum { kStudioInputs = 4 };
extern SynthCtrlDest gStudioInputsA[kStudios][kStudioInputs];       // of effect A
extern SynthCtrlDest gStudioInputsB[kStudios][kStudioInputs];

void fn_800234FC(u8 midi, u8 midiSet, s32 flags);                   // the inputs of a studio that must be worked out again
void fn_80023524(u8 control, u8 midi, u8 midiSet, u8 value);        // sets one
void fn_80023AF4(u8 control, u8 midi, u8 midiSet, u16 value);       // sets one, 14 bits
void fn_80023C1C(u8 midi, u8 midiSet, u32 all);                     // back to their first values; all 0: only some
u16 fn_80023D20(u8 control, u8 midi, u8 midiSet);                   // 14 bits
MidiChannelDefaults* fn_80023FAC(u8 midi, u8 midiSet);
void fn_80023FE8(u8 midi, u8 midiSet);                              // sets those to their first values
void fn_8002402C(SynthCtrlDest* input, u8 control, s32 scale, u8 combine, u32 isVariable);     // combine 0: starts again
void fn_800240C8(u8 control, SynthVoice* to, SynthVoice* from);     // copies one of a sound to another
void fn_800241E4(u8 midi, u8 midiSet, u8 key);                      // the last key; 0xFF: none
u8 fn_80024228(u8 midi, u8 midiSet);
void fn_8002426C(u8 midi, u8 midiSet, u8 on);                       // whether the next key glides from the last one, a guess
u8 fn_800242B0(u8 midi, u8 midiSet);

// The inputs of a voice, 0 to 0x3FFF
u16 fn_8002477C(SynthVoice* voice);                                 // volume
u16 fn_800247C4(SynthVoice* voice);                                 // pan
u16 fn_8002480C(SynthVoice* voice);                                 // surround pan
u16 fn_80024854(SynthVoice* voice);                                 // pitch bend
u16 fn_8002489C(SynthVoice* voice);                                 // Doppler
u16 fn_800248E4(SynthVoice* voice);                                 // modulation
u16 fn_8002492C(SynthVoice* voice);                                 // pedal
u16 fn_80024974(SynthVoice* voice);                                 // portamento
u16 fn_800249BC(SynthVoice* voice);                                 // effect A without the volume
u16 fn_80024A04(SynthVoice* voice);                                 // effect A, reverb
u16 fn_80024A4C(SynthVoice* voice);                                 // effect B without the volume
u16 fn_80024A94(SynthVoice* voice);                                 // effect B
u16 fn_80024ADC(SynthVoice* voice);                                 // tremolo
u16 fn_80024B24(u8 studio, u8 which, u8 midi, u8 midiSet);          // the four of a studio's effect A
u16 fn_80024BE0(u8 studio, u8 which, u8 midi, u8 midiSet);          // and B
void fn_80024C9C(SynthVoice* voice);                                // the first inputs; null: those of the studios

u8 fn_80024F00(u8 control);                                         // the number that macros use -> the one used here
s32 fn_80024F70(SynthVoice* voice, u8 control);                     // the voice's value of one
void fn_80025010(SynthVoice* voice, u8 control, s16 value);
