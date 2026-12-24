#include "Game/BlastWave.hpp"

#include "Engine/Math.hpp"
#include "Game/Effects.hpp"
#include "Game/ObjectRegistry.hpp"
#include "System/Heap.hpp"
#include "System/Memory.hpp"

const Color kFireColors[16] = {
    {139, 0, 0, 35}, {175, 35, 0, 55}, {215, 87, 7, 75}, {255, 155, 19, 95},
    {255, 203, 27, 119}, {255, 247, 35, 139}, {255, 251, 143, 159}, {255, 255, 255, 183},
    {255, 251, 143, 163}, {255, 247, 35, 143}, {255, 203, 27, 127}, {255, 155, 19, 107},
    {215, 87, 7, 87}, {175, 35, 0, 71}, {139, 0, 0, 51}, {91, 0, 0, 35},
};

BlastWaves gBlastWaves;

void BlastWaveUpdate(BlastWave* wave, u16 index, f32 dt) {
    if (wave->mShape.mDelay > 0.0f) {
        if ((wave->mShape.mDelay -= dt) > 0.0f) return;
        wave->mShape.mDelay = 0.0f;
    }
    if (!(wave->mDone.mDone >= 1.0f)) {
        const f32 value = wave->mDone.mValue;
        if (!wave->mBack) {
            VecAddScaled(&wave->mShape.mScale, &wave->mFrom, &wave->mGrowth, value);
        } else {
            if (value < 0.5f)
                VecAddScaled(&wave->mShape.mScale, &wave->mFrom, &wave->mGrowth, 2.0f * value);
            else
                VecAddScaled(&wave->mShape.mScale, &wave->mFrom, &wave->mGrowth, 2.0f * (1.0f - value));
            if (wave->mTurns) PlacementRotateAround(&wave->mPlace, &wave->mAxis, 1000.0f * dt);
        }
        const f32 done = GlideUpdate(&wave->mDone, dt);
        if (wave->mColors) {
            const f32 part = fn_7FC8E90C(done * wave->mNumColors, 1.0f);
            ColorBlendList(&wave->mColor, wave->mColors, wave->mNumColors, false, s32(wave->mNumColors * done), part);
        }
        if (done > wave->mShape.mFadeFrom) {
            const f32 left = (1.0f - done) / (1.0f - wave->mShape.mFadeFrom);
            wave->mColor.a = u8(FClamp(wave->mAlpha * left, 0.0f, 255.0f));
        }
        if (wave->mObject != kNoObject) {
            const Placement* place = ObjectPlace(wave->mObject);
            if (place) {
                Mtx34 m;
                fn_7FC8F9F0(&wave->mPlace.mPos, PlacementMatrix(place, &m), &wave->mOnObject);
            } else {
                wave->mObject = kNoObject;
            }
        }
    } else {
        IndexListGive(gBlastWaves.mUsed, index);
    }
}

void BlastWavesInit(s32 most) {
    MemClear(&gBlastWaves, sizeof(gBlastWaves));
    if (most != 0) {
        gBlastWaves.mModels[kBlastDisc] = EffectModelLoad("_shockwave/shockwave", true, true, false);
        gBlastWaves.mModels[kBlastSphere] = EffectModelLoad("_shocksphere/shocksphere", false, false, false);
        gBlastWaves.mWaves = static_cast<BlastWave*>(HeapAlloc(most * sizeof(BlastWave), 0));
        gBlastWaves.mUsed = IndexListNew(most);
    }
}

void BlastWavesClose() {
    IndexListDelete(gBlastWaves.mUsed);
    HeapFree(gBlastWaves.mWaves);
    for (int i = kNumBlastModels - 1; i >= 0; i--) {
        if (gBlastWaves.mModels[i]) StaticModelDelete(gBlastWaves.mModels[i]);
    }
    MemClear(&gBlastWaves, sizeof(gBlastWaves));
}

void BlastWavesClear() {
    if (gBlastWaves.mWaves) {
        u16 i = IndexListFirst(gBlastWaves.mUsed);
        if (i != IndexList::kNone) {
            do {
                const u16 next = IndexListNext(gBlastWaves.mUsed, i);
                IndexListGive(gBlastWaves.mUsed, i);
                i = next;
            } while (i != IndexList::kNone);
        }
    }
}

void BlastWavesUpdate(f32 dt) {
    if (gBlastWaves.mWaves) {
        u16 i = IndexListFirst(gBlastWaves.mUsed);
        if (i != IndexList::kNone) {
            do {
                const u16 next = IndexListNext(gBlastWaves.mUsed, i);
                BlastWave* wave = &gBlastWaves.mWaves[i];
                BlastWaveUpdate(wave, i, dt);
                i = next;
            } while (i != IndexList::kNone);
        }
    }
}

