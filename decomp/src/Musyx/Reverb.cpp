#include "Musyx/Reverb.hpp"

#include "Engine/Math.hpp"
#include "Musyx/Hardware.hpp"
#include "Musyx/Sound.hpp"

// In samples: three combs, two all-pass filters, then the last one of each channel; prime numbers all of them
extern const s32 kReverbDelays[8];

enum { kReverbCombs = 0, kReverbAllPasses = 3, kReverbLast = 5 };

void sndAuxCallbackReverbHI(u8 reason, void* info, void* user) {
    s32** buffers = static_cast<s32**>(info);
    SoundReverb* reverb = static_cast<SoundReverb*>(user);
    switch (reason) {
    case 0:
        if (!reverb->mOff) ReverbHiProcess(buffers[0], buffers[1], buffers[2], reinterpret_cast<ReverbHi*>(reverb));
        break;
    case 1: break;
    }
}

bool sndAuxCallbackPrepareReverbHI(SoundReverb* reverb) {
    reverb->mOff = false;
    return ReverbHiCreate(reinterpret_cast<ReverbHi*>(reverb), reverb->mColoration, reverb->mTime, reverb->mMix, reverb->mDamping,
                          reverb->mPreDelay, reverb->mCrosstalk);
}

static inline void SetDelay(ReverbDelay* delay, s32 samples) {
    delay->mOut = delay->mIn - samples * 4;
    while (delay->mOut < 0) delay->mOut += delay->mBytes;
}

static inline void CreateDelay(ReverbDelay* delay, s32 samples) {
    delay->mBytes = samples * 4;
    delay->mLine = static_cast<f32*>(fn_80026E50(samples * 4));
    fn_80005298(delay->mLine, 0, samples * 4);
    delay->mLast = 0.0f;
    SetDelay(delay, samples >> 1);
    delay->mIn = 0;
    delay->mOut = 0;
}

bool ReverbHiCreate(ReverbHi* reverb, f32 coloration, f32 time, f32 mix, f32 damping, f32 preDelay, f32 crosstalk) {
    if (coloration < 0.0f || coloration > 1.0f || time < 0.01f || time > 10.0f || mix < 0.0f || mix > 1.0f ||
        crosstalk < 0.0f || crosstalk > 1.0f || damping < 0.0f || damping > 1.0f || preDelay < 0.0f || preDelay > 0.1f)
        return false;
    fn_80005298(reverb, 0, sizeof(ReverbHi));
    for (u8 c = 0; c < 3; c++) {
        for (u8 k = 0; k < 3; k++) {
            CreateDelay(&reverb->mComb[0][c * 3 + k], kReverbDelays[k] + 2);
            SetDelay(&reverb->mComb[0][c * 3 + k], kReverbDelays[k]);
            reverb->mCombGain[0][c * 3 + k] = fn_80053BEC(10.0f, kReverbDelays[k] * -3 / (32000.0f * time));
        }
        for (u8 k = 0; k < 2; k++) {
            CreateDelay(&reverb->mAllPass[0][c * 3 + k], kReverbDelays[kReverbAllPasses + k] + 2);
            SetDelay(&reverb->mAllPass[0][c * 3 + k], kReverbDelays[kReverbAllPasses + k]);
        }
        CreateDelay(&reverb->mAllPass[c][2], kReverbDelays[kReverbLast + c] + 2);
        SetDelay(&reverb->mAllPass[c][2], kReverbDelays[kReverbLast + c]);
        reverb->mLowPass[c] = 0.0f;
    }
    reverb->mAllPassGain = coloration;
    reverb->mLevel = mix;
    reverb->mCrosstalk = crosstalk;
    reverb->mDamping = damping;
    if (reverb->mDamping < 0.05f) reverb->mDamping = 0.05f;
    reverb->mDamping = 1.0f - (0.05f + 0.8f * reverb->mDamping);
    if (preDelay != 0.0f) {
        reverb->mPreDelaySize = s32(32000.0f * preDelay);
        for (u8 c = 0; c < 3; c++) {
            reverb->mPreDelayLine[c] = static_cast<f32*>(fn_80026E50(reverb->mPreDelaySize * 4));
            fn_80005298(reverb->mPreDelayLine[c], 0, reverb->mPreDelaySize * 4);
            reverb->mPreDelayAt[c] = reverb->mPreDelayLine[c];
        }
    } else {
        reverb->mPreDelaySize = 0;
        for (u8 c = 0; c < 3; c++) {
            reverb->mPreDelayAt[c] = nullptr;
            reverb->mPreDelayLine[c] = nullptr;
        }
    }
    return true;
}
