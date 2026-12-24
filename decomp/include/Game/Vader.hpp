#pragma once

#include "Game/Tie.hpp"

// Vader's craft, a TIE with missiles. It shares the lasers, the sound of the engines and the classes behind them.

struct VaderData : CraftData {
    VaderData();
};

extern const u32 lbl_7FDC6BF8[];    // the craft's table, with the weapons' part inside
extern const u32 lbl_7FDC7020[];    // the lasers': PLAYERcraftVaderPrimaryWeaponVars
extern const u32 lbl_7FDC71C0[];    // the missiles'
extern const u32 lbl_7FDC707C[];    // the cockpit's

struct Vader : Craft {
    LoopSound mSound;               // +0x764
    TieTypeLasers mLasers;          // +0x7CC
    TieMissiles mMissiles;          // +0x874
};
CHECK_OFFSETOF(Vader, mLasers, 0x7CC);
CHECK_OFFSETOF(Vader, mMissiles, 0x874);
CHECK_SIZEOF(Vader, 0xDA0);

struct VaderCockpit : Cockpit {
    Vader* mCraft;                  // +0x1CC

    VaderCockpit() {
#ifndef __MWERKS__                  // that one does it by itself
        SetTable(this, 0x80, lbl_7FDC707C);
#endif
        mClass = kCraftVader;
    }
};
CHECK_SIZEOF(VaderCockpit, 0x1D0);

// Game/Vader.cpp
VaderData* fn_7FC63178(VaderData* data, s16 kind);
void VaderLoadData(VaderData* data);
Craft* VaderCreate();

// Game/VaderWeapons.cpp
s32 VaderMissileMuzzle(TieMissiles* missiles, Placement* out, Craft* craft, bool stay);
void VaderWeaponsInit(Vader* craft, u32 slot, u8 link);
void VaderWeaponsReset(Vader* craft, u32 slot, u8 link);
void VaderWeaponsClose(Vader* craft);
void VaderWeaponsUnlock(Vader* craft);
void VaderWeaponsLock(Vader* craft);
bool VaderWeaponsDisable(Vader* craft);
bool VaderWeaponsEnable(Vader* craft);
f32 VaderLaserCharge(Vader* craft);
void VaderFillAmmo(Vader* craft, s32 count);
void VaderSetAmmo(Vader* craft, s32 count);
s32 VaderGetAmmo(Vader* craft);
void VaderSetSlot(Vader* craft, u32 slot);
s32 VaderGetSlot(Vader* craft);
bool VaderTargets(Vader* craft, u32* targets, u32* count);
void VaderForgetTargets(Vader* craft);
void VaderDrawMarks(Vader* craft, u32 r4);
void VaderWeaponsUpdate(Vader* craft, f32 dt);
