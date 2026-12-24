#include "Game/SoundPool.hpp"

#include "Game/ObjectRegistry.hpp"

SoundPool gSoundPool;

void SoundPoolReset(SoundPool* pool) {
    u32 i;
    pool->mItems[0].mPrev = nullptr;
    for (i = 1; i < SoundPool::kMost; i++) {
        pool->mItems[i].mPrev = &pool->mItems[i - 1];
        pool->mItems[i - 1].mNext = &pool->mItems[i];
    }
    pool->mItems[i - 1].mNext = nullptr;
    pool->mFree = pool->mItems;
    pool->mFirst[0] = nullptr;
    pool->mFirst[1] = nullptr;
    pool->mFirst[2] = nullptr;
}

void SoundPoolStop(SoundPool* pool) {
    for (u8 i = 0; i < SoundPool::kNumPriorities; i++) {
        for (PooledSound* sound = pool->mFirst[i]; sound; sound = sound->mNext) {
            if (sndCheckEmitter(&sound->mEmitter)) sndRemoveEmitter(&sound->mEmitter);
        }
        pool->mFirst[i] = nullptr;
    }
    pool->mFree = nullptr;
}

void SoundPoolMove(SoundPool* pool) {
    PooledSound* sound;
    PooledSound* next;
    for (s8 i = SoundPool::kNumPriorities - 1; i >= 0; i--) {
        for (sound = pool->mFirst[i]; sound; sound = next) {
            next = sound->mNext;
            if (!sndCheckEmitter(&sound->mEmitter)) {
                SoundPoolRelease(pool, sound, i);
            } else if (sound->mFlags & PooledSound::kMoves) {
                VecAddScaled(&sound->mPos, &sound->mPos, &sound->mDir, sound->mSpeed * gObjectDelta);
                sndUpdateEmitter(&sound->mEmitter, &sound->mPos, &sound->mDir, sound->mVolume, nullptr);
            }
        }
    }
}

void SoundPoolRelease(SoundPool* pool, PooledSound* sound, s32 priority) {
    sndRemoveEmitter(&sound->mEmitter);
    if (sound->mNext) sound->mNext->mPrev = sound->mPrev;
    if (sound->mPrev)
        sound->mPrev->mNext = sound->mNext;
    else
        pool->mFirst[priority] = sound->mNext;
    if (sound == pool->mLast[priority]) pool->mLast[priority] = sound->mPrev;
    sound->mPrev = nullptr;
    if ((sound->mNext = pool->mFree) != nullptr) sound->mNext->mPrev = sound;
    pool->mFree = sound;
}

PooledSound* SoundPoolTake(SoundPool* pool, s32 priority) {
    PooledSound* sound;
    if ((sound = pool->mFree) != nullptr) {
    take:
        if ((pool->mFree = pool->mFree->mNext) != nullptr) pool->mFree->mPrev = nullptr;
        sound->mPrev = nullptr;
        if ((sound->mNext = pool->mFirst[priority]) != nullptr)
            sound->mNext->mPrev = sound;
        else
            pool->mLast[priority] = sound;
        pool->mFirst[priority] = sound;
        return sound;
    }
    if (priority == 0) return nullptr;
    if (pool->mFirst[0]) {
        SoundPoolRelease(pool, pool->mLast[0], 0);
        sound = pool->mFree;
        goto take;
    }
    if (priority == 1) return nullptr;
    if (!pool->mFirst[1]) return nullptr;
    SoundPoolRelease(pool, pool->mLast[1], 1);
    sound = pool->mFree;
    goto take;
}

void fn_7FD4EA9C(u32 number, const Placement* place, bool noDelay, u8 flags, u32 priority) {
    if (gSoundTable[number].mSound == 0xFFFF) return;
    PooledSound* const sound = SoundPoolTake(&gSoundPool, priority);
    if (sound) {
        sndAddEmitter(&sound->mEmitter, &place->mPos, &place->x30_, gSoundTable[number].mFarthest,
                      gSoundTable[number].mCurve, noDelay ? kEmitterOnce : kEmitterOnce | kEmitterDelay,
                      gSoundTable[number].mSound, gSoundTable[number].mVolume, gSoundTable[number].mLeast, 0);
        sound->mFlags = flags;
        if (flags & PooledSound::kMoves) {
            sound->mPos = place->mPos;
            sound->mDir = place->mAxis.z;
            sound->mSpeed = place->x3c_;
            sound->mVolume = gSoundTable[number].mVolume;
        }
    } else {
        fn_7FD512F8(number, place, noDelay);
    }
}

void SoundPoolInit() { SoundPoolReset(&gSoundPool); }

void SoundPoolUpdate() { SoundPoolMove(&gSoundPool); }

static inline void Restart(SoundPool* pool) {
    SoundPoolStop(pool);
    SoundPoolReset(pool);
}

void SoundPoolStopAll() {
    Restart(&gSoundPool);
}

u32 fn_7FD4ED5C(const Placement* place, u32 count, const u32* numbers, const f32* distances) {
    Vec3 way;
    VecSub(&way, &place->mPos, &gEar.mPlace.mPos);
    const f32 distanceSq = VecLengthSq(&way);
    u32 i;
    for (i = 0; i < count - 1; i++) {
        if (distanceSq <= distances[i] * distances[i]) break;
    }
    return fn_7FD512F8(numbers[i], place, false);
}
