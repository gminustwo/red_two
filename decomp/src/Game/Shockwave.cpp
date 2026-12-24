#include "Game/Shockwave.hpp"

#include "Engine/Geometry.hpp"
#include "Engine/Math.hpp"
#include "Engine/Placement.hpp"
#include "System/Heap.hpp"
#include "System/Memory.hpp"

extern const Vec3 kRingCorners[4] = {{-1.0f, 0.0f, -1.0f}, {1.0f, 0.0f, -1.0f}, {1.0f, 0.0f, 1.0f}, {-1.0f, 0.0f, 1.0f}};
extern const Vec3 kBeamCorners[4] = {{-1.0f, -1.0f, 0.0f}, {1.0f, -1.0f, 0.0f}, {1.0f, 1.0f, 0.0f}, {-1.0f, 1.0f, 0.0f}};

Shockwaves* gShockwaves;

void ShockwavesOpen(u32 count) {
    Shockwaves* waves = static_cast<Shockwaves*>(HeapAlloc(sizeof(Shockwaves), 0));
    MemClear(waves, sizeof(Shockwaves));
    waves->mCount = count;
    gShockwaves = waves;
    waves->mWaves = static_cast<Shockwave*>(HeapAlloc(count * sizeof(Shockwave), 0));
    MemClear(waves->mWaves, count * sizeof(Shockwave));
    ShockwavesClear();
}

void ShockwavesClose() {
    Shockwaves* waves = gShockwaves;
    ShockwavesClear();
    HeapFree(waves->mWaves);
    HeapFree(waves);
    gShockwaves = nullptr;
}

void ShockwavesClear() {
    int i;
    Shockwaves* waves = gShockwaves;
    for (i = 0; i < kNumWaveKinds; i++) {
        while (waves->mFirst[i]) {
            Shockwave* wave = waves->mFirst[i];
            waves->mFirst[i] = wave->mNext;
            ShockwaveClose(wave);
        }
    }
    for (i = 0; i < waves->mCount; i++) {
        waves->mWaves[i].mNext = i != waves->mCount - 1 ? &waves->mWaves[i + 1] : nullptr;
    }
    waves->mFree = waves->mWaves;
    for (i = 0; i < kNumWaveKinds; i++) {
        waves->mLast[i] = nullptr;
        waves->mFirst[i] = nullptr;
    }
}

void ShockwaveAdd(s32 kind, const Placement* place) {
    Shockwaves* waves = gShockwaves;
    Shockwave* wave = ShockwaveTake(waves);
    if (waves->mLast[kind]) waves->mLast[kind]->mNext = wave;
    waves->mLast[kind] = wave;
    if (!waves->mFirst[kind]) waves->mFirst[kind] = wave;
    wave->mAge = 0.0f;
    wave->mPlace = *place;
    switch (kind) {
    case kWaveRing:
        wave->mMesh = fn_7FD32384(1, 2, kRingCorners, 4, nullptr, 0);
        wave->mLeft = 0.8f;
        break;
    case kWaveBeam:
        wave->mMesh = fn_7FD32384(1, 2, kBeamCorners, 4, nullptr, 0);
        wave->mLeft = 0.5f;
        break;
    }
}

void ShockwavesUpdate(f32 dt) {
    Shockwaves* waves = gShockwaves;
    int kind;
    for (kind = 0; kind < kNumWaveKinds; kind++) {
        Shockwave* wave;
        if ((wave = waves->mFirst[kind]) != nullptr) {
            for (; wave; wave = wave->mNext) {
                wave->mLeft -= dt;
                wave->mAge += dt;
            }
        }
    }
    for (kind = 0; kind < kNumWaveKinds; kind++) {
        while (waves->mFirst[kind] && waves->mFirst[kind]->mLeft <= 0.0f) {
            Shockwave* wave = waves->mFirst[kind];
            waves->mFirst[kind] = wave->mNext;
            wave->mNext = waves->mFree;
            waves->mFree = wave;
            if (!waves->mFirst[kind]) waves->mLast[kind] = nullptr;
            ShockwaveClose(wave);
        }
    }
}

void ShockwavesDraw() {
    RgbColor color;
    Mtx34 place;
    Mtx34 turn;
    int kind;
    Shockwave* wave;
    Shockwaves* waves = gShockwaves;
    for (kind = 0; kind < kNumWaveKinds; kind++) {
        if ((wave = waves->mFirst[kind]) == nullptr) continue;
        for (; wave; wave = wave->mNext) {
            switch (kind) {
            case kWaveRing: {
                f32 size = 1.0f + wave->mAge;
                fn_7FC8FEC4(&place, 17.5f * size * size * size);
                fn_7FC907F8(&place, 0.0f, 40.0f * wave->mAge, 0.0f);
                fn_7FC907F8(&place, wave->mPlace.mPos.x, wave->mPlace.mPos.y, wave->mPlace.mPos.z);
                f32 alpha = FClamp(1500.0f * wave->mLeft, 0.0f, 255.0f);
                f32 light = FClamp(75.0f * (0.5f - wave->mAge), 0.0f, 255.0f);
                color.r = color.g = color.b = light;
                fn_7FD324C4(wave->mMesh, alpha, &color, &place);
                break;
            }
            case kWaveBeam: {
                fn_7FC900A8(&turn, 1000.0f * wave->mAge);
                PlacementMatrix(&wave->mPlace, &place);
                fn_7FC90610(&place, &place, &turn);
                fn_7FC9077C(&place, 1.0f + 8.0f * wave->mAge);
                fn_7FC8FD64(&place, &wave->mPlace.mPos, 3);
                f32 alpha = wave->mLeft < 0.25f ? 255.0f * EaseInOut(4.0f * wave->mLeft) : 255.0f;
                f32 light = FClamp(45.0f * (0.5f - wave->mAge), 0.0f, 255.0f);
                color.r = color.g = color.b = light;
                fn_7FD324C4(wave->mMesh, alpha, &color, &place);
                break;
            }
            }
        }
    }
}

Shockwave* ShockwaveTake(Shockwaves* waves) {
    Shockwave* wave;
    if (waves->mFree) {
        wave = waves->mFree;
        waves->mFree = wave->mNext;
    } else {
        for (int kind = 0; kind < kNumWaveKinds; kind++) {
            if ((wave = waves->mFirst[kind]) != nullptr) {
                if ((waves->mFirst[kind] = wave->mNext) == nullptr) waves->mLast[kind] = nullptr;
                ShockwaveClose(wave);
                break;
            }
        }
    }
    wave->mNext = nullptr;
    wave->mMesh = nullptr;
    return wave;
}

void ShockwaveClose(Shockwave* wave) {
    fn_7FD32484(wave->mMesh);
    wave->mMesh = nullptr;
}
