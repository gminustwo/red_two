#include "Engine/Math.hpp"
#include "Engine/ModelPackage.hpp"
#include "Engine/Placement.hpp"
#include "Engine/Vec.hpp"
#include "Game/ChaserView.hpp"
#include "Game/Craft.hpp"
#include "Game/CraftBase.hpp"
#include "Game/CraftForce.hpp"
#include "Game/CraftParts.hpp"
#include "Game/CraftUpgrades.hpp"
#include "Game/Game.hpp"
#include "Game/NewObject.hpp"
#include "Game/ObjectRegistry.hpp"
#include "Game/Packages.hpp"
#include "Game/Progress.hpp"
#include "Game/RayTests.hpp"
#include "Game/Rumble.hpp"
#include "Game/Vox.hpp"
#include "System/Arrays.hpp"
#include "System/Heap.hpp"
#include "System/Memory.hpp"

extern const u32 lbl_7FDBE900[];        // the weapons' part, until the craft's own is set
extern const u32 lbl_7FDBE500[];        // the craft's
extern const u32 lbl_80093080;          // kNoRumble

enum {                      // the pilot's upgrades
    kUpgradeLink = 4,       // a guess
    kUpgradeShield = 5,
    kUpgradeRepeat = 6      // the lasers go on while the button is held
};

enum {                      // what Reset takes
    kResetSpeed = 1,        // and the forces
    kResetState = 2,
    kResetRotation = 4,
    kResetMoves = 8,
    kResetSights = 0x10,
    kResetCockpit = 0x20,
    kResetVoices = 0x40,
    kResetRumble = 0x80,
    kResetAll = 0xFF
};

static inline WObject* Object(Craft* craft) { return reinterpret_cast<WObject*>(craft); }

// The constructor. The first two tables are those of the parts a craft is made from.
Craft* _ZN5CraftC2Ev(Craft* craft) {
    u32* object = reinterpret_cast<u32*>(craft);
    object[0x80 / 4] = reinterpret_cast<u32>(lbl_7FDBC4B0);
    WObjectInit(reinterpret_cast<WObject*>(craft));
    object[0x1A0 / 4] = reinterpret_cast<u32>(lbl_7FDBE900);
    craft->mEngine.mInside.Init();
    craft->mEngine.mOutside.Init();
    craft->mEngine.mOn = false;
    object[0x80 / 4] = reinterpret_cast<u32>(lbl_7FDBE500);
    object[0x1A0 / 4] = reinterpret_cast<u32>(lbl_7FDBE500 + 0x54 / 4);
    return craft;
}

// The compiler's form of a destructor: kind says whether to free the memory as well.
Craft* CraftDtor(Craft* craft, s16 kind) {
    if (craft) {
        SetCraftTables(craft, lbl_7FDBE500);
        WObjectDelete(Object(craft), 0);
        if (kind > 0) WObjectFree(craft);
    }
    return craft;
}

CraftForce* CraftForceDtor(CraftForce* force, s16 kind) {
    if (force) {
        SetTable(force, 0, lbl_7FDBE868);
        ForceReset(force);
        if (kind > 0) MemDelete(force);
    }
    return force;
}

CraftForce* CraftForceCtor(CraftForce* force) {
    SetTable(force, 0, lbl_7FDBE868);
    ForceReset(force);
    return force;
}

static inline bool IsIn(const Craft* craft, s32 kind) { return WObjectIs(reinterpret_cast<const WObject*>(craft), kind); }
static inline u32 AddTo(Craft* craft, s32 kind) { return WObjectAddKind(reinterpret_cast<WObject*>(craft), kind); }
static inline void LeaveLists(Craft* craft) {
    if (IsIn(craft, 1)) WObjectRemoveNode(Object(craft), craft->mPlayerNode);
    if (craft->mData->GetSide() == kSideRebels) {
        if (IsIn(craft, 0x19)) WObjectRemoveNode(Object(craft), craft->mSideNode);
    } else {
        if (IsIn(craft, 0x1C)) WObjectRemoveNode(Object(craft), craft->mSideNode);
    }
    if (IsIn(craft, 9)) WObjectRemoveNode(Object(craft), craft->mNode9);
}
void CraftShutdown(Craft* craft) {
    RaysRemoveObject(craft->mTreeItem);
    craft->StopSound();
    craft->mHealth.Drop();
    craft->DropCockpit();
    craft->DropChaser();
    craft->x0fc_();
    craft->x34c_();
    if (craft->mTurrets) {
        MemDeleteArray(craft->mTurrets);
        craft->mTurrets = nullptr;
    }
    if (craft->mPose) fn_7FC99A08(craft->mPose, 1);
    if (craft->mModel) ModelDelete(craft->mModel);
    CraftUnload(&gCraftManager, false);
    fn_8004D6EC(craft->mForces, DestructFn(CraftForceDtor));
    craft->mForces = nullptr;
    LeaveLists(craft);
}

