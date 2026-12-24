#include "Musyx/Adsr.hpp"

#include "Engine/Math.hpp"
#include "System/Runtime.hpp"

enum { kFull = 0x7FFF0000, kMostDecibel = 193 };        // 193 steps from silence to the full volume

// Volumes for 193 steps of loudness, the loudest first; lbl_80062D04 goes the other way.
extern const u16 lbl_80062B80[kMostDecibel + 1];

static inline s32 VolumeAt(s32 index) {
    s32 step = kMostDecibel - ((index + 0x8000) >> 16);
    if (step < 0) step = 0;
    return lbl_80062B80[step] << 16;
}

u32 fn_8001B6AC(s32 time) { return fn_8004F5DC(1000.0f * fn_80053BEC(2.0f, 1.2715658e-08f * time)); }

// The next state of the envelope; states that take no time are left out.
u32 AdsrNext(Adsr* adsr) {
    u32 over = false;
    switch (adsr->mMode) {
    case Adsr::kLinear:
        switch (adsr->mState) {
        case Adsr::kStart:
            if ((adsr->mCount = adsr->mAttackTime) != 0) {
                adsr->mState = Adsr::kAttack;
                adsr->mVolume = 0;
                adsr->mDelta = kFull / adsr->mAttackTime;
                break;
            }
        case Adsr::kAttack:
            if ((adsr->mCount = adsr->mDecayTime) != 0) {
                adsr->mState = Adsr::kDecay;
                adsr->mVolume = kFull;
                adsr->mDelta = -((kFull - (adsr->mSustainLevel << 16)) / adsr->mDecayTime);
                break;
            }
        case Adsr::kDecay:
            if (adsr->mSustainLevel != 0) {
                adsr->mState = Adsr::kSustain;
                adsr->mVolume = adsr->mSustainLevel << 16;
                adsr->mDelta = 0;
                break;
            }
        case Adsr::kRelease:
            adsr->mVolume = 0;
            over = true;
            break;
        }
        break;
    case Adsr::kDecibel:
        switch (adsr->mState) {
        case Adsr::kStart:
            if ((adsr->mCount = adsr->mAttackTime) != 0) {
                adsr->mState = Adsr::kAttack;
                if (adsr->x26_ == 0) {
                    adsr->mVolume = 0;
                    adsr->mDelta = kFull / adsr->mCount;
                } else {
                    adsr->mIndex = 0;
                    adsr->mVolume = 0;
                    adsr->mDelta = (kMostDecibel << 16) / adsr->mCount;
                }
                break;
            }
        case Adsr::kAttack:
            adsr->mCount = adsr->mDecayTime * (u32((kMostDecibel - adsr->mSustainLevel) << 16) / kMostDecibel) >> 16;
            if (adsr->mCount != 0) {
                adsr->mState = Adsr::kDecay;
                adsr->mVolume = kFull;
                adsr->mIndex = kMostDecibel << 16;
                adsr->mDelta = -(((kMostDecibel - adsr->mSustainLevel) << 16) / adsr->mCount);
                break;
            }
        case Adsr::kDecay:
            if (adsr->mSustainLevel != 0) {
                adsr->mState = Adsr::kSustain;
                adsr->mIndex = adsr->mSustainLevel << 16;
                adsr->mVolume = VolumeAt(adsr->mIndex);
                adsr->mDelta = 0;
                break;
            }
        case Adsr::kRelease:
            adsr->mVolume = 0;
            over = true;
            break;
        }
        break;
    }
    return over;
}

u32 fn_8001B974(Adsr* adsr) {
    adsr->mState = Adsr::kStart;
    return AdsrNext(adsr);
}

u32 fn_8001B99C(Adsr* adsr, u32 time) {
    switch (adsr->mMode) {
    case Adsr::kLinear:
        adsr->mState = Adsr::kRelease;
        if ((adsr->mCount = time) == 0) {
            adsr->mCount = 1;
            adsr->mDelta = 0;
            return true;
        }
        adsr->mDelta = -(adsr->mVolume / time);
        break;
    case Adsr::kDecibel:
        if (adsr->x26_ == 0 && adsr->mState == Adsr::kAttack) {
            adsr->mIndex = (kMostDecibel - lbl_80062D04[adsr->mVolume >> 21]) << 16;
        }
        adsr->mCount = fn_8004F5DC(0.0003238342f * adsr->mIndex * time) >> 12;      // as much of the time as is left to fall
        adsr->mState = Adsr::kRelease;
        if (adsr->mCount == 0) {
            adsr->mCount = 1;
            adsr->mVolume = 0;
            adsr->mIndex = 0;
            adsr->mDelta = 0;
            return true;
        }
        adsr->mDelta = -(adsr->mIndex / adsr->mCount);
        break;
    }
    return false;
}

u32 fn_8001BAF0(Adsr* adsr) {
    switch (adsr->mMode) {
    case Adsr::kLinear:
    case Adsr::kDecibel:
        return fn_8001B99C(adsr, adsr->mReleaseTime);
    }
    return false;
}

u32 fn_8001BB34(Adsr* adsr, u16* volume, u16* delta) {
    u32 over = false;
    switch (adsr->mMode) {
    case Adsr::kLinear:
        if (adsr->mState != Adsr::kSustain) {
            const s32 old = adsr->mVolume;
            adsr->mVolume += adsr->mDelta;
            *volume = old >> 16;
            if (adsr->mDelta >= 0) {
                *delta = adsr->mDelta >> 21;
            } else {
                *delta = -(-adsr->mDelta >> 21);
            }
            if (--adsr->mCount == 0) over = AdsrNext(adsr);
        } else {
            *volume = adsr->mVolume >> 16;
            *delta = 0;
        }
        break;
    case Adsr::kDecibel:
        if (adsr->mState != Adsr::kSustain) {
            const s32 old = adsr->mVolume;
            if (adsr->x26_ == 0 && adsr->mState == Adsr::kAttack) {
                adsr->mVolume = old + adsr->mDelta;
            } else {
                adsr->mIndex += adsr->mDelta;
                adsr->mVolume = VolumeAt(adsr->mIndex);
            }
            *volume = old >> 16;
            const s32 change = adsr->mVolume - old;
            if (change >= 0) {
                *delta = change >> 21;
            } else {
                *delta = -(-change >> 21);
            }
            if (--adsr->mCount == 0) over = AdsrNext(adsr);
        } else {
            *volume = adsr->mVolume >> 16;
            *delta = 0;
        }
        break;
    }
    return over;
}

u32 fn_8001BCD4(Adsr* adsr, u16* volume, u16* delta) {
    for (u8 i = 0; i < 15; i++) {
        if (fn_8001BB34(adsr, volume, delta)) return true;
    }
    return false;
}
