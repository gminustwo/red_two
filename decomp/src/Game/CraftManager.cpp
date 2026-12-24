#include "Engine/Math.hpp"
#include "Engine/ModelPackage.hpp"
#include "Engine/Placement.hpp"
#include "Engine/Video.hpp"
#include "Game/AWing.hpp"
#include "Game/BWing.hpp"
#include "Game/CloudCar.hpp"
#include "Game/Craft.hpp"
#include "Game/CraftBase.hpp"
#include "Game/CraftCamera.hpp"
#include "Game/CraftHits.hpp"
#include "Game/Falcon.hpp"
#include "Game/FalconGun.hpp"
#include "Game/FrontEnd.hpp"
#include "Game/Game.hpp"
#include "Game/Hud.hpp"
#include "Game/Level.hpp"
#include "Game/Nsf.hpp"
#include "Game/ObjectRegistry.hpp"
#include "Game/Packages.hpp"
#include "Game/Progress.hpp"
#include "Game/Rudi.hpp"
#include "Game/Script.hpp"
#include "Game/Shuttle.hpp"
#include "Game/Skyhopper.hpp"
#include "Game/Slave.hpp"
#include "Game/Snowspeeder.hpp"
#include "Game/Stats.hpp"
#include "Game/Tie.hpp"
#include "Game/Vader.hpp"
#include "Game/XWing.hpp"
#include "Game/YWing.hpp"
#include "Sdk/Printf.hpp"
#include "System/Heap.hpp"
#include "System/Log.hpp"
#include "System/Resource.hpp"
#include "System/Runtime.hpp"
#include "System/Str.hpp"

extern u8 lbl_800962EE;             // lives left
extern DestructorEntry lbl_7FDEFE08;

// Objects

// Files and models

// Camera, HUD and lives

// The craft of each mission
extern const CraftClass kMissionCraft[kNumMissionSlots] = {
    kCraftSkyhopper, kCraftXWing,     kCraftXWing,    kCraftSnowspeeder, kCraftYWing,  kCraftBWing, kCraftXWing,
    kCraftSnowspeeder, kCraftAWing,   kCraftXWing,    kCraftXWing,       kCraftFalconGun, kCraftFalcon, kCraftCloudCar,
    kCraftFalcon,    kCraftXWing,     kCraftVader,    kCraftVader,
};

// The craft behind each choice in the hangar
extern const CraftClass kHangarCraft[14] = {
    kCraftXWing, kCraftYWing, kCraftAWing, kCraftBWing, kCraftSnowspeeder, kCraftFalcon, kCraftTie,
    kCraftVader, kCraftCloudCar, kCraftNsf, kCraftSlave, kCraftRudi, kCraftSkyhopper, kCraftShuttle,
};

// Their names, by CraftClass (at 0x7FDBEAF8). Nothing in this file uses them.
extern const char* const kCraftNames[kNumCraftClasses] = {
    "X-Wing", "B-Wing", "A-Wing", "Cloud Car", "Snow Speeder", "Y-Wing", "Falcon", "Falcon Gun",
    "Tie",    "Vader",  "Sky Hopper", "Imperial Shuttle", "Slave", "NSF", "Rudi",
};

// The model whose animation moves the craft in its rolls (these are at 0x80092FB8)
static const char* sRollModel = "tbXWing";
static const char* sRollAnim = "tbXWing_an";

inline void SetRotation(CraftManager* manager, const Placement* place) {
    Mtx34 m;
    PlacementMatrix(place, &m);
    manager->GetCraft()->SetRotation(&m);
}

inline void PlaceAtObject(Placement* place, const LevelObject* object) {
    Mtx34 m;
    fn_7FC8FF80(&m, object->mAngles.x);
    fn_7FC908C0(&m, object->mAngles.y);
    fn_7FC90960(&m, object->mAngles.z);
    fn_7FC907C8(&m, &object->mPos);
    PlacementFromScaledMatrix(place, &m);
}

// Puts the next craft at the start of the level, or above the middle of it.
inline void PlaceAtStart(CraftManager* manager) {
    if (manager->mStart) {
        Mtx34 m;
        fn_7FC8FF80(&m, manager->mStart->mAngles.x);
        fn_7FC908C0(&m, manager->mStart->mAngles.y);
        fn_7FC90960(&m, manager->mStart->mAngles.z);
        fn_7FC907C8(&m, &manager->mStart->mPos);
        PlacementFromScaledMatrix(&manager->mPlace, &m);
    } else {
        manager->mPlace.mPos.y = 10.0f;
    }
}

// Keeps a craft that belongs above the ground from starting too low.
inline void PutAboveGround(CraftManager* manager) {
    if (manager->GetCraft()->IsAboveGround() &&
        manager->GetCraft()->X514() > manager->GetCraft()->X09c() - manager->GetCraft()->X0a0()) {
        Vec3 pos = manager->GetCraft()->GetPosition();
        pos.y = manager->GetCraft()->X50c() + manager->GetCraft()->X09c() - manager->GetCraft()->X0a0();
        manager->GetCraft()->SetPosition(&pos);
    }
}

