#include "Game/CraftUpgrades.hpp"

#include "Game/Game.hpp"
#include "Game/Progress.hpp"

u8 gNewUpgrades[kNumUpgrades];

void NewUpgradesClear() {
    for (int i = 0; i < kNumUpgrades; i++) gNewUpgrades[i] = 0;
}

void NewUpgradesAdd(u8 upgrade, s32 level) { gNewUpgrades[upgrade] |= level; }

void NewUpgradesKeep() {
    for (u8 i = 0; i < kNumUpgrades; i++) {
        const u8 level = gNewUpgrades[i];
        ProgressAddUpgrade(&gProgress, gProgress.mPilot, i, level);
    }
}

u8 NewUpgradesGet(u8 upgrade) { return gNewUpgrades[upgrade]; }

// Other classes than these get back what they are.
u8 CraftWeaponUpgrade(u8 craft) {
    switch (craft) {
    case kCraftXWing:
        return 2;
    case kCraftBWing:
        return 2;
    case kCraftAWing:
        return 0;
    case kCraftFalcon:
        return 0;
    case kCraftRudi:
        return 1;
    case kCraftVader:
        return 1;
    case kCraftSlave:
        return 1;
    case kCraftYWing:
        if (gGame.mMission == kMissionDs1) return 2;
        return 3;
    case kCraftNsf:
        return 2;
    case kCraftCloudCar:
    case kCraftSnowspeeder:
    case kCraftFalconGun:
    case kCraftTie:
    case kCraftSkyhopper:
    case kCraftShuttle:
        return kNoUpgrade;
    }
#ifndef __MWERKS__
    return craft;
#endif
}

s32 CraftWeaponSlot(const Craft* craft) {
    const u8 upgrade = CraftWeaponUpgrade(craft->mClass);
    if (upgrade == kNoUpgrade) return 0;
    s32 slot;
    switch (u8(UpgradeLevel(&gProgress, gProgress.mPilot, upgrade))) {
    case 0:
        slot = 0;
        break;
    case 1:
        slot = 2;
        break;
    case 2:
        slot = 1;
        break;
    case 3:
        slot = 3;
        break;
    }
    return slot;
}
