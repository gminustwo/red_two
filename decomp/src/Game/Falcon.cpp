#include "Game/Falcon.hpp"

#include "Engine/Math.hpp"
#include "Engine/ModelPackage.hpp"
#include "Engine/Placement.hpp"
#include "Engine/Vec.hpp"
#include "Game/CraftCamera.hpp"
#include "Game/CraftNumbers.hpp"
#include "Game/CraftParts.hpp"
#include "Game/Game.hpp"
#include "Game/ObjectRegistry.hpp"
#include "System/Heap.hpp"
#include "System/Str.hpp"

// The tables of virtual functions, and the type information behind lbl_800932B0 and lbl_800932B8.
extern const u32 lbl_7FDC0F10[];    // the craft's, with the weapons' part inside
extern const u32 lbl_7FDC1450[];    // the data's
extern const u32 lbl_800932B0[2];   // PLAYERcraft
extern const u32 lbl_800932B8[2];   // PLAYERcraftFalcon

const f32 kBoostTime = 3.0f;
const f32 kBoostWait = 15.0f;

static inline f32 ToDegrees(f32 radians) { return 57.29578f * radians; }
static inline f32 ToRadians(f32 degrees) { return 0.017453292f * degrees; }

static inline bool Near(f32 a, f32 b) { return fn_7FC8F99C(a, b, 1e-6f); }

FalconData::FalconData() {
#ifndef __MWERKS__          // that one does it by itself
    SetTable(this, 0, lbl_7FDC1450);
#endif
    FalconLoadData(this);
}

// The compiler's form of a destructor: kind says whether to free the memory as well.
FalconData* fn_7FC500CC(FalconData* data, s16 kind) {
    if (data) {
        SetTable(data, 0, lbl_7FDC1450);
        fn_7FC2F1AC(data, 0);
        if (kind > 0) MemDelete(data);
    }
    return data;
}

static inline f32 Third(f32 x) { return x / 3.0f; }
static inline f32 Quarter(f32 x) { return x / 4.0f; }

static inline f32 Times(f32 x, f32 factor) { return x * factor; }
static inline f32 Quick(f32 x) { return Times(x, 1.2f); }

// What turns the Falcon is 1.2 times rounder numbers; the last digits of two of them show it.
void FalconLoadData(FalconData* data) {
    SetMinSpeed(data, SpeedOf(data, 67.5f));
    SetMaxSpeed(data, SpeedOf(data, 168.75f));
    SetBoostSpeed(data, SpeedOf(data, 118.125f));
    SetX018(data, data->GetMaxSpeed());
    SetX01c(data, Third(GetX018(data)));
    SetX024(data, -data->GetMaxSpeed());
    SetX028(data, Quarter(GetX024(data)));
    SetX020(data, -GetX024(data));
    data->x02c_ = Quick(20.0f);
    data->x034_ = Quick(22.5f);
    data->x038_ = -360.0f;
    data->x03c_ = 360.0f;
    data->x044_ = Quick(15.0f);
    data->x048_ = -55.0f;
    data->x04c_ = 55.0f;
    data->x05c_ = 1.3f;
    data->x060_ = 2.0f;
    data->x0fc_ = 0;
    data->x0f4_ = Quick(400.0f);
    StrCopyN(data->mName, "falcon", sizeof(data->mName));
    data->mName[sizeof(data->mName) - 1] = 0;
    data->x1cc_ = 1;
    data->x1d4_ = 50.0f;
    data->x1d8_ = -40.0f;
    data->x1dc_ = 15.0f;
    data->x1e0_ = -80.0f;
    data->x1e4_ = 60.0f;
    data->x1e8_ = 100.0f;
    data->x1ec_ = 100.0f;
    data->x050_ = 1.5f;
    data->x054_ = 1.5f;
    fn_7FC684C0(data, kCraftFalcon);
}

void fn_7FC50290(Cockpit* cockpit) {
    if (cockpit) cockpit->Delete(1);
}

FalconCockpit* fn_7FC502C8(FalconCockpit* cockpit, s16 kind) {
    if (cockpit) {
        SetTable(cockpit, 0x80, lbl_7FDC1390);
        cockpit->Close();
        fn_7FC2E090(cockpit, 0);
        if (kind > 0) WObjectFree(cockpit);
    }
    return cockpit;
}

bool FalconCockpitInit(FalconCockpit* cockpit) {
    fn_7FC2E0F4(cockpit);
    return true;
}