inline void RefillShield(Craft* craft) { craft->SetShield(craft->FullShield()); }

inline void Store(CraftManager* manager, CraftSave* save) {
    save->mPlace = manager->GetCraft()->mPlace;
    save->x4c_ = manager->GetCraft()->x148_();
    save->mShield = manager->GetCraft()->GetShield();
    save->x50_ = manager->GetCraft()->mHealth.x18_();
    save->x54_ = manager->GetCraft()->x154_();
    save->mUsed = true;
}

enum { kRestoreSpeed = 1, kRestoreState = 2, kRestoreRotation = 4, kRestorePosition = 8 };

inline void Restore(CraftManager* manager, CraftSave* save, u32 what) {
    if (what & kRestorePosition) manager->GetCraft()->SetPosition(&save->mPlace.mPos);
    if (what & kRestoreRotation) SetRotation(manager, &save->mPlace);
    if (what & kRestoreSpeed) {
        manager->GetCraft()->mPlace.x3c_ = save->mPlace.x3c_;
        manager->GetCraft()->mPlace.x30_ = save->mPlace.x30_;
    }
    if (what & kRestoreState) {
        manager->GetCraft()->SetShield(save->mShield);
        manager->GetCraft()->x14c_(save->x4c_);
        manager->GetCraft()->mHealth.x14_(save->x50_);
        manager->GetCraft()->x158_(save->x54_);
    }
    save->mUsed = false;
}

inline void Drop(CraftManager* manager) {
    if (manager->mCraft) {
        if (lbl_80095DC8 && lbl_80095DC8->IsMode(CraftView::kMode14)) {
            CameraDropView(lbl_80095DC8, 0);
            CameraDropView(lbl_80095DC8, 1);
        }
        if (manager->mStart && manager->mCraftId != u32(CraftManager::kNoId))
            LevelObjectRemoveInstance(manager->mStart, manager->mCraftId);
        if (ObjectById(manager->mCraftId)) {
            CraftStore(manager, &manager->mSaves[manager->GetCraft()->GetClass()]);
            ObjectDeleteById(manager->GetCraft()->GetId());
        }
    }
    manager->mCraft = nullptr;
    manager->mCraftId = CraftManager::kNoId;
}

inline void SetHome(Craft* craft, LevelObject* home, f32 range) {
    craft->mHome = home;
    craft->mHomeRange = range;
    if (home) {
        fn_7FC317B0(craft);
    } else {
        Placement place;
        PlacementReset(&place);
        fn_7FC315E8(craft, &place, true);
    }
}

// The developers' test textures, for one craft only: a cheat turns them on.
inline bool UsesTestTextures(CraftClass type) { return type == kCraftSlave && gProgress.mCheats & 0x200000; }

inline bool UsesTestTextures(const CraftManager* manager) {
    return manager->mReadAhead == kCraftSlave && gProgress.mCheats & 0x200000;
}

inline void ResetPlace(CraftManager* manager) {
    Placement place;
    Mtx34 m;
    fn_7FC8FC80(&m);
    place.x3c_ = 0.0f;
    PlacementFromMatrix(&place, &m);
    manager->mSpawn = nullptr;
    CraftSetPlace(manager, &place);
}

inline void VecSet(Vec3* v, f32 x, f32 y, f32 z) {
    v->x = x;
    v->y = y;
    v->z = z;
}

inline bool IsZero(const Vec3& v) {
    if (FAbs(v.x) <= 1e-6f && FAbs(v.y) <= 1e-6f && FAbs(v.z) <= 1e-6f) return true;
    return false;
}

// Missions in space: the level ends above and below too.
inline bool IsInSpace() {
    if (gGame.mMission == kMissionRazor || gGame.mMission == kMissionIson || gGame.mMission == kMissionEndor ||
           (gGame.mMission == kMissionBespin && gGame.mMissionPart == 0) ||
           (gGame.mMission == kMissionDs2 && gGame.mMissionPart == 1) ||
           (gGame.mMission == kMissionMaw && gGame.mMissionPart == 0) || gGame.mMission == kMissionAsteroids)
        return true;
    return false;
}

// A few missions have craft that depend on their part.
inline CraftClass CraftOfMission(u32 mission) {
    if (mission == kMissionPrefsbelt) {
        if (gGame.mMissionPart == 1) return kCraftYWing;
        return kCraftSnowspeeder;
    }
    if (mission == kMissionDs2) {
        if (gGame.mMissionPart == 0 || gGame.mMissionPart == 1) return kCraftXWing;
        return kCraftFalcon;
    }
    return kMissionCraft[mission];
}

// The compiler's form of a destructor: kind says whether to free the memory as well.
void* fn_7FC43678(CraftManager* manager, s16 kind) {
    if (manager && kind > 0) MemDelete(manager);
    return manager;
}

