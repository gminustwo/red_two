#pragma once

#include "Game/CraftCamera.hpp"
#include "Game/CraftParts.hpp"

// The TIE fighter, and what Vader's craft shares with it.

struct TieData : CraftData {
    TieData();
};

extern const u32 lbl_7FDC629C[];    // the craft's table, with the weapons' part inside
extern const u32 lbl_7FDC66C0[];    // the lasers': PLAYERcraftTieTypePrimaryWeaponVars
extern const u32 lbl_7FDC66B4[];    // PLAYERcraftTiePrimaryWeaponVars
extern const u32 lbl_7FDC6850[];    // the missiles'
extern const u32 lbl_7FDC6710[];    // the cockpit's

void TieSoundStart(LoopSound* sound, Craft* craft, u32 number);     // only in the missions flown in Vader's craft
void TieSoundUpdate(LoopSound* sound, Craft* craft, const Placement* place);

// A shot that waits for its turn.
struct TieShot {
    f32 mWait;                      // seconds
    s32 mShot;                      // a LaserShot
};

// The lasers fire a few bolts one after the other for one press.
struct TieTypeLasers;
struct TieTypeLasersTable {
    u8 x00_[8];
    const s32* (*GetGuns)(TieTypeLasers*, u8 inside);   // +0x08: the bones of the two guns, of the craft or its cockpit
};
struct TieTypeLasers : CraftLasers {
    enum { kMaxShots = 16 };

    TieShot mShots[kMaxShots];      // +0x20
    u8 mNumShots;                   // +0xA0
    u8 mSide;                       // +0xA1: 0 or 1, the gun that fires next
    TieTypeLasersTable* mTable;     // +0xA4

    const s32* GetGuns(u8 inside) { return mTable->GetGuns(this, inside); }
};

CHECK_SIZEOF(TieTypeLasers, 0xA8);

struct TieMissiles : CraftMissiles {
    u8 mTube;                       // +0x528: 0 or 1, the one the next missile leaves from
};
CHECK_SIZEOF(TieMissiles, 0x52C);

// The same as a constructor sees them, which sets a table for each class in turn.
struct NewTieTypeLasers {
    u8 x00_[0xA4];
    const u32* mTable;              // +0xA4
};
CHECK_SIZEOF(NewTieTypeLasers, sizeof(TieTypeLasers));

// Bones of the craft, and of the cockpit when it is in view: of the lasers and of the missiles.
struct TieGunBones {
    s32 mGuns[2][2];                // outside, then in the cockpit
};
struct TieTubeBones {
    s32 mOutside[2];
    s32 mCockpit[2];
};

struct Tie : Craft {
    LoopSound mSound;               // +0x764
    TieTypeLasers mLasers;          // +0x7CC
    TieMissiles mMissiles;          // +0x874
};
CHECK_OFFSETOF(Tie, mLasers, 0x7CC);
CHECK_OFFSETOF(Tie, mMissiles, 0x874);
CHECK_SIZEOF(Tie, 0xDA0);

struct TieCockpit : Cockpit {
    Tie* mCraft;                    // +0x1CC

    TieCockpit() {
#ifndef __MWERKS__                  // that one does it by itself
        SetTable(this, 0x80, lbl_7FDC6710);
#endif
        mClass = kCraftTie;
    }
};
CHECK_SIZEOF(TieCockpit, 0x1D0);

// Game/Tie.cpp
TieData* fn_7FC61B54(TieData* data, s16 kind);
void TieLoadData(TieData* data);
Craft* TieCreate();

// Game/TieWeapons.cpp
bool IsVaderMission();
void TieTypeLasersReset(TieTypeLasers* lasers, u8 link);
void TieTypeAddShot(TieTypeLasers* lasers, Craft* craft, s32 shot, f32 wait);       // two, one after the other
void TieTypeFire(TieTypeLasers* lasers, Craft* craft, u32 insideSound, u32 outsideSound);
s32 TieMissileMuzzle(TieMissiles* missiles, Placement* out, Craft* craft, bool stay);
void TieWeaponsInit(Tie* craft, u32 slot, u8 link);
void TieWeaponsReset(Tie* craft, u32 slot, u8 link);
void TieWeaponsClose(Tie* craft);
void TieWeaponsUnlock(Tie* craft);
void TieWeaponsLock(Tie* craft);
bool TieWeaponsDisable(Tie* craft);
bool TieWeaponsEnable(Tie* craft);
f32 TieLaserCharge(Tie* craft);
void TieSetSlot(Tie* craft, u32 slot);
s32 TieGetSlot(Tie* craft);
bool TieTargets(Tie* craft, u32* targets, u32* count);
void TieForgetTargets(Tie* craft);
void TieDrawMarks(Tie* craft, u32 r4);
void TieWeaponsUpdate(Tie* craft, f32 dt);

// What a press of the button fires: a charged shot is three pairs.
inline void TieTypeShoot(TieTypeLasers* lasers, s32 shot) {
    switch (shot) {
    case 2:
        TieTypeAddShot(lasers, lasers->mCraft, shot, 0.0f);
        break;
    case 1:
        TieTypeAddShot(lasers, lasers->mCraft, shot, 0.0f);
        TieTypeAddShot(lasers, lasers->mCraft, shot, 0.125f);
        break;
    case 3:
        TieTypeAddShot(lasers, lasers->mCraft, shot, 0.0f);
        TieTypeAddShot(lasers, lasers->mCraft, shot, 0.125f);
        TieTypeAddShot(lasers, lasers->mCraft, shot, 0.25f);
        break;
    }
}
