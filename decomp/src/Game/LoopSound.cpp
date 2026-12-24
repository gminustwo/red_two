#include "Engine/Math.hpp"
#include "Game/ObjectRegistry.hpp"
#include "Game/Sounds.hpp"

static inline void SetVolume(LoopSound* sound, u8 volume) { sound->mVolumeControl.mValue14 = volume << 7; }

void fn_7FD4DFC8(LoopSound* sound, u32 number, u8 volume, bool noDelay, bool restarts) {
    if (sound->mFlags & LoopSound::kWanted) return;
    if (gSoundTable[number].mSound == 0xFFFF) return;
    sound->mSound = number;
    SetVolume(sound, volume);
    sound->mFlags |= LoopSound::kWanted | LoopSound::kStarts;
    if (noDelay) sound->mFlags |= LoopSound::kNoDelay;
    if (restarts) sound->mFlags |= LoopSound::kRestarts;
}

static inline void Remove(LoopSound* sound) {
    sndRemoveEmitter(&sound->mEmitter);
    sound->mFlags &= ~LoopSound::kSounds;
}

void fn_7FD4E02C(LoopSound* sound) {
    if (sound->mFlags & LoopSound::kWanted) {
        if (sound->mFlags & LoopSound::kSounds) Remove(sound);
        sound->mFlags &= ~LoopSound::kWanted;
    }
}

static inline void Move(LoopSound* sound, const Placement* place, u8 volume) {
    if (!(sound->mFlags & LoopSound::kWanted)) return;
    SetVolume(sound, volume);
    if (sound->mFlags & LoopSound::kSounds) {
        const SoundEntry* const entry = &gSoundTable[sound->mSound];
        sndUpdateEmitter(&sound->mEmitter, &place->mPos, &place->x30_, entry->mVolume, nullptr);
        if (!(sound->mFlags & LoopSound::kRestarts) && !sndCheckEmitter(&sound->mEmitter)) Remove(sound);
    } else if (!(sound->mFlags & LoopSound::kSilent) && sound->mFlags & LoopSound::kStarts) {
        u32 flags;
        if (sound->mFlags & LoopSound::kNoDelay)
            flags = kEmitterContinuous | kEmitterDoppler;
        else
            flags = kEmitterContinuous | kEmitterDoppler | kEmitterDelay;
        if (sound->mFlags & LoopSound::kRestarts) flags |= kEmitterRestarts | kEmitterPauses;
        sndAddEmitterPara(&sound->mEmitter, &place->mPos, &place->x30_, gSoundTable[sound->mSound].mFarthest,
                          gSoundTable[sound->mSound].mCurve, flags, gSoundTable[sound->mSound].mSound,
                          gSoundTable[sound->mSound].mVolume, gSoundTable[sound->mSound].mLeast, 0,
                          &sound->mParameters);
        sound->mFlags |= LoopSound::kSounds;
        sound->mFlags &= ~LoopSound::kStarts;
    }
}

void fn_7FD4E088(LoopSound* sound, const Placement* place, u8 volume) { Move(sound, place, volume); }

void fn_7FD4E1B8(LoopSound* sound) {
    sound->mFlags |= LoopSound::kSilent;
    if (sound->mFlags & LoopSound::kSounds) Remove(sound);
}

void fn_7FD4E20C(LoopSound* sound) {
    if (sound->mFlags & LoopSound::kSilent) {
        sound->mFlags &= ~LoopSound::kSilent;
        sound->mFlags |= LoopSound::kStarts;
    }
}

TurnSound::TurnSound() {
    Init();
    mNew = true;
    mTime = 0.0f;
    mTurning = false;
}

void fn_7FD4E278(TurnSound* sound, u32 number, const Placement* place, f32 a, f32 b, f32 toleranceA, f32 toleranceB) {
    if (!sound->mNew) {
        if (fn_7FC8F99C(sound->x6c_, a, toleranceA) && fn_7FC8F99C(sound->x68_, b, toleranceB)) {
            if (sound->mTurning) sound->mTime = 0.0f;
            sound->mTurning = false;
        } else {
            if (!sound->mTurning) sound->mTime = 0.0f;
            sound->mTurning = true;
        }
        if (sound->mFlags & LoopSound::kWanted) {
            Move(sound, place, 127);
            if (!sound->mTurning && sound->mTime > 0.1f) fn_7FD4E02C(sound);
        } else if (sound->mTurning && sound->mTime > 0.1f &&
                   !(sound->mFlags & LoopSound::kWanted && sound->mFlags & LoopSound::kSounds)) {
            fn_7FD4DFC8(sound, number, 127, false, true);
        }
        sound->mTime += gObjectDelta;
    } else {
        sound->mNew = false;
    }
    sound->x6c_ = a;
    sound->x68_ = b;
}