bool CraftManagerInit(CraftManager* manager) {
    manager->mCraft = nullptr;
    manager->mClass = kCraftNone;
    ResetPlace(manager);
    manager->x0f4_ = false;
    manager->x130_ = 0;
    manager->mStart = nullptr;
    CraftRumbleSetUp();
    manager->mHome = nullptr;
    manager->mHomeRange = 0.0f;
    manager->mObjectCount = 0;
    for (u32 i = 0; i < CraftManager::kMaxObjects; i++) manager->mObjects[i] = nullptr;
    fn_7FC44144(manager, 3, false);
    manager->x6d6_ = true;
    manager->x6d7_ = true;
    manager->mRestore = false;
    manager->mRespawn = false;
    manager->mRespawnFlyIn = false;
    manager->mPaused = false;
    CraftClearSaves(manager);
    CraftMakeBuffers(manager);
    manager->mRollModel = 0;
    manager->mRollAnim = nullptr;
    manager->mRoll.mAnim = nullptr;
    manager->mRoll.mStart = 0.0f;
    manager->mRoll.mEnd = 0.0f;
    manager->x6d5_ = true;
    CraftLoadRoll(manager);
    return true;
}

void CraftMakeBuffers(CraftManager* manager) {
    ResourceSearch search;
    u32 position, size;
    char package[64];
    u32 model, textures;
    textures = 0;
    model = 0;
    if (gGame.mMode == 1) {
        manager->mTextureSize = 0;
        manager->mModelSize = 0;
        manager->mTextureBuffer = nullptr;
        manager->mModelBuffer = nullptr;
        manager->mName[0] = '\0';
        manager->mReadAhead = kCraftNone;
        return;
    }

    for (bool found = ResourceFindFirst(&search, "plCraft", ResourceAnyFile()); found; found = ResourceFindNext(&search)) {
        if (StrCompareNoCase(&search.mName[StrLength(search.mName) - 5], "_base") != 0) continue;
        // the Falcon's gun is large, and only one mission has it
        if (gGame.mMission != kMissionEscape && StrCompareNoCase(search.mName, "falcongun_base") == 0) continue;

        fn_80051498(package, "pl_%s", search.mName);
        char* end = StrFindLastChar(package, '_');
        StrCopy(end, "_base");
        if (!fn_7FD5A6D8(package, &position, &size)) continue;
        if (size > model) model = size;
        StrCopy(end, "_craftTex");
        if (fn_7FD5A6D8(package, &position, &size) && size > textures) textures = size;
        StrCopy(end, "_ckpTex");
        if (fn_7FD5A6D8(package, &position, &size) && size > textures) textures = size;
    }

    manager->mModelSize = model + 0x80;
    manager->mTextureSize = textures + 0x80;
    manager->mModelBuffer = HeapAlloc(manager->mModelSize, 0);
    manager->mTextureBuffer = HeapAlloc(manager->mTextureSize, 0);
    manager->mName[0] = '\0';
    manager->mReadAhead = kCraftNone;
    CraftReadAhead(manager, CraftChoose(manager, MissionId(gGame.mMission)));
}

void CraftManagerReset(CraftManager* manager) {
    VideoSetWide(false);
    ResetPlace(manager);
    fn_7FC44144(manager, 3, false);
    manager->x0f4_ = false;
    manager->x130_ = 0;
    manager->mStart = nullptr;
    CraftRumbleSetUp();
    manager->mHome = nullptr;
    manager->mHomeRange = 0.0f;
    manager->mRespawn = false;
    manager->mRespawnFlyIn = false;
    manager->mPaused = false;
    manager->x6d5_ = true;
    manager->x6d6_ = true;
    manager->x6d7_ = true;
    manager->mObjectCount = 0;
    for (u32 i = 0; i < CraftManager::kMaxObjects; i++) manager->mObjects[i] = nullptr;

    // These start with a fresh craft, the others give it back what the last part left of it.
    if (gGame.mMission == kMissionPrefsbelt || gGame.mMission == kMissionTatooine ||
        (gGame.mMission == kMissionDs2 && gGame.mMissionPart == 1)) {
        manager->mRestore = false;
        CraftClearSaves(manager);
    } else {
        manager->mRestore = true;
        for (u32 i = 0; i < kNumCraftClasses; i++) {
            if (i != manager->mClass) manager->mSaves[i].mUsed = false;
        }
    }
}