static inline u8 PilotUpgrade(u8 upgrade) { return UpgradeLevel(&gProgress, gProgress.mPilot, upgrade); }
static inline bool HasUpgrade(u8 upgrade) { return PilotUpgrade(upgrade) != 0; }

static inline bool SetLaserRepeat(Craft* craft) {
    const u8 level = PilotUpgrade(kUpgradeRepeat);
    const bool on = level != 0;
    if (!level) {
        craft->mInput->mRepeat &= ~craft->GetInput()->GetLaserMask();
    } else {
        craft->mInput->mRepeat |= craft->GetInput()->GetLaserMask();
    }
    return on;
}

static inline void EnterLists(Craft* craft) {
    if (!IsIn(craft, 1)) craft->mPlayerNode = AddTo(craft, 1);
    if (craft->mData->GetSide() == kSideRebels) {
        if (!IsIn(craft, 0x19)) craft->mSideNode = AddTo(craft, 0x19);
    } else {
        if (!IsIn(craft, 0x1C)) craft->mSideNode = AddTo(craft, 0x1C);
    }
    if (!IsIn(craft, 9)) craft->mNode9 = AddTo(craft, 9);
}
bool CraftInit(Craft* craft) {
    craft->mData = gCraftData.Get(craft->GetClass());
    craft->mInput = CraftInputGet();
    craft->ResetInput();
    craft->mSide = CraftSide(craft->GetData()->GetSide());
    EnterLists(craft);
    AddTo(craft, 0x35);
    AddTo(craft, 0x38);
    AddTo(craft, 0x34);
    craft->mState = kCraftFlying;
    craft->mLastState = craft->GetState();
    craft->x6f9_ = true;
    craft->x6fa_ = true;
    craft->x6fe_ = true;
    craft->x6ff_ = true;
    craft->x701_ = false;
    craft->x700_ = false;
    PlacementReset(&craft->mPlace);
    Vec3 up;
    up.x = 0.0f;
    up.y = 1.0f;
    up.z = 0.0f;
    fn_7FC31654(craft, &up);
    craft->x44c_ = false;
    TurnStartAtSpeed(&craft->x53c_, &up, &up, 90.0f);
    craft->mHome = nullptr;
    craft->mHomeRange = 0.0f;
    craft->x71c_ = 0.0f;
    craft->mForces = static_cast<CraftForce*>(
        fn_8004D998(MemNewArray(kMaxForces * sizeof(CraftForce) + 8), ConstructFn(CraftForceCtor), DestructFn(CraftForceDtor), sizeof(CraftForce), kMaxForces));
    craft->x760_ = 0;
    craft->LoadModel();
    const int link = UpgradeLevel(&gProgress, gProgress.mPilot, kUpgradeLink);
    craft->mHealth.Load(CraftWeaponSlot(craft), u8(link) != 0);
    craft->x70a_ = SetLaserRepeat(craft);
    craft->x250_();
    craft->MakeChaser();
    craft->x0f8_();
    craft->x348_();
    craft->mTurrets = nullptr;
    if (craft->NumTurrets()) craft->mTurrets = static_cast<CraftTurret*>(MemNewArray(craft->NumTurrets() * sizeof(CraftTurret)));
    craft->Reset(kResetAll);
    craft->mTreeItem = RaysAddObject(reinterpret_cast<WObject*>(craft));
    return true;
}

u32 CraftNoTurrets(Craft*) { return 0; }

void CraftResetInput(Craft* craft) {
    CraftInputReset(craft->mInput);
    SetLaserRepeat(craft);
}

static inline const CraftData* Data(const Craft* craft) { return craft->mData; }
static inline s32 NumAnims(const CraftData* data) { return data->x1cc_; }
static inline const char* Name(const CraftData* data) { return data->mName; }
void CraftSetup(Craft* craft) {
    craft->mModel = 0;
    craft->mAnim = nullptr;
    craft->mPose = nullptr;
    if (Name(Data(craft))) {
        CraftLoadModel(&gCraftManager, Name(Data(craft)));
        CraftLoadTextures(&gCraftManager);
        craft->mModel = ModelNew("plCraft", NumAnims(Data(craft)));
        ModelSetShadow(craft->mModel, 0x100, 1);
        ModelSetReflects(craft->mModel);
        if (NumAnims(Data(craft)) > 0) {
            ModelAnim* anim = static_cast<ModelAnim*>(fn_7FD5A93C("plCraft_an", nullptr));
            if (anim) {
                craft->mPose = reinterpret_cast<u32*>(new BonePose(craft, craft->mModel));
                craft->mAnim = anim;
                fn_7FC99A74(craft->mPose, craft->mAnim);
                fn_7FC99AE8(craft->mPose);
            }
        }
        ModelPoseFor(craft, craft->mModel);
    }
    craft->MakeCockpit();
    craft->SetEngines();
}

