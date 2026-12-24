#include "Game/Atmosphere.hpp"

#include "Engine/Math.hpp"
#include "Game/Craft.hpp"
#include "Game/CraftParts.hpp"
#include "Game/Game.hpp"
#include "Game/HeightRay.hpp"
#include "Game/Listener.hpp"
#include "Game/Sounds.hpp"
#include "System/Heap.hpp"

bool gAtmosphereMade;
u8 gAtmospherePaused;
Atmosphere* gAtmosphere;

extern const u32 kAtmosphereTable[];
extern const u32 kAtmosphereGenericTable[];
extern const u32 kAtmosphereHothTable[];
extern const u32 kAtmosphereKothlisTable[];
extern const u32 kAtmospherePrefsbeltTable[];
extern const Vec3 kHothSoundPlaces[2];

static inline VoiceId Check(VoiceId voice) { return sndFXCheck(voice); }
void AtmosphereHothMix(AtmosphereHoth* atmosphere, f32 dt);
void AtmosphereKothlisMix(AtmosphereKothlis* atmosphere, f32 dt);

// The classes as their constructors see them, see Game/NewObject.hpp.
#ifdef __MWERKS__
#define TABLE(name) virtual ~name();
#define NEW static void* operator new(unsigned long size);
#define SET_TABLE(table)
struct NewAtmosphere {
    virtual ~NewAtmosphere();
    virtual void Update(f32 dt) = 0;
    NewAtmosphere() {}
};
#else
#define TABLE(name)
#define NEW static void* operator new(unsigned long size) noexcept { return MemNew(size); }
#define SET_TABLE(table) mTable = table
struct NewAtmosphere {
    const u32* mTable;
    void Update(f32 dt) { reinterpret_cast<Atmosphere*>(this)->Update(dt); }
    NewAtmosphere() { SET_TABLE(kAtmosphereTable); }
};
#endif

struct NewAtmosphereGeneric : NewAtmosphere {
    TABLE(NewAtmosphereGeneric)
    NEW
#ifdef __MWERKS__
    virtual void Update(f32 dt);
#endif
    u32 mNumber;
    bool mPaused;
    VoiceId mVoice;

    NewAtmosphereGeneric(bool paused, u32 number);
};
CHECK_SIZEOF(NewAtmosphereGeneric, sizeof(AtmosphereGeneric));

struct NewAtmosphereHoth : NewAtmosphere {
    TABLE(NewAtmosphereHoth)
    NEW
#ifdef __MWERKS__
    virtual void Update(f32 dt);
#endif
    bool mPaused;
    VoiceId mVoice;
    f32 mVolume;

    NewAtmosphereHoth(bool paused);
};
CHECK_SIZEOF(NewAtmosphereHoth, sizeof(AtmosphereHoth));

struct NewAtmosphereKothlis : NewAtmosphere {
    TABLE(NewAtmosphereKothlis)
    NEW
#ifdef __MWERKS__
    virtual void Update(f32 dt);
#endif
    bool mPaused;
    VoiceId mOpen;
    VoiceId mShore;
    f32 mOpenVolume;
    f32 mShoreVolume;
    f32 mShoreVolumeTo;

    NewAtmosphereKothlis(bool paused);
};
CHECK_SIZEOF(NewAtmosphereKothlis, sizeof(AtmosphereKothlis));

struct NewAtmospherePrefsbelt : NewAtmosphere {
    TABLE(NewAtmospherePrefsbelt)
    NEW
#ifdef __MWERKS__
    virtual void Update(f32 dt);
#endif
    LoopSound mSound;
    Placement mPlace;
    bool mPaused;
    bool mOn;

    NewAtmospherePrefsbelt(bool paused);
};
CHECK_SIZEOF(NewAtmospherePrefsbelt, sizeof(AtmospherePrefsbelt));

static inline void SetTable(Atmosphere* atmosphere, const u32* table) {
    *reinterpret_cast<const u32**>(atmosphere) = table;
}

struct AtmosphereHead {
    const u32* mTable;
};