void CraftFindStart(CraftManager* manager) {
    manager->x0f4_ = true;
    Vec3 limitsMin, limitsMax;
    VecSet(&limitsMin, -500.0f, -5000.0f, -5000.0f);    // -500 is what the game has
    VecSet(&limitsMax, 5000.0f, 5000.0f, 5000.0f);
    Vec3 boundsMin = limitsMin;
    Vec3 boundsMax = limitsMax;
    manager->mStart = static_cast<LevelStart*>(LevelObjectByName("player_StartPosition"));

    bool aroundBounds = false;
    if (manager->mStart) {
        limitsMin.x = manager->mStart->mBounds.mMinX;
        limitsMax.x = manager->mStart->mBounds.mMaxX;
        limitsMin.y = -1.0f * manager->mStart->mBounds.mMaxY;
        limitsMax.y = -1.0f * manager->mStart->mBounds.mMinY;
        limitsMin.z = -1.0f * manager->mStart->mBounds.mMaxZ;
        limitsMax.z = -1.0f * manager->mStart->mBounds.mMinZ;
        boundsMin = limitsMin;
        boundsMax = limitsMax;
        Vec3 min, max;
        min.x = manager->mStart->mLimits.mMinX;
        max.x = manager->mStart->mLimits.mMaxX;
        min.y = -1.0f * manager->mStart->mLimits.mMaxY;
        max.y = -1.0f * manager->mStart->mLimits.mMinY;
        min.z = -1.0f * manager->mStart->mLimits.mMaxZ;
        max.z = -1.0f * manager->mStart->mLimits.mMinZ;
        if (IsZero(min) && IsZero(max)) {
            aroundBounds = true;
        } else {
            limitsMin = min;
            limitsMax = max;
        }
    } else {
        LogPrintf("No player start found!\n");
    }

    if (aroundBounds) {
        f32 margin = 600.0f;
        Vec3 grow;
        if (!IsInSpace())
            VecSet(&grow, margin, 0.0f, margin);
        else
            VecSet(&grow, margin, margin, margin);
        VecSub(&limitsMin, &limitsMin, &grow);
        VecAdd(&limitsMax, &limitsMax, &grow);
    }

    VecScale(&manager->mLimitsMin, &limitsMin, 1.0f);
    VecScale(&manager->mLimitsMax, &limitsMax, 1.0f);
    VecScale(&manager->mBoundsMin, &boundsMin, 1.0f);
    VecScale(&manager->mBoundsMax, &boundsMax, 1.0f);
    manager->x0f0_ = 0;
    manager->x128_ = 20.0f;
    manager->x12c_ = 20.0f;
}

void CraftManagerClose(CraftManager* manager) {
    manager->mRestore = false;
    manager->mRespawn = false;
    manager->mRespawnFlyIn = false;
    manager->mPaused = false;
    CraftClearSaves(manager);
    CraftDrop(manager);
    CraftFreeRoll(manager);
    CraftUnload(manager, true);
    CraftReadAhead(manager, kCraftNone);
    if (manager->mModelBuffer) HeapFree(manager->mModelBuffer);
    if (manager->mTextureBuffer) HeapFree(manager->mTextureBuffer);
}

void fn_7FC44144(CraftManager* manager, s32 x0c, bool apply) {
    manager->x00c_ = x0c;
    if (apply && manager->mCraft) {
        manager->GetCraft()->x0fc_();
        manager->GetCraft()->x0f8_();
    }
}

s32 fn_7FC441A8(const CraftManager* manager) {
    if (manager->x00c_ != 3) return manager->x00c_;
    switch (gGame.mMission) {
    case kMissionMaw:
    case kMissionRazor:
    case kMissionKothlis:
    case kMissionPrefsbelt:
    case kMissionBespin: return 1;
    case kMission16:
    case kMission17: return 2;
    default: return 0;
    }
}

void CraftDrop(CraftManager* manager) { Drop(manager); }

bool CraftCreate(CraftManager* manager, CraftClass type) {
    Drop(manager);

    switch (type) {
    case kCraftXWing:
        gObjectPriority = 15;
        manager->mCraft = XWingCreate();
        break;
    case kCraftBWing:
        gObjectPriority = 15;
        manager->mCraft = BWingCreate();
        break;
    case kCraftAWing:
        gObjectPriority = 15;
        manager->mCraft = AWingCreate();
        break;
    case kCraftCloudCar:
        gObjectPriority = 15;
        manager->mCraft = CloudCarCreate();
        break;
    case kCraftSnowspeeder:
        gObjectPriority = 15;
        manager->mCraft = SnowspeederCreate();
        break;
    case kCraftYWing:
        gObjectPriority = 15;
        manager->mCraft = YWingCreate();
        break;
    case kCraftFalcon:
        gObjectPriority = 15;
        manager->mCraft = FalconCreate();
        break;
    case kCraftFalconGun:
        gObjectPriority = 15;
        manager->mCraft = FalconGunCreate();
        break;
    case kCraftTie:
        gObjectPriority = 15;
        manager->mCraft = TieCreate();
        break;
    case kCraftVader:
        gObjectPriority = 15;
        manager->mCraft = VaderCreate();
        break;
    case kCraftSkyhopper:
        gObjectPriority = 15;
        manager->mCraft = SkyhopperCreate();
        break;
    case kCraftShuttle:
        gObjectPriority = 15;
        manager->mCraft = ShuttleCreate();
        break;
    case kCraftSlave:
        gObjectPriority = 15;
        manager->mCraft = SlaveCreate();
        break;
    case kCraftNsf:
        gObjectPriority = 15;
        manager->mCraft = NsfCreate();
        break;
    case kCraftRudi:
        gObjectPriority = 15;
        manager->mCraft = RudiCreate();
        break;
    default: break;
    }

    manager->mCraftId = manager->GetCraft()->GetId();
    if (manager->mStart) LevelObjectAddInstance(manager->mStart, manager->GetCraft()->GetId());
    VecSet(&manager->mCraft->mPlace.mPos, 0.0f, 0.0f, 0.0f);
    HudCraftSymbols(&lbl_7FDF6310);
    if (manager->mHome) SetHome(manager->GetCraft(), manager->mHome, manager->mHomeRange);
    manager->mClass = type;
    return true;
}