void FalconCockpitPose(FalconCockpit* cockpit) {
    for (u32 i = 0; i < 2; i++) {
        fn_7FC99AC0(cockpit->mPose, 0, ToRadians(cockpit->mPitch[i]));
        fn_7FC99AC0(cockpit->mPose, 4, ToRadians(cockpit->mYaw[i]));
    }
    fn_7FC99AC0(cockpit->mPose, 0x10, ToRadians(cockpit->mDishPitch));
    fn_7FC99AC0(cockpit->mPose, 0x14, ToRadians(cockpit->mDishYaw));
    fn_7FC99AE8(cockpit->mPose);
}

void FalconCockpitUpdate(FalconCockpit* cockpit) {
    if (InCockpit()) {
        bool changed = false;
        for (u32 i = 0; i < cockpit->mCraft->NumTurrets(); i++) {
            if (cockpit->mCraft->GetTurret(i)->mPitch != cockpit->mPitch[i]) {
                cockpit->mPitch[i] = cockpit->mCraft->GetTurret(i)->mPitch;
                changed = true;
            }
            if (cockpit->mCraft->GetTurret(i)->mYaw != cockpit->mYaw[i]) {
                cockpit->mYaw[i] = cockpit->mCraft->GetTurret(i)->mYaw;
                changed = true;
            }
        }
        if (!Near(cockpit->mCraft->mDishPitch, cockpit->mDishPitch)) {
            cockpit->mDishPitch = cockpit->mCraft->mDishPitch;
            changed = true;
        }
        if (!Near(cockpit->mCraft->mDishYaw, cockpit->mDishYaw)) {
            cockpit->mDishYaw = cockpit->mCraft->mDishYaw;
            changed = true;
        }
        if ((cockpit->mCraft->GetStatus() & 0x2000) || changed) cockpit->PoseModel();
    }
}

u32 FalconNumTurrets(Falcon*) { return 2; }

extern const Vec3 lbl_7FDC0C00;     // 1.46, 0.6, -0.91

void FalconCockpitReset(FalconCockpit* cockpit) {
    fn_7FC2E27C(cockpit);
    for (u32 i = 0; i < 2; i++) {
        cockpit->mPitch[i] = 0.0f;
        cockpit->mYaw[i] = 0.0f;
    }
    cockpit->mDishPitch = 0.0f;
    cockpit->mDishYaw = 0.0f;
    if (cockpit->mModel) {
        Placement origin;
        Vec3 eyes;
        PlacementReset(&origin);
        ModelBonePos(&eyes, cockpit->mModel, &origin, 0x1B);
        VecScale(&cockpit->x104_, &eyes, 1.0f);
    } else {
        VecScale(&cockpit->x104_, &lbl_7FDC0C00, 1.0f);
    }
    cockpit->PoseModel();
}

void FalconCockpitSetCraft(FalconCockpit* cockpit, Craft* craft) {
    cockpit->mCraft = static_cast<Falcon*>(fn_8004DDF8(craft, 0x80, lbl_800932B8, lbl_800932B0, 0));
}

Falcon* fn_7FC50700(Falcon* craft, s16 kind) {
    if (craft) {
        SetCraftTables(craft, lbl_7FDC0F10);
        craft->Shutdown();
        if (&craft->mLasers) LasersDelete(&craft->mLasers, 0);
        CraftDtor(craft, 0);
        if (kind > 0) WObjectFree(craft);
    }
    return craft;
}

extern const u32 lbl_7FDC154C[], lbl_7FDC15B4[];        // the effects'
extern const u32 lbl_7FDC16AC[];                        // the missiles'

// The Falcon as its constructor sees it. The craft comes first as a member: as a base class with virtual
// functions it would make this compiler set the tables by itself, and only after the parts.
struct NewFalcon {
    Craft mCraft;
    CraftGlow mGlow;
    CraftPlasma mPlasma;
    f32 mDishPitch;
    f32 mDishYaw;
    FalconLasers mLasers;
    NewBaseMissiles* mWeapon;       // from here on they are FalconMissiles
    u8 mSide;
    const u32* mTable;
    NewBaseMissiles mMissiles;
    f32 mBoost;
    f32 mBoostPart;

