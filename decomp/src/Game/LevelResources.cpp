#include "Game/Level.hpp"

#include "Game/Academy.hpp"
#include "Game/Atat.hpp"
#include "Game/Atst.hpp"
#include "Game/CraftSelect.hpp"
#include "Game/Flock.hpp"
#include "Game/HangarPilot.hpp"
#include "Game/HothObjects.hpp"
#include "Game/HothTripods.hpp"
#include "Game/LevelKinds.hpp"
#include "Game/ObjAtpt.hpp"
#include "Game/ObjBespin.hpp"
#include "Game/ObjCapitalShips.hpp"
#include "Game/ObjImperialLander.hpp"
#include "Game/ObjImperialTroopers.hpp"
#include "Game/ObjMaw.hpp"
#include "Game/ObjRebelTroopers.hpp"
#include "Game/ObjStarDestroyer.hpp"
#include "Game/ObjTripodCarry.hpp"
#include "Game/ObjYavin.hpp"
#include "Game/ObjectRegistry.hpp"
#include "Game/Packages.hpp"
#include "Game/Script.hpp"
#include "Game/Turret.hpp"
#include "Game/VolFog.hpp"
#include "System/Memory.hpp"
#include "System/Random.hpp"
#include "System/Runtime.hpp"
#include "System/Str.hpp"

s32 lbl_80095DF8;
u32 gKindsLoaded[8];                // a bit for each kind of level object

struct GroupMember : WObject {
    u8 xe0_[0x10];
    LevelGroup* mGroup;     // +0xF0
};
CHECK_OFFSETOF(GroupMember, mGroup, 0xF0);
extern const TypeInfo lbl_80092E24;     // WObject
extern const TypeInfo lbl_80092E2C;     // AI

static inline LevelObject* FindSpawn(u32 ref) {
    const u32 number = ref & 0xFFFF;
    if (number == 0 || number == 0xFFFF || (ref >> 16 & 0xFF) != 0) return nullptr;
    LevelObject* const object = gLevel.mData->mObjects[number - 1];
    if (object->mClass == 0) return object;
    return nullptr;
}

// What loads the resources of a kind.