const char* CraftName(CraftClass type) {
    switch (type) {
    case kCraftXWing: return "xwing";
    case kCraftBWing: return "bwing";
    case kCraftAWing: return "awing";
    case kCraftCloudCar: return "cloudcar";
    case kCraftSnowspeeder: return "snowspeeder";
    case kCraftYWing: return "ywing";
    case kCraftFalcon: return "falcon";
    case kCraftFalconGun: return "falcongun";
    case kCraftTie: return "tie";
    case kCraftVader: return "vader";
    case kCraftSkyhopper: return "skyhopper";
    case kCraftShuttle: return "shuttle";
    case kCraftSlave: return "slave";
    case kCraftNsf: return "nsf";
    case kCraftRudi: return "rudi";
    default: return nullptr;
    }
}

void CraftReadAhead(CraftManager* manager, CraftClass type) {
    char file[64];
    char package[32];
    if (type == manager->mReadAhead) return;

    if (manager->mReadAhead != kCraftNone) {
        const char* name = CraftName(manager->mReadAhead);
        fn_80051498(package, "pl_%s_base", name);
        fn_7FD5A414(package);
        fn_80051498(package, "pl_%s_craftTex", UsesTestTextures(manager) ? "test" : name);
        fn_7FD5A414(package);
        fn_80051498(package, "pl_%s_ckpTex", name);
        fn_7FD5A414(package);
    }

    if (type != kCraftNone) {
        const char* name = CraftName(type);
        fn_80051498(file, "plCraft/%s_base", name);
        fn_80051498(package, "pl_%s_base", name);
        fn_7FD5A27C(file, package, 0);
        fn_80051498(file, "plCraft/%s_crft", UsesTestTextures(type) ? "test" : name);
        fn_80051498(package, "pl_%s_craftTex", UsesTestTextures(type) ? "test" : name);
        fn_7FD5A27C(file, package, 0);
        fn_80051498(file, "plCraft/%s_ckp", name);
        fn_80051498(package, "pl_%s_ckpTex", name);
        fn_7FD5A27C(file, package, 0);
    }
    manager->mReadAhead = type;
}

bool CraftReadAheadDone(const CraftManager* manager) {
    if (manager->mReadAhead != kCraftNone) {
        const char* name = CraftName(manager->mReadAhead);
        char package[32];
        fn_80051498(package, "pl_%s_base", name);
        if (fn_7FD5A458(package) <= 0) return false;
        fn_80051498(package, "pl_%s_craftTex", UsesTestTextures(manager) ? "test" : name);
        if (fn_7FD5A458(package) <= 0) return false;
        fn_80051498(package, "pl_%s_ckpTex", name);
        if (fn_7FD5A458(package) <= 0) return false;
    }
    return true;
}

void CraftLoadModel(CraftManager* manager, const char* name) {
    CraftUnload(manager, true);
    StrCopy(manager->mName, name);
    char file[64];
    char package[32];
    fn_80051498(file, "plCraft/%s_base", name);
    fn_80051498(package, "pl_%s_base", name);
    fn_7FD59D94(manager->mModelBuffer, file, package, 0, 0);
    manager->mTextures = kTexturesNone;
}

void CraftUnload(CraftManager* manager, bool) {
    if (manager->mName[0] == '\0') return;

    char package[32];
    fn_80051498(package, "pl_%s_craftTex",
                StrCompareNoCase(manager->mName, "slave") == 0 && gProgress.mCheats & 0x200000 ? "test" : manager->mName);
    if (manager->mTextures == kTexturesCraft) fn_7FD5A0F0(package);
    fn_80051498(package, "pl_%s_ckpTex", manager->mName);
    if (manager->mTextures == kTexturesCockpit) fn_7FD5A0F0(package);

    VideoWait(false);
    if (PackageExists("plCraft")) PackageDrop("plCraft");
    if (PackageExists("plCockpit")) PackageDrop("plCockpit");
    HudCraftSymbolsDrop(&lbl_7FDF6310);
    fn_80051498(package, "pl_%s_base", manager->mName);
    fn_7FD5A0F0(package);
    manager->mName[0] = '\0';
    manager->mTextures = kTexturesNone;
}

