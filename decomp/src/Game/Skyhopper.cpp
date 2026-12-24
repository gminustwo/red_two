#include "Game/Skyhopper.hpp"

#include "Engine/ModelPackage.hpp"
#include "Engine/Placement.hpp"
#include "Engine/Vec.hpp"
#include "Game/CraftCamera.hpp"
#include "Game/CraftNumbers.hpp"
#include "Game/CraftParts.hpp"
#include "Game/ObjectRegistry.hpp"
#include "System/Heap.hpp"
#include "System/Str.hpp"
#include "Game/Stats.hpp"

// The tables of virtual functions, and the type information behind the dynamic_cast.
extern const u32 lbl_7FDC4278[];    // the craft's, with the weapons' part inside
extern const u32 lbl_7FDC47E4[];    // the data's
extern const u32 lbl_800935D0[2];   // PLAYERcraft
extern const u32 lbl_800935D8[2];   // PLAYERcraftSkyhopper

const Vec3 kSkyhopperEyes = {1.46f, 0.6f, -0.91f};     // where the pilot's are, for a cockpit without a model

CraftEngine kSkyhopperEngines[] = {
    {0, 0x05, 0.25f, {0}, true}, {0, 0x06, 0.25f, {0}, true}, {0, 0x07, 1.0f, {0}, true},
    {0, 0x0F, 1.5f, {0}, true}, {0, 0x10, 1.5f, {0}, true}, {0, 0x11, 0.5f, {0}, true},
    {0, 0x12, 0.5f, {0}, true}, {0, 0x13, 0.3f, {0}, true}, {0, 0x14, 0.3f, {0}, true},
    {0, 0x15, 0.3f, {0}, true}, {0, 0x16, 0.3f, {0}, true}, {0, 0x17, 0.3f, {0}, true},
    {0, 0x18, 0.3f, {0}, true}, {0, 0x19, 0.3f, {0}, true}, {0, 0x1A, 0.3f, {0}, true},
    {0, 0x1B, 0.3f, {0}, true}, {0, kNoBone, 0.0f, {0}, true},
};

const f32 kBoostWait = 15.0f;
const f32 kBoostTime = 4.0f;

SkyhopperData::SkyhopperData() {
#ifndef __MWERKS__          // that one does it by itself
    SetTable(this, 0, lbl_7FDC47E4);
#endif
    SkyhopperLoadData(this);
}

// The compiler's form of a destructor: kind says whether to free the memory as well.
SkyhopperData* fn_7FC5AB3C(SkyhopperData* data, s16 kind) {
    if (data) {
        SetTable(data, 0, lbl_7FDC47E4);
        fn_7FC2F1AC(data, 0);
        if (kind > 0) MemDelete(data);
    }
    return data;
}

static inline f32 Third(f32 x) { return x / 3.0f; }

void SkyhopperLoadData(SkyhopperData* data) {
    SetMinSpeed(data, SpeedOf(data, 67.5f));
    SetBoostSpeed(data, SpeedOf(data, 90.0f));
    SetMaxSpeed(data, SpeedOf(data, 180.0f));
    SetX018(data, Third(data->GetMaxSpeed()));
    SetX01c(data, Third(GetX018(data)));
    SetX024(data, Third(-data->GetMaxSpeed()));
    SetX028(data, GetX024(data) / 8.0f);
    SetX020(data, -GetX024(data));
    data->x02c_ = 40.0f;
    data->x034_ = 30.0f;
    data->x038_ = -360.0f;
    data->x03c_ = 360.0f;
    data->x044_ = 30.0f;
    data->x048_ = -50.0f;
    data->x04c_ = 50.0f;
    data->x05c_ = 1.6f;
    data->x060_ = 1.75f;
    data->x0fc_ = 0;
    data->x0f4_ = 96.0f;
    StrCopyN(data->mName, "skyhopper", sizeof(data->mName));
    data->mName[sizeof(data->mName) - 1] = 0;
    data->x1cc_ = 1;
    data->x1d4_ = 50.0f;
    data->x1d8_ = -25.0f;
    data->x1dc_ = 15.0f;
    data->x1e0_ = -35.0f;
    data->x1e4_ = 35.0f;
    data->x1e8_ = 100.0f;
    data->x1ec_ = 100.0f;
    fn_7FC684C0(data, kCraftSkyhopper);
}

void fn_7FC5ACFC(Cockpit* cockpit) {
    if (cockpit) cockpit->Delete(1);
}