bool LevelLoadKind(LevelObject* record) {
    bool loaded = false;
    if (gKindsLoaded[record->mKind >> 5] & 1 << (record->mKind & 31)) return true;
    switch (record->mKind) {
    default: return true;
    case kObjSdIonCannon:
        loaded = IonCannonLoad(record);
        break;
    case kObjSdIonCannon2:
        loaded = IonCannonLoad(record);
        break;
    case kObjSdSmallGun:
        loaded = SmallGunLoad(record);
        break;
    case kObjSdSmallGun2:
        loaded = SmallGunLoad(record);
        break;
    case kObjSdShieldGen:
        loaded = ObjSdShieldGenLoad(record);
        break;
    case kObjSdComDeck:
        loaded = ObjSdComDeckLoad(record);
        break;
    case kObjDeathStarTurret:
        loaded = DeathStarTurretLoad(record);
        break;
    case kObjDeathStar2Turret:
        loaded = DeathStar2TurretLoad(record);
        break;
    case kObjTurboLaserTurret:
        loaded = TurboLaserTurretLoad(record);
        break;
    case kObjHothTurret:
        loaded = HothTurretLoad(record);
        break;
    case kObjHothObservationTower:
        loaded = HothTowerLoad();
        break;
    case kObjHothCannon:
        loaded = HothCannonLoad(record);
        break;
    case kObjHothTripodRebel:
        loaded = HothTripodLoad();
        break;
    case kObjHothTripodImperial:
        loaded = HothTripodLoad();
        break;
    case kObjImperialTripod:
        loaded = HothTripodLoad();
        break;
    case kObjRebelTripod:
        loaded = HothTripodLoad();
        break;
    case kObjHothTripodImperialCarry:
        loaded = HothTripodImperialCarryLoad(record);
        break;
    case kObjImperialTripodCarry:
        loaded = ImperialTripodCarryLoad(record);
        break;
    case kObjRebelTripodCarry:
        loaded = RebelTripodCarryLoad(record);
        break;
    case kObjBespinBalloon:
        loaded = ObjBalloonLoad(static_cast<LevelBalloon*>(record));
        break;
    case kObjCraftSelect:
        loaded = CraftSelectLoad();
        break;
    case kObjAcademyAABuilding:
        loaded = fn_7FD0051C();
        break;
    case kObjBlockadeRunner:
        loaded = BlockadeRunnerLoad();
        break;
    case kObjMawGunTower:
        loaded = MawGunTowerLoad();
        break;
    case kObjMawGunSphere:
        loaded = MawGunSphereLoad();
        break;
    case kObjMawShieldGen:
        loaded = MawShieldGenLoad();
        break;
    case kObjImperialATSTLander:
        loaded = ObjAtstLanderLoad(record);
        break;
    case kObjYavinRebelTurret:
        loaded = RebelTurretLoad();
        break;
    case kObjYavinScoutTower:
        loaded = ScoutTowerLoad();
        break;
    case kObjBespinBalloonEngine:
        loaded = ObjBalloonEngineLoad(record);
        break;
    case kObjBespinGasContainer:
        loaded = ObjGasContainerLoad(record);
        break;
    case kObjFlock:
        if (LevelObject* const other = FindSpawn(reinterpret_cast<const u32*>(record)[0xE0 / 4])) {
            other->mFlags |= 0x10004;
        }
        loaded = FlockLoad();
        break;
    case kObjGroup:
        LevelGroupInit(reinterpret_cast<LevelGroup*>(record));
        break;
    case kObjHangarPilot:
        loaded = HangarPilotLoad(record);
        break;
    case kObjAtat:
        loaded = AtatLoad(record);
        break;
    case kObjAtst:
        loaded = AtstLoad(record);
        break;
    case kObjAtpt:
        loaded = AtptLoad(record);
        break;
    case kObjRebelSnowTrooper:
        loaded = RebelSnowTrooperLoad(record);
        break;
    case kObjRebelPilot:
        loaded = RebelPilotLoad(record);
        break;
    case kObjRebelAssaultTrooper:
        loaded = RebelAssaultTrooperLoad(record);
        break;
    case kObjImperialSnowTrooper:
        loaded = ImperialSnowTrooperLoad(record);
        break;
    case kObjImperialStormTrooper:
        loaded = ImperialStormTrooperLoad(record);
        break;
    case kObjImperialStormDancer:
        loaded = ImperialStormDancerLoad(record);
        break;
    case kObjImperialOfficer:
        loaded = ImperialOfficerLoad(record);
        break;
    case kObjImperialTiePilot:
        loaded = ImperialTiePilotLoad(record);
        break;
    case kObjWomprat:
        loaded = WompratLoad(record);
        break;
    case kObjVolFog:
        loaded = VolFogLoad();
        break;
    case kObj8B:
        record->mFlags |= 4;
        break;
    case kObjCraftSelectCraft:
    case kObjCraftSelectCraft2:
    case kObjCraftSelectCraft3:
    case kObjCraftSelectCraft4:
    case kObjCraftSelectCraft5:
    case kObjCraftSelectCraft6:
    case kObjCraftSelectCraft7:
    case kObjCraftSelectCraft8:
    case kObjCraftSelectCraft9:
    case kObjCraftSelectCraft10:
    case kObjCraftSelectCraft11:
    case kObjCraftSelectCraft12:
    case kObjCraftSelectCraft13:
        loaded = SelectCraftLoad(record);
        break;
    case kObjXWing2:
    case kObjAWing2:
    case kObjBWing2:
    case kObjYWing2:
    case kObjSnowSpeeder2:
    case kObjTieFighter3:
        record->mFlags |= 0x40000;
        break;
    case kObj07:
    case kObjHangar:
        break;
    }
    if (loaded) gKindsLoaded[record->mKind >> 5] |= 1 << (record->mKind & 31);
    return true;
}


