#include "Engine/Math.hpp"
#include "Game/Listener.hpp"
#include "Game/Sounds.hpp"

void PassSoundMove(PassSound* pass, const Placement* place) {
    if (pass->mSound == 0xFFFF) return;
    if (gListenerStands) return;
    Vec3 way;
    VecSub(&way, &place->mPos, &gListener.mPos);
    const bool near = fn_7FC90A9C(&way) < pass->mDistance;
    if (pass->mNew) {
        pass->mNew = false;
        pass->mNear = near;
    }
    if (!pass->mSounds && pass->mSound != 0xFFFF) {
        if (near && pass->mNear != near) {
            Vec3 velocity;
            VecSub(&velocity, &place->x30_, &gListener.mVelocity);
            if (fn_7FC90A9C(&velocity) > pass->mSpeed) {
                sndAddEmitter(&pass->mEmitter, &place->mPos, &place->x30_, gSoundTable[pass->mSound].mFarthest,
                              gSoundTable[pass->mSound].mCurve, kEmitterContinuous | kEmitterDelay,
                              gSoundTable[pass->mSound].mSound, gSoundTable[pass->mSound].mVolume,
                              gSoundTable[pass->mSound].mLeast, 0);
                pass->mSounds = true;
            }
        }
    } else if (sndCheckEmitter(&pass->mEmitter)) {
        sndUpdateEmitter(&pass->mEmitter, &place->mPos, &place->x30_, gSoundTable[pass->mSound].mVolume, nullptr);
    } else {
        pass->mSounds = false;
    }
    pass->mNear = near;
}

static inline void InitPass(PassSound* pass, s32 number, f32 distance, f32 speed) {
    pass->mSound = number;
    pass->mSounds = false;
    pass->mDistance = distance;
    pass->mSpeed = speed;
    pass->mNear = false;
    pass->mNew = true;
}

static inline void Start(EngineSound* sound, u32 number, s32 passNumber, u8 volume, bool noDelay, f32 lowSpeed,
                         f32 highSpeed, f32 pitch) {
    fn_7FD4DFC8(sound, number, volume, noDelay, true);
    sound->mLowSpeed = lowSpeed;
    sound->mHighSpeed = highSpeed;
    sound->mPitch = pitch;
    InitPass(&sound->mPass, passNumber, 140.0f, 100.0f);
}

void fn_7FD4EFD4(EngineSound* sound, u32 number, s32 passNumber, u8 volume, bool noDelay, f32 lowSpeed, f32 highSpeed) {
    f32 pitch = 1.0f;
    Start(sound, number, passNumber, volume, noDelay, lowSpeed, highSpeed, pitch);
}

static inline void Stop(EngineSound* sound) {
    if (sound->mFlags & LoopSound::kSounds && sound->mPass.mSounds) sndRemoveEmitter(&sound->mPass.mEmitter);
    fn_7FD4E02C(sound);
}

void fn_7FD4F068(EngineSound* sound) { Stop(sound); }

static inline void Move(EngineSound* sound, const Placement* place, u8 volume) {
    if (!(sound->mFlags & LoopSound::kWanted)) return;
    fn_7FD4E088(sound, place, volume);
    if (sound->mFlags & LoopSound::kSilent) return;
    if (sound->mFlags & LoopSound::kSounds) {
        const f32 low = sound->mLowSpeed;
        const f32 high = sound->mHighSpeed;
        if (low != high) {
            const f32 speed = FClamp(place->x3c_, low, high);
            sound->mPitchControl.mValue14 =
                FClamp(16383.0f * sound->mPitch * ((speed - low) / (high - low)), 0.0f, 16383.0f);
        } else {
            sound->mPitchControl.mValue14 = FClamp(8192.0f * sound->mPitch, 0.0f, 16383.0f);
        }
    }
    PassSoundMove(&sound->mPass, place);
}

void fn_7FD4F0B8(EngineSound* sound, const Placement* place, u8 volume) { Move(sound, place, volume); }

