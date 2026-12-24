#pragma once

#include "Game/Craft.hpp"
#include "types.h"

// The upgrades found in the current mission, and what they do to the missiles.
enum { kNumUpgrades = 7, kNoUpgrade = 0xFF };

extern u8 gNewUpgrades[kNumUpgrades];       // levels, a bit for each; the pilot gets them when the mission is won

void NewUpgradesClear();
void NewUpgradesAdd(u8 upgrade, s32 level);
void NewUpgradesKeep();                     // gives them to the pilot
u8 NewUpgradesGet(u8 upgrade);
u8 CraftWeaponUpgrade(u8 craft);            // the upgrade for the missiles of a CraftClass
s32 CraftWeaponSlot(const Craft* craft);    // the kind of missile the pilot's upgrades give it