SkyhopperCockpit* fn_7FC5AD34(SkyhopperCockpit* cockpit, s16 kind) {
    if (cockpit) {
        SetTable(cockpit, 0x80, lbl_7FDC4720);
        cockpit->Close();
        fn_7FC2E090(cockpit, 0);
        if (kind > 0) WObjectFree(cockpit);
    }
    return cockpit;
}

bool SkyhopperCockpitInit(SkyhopperCockpit* cockpit) {
    fn_7FC2E0F4(cockpit);
    return true;
}

void SkyhopperCockpitReset(SkyhopperCockpit* cockpit) {
    fn_7FC2E27C(cockpit);
    if (cockpit->mModel) {
        Placement origin;
        Vec3 eyes;
        PlacementReset(&origin);
        ModelBonePos(&eyes, cockpit->mModel, &origin, 1);
        VecScale(&cockpit->x104_, &eyes, 1.0f);
    } else {
        VecScale(&cockpit->x104_, &kSkyhopperEyes, 1.0f);
    }
}

void SkyhopperCockpitSetCraft(SkyhopperCockpit* cockpit, Craft* craft) {
    cockpit->mCraft = static_cast<Skyhopper*>(fn_8004DDF8(craft, 0x80, lbl_800935D8, lbl_800935D0, 0));
}

Skyhopper* fn_7FC5AEB8(Skyhopper* craft, s16 kind) {
    if (craft) {
        SetCraftTables(craft, lbl_7FDC4278);
        craft->Shutdown();
        if (&craft->mLasers) LasersDelete(&craft->mLasers, 0);
        CraftDtor(craft, 0);
        if (kind > 0) WObjectFree(craft);
    }
    return craft;
}

extern const u32 lbl_7FDC48E8[], lbl_7FDC4954[];        // the effects'
extern const u32 lbl_7FDC49DC[];                        // the missiles'

// The constructor of the missiles. whole: not as a base of something larger.
SkyhopperMissiles* fn_7FC5B034(SkyhopperMissiles* missiles, s16 whole);

// A skyhopper as its constructor sees it. The craft comes first as a member: as a base class with virtual functions it would
// make this compiler set the tables by itself, and only after the parts.
struct NewSkyhopper {
    Craft mCraft;
    CraftGlow mGlow;
    CraftPlasma mPlasma;
    SkyhopperLasers mLasers;
    u8 mMissiles[sizeof(SkyhopperMissiles)];
    f32 mBoost;
    f32 mBoostPart;

    // The base classes of the parts set their tables first.
    NewSkyhopper() {
        SetCraftTables(&mCraft, lbl_7FDC4278);
        mGlow.mTable = lbl_7FDBF40C;
        mGlow.mTable = lbl_7FDBF3FC;
        mGlow.x250_ = true;
        mGlow.mTable = lbl_7FDC4954;
        mPlasma.mTable = lbl_7FDBF3C0;
        mPlasma.mTable = lbl_7FDBF3B0;
        mPlasma.mTable = lbl_7FDC48E8;
        SkyhopperLasers* lasers = &mLasers;
        LasersInit(lasers, &mCraft);
        fn_7FC5B034(reinterpret_cast<SkyhopperMissiles*>(mMissiles), 1);
        mCraft.mClass = kCraftSkyhopper;
    }

    static void* operator new(unsigned long size)              // only declared, as in Craft
#ifdef __MWERKS__
        ;
#else
        { return _ZN7CockpitnwEm(size); }
#endif
};
CHECK_SIZEOF(NewSkyhopper, sizeof(Skyhopper));

Craft* SkyhopperCreate() {
    NewSkyhopper* craft = new NewSkyhopper;
    craft->mCraft.Init();
    return &craft->mCraft;
}

SkyhopperMissiles* fn_7FC5B034(SkyhopperMissiles* missiles, s16 whole) {
    if (whole) {
        missiles->mWeapon = &missiles->mBase;
        SetTable(&missiles->mBase, 0x524, lbl_7FDBE8D4);
    }
    SetTable(missiles, 0xC, lbl_7FDC49DC);
    SetTable(missiles->mWeapon, 0x524, lbl_7FDC49DC + 0x10 / 4);
    *reinterpret_cast<s32*>(reinterpret_cast<u8*>(missiles->mWeapon) + 0x528) =
        reinterpret_cast<u8*>(&missiles->mBase) - reinterpret_cast<u8*>(missiles->mWeapon);
    missiles->mSound = 0xFFFFFFFF;
    missiles->mTurret = false;
    return missiles;
}

void fn_7FC5B08C(Craft* craft) {
    if (craft) craft->Delete(1);
}