void CraftNoCockpit(Craft* craft) { craft->mCockpit = nullptr; }

void CraftDropCockpit(Craft* craft) {
    if (craft->mCockpit) ObjectDelete(reinterpret_cast<WObject*>(craft->mCockpit));
    craft->mCockpit = nullptr;
}

void CraftMakeChaser(Craft* craft) {
    craft->mChaser = new ChaserView;
    craft->GetChaser()->SetFindRange(craft->GetData()->GetChaserFindRange());
    craft->GetChaser()->SetKeepRange(craft->GetData()->GetChaserKeepRange());
    craft->GetChaser()->SetFindAngle(craft->GetData()->GetChaserFindAngle());
    craft->GetChaser()->SetKeepAngle(craft->GetData()->GetChaserKeepAngle());
    craft->GetChaser()->SetMinTime(craft->GetData()->GetChaserMinTime());
    craft->GetChaser()->SetStayTime(craft->GetData()->GetChaserStayTime());
}

void CraftDropChaser(Craft* craft) {
    if (craft->mChaser) {
        fn_7FC2D888(craft->mChaser, 1);
        craft->mChaser = nullptr;
    }
}

static inline bool InMission(s32 mission) {
    bool in = false;
    if (gGame.mMission == mission) in = true;
    return in;
}
void CraftMakeVoices(Craft* craft) {
    craft->x36c_ = fn_7FC441A8(&gCraftManager);
    if (craft->GetClass() == kCraftVader && craft->mSide == kSideEmpire) craft->x36c_ = 2;
    const bool silent = InMission(kMissionAsteroids);
    craft->mVox = nullptr;
    if (!silent) {
        switch (craft->x36c_) {
        case 1:
            craft->mVox = new VoxWedge;
            break;
        case 2:
            craft->mVox = new VoxVader;
            break;
        case 0:
        default:
            craft->mVox = new VoxLuke;
            break;
        }
        craft->mVox->AddLines();
    }
    craft->mVoxR2 = nullptr;
    if (craft->GetData()->X0fc()) {
        craft->mVoxR2 = new VoxR2;
        craft->mVoxR2->AddLines();
    }
}

static inline void VoxDelete(Vox* vox) {
    if (vox) vox->Delete(1);
}
void CraftDropVoices(Craft* craft) {
    if (craft->mVox) {
        VoxDelete(craft->mVox);
        craft->mVox = nullptr;
    }
    if (craft->mVoxR2) {
        VoxDelete(craft->mVoxR2);
        craft->mVoxR2 = nullptr;
    }
}

void CraftStopSound(Craft* craft) { fn_7FD4F320(&craft->mEngine); }

f32 CraftFullShield(Craft* craft) {
    f32 full = 1.0f;
    if (HasUpgrade(kUpgradeShield)) full = 1.1f;
    return full * craft->GetData()->X0f4();
}

static inline void TurretInit(CraftTurret* turret) {
    turret->mPitch = 0.0f;
    turret->mYaw = 0.0f;
    turret->mWantedPitch = 0.0f;
    turret->mWantedYaw = 0.0f;
    turret->mBone = 0xFFFFFFFF;
    turret->mLimit = 90.0f;
    turret->x18_ = 500.0f;
    turret->x1c_ = 2;
    turret->mPitchBone = 0xFFFFFFFF;
    turret->mYawBone = 0xFFFFFFFF;
    turret->x2c_ = -1;
    turret->mSpeed = 90.0f;
}

static inline void ResetTilt(Craft* craft) {
    VecZero(&craft->x4e0_);
    VecZero(&craft->x490_);
    PlacementReset(&craft->x49c_);
    craft->x4ec_ = false;
    craft->x48c_ = 0.0f;
}