    NewFalcon() {
        // The base classes of the parts set their tables first.
        SetCraftTables(&mCraft, lbl_7FDC0F10);
        mGlow.mTable = lbl_7FDBF40C;
        mGlow.mTable = lbl_7FDBF3FC;
        mGlow.x250_ = true;
        mGlow.mTable = lbl_7FDC15B4;
        mPlasma.mTable = lbl_7FDBF3C0;
        mPlasma.mTable = lbl_7FDBF3B0;
        mPlasma.mTable = lbl_7FDC154C;
        FalconLasers* lasers = &mLasers;
        LasersInit(lasers, &mCraft);
        mWeapon = &mMissiles;
        mMissiles.mTable = lbl_7FDBE8D4;
        mTable = lbl_7FDC16AC;
        mWeapon->mTable = lbl_7FDC16AC + 0x10 / 4;
        mWeapon->mOffset = reinterpret_cast<u8*>(&mMissiles) - reinterpret_cast<u8*>(mWeapon);
        mCraft.mClass = kCraftFalcon;
    }

    static void* operator new(unsigned long size)              // only declared, as in Craft
#ifdef __MWERKS__
        ;
#else
        { return _ZN7CockpitnwEm(size); }
#endif
};
CHECK_SIZEOF(NewFalcon, sizeof(Falcon));

Craft* FalconCreate() {
    NewFalcon* craft = new NewFalcon;
    craft->mCraft.Init();
    return &craft->mCraft;
}

void fn_7FC508A8(Craft* craft) {
    if (craft) craft->Delete(1);
}

void FalconEngineSound(Falcon* craft) {
    fn_7FD4F1C0(&craft->mEngine, 0x3F, 0x3E, InCockpit(), craft->GetData()->GetMinSpeed(), craft->GetData()->GetMaxSpeed());
}

void FalconReset(Falcon* craft, u32 what) {
    CraftReset(craft, what);
    if (what & 2) {
        for (u32 i = 0; i < craft->NumTurrets(); i++) {
            CraftTurret* turret = &craft->mTurrets[i];
            turret->mPitch = 0.0f;
            turret->mYaw = 0.0f;
            turret->mWantedPitch = 0.0f;
            turret->mWantedYaw = 0.0f;
            turret->mBone = kNoBone;
            turret->mLimit = 90.0f;
            turret->x18_ = 500.0f;
            turret->x1c_ = 2;
            turret->mPitchBone = kNoBone;
            turret->mYawBone = kNoBone;
            turret->x2c_ = -1;
            turret->mSpeed = 90.0f;
        }
        craft->mTurrets[0].mBone = 6;
        craft->mTurrets[0].mLimit = ToRadians(5.0f);
        craft->mTurrets[0].mPitchBone = 0x30;
        craft->mTurrets[0].mYawBone = 0x34;
        craft->mTurrets[0].x18_ = 100.0f;
        craft->mTurrets[0].x1c_ = 2;
        craft->mTurrets[1].mBone = 0x10;
        craft->mTurrets[1].mLimit = ToRadians(95.0f);
        craft->mTurrets[1].x1c_ = 1;
        craft->mTurrets[1].mPitchBone = 0x38;
        craft->mTurrets[1].mYawBone = 0x3C;
        craft->mDishPitch = 0.0f;
        craft->mDishYaw = 0.0f;
        craft->PoseModel();
        craft->mBoost = kBoostWait;
        craft->mBoostPart = craft->mBoost / kBoostTime;
    }
}

void FalconMakeCockpit(Falcon* craft) {
    gObjectPriority = 15;
    FalconCockpit* cockpit = new FalconCockpit;
    cockpit->Init();
    craft->mCockpit = cockpit;
    craft->mCockpit->SetCraft(craft);
}

extern const CraftEngine lbl_7FDC0C0C[];

void FalconSetEngines(Falcon* craft) {
    craft->mEngines = lbl_7FDC0C0C;
    const CraftEngine* engine;
    s32 count = 0;
    for (engine = craft->mEngines; engine->mBone != 0xFFFFFFFF; count++) engine++;
    craft->mNumEngines = count;
}

void FalconPoseModel(Falcon* craft) {
    for (u32 i = 0; i < craft->NumTurrets(); i++) {
        fn_7FC99AC0(craft->mPose, craft->mTurrets[i].mPitchBone, ToRadians(craft->mTurrets[i].mPitch));
        fn_7FC99AC0(craft->mPose, craft->mTurrets[i].mYawBone, ToRadians(craft->mTurrets[i].mYaw));
    }
    fn_7FC99AC0(craft->mPose, 0x40, ToRadians(craft->mDishPitch));
    fn_7FC99AC0(craft->mPose, 0x44, ToRadians(craft->mDishYaw));
    fn_7FC99AE8(craft->mPose);
}