static inline void EndBase(Atmosphere* atmosphere) {
    if (atmosphere) reinterpret_cast<AtmosphereHead*>(atmosphere)->mTable = kAtmosphereTable;
}

void AtmosphereInit() {
    gAtmosphereMade = false;
    gAtmospherePaused = false;
}

void AtmosphereEnd() {
    if (!gAtmosphereMade) return;
    if (gAtmosphere) {
        if (gAtmosphere) gAtmosphere->Delete(1);
    }
    gAtmosphereMade = false;
}

Atmosphere* AtmosphereDelete(Atmosphere* atmosphere, s16 how) {
    if (atmosphere) {
        SetTable(atmosphere, kAtmosphereTable);
        if (how > 0) MemDelete(atmosphere);
    }
    return atmosphere;
}

static inline void Make() {
    gAtmosphere = nullptr;
    switch (gGame.mMission) {
    case kMissionDs1:
    case kMission16:
        gAtmosphere = reinterpret_cast<Atmosphere*>(new NewAtmosphereGeneric(gAtmospherePaused, 0x139));
        break;
    case kMissionHoth:
        gAtmosphere = reinterpret_cast<Atmosphere*>(new NewAtmosphereHoth(gAtmospherePaused));
        break;
    case kMissionKothlis:
        gAtmosphere = reinterpret_cast<Atmosphere*>(new NewAtmosphereKothlis(gAtmospherePaused));
        break;
    case kMissionPrefsbelt:
        gAtmosphere = reinterpret_cast<Atmosphere*>(new NewAtmospherePrefsbelt(gAtmospherePaused));
        break;
    case kMissionBespin:
        gAtmosphere = reinterpret_cast<Atmosphere*>(new NewAtmosphereGeneric(gAtmospherePaused, 0x143));
        break;
    }
    gAtmosphereMade = true;
}

void AtmosphereUpdate(f32 dt) {
    if (!gAtmosphereMade)
        Make();
    else if (gAtmosphere)
        gAtmosphere->Update(dt);
}

void AtmospherePause() {
    if (gAtmosphereMade && gAtmosphere) gAtmosphere->Pause();
    gAtmospherePaused = true;
}

void AtmosphereResume() {
    if (gAtmosphereMade && gAtmosphere) gAtmosphere->Resume();
    gAtmospherePaused = false;
}

void AtmosphereTell(u32 what) {
    if (gAtmosphereMade && gAtmosphere) gAtmosphere->Tell(what);
}

void AtmosphereTold(Atmosphere*, u32) {}

NewAtmosphereGeneric::NewAtmosphereGeneric(bool paused, u32 number) {
    SET_TABLE(kAtmosphereGenericTable);
    mNumber = number;
    mVoice = kNoVoiceId;
    mPaused = paused;
    Update(0.0f);
}

AtmosphereGeneric* AtmosphereGenericDelete(AtmosphereGeneric* atmosphere, s16 how) {
    if (atmosphere) {
        SetTable(atmosphere, kAtmosphereGenericTable);
        sndFXKeyOff(atmosphere->mVoice);
        EndBase(atmosphere);
        if (how > 0) MemDelete(atmosphere);
    }
    return atmosphere;
}

void AtmosphereGenericUpdate(AtmosphereGeneric* atmosphere, f32) {
    atmosphere->mVoice = Check(atmosphere->mVoice);
    if (!atmosphere->mPaused && atmosphere->mVoice == kNoVoiceId)
        atmosphere->mVoice = SoundPlayPanned(atmosphere->mNumber, 0x40, 0x40, 127);
}

void AtmosphereGenericPause(AtmosphereGeneric* atmosphere) {
    if (atmosphere->mPaused) return;
    sndFXKeyOff(atmosphere->mVoice);
    atmosphere->mVoice = kNoVoiceId;
    atmosphere->mPaused = true;
}

void AtmosphereGenericResume(AtmosphereGeneric* atmosphere) { atmosphere->mPaused = false; }

NewAtmosphereHoth::NewAtmosphereHoth(bool paused) {
    SET_TABLE(kAtmosphereHothTable);
    mVoice = kNoVoiceId;
    mVolume = 0.0f;
    mPaused = paused;
    if (!paused) AtmosphereHothMix(reinterpret_cast<AtmosphereHoth*>(this), 0.0f);
}