void fn_7FD4F1C0(CraftEngineSound* engine, u32 inside, u32 outside, bool isInside, f32 lowSpeed, f32 highSpeed) {
    if (engine->mOn) return;
    engine->mIsInside = isInside;
    if (isInside == true) {
        Start(&engine->mInside, inside, 0xFFFF, 127, true, lowSpeed, highSpeed, 1.0f);
        engine->mInsideVolume = 1.0f;
        engine->mOutsideVolume = 0.0f;
    } else {
        Start(&engine->mOutside, outside, 0xFFFF, 127, true, lowSpeed, highSpeed, 1.0f);
        engine->mInsideVolume = 0.0f;
        engine->mOutsideVolume = 1.0f;
    }
    engine->mInsideSound = inside;
    engine->mOutsideSound = outside;
    engine->mLowSpeed = lowSpeed;
    engine->mHighSpeed = highSpeed;
    engine->mOn = true;
    engine->mPaused = false;
}

void fn_7FD4F320(CraftEngineSound* engine) {
    if (!engine->mOn) return;
    Stop(&engine->mInside);
    Stop(&engine->mOutside);
    engine->mOn = false;
}

void fn_7FD4F3AC(CraftEngineSound* engine, const Placement* place, bool isInside, f32 dt) {
    if (!engine->mOn) return;
    engine->mIsInside = isInside;
    if (isInside == true) {
        if (0.0f != engine->mOutsideVolume) {
            engine->mOutsideVolume -= dt / 0.25f;
            if (engine->mOutsideVolume < 0.0f) {
                engine->mOutsideVolume = 0.0f;
                Stop(&engine->mOutside);
            }
        }
        if (1.0f != engine->mInsideVolume) {
            engine->mInsideVolume += dt / 0.25f;
            if (engine->mInsideVolume > 1.0f) engine->mInsideVolume = 1.0f;
        }
        if (!engine->mPaused)
            Start(&engine->mInside, engine->mInsideSound, 0xFFFF, 127.0f * engine->mInsideVolume, true,
                  engine->mLowSpeed, engine->mHighSpeed, 1.0f);
    } else {
        if (0.0f != engine->mInsideVolume) {
            engine->mInsideVolume -= dt / 0.25f;
            if (engine->mInsideVolume < 0.0f) {
                engine->mInsideVolume = 0.0f;
                Stop(&engine->mInside);
            }
        }
        if (1.0f != engine->mOutsideVolume) {
            engine->mOutsideVolume += dt / 0.25f;
            if (engine->mOutsideVolume > 1.0f) engine->mOutsideVolume = 1.0f;
        }
        if (!engine->mPaused)
            Start(&engine->mOutside, engine->mOutsideSound, 0xFFFF, 127.0f * engine->mOutsideVolume, true,
                  engine->mLowSpeed, engine->mHighSpeed, 1.0f);
    }
    Move(&engine->mInside, place, 127.0f * engine->mInsideVolume);
    Move(&engine->mOutside, place, 127.0f * engine->mOutsideVolume);
}

void fn_7FD4F7FC(CraftEngineSound* engine) {
    if (!engine->mOn) return;
    if (engine->mPaused) return;
    fn_7FD4E1B8(&engine->mInside);
    fn_7FD4E1B8(&engine->mOutside);
    engine->mPaused = true;
}

static inline void Restart(CraftEngineSound* engine) {
    if (!engine->mOn) return;
    if (engine->mIsInside) {
        Stop(&engine->mOutside);
        Start(&engine->mInside, engine->mInsideSound, 0xFFFF, 127.0f * engine->mInsideVolume, true,
              engine->mLowSpeed, engine->mHighSpeed, 1.0f);
        engine->mInsideVolume = 1.0f;
        engine->mOutsideVolume = 0.0f;
    } else {
        Start(&engine->mOutside, engine->mOutsideSound, 0xFFFF, 127.0f * engine->mOutsideVolume, true,
              engine->mLowSpeed, engine->mHighSpeed, 1.0f);
        Stop(&engine->mInside);
        engine->mInsideVolume = 0.0f;
        engine->mOutsideVolume = 1.0f;
    }
}

void fn_7FD4F854(CraftEngineSound* engine) {
    if (!engine->mPaused) return;
    if (!engine->mOn) return;
    engine->mPaused = false;
    fn_7FD4E20C(&engine->mInside);
    fn_7FD4E20C(&engine->mOutside);
    Restart(engine);
}

void fn_7FD4FA30(EngineSound* sound, u32 number, s32 passNumber, u8 volume, bool noDelay, f32 lowSpeed, f32 highSpeed) {
    const u32 kind = SoundMissionKind();
    if (passNumber != 0xFFFF) passNumber += kind;
    f32 pitch = 1.0f;
    Start(sound, number + kind, passNumber, volume, noDelay, lowSpeed, highSpeed, pitch);
}