void SkyhopperEngineSound(Skyhopper* craft) {
    fn_7FD4F1C0(&craft->mEngine, 0x53, 0x52, InCockpit(), craft->GetData()->GetMinSpeed(), craft->GetData()->GetMaxSpeed());
}

void SkyhopperReset(Skyhopper* craft, u32 what) {
    CraftReset(craft, what);
    if (what & 2) {
        craft->mBoost = kBoostWait;
        craft->mBoostPart = craft->mBoost / kBoostTime;
    }
}

void SkyhopperMakeCockpit(Skyhopper* craft) {
    gObjectPriority = 15;
    SkyhopperCockpit* cockpit = new SkyhopperCockpit;
    cockpit->Init();
    craft->mCockpit = cockpit;
    craft->mCockpit->SetCraft(craft);
}

void SkyhopperSetEngines(Skyhopper* craft) {
    craft->mEngines = kSkyhopperEngines;
    const CraftEngine* engine = craft->mEngines;
    s32 count = 0;
    while (engine->mBone != kNoBone) {
        engine++;
        count++;
    }
    craft->mNumEngines = count;
}

// How much of the wait for the next boost is over.
f32 SkyhopperBoostReady(Skyhopper* craft) {
    f32 part = craft->mBoost / kBoostWait;
    if (part < 0.0f) part = 0.0f;
    if (part > 1.0f) part = 1.0f;
    return part;
}

void SkyhopperBoost(Skyhopper* craft) {
    f32* boosted = &gStats.x3c_;
    *boosted = 0.0f;
    if (craft->GetBoost() >= kBoostWait && craft->x19c_()) {
        craft->mBoost = 0.0f;
        craft->mBoostPart = 0.0f;
        if (!InCockpit())
            fn_7FD512F8(0x5E, &craft->mPlace, 0);
        else
            fn_7FD5123C(0x5F, 0x40);
        CraftRumble(craft, 8);
        *boosted = 1.0f;
    }
}

static inline f32 Lerp(f32 a, f32 b, f32 t) { return a + t * (b - a); }

// The boost: faster at once, and back over its last seconds.
void SkyhopperUpdate(Skyhopper* craft) {
    craft->x484_ = 1.0f;
    craft->mBoostPart = craft->mBoost / kBoostTime;
    if (craft->mBoostPart > 1.0f) {
        if (craft->mBoostPart < 1.5f)
            craft->x484_ = 1.0f + 0.8f * (1.0f - (craft->mBoostPart - 1.0f) / 0.5f);
        else
            craft->x484_ = 1.0f;
        craft->x6dc_ = craft->GetData()->X05c();
    } else {
        craft->x484_ = craft->mBoostPart < 0.5f ? 1.0f + Lerp(0.0f, 0.8f, craft->mBoostPart / 0.5f) : 1.8f;
        craft->x6dc_ = 0.8f * craft->GetData()->X05c();
    }
    craft->mBoost += gObjectDelta;
}

f32 fn_7FC5B41C(Skyhopper* craft) {
    return 1.0f + (craft->GetSpeed() - craft->GetData()->GetMinSpeed()) / (craft->GetData()->GetMaxSpeed() - craft->GetData()->GetMinSpeed()) / craft->x484_;
}

static inline void SetVec(Vec3* v, f32 x, f32 y, f32 z) {
    v->x = x;
    v->y = y;
    v->z = z;
}

void SkyhopperView1(Skyhopper* craft, ViewOffset* out) {
    SetVec(&out->mTarget, 0.0f, 0.0f, 0.0f);
    SetVec(&out->mPos, 0.0f, 2.6f, -18.0f);
    out->x1c_ = 270.0f;
    out->x30_ = craft->x30c_();
    out->mKind = 0x27;
}

void SkyhopperView2(Skyhopper* craft, ViewOffset* out) {
    SetVec(&out->mTarget, 0.0f, 3.0f, 30.0f);
    SetVec(&out->mPos, 0.0f, 4.2f, -25.0f);
    out->x1c_ = 216.0f;
    out->x30_ = craft->x30c_();
    out->mKind = 0x27;
}

void SkyhopperView3(Skyhopper* craft, ViewOffset* out) {
    SetVec(&out->mTarget, 0.0f, Scaled(1.0546875f), Scaled(67.5f));
    SetVec(&out->mPos, 0.0f, 4.0f, -100.0f);
    out->x1c_ = 208.0f;
    out->x30_ = craft->x30c_();
    out->mKind = 0x27;
}

