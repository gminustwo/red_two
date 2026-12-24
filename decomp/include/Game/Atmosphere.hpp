#pragma once

#include "Game/EngineSound.hpp"
#include "Engine/Placement.hpp"
#include "Musyx/Sound.hpp"
#include "types.h"

// The sound that some missions have all around: wind, a station's hum. The game's own names for the classes are ATMOBASE,
// ATMOGENERIC, ATMO3, ATMO6 and ATMO7 (after the missions), in a namespace AUD.
struct Atmosphere;
struct AtmosphereTable {
    u8 x00_[8];
    Atmosphere* (*Delete)(Atmosphere*, s16 how);    // +0x08: the destructor; how > 0 frees the memory too
    void (*Update)(Atmosphere*, f32 dt);            // +0x0C
    void (*Pause)(Atmosphere*);                     // +0x10: for a cutscene
    void (*Resume)(Atmosphere*);                    // +0x14
    void (*Tell)(Atmosphere*, u32 what);            // +0x18: from the mission's script
};
CHECK_OFFSETOF(AtmosphereTable, Tell, 0x18);

struct Atmosphere {
    AtmosphereTable* mTable;

    Atmosphere* Delete(s16 how) { return mTable->Delete(this, how); }
    void Update(f32 dt) { mTable->Update(this, dt); }
    void Pause() { mTable->Pause(this); }
    void Resume() { mTable->Resume(this); }
    void Tell(u32 what) { mTable->Tell(this, what); }
};

// One sound, always as loud.
struct AtmosphereGeneric : Atmosphere {
    u32 mNumber;                    // +0x04
    bool mPaused;                   // +0x08
    VoiceId mVoice;                 // +0x0C
};
CHECK_SIZEOF(AtmosphereGeneric, 0x10);

// Hoth: two sounds with a place each, of which the louder one is heard: loudest at half of its reach, silent beyond it.
struct AtmosphereHoth : Atmosphere {
    bool mPaused;                   // +0x04
    VoiceId mVoice;                 // +0x08
    f32 mVolume;                    // +0x0C
};
CHECK_SIZEOF(AtmosphereHoth, 0x10);

// Kothlis: one sound where the ground is about as high as the water, another one elsewhere. Both are silent up high.
struct AtmosphereKothlis : Atmosphere {
    bool mPaused;                   // +0x04
    VoiceId mOpen;                  // +0x08
    VoiceId mShore;                   // +0x0C
    f32 mOpenVolume;                // +0x10
    f32 mShoreVolume;                 // +0x14: goes to mShoreVolumeTo, 2 a second
    f32 mShoreVolumeTo;
};
CHECK_SIZEOF(AtmosphereKothlis, 0x1C);

// Prefsbelt: something at one place, from when the script says so.
struct AtmospherePrefsbelt : Atmosphere {
    LoopSound mSound;               // +0x04
    Placement mPlace;               // +0x6C
    bool mPaused;                   // +0xB0
    bool mOn;                       // +0xB1
};
CHECK_OFFSETOF(AtmospherePrefsbelt, mPaused, 0xB0);
CHECK_SIZEOF(AtmospherePrefsbelt, 0xB4);

extern bool gAtmosphereMade;
extern u8 gAtmospherePaused;
extern Atmosphere* gAtmosphere;     // null for most missions

void AtmosphereInit();
void AtmosphereEnd();
void AtmosphereUpdate(f32 dt);      // makes it first
void AtmospherePause();
void AtmosphereResume();
void AtmosphereTell(u32 what);