AtmosphereHoth* AtmosphereHothDelete(AtmosphereHoth* atmosphere, s16 how) {
    if (atmosphere) {
        SetTable(atmosphere, kAtmosphereHothTable);
        sndFXKeyOff(atmosphere->mVoice);
        EndBase(atmosphere);
        if (how > 0) MemDelete(atmosphere);
    }
    return atmosphere;
}

void AtmosphereHothMix(AtmosphereHoth* atmosphere, f32) {
    static const f32 kNear[2] = {300.0f, 150.0f};
    static const f32 kFar[2] = {2000.0f, 1400.0f};
    f32 volumes[2];
    for (u32 i = 0; i < 2; i++) {
        Vec3 way;
        VecSub(&way, &gEar.mPlace.mPos, &kHothSoundPlaces[i]);
        const f32 distance = fn_7FC90A9C(&way);
        const f32 part = FClamp(distance / kFar[i], kNear[i] / kFar[i], 1.0f);
        volumes[i] = FAtMost(1.5f * (1.0f - 2.0f * FAbs(part - 0.5f)), 1.0f);
    }
    u32 number;
    if (volumes[0] > volumes[1]) {
        atmosphere->mVolume = volumes[0];
        number = 0x178;
    } else {
        atmosphere->mVolume = volumes[1];
        number = 0x179;
    }
    if (atmosphere->mVoice == kNoVoiceId)
        atmosphere->mVoice = SoundPlayPanned(number, 0x40, 0x40, 127.0f * atmosphere->mVolume);
    else
        sndFXCtrl(atmosphere->mVoice, kControlVolume, 127.0f * atmosphere->mVolume);
}

void AtmosphereHothUpdate(AtmosphereHoth* atmosphere, f32 dt) {
    atmosphere->mVoice = Check(atmosphere->mVoice);
    AtmosphereHothMix(atmosphere, dt);
}

void AtmosphereHothPause(AtmosphereHoth* atmosphere) {
    if (atmosphere->mPaused) return;
    sndFXKeyOff(atmosphere->mVoice);
    atmosphere->mVoice = kNoVoiceId;
    atmosphere->mPaused = true;
}

void AtmosphereHothResume(AtmosphereHoth* atmosphere) { atmosphere->mPaused = false; }

NewAtmosphereKothlis::NewAtmosphereKothlis(bool paused) {
    SET_TABLE(kAtmosphereKothlisTable);
    mOpen = kNoVoiceId;
    mShore = kNoVoiceId;
    mShoreVolume = 0.0f;
    mShoreVolumeTo = 0.0f;
    mOpenVolume = 0.0f;
    mPaused = paused;
    if (!paused) AtmosphereKothlisMix(reinterpret_cast<AtmosphereKothlis*>(this), 0.0f);
}

AtmosphereKothlis* AtmosphereKothlisDelete(AtmosphereKothlis* atmosphere, s16 how) {
    if (atmosphere) {
        SetTable(atmosphere, kAtmosphereKothlisTable);
        sndFXKeyOff(atmosphere->mOpen);
        sndFXKeyOff(atmosphere->mShore);
        EndBase(atmosphere);
        if (how > 0) MemDelete(atmosphere);
    }
    return atmosphere;
}