void SkyhopperView4(Skyhopper* craft, ViewOffset* out) {
    SetVec(&out->mTarget, 0.0f, Scaled(-1.0546875f), 0.0f);
    SetVec(&out->mPos, 0.0f, 20.0f, -11.0f);
    out->x1c_ = 216.0f;
    out->x30_ = craft->x30c_();
    out->mKind = 0x27;
}

static inline bool IsFlying(const Craft* craft) {
    if (craft->mState != kCraftFlying) return false;
    return true;
}

// Whether the C stick may change the view: not through the sight of the turret.
bool fn_7FC5B620(Skyhopper* craft) {
    if (IsFlying(craft)) {
        if (GetCraftCamera()->IsMode(0xD)) return false;
        return true;
    }
    return false;
}

// The table of the weapons' part leads here: the compiler's steps from that part to the whole craft. The functions
// themselves are in Game/SkyhopperWeapons.cpp.
static inline Skyhopper* Whole(CraftHealth* weapons) {
    return reinterpret_cast<Skyhopper*>(reinterpret_cast<u8*>(weapons) - 0xE0);
}

Placement* fn_7FC5B688(CraftHealth* weapons, Placement* out) { return SkyhopperTurretPlace(Whole(weapons), out); }
void fn_7FC5B690(CraftHealth* weapons, f32 time) { SkyhopperHold(Whole(weapons), time); }
void fn_7FC5B698(CraftHealth* weapons, bool fired) { SkyhopperHoldEnd(Whole(weapons), fired); }
void fn_7FC5B6A0(CraftHealth* weapons) { SkyhopperHoldStart(Whole(weapons)); }
bool fn_7FC5B6A8(CraftHealth* weapons) { return SkyhopperIsAiming(Whole(weapons)); }
bool fn_7FC5B6B0(CraftHealth* weapons) { return SkyhopperHasTurret(Whole(weapons)); }
void fn_7FC5B6B8(CraftHealth* weapons, s32 on) { SkyhopperSetTurret(Whole(weapons), on); }
void fn_7FC5B6C0(CraftHealth* weapons) { SkyhopperForgetTargets(Whole(weapons)); }
bool fn_7FC5B6C8(CraftHealth* weapons, u32* targets, u32* count) { return SkyhopperTargets(Whole(weapons), targets, count); }
f32 fn_7FC5B6D0(CraftHealth* weapons) { return SkyhopperIonCharge(Whole(weapons)); }
f32 fn_7FC5B6D8(CraftHealth* weapons) { return SkyhopperLaserCharge(Whole(weapons)); }
void fn_7FC5B6E0(CraftHealth* weapons, u32 r4, void* r5, f32 f1, f32 f2) { SkyhopperDrawMarksAt(Whole(weapons), r4, r5, f1, f2); }
void fn_7FC5B6E8(CraftHealth* weapons, u32 r4) { SkyhopperDrawMarks(Whole(weapons), r4); }
bool fn_7FC5B6F0(CraftHealth* weapons) { return SkyhopperWeaponsEnable(Whole(weapons)); }
bool fn_7FC5B6F8(CraftHealth* weapons) { return SkyhopperWeaponsDisable(Whole(weapons)); }
void fn_7FC5B700(CraftHealth* weapons, f32 dt) { SkyhopperWeaponsUpdate(Whole(weapons), dt); }
void fn_7FC5B708(CraftHealth* weapons, u32 slot, u8 link) { SkyhopperWeaponsReset(Whole(weapons), slot, link); }
void fn_7FC5B710(CraftHealth* weapons) { SkyhopperWeaponsLock(Whole(weapons)); }
void fn_7FC5B718(CraftHealth* weapons) { SkyhopperWeaponsUnlock(Whole(weapons)); }
s32 fn_7FC5B720(CraftHealth* weapons) { return SkyhopperGetSlot(Whole(weapons)); }
void fn_7FC5B728(CraftHealth* weapons, u32 slot) { SkyhopperSetSlot(Whole(weapons), slot); }
s32 fn_7FC5B730(CraftHealth* weapons) { return SkyhopperGetAmmo(Whole(weapons)); }
void fn_7FC5B738(CraftHealth* weapons, s32 count) { SkyhopperSetAmmo(Whole(weapons), count); }
void fn_7FC5B740(CraftHealth* weapons, s32 count) { SkyhopperFillAmmo(Whole(weapons), count); }
void fn_7FC5B748(CraftHealth* weapons) { SkyhopperWeaponsClose(Whole(weapons)); }
void fn_7FC5B750(CraftHealth* weapons, u32 slot, u8 link) { SkyhopperWeaponsInit(Whole(weapons), slot, link); }

void fn_7FC5B758(CraftGlow* glow) { fn_7FC3DAAC(glow); }
