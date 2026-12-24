#pragma once

#include "Game/CraftParts.hpp"

struct XWingData : CraftData {
    XWingData();
};

struct XWingLasers : CraftLasers {
    u8 mGun;                        // +0x20: the one that fires next
};
CHECK_SIZEOF(XWingLasers, 0x24);

struct XWingMissiles : CraftMissiles {
    u8 mTube;                       // +0x528: 0 or 1, the one the next missile leaves from
};
CHECK_SIZEOF(XWingMissiles, 0x52C);

struct XWing : Craft {
    CraftGlow mGlow;                // +0x764
    CraftGlow mGlowInner;           // +0x9B8
    CraftPlasma mPlasma;            // +0xC0C
    bool mWingsOpen;                // +0xC44: or about to be
    f32 mWingTime;                  // +0xC48: seconds left until they are
    f32 mWingPosition;              // +0xC4C: 0 closed to 1 open
    XWingLasers mLasers;            // +0xC50
    XWingMissiles mMissiles;        // +0xC74

    f32 GetWingPosition() const { return mWingPosition; }
};
CHECK_OFFSETOF(XWing, mGlowInner, 0x9B8);
CHECK_OFFSETOF(XWing, mWingsOpen, 0xC44);
CHECK_OFFSETOF(XWing, mLasers, 0xC50);
CHECK_OFFSETOF(XWing, mMissiles, 0xC74);
CHECK_SIZEOF(XWing, 0x11A0);

extern const u32 lbl_7FDC7A38[];    // the cockpit's table of virtual functions
struct XWingCockpit : Cockpit {
    f32 mWings;                     // +0x1CC: the wings' position its model shows
    XWing* mCraft;                  // +0x1D0

    XWingCockpit() {
#ifndef __MWERKS__                  // that one does it by itself
        SetTable(this, 0x80, lbl_7FDC7A38);
#endif
        mClass = kCraftXWing;
    }
};
CHECK_SIZEOF(XWingCockpit, 0x1D4);

// Game/XWing.cpp
XWingData* fn_7FC641C4(XWingData* data, s16 kind);
void XWingLoadData(XWingData* data);
Craft* XWingCreate();
void XWingMoveWings(XWing* craft);

// Game/XWingEffects.cpp
bool XWingEffectsInit(XWing* craft);
void XWingEffectsClose(XWing* craft);
void XWingEffectsReset(XWing* craft);
void XWingEffectsUpdate(XWing* craft);
void XWingEffectsDraw(XWing* craft, u32 r4);

// Game/XWingWeapons.cpp
void XWingFire(XWingLasers* lasers, s32 shot);
s32 XWingMissileMuzzle(XWingMissiles* missiles, Placement* out, Craft* craft, bool stay);
void XWingWeaponsInit(XWing* craft, u32 slot, u8 link);
void XWingWeaponsReset(XWing* craft, u32 slot, u8 link);
void XWingWeaponsClose(XWing* craft);
void XWingWeaponsUnlock(XWing* craft);
void XWingWeaponsLock(XWing* craft);
bool XWingWeaponsDisable(XWing* craft);
bool XWingWeaponsEnable(XWing* craft);
f32 XWingLaserCharge(XWing* craft);
void XWingFillAmmo(XWing* craft, s32 count);
void XWingSetAmmo(XWing* craft, s32 count);
s32 XWingGetAmmo(XWing* craft);
void XWingSetSlot(XWing* craft, u32 slot);
s32 XWingGetSlot(XWing* craft);
bool XWingTargets(XWing* craft, u32* targets, u32* count);
void XWingForgetTargets(XWing* craft);
void XWingDrawMarks(XWing* craft, u32 r4);
void XWingWeaponsUpdate(XWing* craft, f32 dt);