void CraftLoadTextures(CraftManager* manager) {
    if (manager->mTextures == kTexturesCraft) return;
    char file[64];
    char package[32];
    if (manager->mTextures == kTexturesCockpit) {
        fn_80051498(package, "pl_%s_ckpTex", manager->mName);
        fn_7FD5A0F0(package);
        manager->mTextures = kTexturesNone;
    }

    fn_80051498(file, "plCraft/%s_crft", UsesTestTextures(manager) ? "test" : manager->mName);
    fn_80051498(package, "pl_%s_craftTex", UsesTestTextures(manager) ? "test" : manager->mName);
    fn_7FD59D94(manager->mTextureBuffer, file, package, 9, 0);
    if (!PackageExists("plCraft")) {
        ModelFiles parts;
        parts.mSkeleton = reinterpret_cast<ModelSkeleton*>(fn_7FD5A93C("plCraft_su", nullptr));
        parts.mGeometry = reinterpret_cast<ModelGeometry*>(fn_7FD5A93C("plCraft_ge", nullptr));
        parts.mTextures = reinterpret_cast<ModelTextures*>(fn_7FD5A93C("plCraft_si", nullptr));
        parts.mCollision = reinterpret_cast<ModelCollision*>(fn_7FD5A93C("plCraft_cl", nullptr));
        opkgRegisterStaticPackage("plCraft", &parts, 0);
    }
    manager->mTextures = kTexturesCraft;
}

void CraftLoadCockpit(CraftManager* manager) {
    if (manager->mTextures == kTexturesCockpit) return;
    char file[64];
    char package[32];
    if (manager->mTextures == kTexturesCraft) {
        fn_80051498(package, "pl_%s_craftTex", UsesTestTextures(manager) ? "test" : manager->mName);
        fn_7FD5A0F0(package);
        manager->mTextures = kTexturesNone;
    }

    fn_80051498(file, "plCraft/%s_ckp", manager->mName);
    fn_80051498(package, "pl_%s_ckpTex", manager->mName);
    fn_7FD59D94(manager->mTextureBuffer, file, package, 1, 0);
    if (!PackageExists("plCockpit")) {
        ModelFiles parts;
        parts.mSkeleton = reinterpret_cast<ModelSkeleton*>(fn_7FD5A93C("plCockpit_su", nullptr));
        parts.mGeometry = reinterpret_cast<ModelGeometry*>(fn_7FD5A93C("plCockpit_ge", nullptr));
        parts.mTextures = reinterpret_cast<ModelTextures*>(fn_7FD5A93C("plCockpit_si", nullptr));
        parts.mCollision = reinterpret_cast<ModelCollision*>(fn_7FD5A93C("plCockpit_cl", nullptr));
        opkgRegisterStaticPackage("plCockpit", &parts, 0);
    }
    manager->mTextures = kTexturesCockpit;
}

void CraftLoadForView(CraftManager* manager) {
    if (lbl_80095DC8->IsMode(CraftView::kCockpit) && manager->mTextures != kTexturesCockpit)
        CraftLoadCockpit(manager);
    else if (!lbl_80095DC8->IsMode(CraftView::kCockpit) && manager->mTextures != kTexturesCraft)
        CraftLoadTextures(manager);
}

bool CraftLendTextures(CraftManager* manager, void** buffer, u32* size) {
    char package[32];
    *buffer = manager->mTextureBuffer;
    *size = manager->mTextureSize;
    switch (manager->mTextures) {
    case kTexturesCockpit:
        fn_80051498(package, "pl_%s_ckpTex", manager->mName);
        fn_7FD5A0F0(package);
        break;
    case kTexturesCraft:
        fn_80051498(package, "pl_%s_craftTex", UsesTestTextures(manager) ? "test" : manager->mName);
        fn_7FD5A0F0(package);
        break;
    default: break;
    }
    manager->mTextures = kTexturesNone;
    return true;
}

void fn_7FC44FC0(CraftManager*) {}

s32 fn_7FC44FC4(const CraftManager*) { return lbl_800962EE; }

void CraftSetPlace(CraftManager* manager, const Placement* place) {
    PlacementReset(&manager->mPlace);
    if (!place)
        PlaceAtStart(manager);
    else
        manager->mPlace = *place;
    manager->mSpawn = nullptr;
}

void CraftSetStart(CraftManager* manager, const LevelObject* start) {
    if (!start) return;
    PlacementReset(&manager->mPlace);
    PlaceAtObject(&manager->mPlace, start);
    manager->mSpawn = nullptr;
    if (start->mSpawn) manager->mSpawn = LevelObjectByNumber(start->mSpawn);
}

// Gives the craft back what it had when it was changed for another.
static inline void RestoreSaved(CraftManager* manager) {
    CraftRestore(manager, &manager->mSaves[manager->GetCraft()->GetClass()], kRestoreState);
    manager->mRestore = false;
}