void LevelUnloadKinds() {
    for (s32 kind = 0; kind < 256; kind++) {
        if (!(gKindsLoaded[kind >> 5] & 1 << (kind & 31))) continue;
        switch (kind) {
        case kObjHangarPilot: HangarPilotUnload(); break;
        case kObjAtat: AtatUnload(); break;
        case kObjAtst: AtstUnload(); break;
        case kObjAtpt: AtptUnload(); break;
        case kObjRebelSnowTrooper: RebelSnowTrooperUnload(); break;
        case kObjRebelPilot: RebelPilotUnload(); break;
        case kObjRebelAssaultTrooper: RebelAssaultTrooperUnload(); break;
        case kObjImperialSnowTrooper: ImperialSnowTrooperUnload(); break;
        case kObjImperialStormTrooper: ImperialStormTrooperUnload(); break;
        case kObjImperialStormDancer: ImperialStormDancerUnload(); break;
        case kObjImperialOfficer: ImperialOfficerUnload(); break;
        case kObjImperialTiePilot: ImperialTiePilotUnload(); break;
        case kObjWomprat: WompratUnload(); break;
        case kObjVolFog: VolFogUnload(); break;
        case kObjCraftSelect: CraftSelectUnload(); break;
        }
        gKindsLoaded[kind >> 5] &= ~(1 << (kind & 31));
    }
}

void LevelGroupInit(LevelGroup* group) {
    s32 i = 0;
    s32 used = 0;
    for (; i < LevelGroup::kNumObjects; i++) {
        LevelObject* const object = FindSpawn(group->mObjects[i]);
        if (object) {
            object->mFlags |= 0x10004;
            used |= 1 << i;
        }
    }
    group->mUsed = used;
    if (used && group->mScript) fn_7FC96AB8(reinterpret_cast<u8*>(group) + group->mScript, 0, group);
}

bool LevelGroupSpawn(LevelGroup* group, s32 which) {
    LevelObject* objects[LevelGroup::kNumObjects];
    s32 i;
    s32 count;
    i = count = 0;
    for (; i < LevelGroup::kNumObjects; i++) {
        LevelObject* object;
        if ((object = FindSpawn(group->mObjects[i])) != nullptr) {
            objects[count] = object;
            if (i == which) {
                i = count;
                break;
            }
            count++;
        }
    }
    // RandomUpTo may return count itself, one too many.
    if (i >= LevelGroup::kNumObjects && which < 0) i = count > 1 ? RandomUpTo(count) : 0;
    if (i >= LevelGroup::kNumObjects) return false;
    LevelObject* const object = objects[i];
    if (!LevelObjectMayAppear(object)) return false;
    const ObjectId id = LevelObjectSpawn(object);
    WObject* made;
    if (id == kNoObject || !(made = ObjectById(id))) return false;
    GroupMember* const member = static_cast<GroupMember*>(fn_8004DDF8(made, 0x80, &lbl_80092E2C, &lbl_80092E24, 0));
    if (member) member->mGroup = group;
    const u32 number = group->mCounter & 0xFFFF;
    if (number != 0 && number != 0xFFFF && (group->mCounter >> 16 & 0xFF) == 4) lbl_7FDE82A4[number]++;
    return true;
}

void* LevelFindAnimation(const char* model, u32* size) {
    char name[64];
    StrCopy(name, model);
    StrAppend(name, "_an");
    return fn_7FD5A93C(name, size);
}

void LevelResetKinds(s32) {
    lbl_80095DF8 = 0;
    MemClear(gKindsLoaded, sizeof(gKindsLoaded));
}

void LevelUnloadAllKinds() { LevelUnloadKinds(); }