void BlastWavesDraw(const Camera* camera) {
    if (gBlastWaves.mWaves && IndexListFirst(gBlastWaves.mUsed) != IndexList::kNone) {
        u16 i = IndexListFirst(gBlastWaves.mUsed);
        while (i != IndexList::kNone) {
            const BlastWave* wave = &gBlastWaves.mWaves[i];
            if (wave->mShape.mDelay == 0.0f) {
                Mtx34 m;
                Color unused;       // the game keeps room for one
                fn_7FC90610(&m, &camera->mWorld, PlacementMatrixStretched(&wave->mPlace, &m, &wave->mShape.mScale));
                StaticModelSetColor(gBlastWaves.mModels[wave->mModel], wave->mColor.r, wave->mColor.g, wave->mColor.b, wave->mColor.a);
                StaticModelDraw(gBlastWaves.mModels[wave->mModel], &m, 0, 0);
            }
            i = IndexListNext(gBlastWaves.mUsed, i);
        }
    }
}

#define SMALLER(a, b) ((a) < (b) ? (a) : (b))
#define LARGER(a, b) ((a) > (b) ? (a) : (b))

BlastWave* BlastWaveNew(const Placement* place, ObjectId object, s32 model, const Vec3* from, const Vec3* to, const Color* color,
                        bool back, f32 seconds, f32 start, f32 fadeFrom, f32 delay) {
    if (gBlastWaves.mWaves) {
        const u16 index = IndexListTake(gBlastWaves.mUsed);
        if (index != IndexList::kNone) {
            BlastWave* wave = &gBlastWaves.mWaves[index];
            wave->mPlace = *place;
            wave->mModel = model;
            if (from)
                wave->mShape.mScale = *from;
            else
                wave->mShape.mScale.z = wave->mShape.mScale.y = wave->mShape.mScale.x = 0.1f;
            wave->mFrom = wave->mShape.mScale;
            if (to)
                VecSub(&wave->mGrowth, to, from);
            else
                wave->mGrowth.z = wave->mGrowth.y = wave->mGrowth.x = 10.0f;
            wave->mShape.mFadeFrom = fadeFrom / seconds;
            if (color)
                wave->mColor = *color;
            else
                wave->mColor.r = wave->mColor.g = wave->mColor.b = wave->mColor.a = 255;
            wave->mAlpha = wave->mColor.a;
            wave->mShape.mDelay = delay;
            wave->mBack = back;
            if (!back) {
                wave->mTurns = false;
                GlideStart(&wave->mDone, 0.0f, 1.0f, seconds, kGlideRoot, nullptr);
            } else {
                if (model == kBlastSphere) {
                    // Around its longest axis, unless it is about round
                    wave->mTurns = true;
                    Vec3 size;
                    size.x = FAbs(to->x);
                    size.y = FAbs(to->y);
                    size.z = FAbs(to->z);
                    if (size.x > size.y && size.x > size.z)
                        wave->mAxis = place->mAxis.x;
                    else if (size.y > size.x && size.y > size.z)
                        wave->mAxis = place->mAxis.y;
                    else
                        wave->mAxis = place->mAxis.z;
                    const f32 least = SMALLER(size.x, SMALLER(size.y, size.z));
                    const f32 most = LARGER(size.x, LARGER(size.y, size.z));
                    if (most / least > 1.5f) wave->mTurns = false;
                } else {
                    wave->mTurns = false;
                }
                GlideStart(&wave->mDone, 0.0f, 1.0f, seconds, kGlideHalfSines, nullptr);
            }
            GlideJump(&wave->mDone, start / seconds);
            const WObject* moving = ObjectById(object);
            if (moving) {
                wave->mObject = object;
                Mtx34 m;
                fn_7FC904DC(&m, PlacementMatrix(&moving->mPlace, &m));
                fn_7FC8F9F0(&wave->mOnObject, &m, &wave->mPlace.mPos);
            } else {
                wave->mObject = kNoObject;
            }
            return wave;
        }
    }
    return nullptr;
}

void BlastWaveAdd(const Placement* place, ObjectId object, s32 model, const Vec3* from, const Vec3* to, const Color* color,
                  bool back, f32 seconds, f32 start, f32 fadeFrom, f32 delay) {
    BlastWave* wave = BlastWaveNew(place, object, model, from, to, color, back, seconds, start, fadeFrom, delay);
    if (wave) {
        wave->mColors = nullptr;
        wave->mNumColors = 0;
    }
}

void BlastWaveAddFire(const Placement* place, ObjectId object, s32 model, const Vec3* from, const Vec3* to, const Color* colors,
                      s32 numColors, bool back, f32 seconds, f32 start, f32 fadeFrom, f32 delay) {
    BlastWave* wave = BlastWaveNew(place, object, model, from, to, nullptr, back, seconds, start, fadeFrom, delay);
    if (wave) {
        wave->mColors = colors ? colors : kFireColors;
        wave->mNumColors = colors ? numColors : 16;
    }
}