void AtmosphereKothlisMix(AtmosphereKothlis* atmosphere, f32 dt) {
    const Vec3* const ear = &gEar.mPlace.mPos;
    f32 ground;
    f32 water;
    if (HeightGroundAndWater(ear->x, ear->z, &ground, &water, nullptr, nullptr)) {
        const f32 low = 1.0f - FClamp(0.0016666667f * (ear->y - water), 0.0f, 1.0f);
        const f32 depth = FAtMost(0.04f * FAbs(water - ground), 1.0f);
        const f32 shore = (1.0f - depth) * FClamp(3.3333333f * (low - 0.7f), 0.0f, 1.0f);
        atmosphere->mOpenVolume = low * (1.0f - shore);
        atmosphere->mShoreVolumeTo = low * shore;
    }
    if (atmosphere->mShoreVolumeTo > atmosphere->mShoreVolume)
        atmosphere->mShoreVolume = FMin(atmosphere->mShoreVolume + 2.0f * dt, atmosphere->mShoreVolumeTo);
    else
        atmosphere->mShoreVolume = FClamp(atmosphere->mShoreVolume - 2.0f * dt, atmosphere->mShoreVolumeTo, 1.0f);
    if (atmosphere->mPaused) return;
    if (atmosphere->mShore == kNoVoiceId)
        atmosphere->mShore = SoundPlayPanned(0x144, 0x40, 0x40, 127.0f * atmosphere->mShoreVolume);
    else
        sndFXCtrl(atmosphere->mShore, kControlVolume, 127.0f * atmosphere->mShoreVolume);
    if (atmosphere->mOpen == kNoVoiceId)
        atmosphere->mOpen = SoundPlayPanned(0x145, 0x40, 0x40, 127.0f * atmosphere->mOpenVolume);
    else
        sndFXCtrl(atmosphere->mOpen, kControlVolume, 127.0f * atmosphere->mOpenVolume);
}

void AtmosphereKothlisUpdate(AtmosphereKothlis* atmosphere, f32 dt) {
    atmosphere->mOpen = Check(atmosphere->mOpen);
    atmosphere->mShore = Check(atmosphere->mShore);
    AtmosphereKothlisMix(atmosphere, dt);
}

void AtmosphereKothlisPause(AtmosphereKothlis* atmosphere) {
    if (atmosphere->mPaused) return;
    sndFXKeyOff(atmosphere->mOpen);
    sndFXKeyOff(atmosphere->mShore);
    atmosphere->mOpen = kNoVoiceId;
    atmosphere->mShore = kNoVoiceId;
    atmosphere->mPaused = true;
}

void AtmosphereKothlisResume(AtmosphereKothlis* atmosphere) { atmosphere->mPaused = false; }

NewAtmospherePrefsbelt::NewAtmospherePrefsbelt(bool paused) {
    SET_TABLE(kAtmospherePrefsbeltTable);
    mSound.Init();
    mPaused = paused;
    mOn = false;
    mPlace.mPos.x = 4615.0f;
    mPlace.mPos.y = 186.0f;
    mPlace.mPos.z = 6748.0f;
    VecZero(&mPlace.x30_);
    mPlace.x3c_ = 0.0f;
}

AtmospherePrefsbelt* AtmospherePrefsbeltDelete(AtmospherePrefsbelt* atmosphere, s16 how) {
    if (atmosphere) {
        SetTable(atmosphere, kAtmospherePrefsbeltTable);
        if (atmosphere->mOn) fn_7FD4E02C(&atmosphere->mSound);
        EndBase(atmosphere);
        if (how > 0) MemDelete(atmosphere);
    }
    return atmosphere;
}

void AtmospherePrefsbeltPause(AtmospherePrefsbelt* atmosphere) {
    if (atmosphere->mPaused) return;
    fn_7FD4E1B8(&atmosphere->mSound);
    atmosphere->mPaused = true;
}

void AtmospherePrefsbeltResume(AtmospherePrefsbelt* atmosphere) {
    if (!atmosphere->mPaused) return;
    fn_7FD4E20C(&atmosphere->mSound);
    if (atmosphere->mOn) fn_7FD4DFC8(&atmosphere->mSound, 0x14E, 127, true, true);
    atmosphere->mPaused = false;
}

void AtmospherePrefsbeltUpdate(AtmospherePrefsbelt* atmosphere, f32) {
    if (atmosphere->mOn) fn_7FD4E088(&atmosphere->mSound, &atmosphere->mPlace, 127);
}

void AtmospherePrefsbeltTell(AtmospherePrefsbelt* atmosphere, u32 what) {
    if (what != 0) return;
    if (!atmosphere->mOn && !atmosphere->mPaused) fn_7FD4DFC8(&atmosphere->mSound, 0x14E, 127, true, true);
    atmosphere->mOn = true;
}
