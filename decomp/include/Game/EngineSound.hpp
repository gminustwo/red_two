#pragma once

#include "Musyx/Sound.hpp"
#include "types.h"

// Sounds that go on and move with something, and what is made of them. Sounds.hpp has the functions.

// A sound that goes on and moves with its craft: the scream of these engines, and what the shuttle has.
struct LoopSound {
    enum {
        kSilent = 1,
        kSounds = 2,                // it is with the sound system
        kWanted = 4,
        kRestarts = 8,              // the sound system starts it again when it has ended or comes near
        kNoDelay = 0x10,            // no difference in time between the ears
        kStarts = 0x20              // with the next move
    };

    SoundEmitter mEmitter;
    u32 mSound;                     // +0x50
    u8 mFlags;                      // +0x54
    SoundParameter mVolumeControl;  // +0x56: 0 to 0x3F80
    SoundParameter mPitchControl;   // +0x5A: 0x2000 for the sound's own
    SoundParameters mParameters;    // +0x60: these two

    void Init() {
        mParameters.mCount = 2;
        mParameters.mList = &mVolumeControl;
        mVolumeControl.mControl = kControlVolume;
        mPitchControl.mControl = kControlPitch;
        mPitchControl.mValue14 = 0x2000;
        mFlags = 0;
    }
};
CHECK_OFFSETOF(LoopSound, mVolumeControl, 0x56);
CHECK_SIZEOF(LoopSound, 0x68);

// The sound of something that turns: it plays while the angles change.
struct TurnSound : LoopSound {
    f32 x68_;                       // the angles it was last told
    f32 x6c_;
    f32 mTime;                      // +0x70: since it began to turn, or stopped
    bool mNew;                      // +0x74
    bool mTurning;
    u8 x76_[2];

    TurnSound();
};
CHECK_SIZEOF(TurnSound, 0x78);

// What is heard once when a craft flies past the camera.
struct PassSound {
    s32 mSound;                     // 0xFFFF for none
    SoundEmitter mEmitter;          // +0x04
    bool mSounds;                   // +0x54
    bool mNear;                     // +0x55: when it was last moved
    bool mNew;                      // +0x56
    f32 mDistance;                  // +0x58: from the camera
    f32 mSpeed;                     // +0x5C: at least that much to the camera's
};
CHECK_SIZEOF(PassSound, 0x60);

// The engine of a craft that others fly (AUD::ENGINE): higher as it gets faster.
struct EngineSound : LoopSound {
    f32 mLowSpeed;                  // +0x68: the same two for a sound that doesn't change
    f32 mHighSpeed;
    f32 mPitch;                     // +0x70: its highest, 0 to 1
    PassSound mPass;                // +0x74
};
CHECK_SIZEOF(EngineSound, 0xD4);

// The same as the constructors of its owners see it. A file whose copy of the game calls this one defines OWN_CALL for clang
// before it includes this.
#ifndef OWN_CALL
#define OWN_CALL
#endif
struct NewEngineSound : EngineSound {
    OWN_CALL NewEngineSound() { Init(); }
};

// The engine of the player's craft: one sound for the cockpit and one for outside. The other one fades out.
void PassSoundMove(PassSound* pass, const struct Placement* place);

struct CraftEngineSound {
    EngineSound mInside;
    EngineSound mOutside;           // +0x0D4
    f32 mInsideVolume;              // +0x1A8: 0 to 1
    f32 mOutsideVolume;
    u32 mInsideSound;               // +0x1B0
    u32 mOutsideSound;
    f32 mLowSpeed;                  // +0x1B8
    f32 mHighSpeed;
    bool mIsInside;                 // +0x1C0
    bool mOn;                       // +0x1C1
    bool mPaused;                   // +0x1C2
};
CHECK_OFFSETOF(CraftEngineSound, mInsideVolume, 0x1A8);
CHECK_SIZEOF(CraftEngineSound, 0x1C4);
