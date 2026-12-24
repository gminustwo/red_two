#pragma once

#include "Engine/Placement.hpp"
#include "Game/EngineSound.hpp"
#include "types.h"

// The sounds of the game: single ones, and those of the engines that go on.

// The game's own numbers of sounds are places in this table.
struct SoundEntry {
    u16 mSound;                     // MusyX's, 0xFFFF for none
    u8 mLeast;                      // +0x02: the volume it never falls below
    u8 mVolume;                     // +0x03: 0 to 127
    f32 mFarthest;                  // +0x04: where it can't be heard any more
    f32 mCurve;                     // +0x08: how it gets quieter up to there
};
CHECK_SIZEOF(SoundEntry, 0xC);

extern SoundEntry* gSoundTable;
extern u8 gCommentary;              // the audio commentary runs

struct HitInfo;

void SoundTableSet();
void SoundsUpdate(f32 dt);           // everything that sounds, each frame
void CommentaryStart();             // the audio commentary, if it is chosen and the mission has one
bool CommentaryRuns();
u32 SoundMissionKind();             // which of three sounds: 1 in space, 2 on two of the planets, else 0

s32 fn_7FD50AFC(const HitInfo* hit);                                // the sound for what was hit, by its ground; -1
void fn_7FD50CD8(const HitInfo* hit, s32 kind);                     // the same; the kind isn't used
void fn_7FD50CF8(const Placement* place, u32 sound, s32 nearSound); // the second one, if not 0xFFFF, for a camera near it
void fn_7FD50F2C(const Placement* place, u32 sound, s32 nearSound);  // the same with three of the first for the kinds of missions
void fn_7FD50E00(const Vec3* pos, s32 sound, s32 nearSound);
u32 fn_7FD5123C(u32 sound, u8 pan);                                 // plays it, with a pan
u32 SoundPlayPanned(u32 sound, u8 pan, u8 span, u8 volume);         // fn_7FD5123C with a volume of its own
u32 fn_7FD512F8(u32 sound, const Placement* place, bool noDelay);   // plays it somewhere
u32 fn_7FD51370(u32 sound, const Vec3* pos, bool noDelay);          // plays it there
u32 fn_7FD51068(const Placement* place);                            // a shot of the Death Stars' turrets, also from scripts
u32 fn_7FD51418(u32 sound, const Placement* place, bool noDelay);   // like fn_7FD512F8, one of three

void fn_7FD4DFC8(LoopSound* sound, u32 number, u8 volume, bool r6, bool r7);        // starts it
void fn_7FD4E088(LoopSound* sound, const Placement* place, u8 volume);              // moves it, a guess

void fn_7FD4E02C(LoopSound* sound);                                 // stops it
void fn_7FD4E278(TurnSound* sound, u32 number, const Placement* place, f32 a, f32 b, f32 toleranceA, f32 toleranceB);

void fn_7FD4E1B8(LoopSound* sound);                                 // silent until the next one
void fn_7FD4E20C(LoopSound* sound);
void fn_7FD4EFD4(EngineSound* sound, u32 number, s32 passNumber, u8 volume, bool r7, f32 lowSpeed, f32 highSpeed);  // starts it
void fn_7FD4F068(EngineSound* sound);                               // stops it and the one of flying past
void fn_7FD4F0B8(EngineSound* sound, const Placement* place, u8 volume);    // moves it
// Like fn_7FD4EFD4; the number is the first of three that go with the kinds of missions (space, sky...), a guess
void fn_7FD4FA30(EngineSound* sound, u32 number, s32 passNumber, u8 volume, bool r7, f32 lowSpeed, f32 highSpeed);

void fn_7FD4F1C0(CraftEngineSound* engine, u32 inside, u32 outside, bool isInside, f32 lowSpeed, f32 highSpeed);    // starts it
void fn_7FD4F320(CraftEngineSound* engine);                              // stops it
void fn_7FD4F3AC(CraftEngineSound* engine, const Placement* place, bool isInside, f32 dt);   // moves it and fades
void fn_7FD4F7FC(CraftEngineSound* engine);                              // stops for a while
void fn_7FD4F854(CraftEngineSound* engine);                              // and goes on
