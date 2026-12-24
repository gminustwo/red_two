#pragma once

#include "Musyx/DspCtrl.hpp"
#include "Musyx/Sound.hpp"
#include "types.h"

// Sounds that are somewhere: emitters, those who hear them, rooms with their own studio and the doors between them. This
// game has no rooms.

enum { kNoStudio = 0xFF, kFullFade = 0x7F0000, kFadeStep = 0x40000 };

struct SoundRoom {
    enum { kFadesIn = 0x80000000, kFadesOut = 0x40000000 };     // mFlags

    SoundRoom* mNext;
    SoundRoom* mPrev;
    u32 mFlags;                     // +0x08
    Vec3 mPos;
    f32 mDistance;                  // +0x18: from the listeners
    u8 mStudio;                     // +0x1C
    void (*mStart)(u8 studio, void* user);                      // +0x20: it gets the studio
    void (*mStop)(u8 studio);
    void* mUser;                    // +0x28
    u32 mFade;                      // +0x2C
};
CHECK_SIZEOF(SoundRoom, 0x30);

struct SoundDoor {
    enum { kBackwards = 1, kIsOpen = 0x80000000 };              // mFlags: from room A to B; the studios are linked

    SoundDoor* mNext;
    SoundDoor* mPrev;
    Vec3 mPos;                      // +0x08
    f32 mVolume;                    // +0x14
    f32 x18_;
    u8 mAux;                        // +0x1C
    u8 mStudio;                     // +0x1D
    SoundRoom* mA;                  // +0x20
    SoundRoom* mB;
    u32 mFlags;                     // +0x28
    u32 x2c_[2];
    DspStudioInput mInput;          // +0x34
};
CHECK_OFFSETOF(SoundDoor, mInput, 0x34);

// Emitters with the same number share the voices that their sound may have at most: the loudest get them.
struct EmitterStart {
    EmitterStart* mNext;            // from the loudest on
    f32 mVolume;
    f32 mX;                         // to the right
    f32 mY;
    f32 mZ;                         // to the front
    f32 mPitch;                     // +0x14
    SoundEmitter* mEmitter;
};
CHECK_SIZEOF(EmitterStart, 0x1C);

struct EmitterRun {
    EmitterRun* mNext;              // from the quietest on
    f32 mVolume;
    SoundEmitter* mEmitter;
};
CHECK_SIZEOF(EmitterRun, 0xC);

struct EmitterGroup {
    u32 mId;
    EmitterStart* mStarts;
    EmitterRun* mRuns;              // +0x08
    u16 mRunCount;
};
CHECK_SIZEOF(EmitterGroup, 0x10);

enum { kMostEmitters = 64 };

void UpdateRoomDistances();
void UpdateRooms();
void UpdateDoors();
void HearEmitter(const SoundEmitter* emitter, f32* volume, f32* pitch, f32* x, f32* y, f32* z);
void SetEmitterControls(SoundEmitter* emitter, f32 volume, f32 x, f32 y, f32 z, f32 pitch);
void RemoveEmitter(SoundEmitter* emitter);
VoiceId AddEmitter(SoundEmitter* emitter, const Vec3* pos, const Vec3* velocity, f32 farthest, f32 curve, u32 flags,
                   u16 sound, u32 id, u8 volume, u8 least, SoundRoom* room, SoundParameters* parameters, u8 studio);
void fn_800222DC(void* sounds, u32 count);                      // removes those with one of these sounds, 10 bytes each
void AddEmitterRun(SoundEmitter* emitter, f32 volume);
u32 AddEmitterStart(SoundEmitter* emitter, f32 volume, f32 x, f32 y, f32 z, f32 pitch);
void StartEmitters();
void fn_80022BFC();                                             // each frame
void fn_80022FC8(u32 flags);                                    // sets it all up; flags 2: a sound's limit counts here