void CraftRespawn(CraftManager* manager, bool flyIn) {
    if (manager->mPaused) {
        manager->mRespawn = true;
        manager->mRespawnFlyIn = flyIn;
        return;
    }

    if (manager->mSpawn) {
        const WObject* spawn;
        const u32 id = LevelObjectFirst(manager->mSpawn, nullptr);
        if (id == u32(CraftManager::kNoId) || (spawn = ObjectById(id)) == nullptr)
            manager->GetCraft()->SetPosition(&manager->mPlace.mPos);
        else
            manager->GetCraft()->SetPosition(&spawn->mPlace.mPos);
    } else {
        manager->GetCraft()->SetPosition(&manager->mPlace.mPos);
    }
    SetRotation(manager, &manager->mPlace);
    manager->GetCraft()->Reset(0xF3);
    if (manager->mRestore) {
        RestoreSaved(manager);
    }
    manager->GetCraft()->x130_();
    PutAboveGround(manager);
    manager->GetCraft()->StartView(0, flyIn, 0.0f);
    if (flyIn) {
        manager->GetCraft()->x160_(1.0f);
        manager->GetCraft()->x168_(0.0f);
    }
    fn_7FCCBECC(&lbl_7FDF6310);
    if (manager->mStart->mScript)
        ScriptRun(reinterpret_cast<void*>(manager->mStart->mScript + u32(manager->mStart)), true, manager->mStart,
                  manager->mStart);
    manager->mRespawn = false;
    manager->mRespawnFlyIn = false;
}

void CraftMoveTo(CraftManager* manager, const Placement* place, bool keepState) {
    manager->GetCraft()->SetPosition(&place->mPos);
    SetRotation(manager, place);
    if (keepState)
        manager->GetCraft()->Reset(1);
    else
        manager->GetCraft()->Reset(0xF3);
    manager->GetCraft()->x130_();
    PutAboveGround(manager);
    manager->GetCraft()->StartView(0, false, 0.0f);
}

void CraftClearSaves(CraftManager* manager) {
    for (u32 i = 0; i < kNumCraftClasses; i++) manager->mSaves[i].mUsed = false;
}

void fn_7FC45568(CraftManager* manager) {
    if (manager->GetCraft()->GetState() == kCraftDead || manager->GetCraft()->GetState() == kCraftExploding) {
        RefillShield(manager->GetCraft());
        manager->GetCraft()->x14c_(manager->GetCraft()->X0fc());
        PlayerDeathCheck(manager, false);
    }
    manager->GetCraft()->x184_(true, true);
    CraftStore(manager, &manager->mSaves[manager->GetCraft()->GetClass()]);
}

void CraftStore(CraftManager* manager, CraftSave* save) { Store(manager, save); }

void CraftRestore(CraftManager* manager, CraftSave* save, u32 what) { Restore(manager, save, what); }

void CraftChange(CraftManager* manager, CraftClass type, bool startView) {
    CraftSave save;
    bool had = false;
    if (manager->mCraft) {
        Store(manager, &save);
        had = true;
    }
    CraftCreate(manager, type);
    if (had) Restore(manager, &save, kRestorePosition | kRestoreRotation);
    manager->GetCraft()->x130_();
    if (startView) manager->GetCraft()->StartView(0, false, 0.0f);
}

void CraftSetPaused(CraftManager* manager, bool paused) {
    if (paused) {
        if (GetCraftCamera()->IsMode(CraftView::kMode13)) CameraPauseViewEnd(lbl_80095DC8, false);
        manager->x6d2_ = GetCraftCamera()->InCockpit();
        if (manager->GetCraft()->x708_ && !manager->GetCraft()->x709_) manager->x6d2_ = false;
    } else if (manager->GetCraft()->x708_) {
        manager->GetCraft()->x184_(true, true);
    } else if (GetCraftCamera()->InCockpit() && !manager->x6d2_) {
        CameraToggleCockpit(lbl_80095DC8, true);
    }
    manager->mPaused = paused;
}

void PlayerDeathCheck(CraftManager* manager, bool respawn) {
    if (!manager->mCraft) return;

    bool again = false;
    if (manager->GetCraft()->GetState() == kCraftDead) {
        manager->x6d5_ = false;
        if (!gGame.x219_ && !gGame.x21a_) {
            if (fn_7FD7646C()) {
                again = true;
                gStats.mLivesLost++;
            } else {
                again = false;
                gStats.mLivesLost++;
            }
        }
    }
    if (again && respawn) CraftRespawn(manager, true);
}

void CraftManagerUpdate(CraftManager* manager, f32 dt) {
    if (!manager->mCraft) return;

    if (!manager->mPaused && manager->mRespawn) {
        if (manager->GetCraft()->GetState() == kCraftExploding || manager->GetCraft()->GetState() == kCraftDead) {
            manager->GetCraft()->Die();
            PlayerDeathCheck(manager, true);
        } else {
            CraftSave save;
            Store(manager, &save);
            CraftRespawn(manager, manager->mRespawnFlyIn);
            Restore(manager, &save, kRestoreState);
        }
    }
    PlayerDeathCheck(manager, true);
    gObjectDelta = dt;
    manager->GetCraft()->Update();
}

void fn_7FC45D8C(CraftManager* manager, LevelObject* object) {
    manager->mObjects[manager->mObjectCount] = object;
    manager->mObjectCount++;
}

