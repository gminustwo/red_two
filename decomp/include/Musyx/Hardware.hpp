#pragma once

#include "Musyx/Sound.hpp"
#include "Sdk/Mem.hpp"
#include "types.h"

// What the sound library asks of the machine: memory, interrupts, the sound memory.

void fn_80026DD8();                                             // interrupts off; these two may be nested
void fn_80026DA0();                                             // and on again
void* fn_80026E50(u32 size);                                    // the game's own allocator
u32 fn_80026618();                                              // the start of the free sound memory: zeros
u32 fn_80025FB4(void* samples);                                 // the address in the sound memory's terms: the same
void fn_80026150();                                             // waits until the samples have been copied

void fn_80025DF8(u32 voice, u8 studio);                         // moves a voice to another studio

// Voices, the numbers from 0 on, and streams
struct SampleInfo;                                              // Musyx/DspCtrl.hpp
struct SampleHeader;                                            // Musyx/SoundData.hpp
struct StudioInput;

struct LevelEnvelope {                                          // for kind 0
    u16 mAttack;                                                // milliseconds
    u16 mDecay;
    u16 mSustain;                                               // 0x1000: the full volume
    u16 mRelease;
};

struct EnvelopeTimes {                                          // for the others
    s32 mAttack;                                                // kind 1: as fn_8001B6AC takes it, 2: milliseconds
    s32 mDecay;
    u16 mSustain;                                               // 1: 0x1000 is the full volume, 2: Adsr::mSustainLevel
    u16 mRelease;
    s32 mAttackByVolume;                                        // not looked at: already in mAttack and mDecay
    s32 mDecayByKey;
};

void fn_800254A8(u32 voice, u16 number, const SampleInfo* sample, u32 resetEnvelope, u32 priority, u32 id, u32 resample,
                 u8 itd);                                       // starts a sample
void fn_8002567C(u32 voice, const void* envelope, u8 kind);     // its volume
void fn_8002589C(u32 voice, u8 studio);
void fn_80025900(u32 voice, u16 pitch);                         // 0x1000: a sample for a sample
void fn_80025A2C(u32 voice, u8 table, f32 volume, u32 pan, u32 span, f32 auxA, f32 auxB);
void fn_80025CFC(u32 voice);                                    // stops
void fn_80025D28(u8 studio, SoundAuxCallback a, void* userA, SoundAuxCallback b, void* userB);
void fn_80025D50(u8 studio, u32 isMaster, u32 mode);            // starts a studio
void fn_80025D70(u8 studio);                                    // and stops it
u32 fn_80025D90(u8 studio, const StudioInput* input);          // another studio's sound comes in
u32 fn_80025DC4(u8 studio, const StudioInput* input);
u8 fn_80025F50(u32 size);                                       // a stream's buffer in the sound memory; 0xFF: no room
void fn_80025F70(u8 buffer);
u32 fn_80025F90(u8 buffer);                                     // its address
void fn_80026014(u32 start, u32 size);                          // sets up the sound memory
void fn_80026038(SampleHeader** header, u32* samples);          // brings a sample to the sound memory; its address there
void fn_800260CC(const SampleHeader* header, u32 samples);

// The voices of the sound processor, by number
u32 fn_8002546C(u32 voice);                                     // whether it plays, 0 or 1
void fn_80025654(u32 voice);                                    // stops it
u32 fn_80025E24(u32 voice);                                     // the sample it is at
u16 fn_80025874(u32 voice);                                     // the number of its sample,
u8 fn_80025860(u32 voice);                                      // and SampleInfo::mFormat
u32 fn_8002584C(u32 voice);                                     // whether it plays from the buffer set here:
void fn_8002582C(u32 voice, u32 address, u32 length);
void fn_80025888(u32 voice, u8 predScale);                      // for the start of that buffer
u32 fn_80026194(u32 voice);                                     // the virtual sample it plays, or -1
u32 fn_800261BC(u32 voice);                                     // whether it is only about to start

// Buffers in the sound memory
typedef void (*SoundMemoryCallback)(u32 user);
u8 fn_80026780(u32 bytes);                                      // makes one; 0xFF: there is no room
void fn_800268C4(u8 buffer);
u32 fn_8002688C(u8 buffer, u32* bytes);                         // its address
void fn_80025EC8(void* data, u32 offset, u32 bytes, u8 buffer, SoundMemoryCallback callback, u32 user);     // copies

// What a turn of the sound processor does, and the smaller settings of a voice
extern SoundHooks gSoundHooks;                                  // what sndSetHooks was given
void fn_80026E78(void* memory);                                 // gives the game's memory back
void fn_8002522C();                                             // makes the next 5 milliseconds
s32 fn_80025398(u32* mixFrequency, u16 voices, u16 studios, u32 flags);     // starts the hardware; -1: no memory
void fn_8002545C(u8 millisecond);                               // which one of the five is worked out now
u8 fn_80025464();
void fn_8002548C(u32 (*callback)(u32 reason, u32 arg));         // hears of voices that end
void fn_80025494(u32 voice, u32 priority);
void fn_800258D8(u32 voice);                                    // key off
void fn_80025978(u32 voice, u8 type);                           // how the sample is resampled,
void fn_800259A4(u32 voice, u8 filter);                         // and with which filter
void fn_800259D0(u32 voice, u8 itd);                            // 0: the ears differ in time
s32 fn_80025FB8(s32 cents);                                     // a sweep's speed, never negative
void fn_80026170();                                             // nothing
void fn_80026188();                                             // surround sound off; after each change of the output
