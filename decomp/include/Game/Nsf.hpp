#pragma once

#include "Game/CraftParts.hpp"

struct NsfData : CraftData {
    NsfData();
};

struct NsfLasers : CraftLasers {
    u8 mGun;                        // +0x20: 0 or 1, the one that fires next
};
CHECK_SIZEOF(NsfLasers, 0x24);

struct NsfMissiles : CraftMissiles {
    u8 mTube;                       // +0x528: always 0: it has only one
};
CHECK_SIZEOF(NsfMissiles, 0x52C);

// The Naboo starfighter.
struct Nsf : Craft {
    CraftGlow mGlow;                // +0x764
    CraftPlasma mPlasma;            // +0x9B8
    NsfLasers mLasers;              // +0x9F0
    NsfMissiles mMissiles;          // +0xA14
};
CHECK_OFFSETOF(Nsf, mLasers, 0x9F0);
CHECK_OFFSETOF(Nsf, mMissiles, 0xA14);
CHECK_SIZEOF(Nsf, 0xF40);

extern const u32 lbl_7FDC248C[];    // the cockpit's table of virtual functions
struct NsfCockpit : Cockpit {
    Nsf* mCraft;                    // +0x1CC

    NsfCockpit() {
#ifndef __MWERKS__                  // that one does it by itself
        SetTable(this, 0x80, lbl_7FDC248C);
#endif
        mClass = kCraftNsf;
    }
};
CHECK_SIZEOF(NsfCockpit, 0x1D0);

// Game/Nsf.cpp
NsfData* fn_7FC5486C(NsfData* data, s16 kind);
void NsfLoadData(NsfData* data);
Craft* NsfCreate();
Nsf* fn_7FC54B9C(Nsf* craft, s16 kind);

// Game/NsfEffects.cpp
bool NsfEffectsInit(Nsf* craft);
void NsfEffectsClose(Nsf* craft);
void NsfEffectsReset(Nsf* craft);
void NsfEffectsUpdate(Nsf* craft);
void NsfEffectsDraw(Nsf* craft, u32 r4);

// Game/NsfWeapons.cpp
void NsfFire(NsfLasers* lasers, s32 how);
s32 NsfMissileMuzzle(NsfMissiles* missiles, Placement* out, Craft* craft, bool stay);
void NsfWeaponsInit(Nsf* craft, u32 slot, u8 link);
void NsfWeaponsReset(Nsf* craft, u32 slot, u8 link);
void NsfWeaponsClose(Nsf* craft);
void NsfWeaponsUnlock(Nsf* craft);
void NsfWeaponsLock(Nsf* craft);
bool NsfWeaponsDisable(Nsf* craft);
bool NsfWeaponsEnable(Nsf* craft);
f32 NsfLaserCharge(Nsf* craft);
void NsfFillAmmo(Nsf* craft, s32 count);
void NsfSetAmmo(Nsf* craft, s32 count);
s32 NsfGetAmmo(Nsf* craft);
void NsfSetSlot(Nsf* craft, u32 slot);
s32 NsfGetSlot(Nsf* craft);
bool NsfTargets(Nsf* craft, u32* targets, u32* count);
void NsfForgetTargets(Nsf* craft);
void NsfDrawMarks(Nsf* craft, u32 r4);
void NsfWeaponsUpdate(Nsf* craft, f32 dt);
void NsfMissileSound(NsfMissiles* missiles, const Placement* place);