void CraftGetView(CraftManager* manager, s32 view, ViewOffset* out) {
    switch (view) {
    case 0: out->mKind = 0; break;
    case 1: manager->GetCraft()->x310_(out); break;
    case 2:
    case 5:
    case 6: manager->GetCraft()->x314_(out); break;
    case 3:
    case 7:
    case 8: manager->GetCraft()->x318_(out); break;
    case 4:
    case 9:
    case 10: manager->GetCraft()->x31c_(out); break;
    case 13: manager->GetCraft()->x320_(out); break;
    case 14: manager->GetCraft()->x324_(out); break;
    case 16: manager->GetCraft()->x328_(out); break;
    default: break;
    }

    // the same views again from the sides, by the look of it
    if (view == 10 || view == 6 || view == 8) {
        out->mPos.x = -20.0f;
        VecZero(&out->mTarget);
        out->mTarget.y = out->mPos.y;
        out->mTarget.z = 0.0f;
    }
    if (view == 9 || view == 5 || view == 7) {
        out->mPos.x = 20.0f;
        VecZero(&out->mTarget);
        out->mTarget.y = out->mPos.y;
        out->mTarget.z = 0.0f;
    }
}

CraftClass MissionCraft(u32 mission) { return CraftOfMission(mission); }

CraftClass CraftChoose(const CraftManager* manager, MissionId mission) {
    CraftClass type;
    switch (mission) {
    case kMissionTatooine:
    case kMissionPrefsbelt:
    case kMissionDs2:
    case kMissionEscape:
    case kMissionAsteroids: type = CraftOfMission(mission); break;
    default:
        if (gGame.mMissionPart > 0 && manager->mClass != kCraftNone)
            type = manager->mClass;
        else if (gGame.mHangarChoice == -1)
            type = CraftOfMission(mission);
        else
            type = kHangarCraft[gGame.mHangarChoice];
        break;
    }
    return type;
}

// The same once more, but through MissionCraft.
inline CraftClass ChooseCraft(const CraftManager* manager, MissionId mission) {
    CraftClass type;
    switch (mission) {
    case kMissionTatooine:
    case kMissionPrefsbelt:
    case kMissionDs2:
    case kMissionEscape:
    case kMissionAsteroids: type = MissionCraft(mission); break;
    default:
        if (gGame.mMissionPart > 0 && manager->mClass != kCraftNone)
            type = manager->mClass;
        else if (gGame.mHangarChoice == -1)
            type = MissionCraft(mission);
        else
            type = kHangarCraft[gGame.mHangarChoice];
        break;
    }
    return type;
}

void PlayerCreate(CraftManager* manager, MissionId mission) {
    CraftClass type = ChooseCraft(manager, mission);
    CraftCreate(manager, type);

    PlacementReset(&manager->mPlace);
    PlaceAtStart(manager);
    manager->mSpawn = nullptr;
    CraftRespawn(manager, true);
}

inline void LoadRoll(CraftManager* manager) {
    manager->mRollModel = ModelNew(sRollModel, 0);
    manager->mRollAnim = static_cast<ModelAnim*>(fn_7FD5A93C(sRollAnim, nullptr));
    ModelPrepareAnim(manager->mRollModel, manager->mRollAnim, &manager->mRoll);
    ModelAnimRange(manager->mRollModel, manager->mRoll.mAnim, &manager->mRoll);
    ModelStartAnim(manager->mRollModel, &manager->mRoll, 0);
}

void CraftLoadRoll(CraftManager* manager) { LoadRoll(manager); }

void CraftFreeRoll(CraftManager* manager) {
    if (manager->mRollModel) ModelDelete(manager->mRollModel);
    manager->mRollModel = 0;
    manager->mRollAnim = nullptr;
}

// Where a bone of the model is at a time from 0 to 1.
void CraftRollMatrix(CraftManager* manager, Mtx34* out, const Placement* base, u32 bone, f32 time) {
    if (!manager->mRollModel) LoadRoll(manager);
    ModelSetAnimTime(manager->mRollModel, time * (manager->mRoll.mEnd - manager->mRoll.mStart), 0);
    ModelPose(manager->mRollModel);
    Placement origin, place;
    const Placement* from;
    if (base) {
        from = base;
    } else {
        PlacementReset(&origin);
        from = &origin;
    }
    u32 which = 0;
    if (bone != u32(-1)) which = bone;
    ModelBonePlace(&place, manager->mRollModel, from, which);
    PlacementMatrix(&place, out);
}

bool PlayerOutOfBounds(CraftManager* manager) {
    if (!manager->mCraft) return false;
    return manager->GetCraft()->OutOfBounds(manager->GetBoundsMin(), manager->GetBoundsMax(), false);
}

// Made by the compiler: registers the destructor of gCraftManager.
void fn_7FC46478() { fn_8004D65C(&gCraftManager, reinterpret_cast<void*>(fn_7FC43678), &lbl_7FDEFE08); }