// -180 to 180
static inline f32 WrapDegrees(f32 angle) {
    f32 rest = fn_7FC8E90C(180.0f + angle, 360.0f);
    if (rest < 0.0f)
        rest += 180.0f;
    else
        rest -= 180.0f;
    return rest;
}

// From one angle to another the shorter way round.
static inline f32 ShortWay(f32 from, f32 to) {
    const f32 start = 360.0f + WrapDegrees(from);
    const f32 way = 360.0f + WrapDegrees(to) - start;
    const f32 other = way > 0.0f ? way - 360.0f : 360.0f + way;
    if (FAbs(way) < FAbs(other)) return way;
    return other;
}

// Turns a turret towards where it should point; whether it had to.
bool FalconTurnTurret(Falcon*, const Vec3* angles, CraftTurret* turret) {
    bool moved = false;
    turret->mWantedPitch = -angles->x;
    turret->mWantedYaw = angles->y;

    // slower for the last 20 degrees
    {
        const f32 turn = ShortWay(turret->mPitch, turret->mWantedPitch);
        if (!Near(turn, 0.0f)) {
            f32 part = turn / 20.0f;
            f32 step = turret->mSpeed * gObjectDelta;
            if (part < -1.0f) part = -1.0f;
            if (part > 1.0f) part = 1.0f;
            step *= part;
            turret->mPitch += step;
            moved = true;
        }
    }
    {
        const f32 turn = ShortWay(turret->mYaw, turret->mWantedYaw);
        if (!Near(turn, 0.0f)) {
            f32 part = turn / 20.0f;
            f32 step = turret->mSpeed * gObjectDelta;
            if (part < -1.0f) part = -1.0f;
            if (part > 1.0f) part = 1.0f;
            step *= part;
            turret->mYaw += step;
            moved = true;
        }
    }
    return moved;
}

// The second turret points backwards.
void FalconTurretMuzzle(Falcon* craft, u32 turret, Placement* out) {
    *out = craft->mPlace;
    if (turret) {
        VecNeg(&out->mAxis.y, &out->mAxis.y);
        VecNeg(&out->mAxis.x, &out->mAxis.x);
        ModelBonePos(&out->mPos, craft->mModel, &craft->mPlace, craft->mTurrets[turret].mBone);
    } else {
        ModelBonePos(&out->mPos, craft->mModel, &craft->mPlace, craft->mTurrets[turret].mBone);
    }
}

// How much of the wait for the next boost is over.
f32 FalconBoostReady(Falcon* craft) {
    f32 part = craft->mBoost / kBoostWait;
    if (part < 0.0f) part = 0.0f;
    if (part > 1.0f) part = 1.0f;
    return part;
}

// Only asks: the Falcon has no boost.
void FalconBoost(Falcon* craft) {
    if (craft->GetBoost() >= kBoostWait) craft->x19c_();
}

static inline void Limit(f32* x, f32 low, f32 high) {
    if (*x < low) *x = low;
    if (*x > high) *x = high;
}

static inline f32 Lerp(f32 a, f32 b, f32 t) { return a + t * (b - a); }

void FalconUpdate(Falcon* craft) {
    Placement base, muzzle;
    Vec3 angles;
    craft->x484_ = 1.5f;

    ModelBonePlace(&base, craft->mModel, &craft->mPlace, craft->mTurrets[0].mBone);
    craft->TurretMuzzle(0, &muzzle);
    craft->TurretAim(craft->TurretTarget(&muzzle, 0), &muzzle, &base, &angles);
    Limit(&angles.x, -ToDegrees(craft->mTurrets[0].mLimit), ToDegrees(craft->mTurrets[0].mLimit));
    Limit(&angles.y, -ToDegrees(craft->mTurrets[0].mLimit), ToDegrees(craft->mTurrets[0].mLimit));
    FalconTurnTurret(craft, &angles, &craft->mTurrets[0]);

    ModelBonePlace(&base, craft->mModel, &craft->mPlace, craft->mTurrets[1].mBone);
    craft->TurretMuzzle(1, &muzzle);
    craft->TurretAim(craft->TurretTarget(&muzzle, 1), &muzzle, &base, &angles);
    angles.y *= -1.0f;
    angles.x *= -1.0f;
    FalconTurnTurret(craft, &angles, &craft->mTurrets[1]);

    craft->mDishYaw += 90.0f * gObjectDelta;
    craft->mDishYaw = WrapDegrees(craft->mDishYaw);
    craft->mDishPitch = Lerp(ToDegrees(0.65f), ToDegrees(1.3f), fn_80053A18(gGame.mTime));
    craft->PoseModel();
}