static inline Rumble* GetRumble() { return &gRumble; }
static inline void RumblePause(Rumble* rumble) {
    for (u32 pad = 0; pad < Rumble::kNumPads; pad++) RumbleStop(rumble, pad);
    rumble->mPaused = true;
}
void CraftReset(Craft* craft, u32 what) {
    if (what & kResetState) {
        if (craft->GetState() != kCraftFlying) craft->mLastState = craft->mState;
        craft->mState = kCraftFlying;
        craft->SetShield(craft->FullShield());
        craft->x14c_(craft->X0fc());
        craft->x6fb_ = true;
        craft->x74c_ = false;
        craft->x74e_ = false;
        craft->x74d_ = false;
        craft->x74f_ = false;
        craft->x751_ = false;
        craft->x750_ = false;
        const int link = UpgradeLevel(&gProgress, gProgress.mPilot, kUpgradeLink);
        craft->mHealth.Reset(CraftWeaponSlot(craft), u8(link) != 0);
        craft->mStatus = 0;
        craft->x6fc_ = true;
        craft->x350_();
        craft->x700_ = false;
        craft->x704_ = craft->mData->x0e0_;
        craft->x708_ = false;
        EnterLists(craft);
        MemClear(&craft->x4f0_, 0xCC);
        craft->x4f0_ = false;
        craft->x158_(1);
        craft->x710_ = 0.0f;
        craft->x728_ = 0.0f;
        craft->x740_ = 0;
        craft->x73c_ = 0;
        craft->x724_ = 0.0f;
        craft->x720_ = 0.0f;
        craft->x72d_ = false;
        craft->x72c_ = false;
        craft->x72e_ = false;
        VecZero(&craft->x730_);
        for (u32 i = 0; i < craft->NumTurrets(); i++) TurretInit(&craft->mTurrets[i]);
        craft->x714_ = true;
        craft->x715_ = 0;
        craft->x716_ = 0;
        craft->x718_ = 0.0f;
        ResetTilt(craft);
        craft->x701_ = false;
        craft->x744_ = true;
        craft->x745_ = true;
        craft->StopSound();
        switch (gGame.mMission) {
        case kMissionEndurance:
        case 22:
        case 23:
            break;
        default:
            craft->StartSound();
            break;
        }
        craft->mEngine.mInside.mPitch = 1.0f;
        craft->mEngine.mOutside.mPitch = 1.0f;
    }
    if (what & kResetRotation) {
        Mtx34 m;
        Vec4 rotation;
        fn_7FC8FC80(&m);
        fn_7FC8F184(&rotation, &m);
        craft->x114_(&rotation);
        PlacementReset(reinterpret_cast<Placement*>(craft->x3d4_));
        craft->x4f0_ = false;
    }
    if (what & kResetMoves) {
        VecZero(&craft->mPlace.mPos);
        VecZero(&craft->x3a0_);
        VecZero(&craft->mMove);
        VecZero(&craft->x3ac_);
        craft->x4f0_ = false;
        ResetTilt(craft);
    }
    if (what & kResetSpeed) {
        craft->x484_ = 1.0f;
        const CraftData* data = craft->mData;
        craft->x6cc_ = data->mBoostSpeed;
        craft->mPlace.x3c_ = craft->x6cc_;
        VecScale(&craft->mPlace.x30_, &craft->mPlace.mAxis.z, craft->x6cc_);
        craft->x6dc_ = craft->mData->x05c_;
        craft->x6e0_ = craft->mData->x060_;
        craft->DropForces();
        if (craft->mData->mAboveGround) {
            LocalForce force;
            force.SetSway(0.0f, craft->GetData()->X0ac(), craft->GetData()->X0b0(), craft->GetData()->X0b4(), craft->GetData()->X0b8(),
                          craft->GetData()->X0bc(), craft->GetData()->X0c0());
            force.SetForever();
            craft->AddForce(&force);
            ForceReset(&force);
            force.SetGround(0.0f, craft->GetData()->X08c(), craft->GetData()->X090());
            force.SetForever();
            craft->AddForce(&force);
        } else {
            LocalForce force;
            force.SetSway(0.0f, craft->GetData()->X0ac(), craft->GetData()->X0b0(), craft->GetData()->X0b4(), craft->GetData()->X0b8(),
                          craft->GetData()->X0bc(), craft->GetData()->X0c0());
            force.SetForever();
            craft->AddForce(&force);
        }
    }
    if (what & kResetSights) {
        craft->mHealth.Hide();
        craft->mHealth.Show();
    }
    if (what & kResetCockpit) {
        if (craft->mCockpit) craft->mCockpit->Reset();
    }
    if (what & kResetVoices) {
        if (craft->mVox) VoxReset(craft->mVox);
        if (craft->mVoxR2) VoxReset(craft->mVoxR2);
    }
    if (what & kResetRumble) {
        RumblePause(GetRumble());
        craft->mRumble = 0;
        craft->mRumbleId = lbl_80093080;
    }
}

void CraftNoSound(Craft*) {}