f32 fn_7FC512A4(Falcon* craft) { return craft->x484_; }

static inline void SetVec(Vec3* v, f32 x, f32 y, f32 z) {
    v->x = x;
    v->y = y;
    v->z = z;
}

void FalconView1(Falcon* craft, ViewOffset* view) {
    SetVec(&view->mTarget, 0.0f, 0.0f, 0.0f);
    SetVec(&view->mPos, 0.0f, 2.6f, -12.0f);
    view->x1c_ = 270.0f;
    view->x30_ = craft->x30c_();
    view->mKind = 0x27;
}

void FalconView2(Falcon* craft, ViewOffset* view) {
    SetVec(&view->mTarget, 0.0f, 4.0f, 30.0f);
    SetVec(&view->mPos, 0.0f, 6.0f, -20.0f);
    view->x1c_ = 250.0f;
    view->x30_ = craft->x30c_();
    view->mKind = 0x27;
}

void FalconView3(Falcon* craft, ViewOffset* view) {
    SetVec(&view->mTarget, 0.0f, Scaled(1.0546875f), Scaled(67.5f));
    SetVec(&view->mPos, 0.0f, 4.0f, Scaled(-50.625f));
    view->x1c_ = 208.0f;
    view->x30_ = craft->x30c_();
    view->mKind = 0x27;
}

bool fn_7FC5140C(Falcon*) { return false; }
bool fn_7FC51414(Falcon*) { return false; }

// The table of the weapons' part leads here: the compiler's steps from that part to the whole craft. The functions
// themselves are in Game/FalconWeapons.cpp.
static inline Falcon* Whole(CraftHealth* weapons) {
    return reinterpret_cast<Falcon*>(reinterpret_cast<u8*>(weapons) - 0xE0);
}

void fn_7FC5141C(CraftHealth* weapons) { FalconForgetTargets(Whole(weapons)); }
bool fn_7FC51424(CraftHealth* weapons, u32* targets, u32* count) { return FalconTargets(Whole(weapons), targets, count); }
f32 fn_7FC5142C(CraftHealth* weapons) { return fn_7FC52638(Whole(weapons)); }
void fn_7FC51434(CraftHealth* weapons, u32 r4) { FalconDrawMarks(Whole(weapons), r4); }
bool fn_7FC5143C(CraftHealth* weapons) { return FalconWeaponsEnable(Whole(weapons)); }
bool fn_7FC51444(CraftHealth* weapons) { return FalconWeaponsDisable(Whole(weapons)); }
void fn_7FC5144C(CraftHealth* weapons, f32 dt) { FalconWeaponsUpdate(Whole(weapons), dt); }
void fn_7FC51454(CraftHealth* weapons, u32 slot, u8 link) { FalconWeaponsReset(Whole(weapons), slot, link); }
void fn_7FC5145C(CraftHealth* weapons) { FalconWeaponsLock(Whole(weapons)); }
void fn_7FC51464(CraftHealth* weapons) { FalconWeaponsUnlock(Whole(weapons)); }
s32 fn_7FC5146C(CraftHealth* weapons) { return FalconGetSlot(Whole(weapons)); }
void fn_7FC51474(CraftHealth* weapons, u32 slot) { FalconSetSlot(Whole(weapons), slot); }
s32 fn_7FC5147C(CraftHealth* weapons) { return FalconGetAmmo(Whole(weapons)); }
void fn_7FC51484(CraftHealth* weapons, s32 count) { FalconSetAmmo(Whole(weapons), count); }
void fn_7FC5148C(CraftHealth* weapons, s32 count) { FalconFillAmmo(Whole(weapons), count); }
void fn_7FC51494(CraftHealth* weapons) { FalconWeaponsClose(Whole(weapons)); }
void fn_7FC5149C(CraftHealth* weapons, u32 slot, u8 link) { FalconWeaponsInit(Whole(weapons), slot, link); }

void fn_7FC514A4(CraftGlow* glow) { fn_7FC3DAAC(glow); }
