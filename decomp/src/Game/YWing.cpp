#include "Game/YWing.hpp"

#include "Engine/ModelPackage.hpp"
#include "Engine/Placement.hpp"
#include "Engine/Vec.hpp"
#include "Game/CraftCamera.hpp"
#include "Game/CraftNumbers.hpp"
#include "Game/ObjectRegistry.hpp"
#include "System/Heap.hpp"
#include "System/Str.hpp"

// The tables of virtual functions, and the type information behind the dynamic_cast.
extern const u32 lbl_7FDC80F8[];    // the craft's, with the weapons' part inside
extern const u32 lbl_7FDC8658[];    // the data's
extern const u32 lbl_80093958[2];   // PLAYERcraft
extern const u32 lbl_80093960[2];   // PLAYERcraftYWing

const Vec3 kYWingEyes = {1.46f, 0.6f, -0.91f};      // where the pilot's are, for a cockpit without a model

const CraftEngine kYWingEngines[] = {
    {0, 0x0E, 0.26f, {0}, true}, {0, 0x0F, 0.26f, {0}, true}, {0, 0x10, 0.3f, {0}, true},  {0, 0x11, 0.3f, {0}, true},
    {0, 0x12, 0.8f, {0}, true},  {0, 0x13, 0.4f, {0}, true},  {0, 0x14, 0.96f, {0}, true}, {0, 0x15, 0.4f, {0}, true},
    {0, 0x16, 1.1f, {0}, true},  {0, 0x17, 0.85f, {0}, true}, {0, 0x18, 0.35f, {0}, true}, {0, 0x19, 0.35f, {0}, true},
    {0, 0x1A, 1.0f, {0}, true},  {0, 0x1B, 1.0f, {0}, true},  {0, 0x1C, 1.0f, {0}, true},  {0, 0x1D, 1.0f, {0}, true},
    {0, 0x1E, 1.0f, {0}, true},  {0, 0x1F, 1.0f, {0}, true},  {0, kNoBone, 0.0f, {0}, true},
};

YWingData::YWingData() {
#ifndef __MWERKS__          // that one does it by itself
    SetTable(this, 0, lbl_7FDC8658);
#endif
    YWingLoadData(this);
}

// The compiler's form of a destructor: kind says whether to free the memory as well.
YWingData* fn_7FC6622C(YWingData* data, s16 kind) {
    if (data) {
        SetTable(data, 0, lbl_7FDC8658);
        fn_7FC2F1AC(data, 0);
        if (kind > 0) MemDelete(data);
    }
    return data;
}

static inline f32 Third(f32 x) { return x / 3.0f; }

void YWingLoadData(YWingData* data) {
    SetMinSpeed(data, SpeedOf(data, 67.5f));
    SetBoostSpeed(data, SpeedOf(data, 90.0f));
    SetMaxSpeed(data, SpeedOf(data, 140.625f));
    SetX018(data, Third(data->GetMaxSpeed()));
    SetX01c(data, Third(GetX018(data)));
    SetX024(data, 1.5f * -Third(data->GetMaxSpeed()));
    SetX028(data, GetX024(data) / 8.0f);
    SetX020(data, -GetX024(data));
    data->x02c_ = 48.0f;
    data->x034_ = 28.0f;
    data->x038_ = -360.0f;
    data->x03c_ = 360.0f;
    data->x044_ = 32.0f;
    data->x048_ = -60.0f;
    data->x04c_ = 60.0f;
    data->x05c_ = 1.3f;
    data->x060_ = 2.0f;
    data->x0fc_ = 1;
    data->x0f4_ = 1.2f * 350.0f;
    StrCopyN(data->mName, "ywing", sizeof(data->mName));
    data->mName[sizeof(data->mName) - 1] = 0;
    data->x1cc_ = 1;
    data->x1d4_ = 50.0f;
    data->x1d8_ = -40.0f;
    data->x1dc_ = 15.0f;
    data->x1e0_ = -80.0f;
    data->x1e4_ = 80.0f;
    data->x1e8_ = 100.0f;
    data->x1ec_ = 100.0f;
    data->x050_ = 1.5f;
    data->x054_ = 1.5f;
    fn_7FC684C0(data, kCraftYWing);
}

void fn_7FC66400(Cockpit* cockpit) {
    if (cockpit) cockpit->Delete(1);
}

YWingCockpit* fn_7FC66438(YWingCockpit* cockpit, s16 kind) {
    if (cockpit) {
        SetTable(cockpit, 0x80, lbl_7FDC8598);
        cockpit->Close();
        fn_7FC2E090(cockpit, 0);
        if (kind > 0) WObjectFree(cockpit);
    }
    return cockpit;
}

bool YWingCockpitInit(YWingCockpit* cockpit) {
    fn_7FC2E0F4(cockpit);
    return true;
}

void YWingCockpitReset(YWingCockpit* cockpit) {
    fn_7FC2E27C(cockpit);
    if (cockpit->mModel) {
        Placement origin;
        Vec3 eyes;
        PlacementReset(&origin);
        ModelBonePos(&eyes, cockpit->mModel, &origin, 0x1A);
        VecScale(&cockpit->x104_, &eyes, 1.0f);
    } else {
        VecScale(&cockpit->x104_, &kYWingEyes, 1.0f);
    }
}

void YWingCockpitSetCraft(YWingCockpit* cockpit, Craft* craft) {
    cockpit->mCraft = static_cast<YWing*>(fn_8004DDF8(craft, 0x80, lbl_80093960, lbl_80093958, 0));
}

YWing* fn_7FC665BC(YWing* craft, s16 kind) {
    if (craft) {
        SetCraftTables(craft, lbl_7FDC80F8);
        craft->Shutdown();
        if (&craft->mLasers) LasersDelete(&craft->mLasers, 0);
        CraftDtor(craft, 0);
        if (kind > 0) WObjectFree(craft);
    }
    return craft;
}

extern const u32 lbl_7FDC8754[], lbl_7FDC87BC[];        // the effects'
extern const u32 lbl_7FDC8858[];                        // the missiles'

// A Y-wing as its constructor sees it. The craft comes first as a member: as a base class with virtual functions it would
// make this compiler set the tables by itself.
struct NewYWing {
    Craft mCraft;
    CraftGlow mGlow;
    CraftPlasma mPlasma;
    YWingLasers mLasers;            // +0x9F0
    NewMissiles mMissiles;          // +0xA14
    u32 mChargeSound;               // +0xF40

    // The base classes of the parts set their tables first.
    NewYWing() {
        SetCraftTables(&mCraft, lbl_7FDC80F8);
        mGlow.mTable = lbl_7FDBF40C;
        mGlow.mTable = lbl_7FDBF3FC;
        mGlow.x250_ = true;
        mGlow.mTable = lbl_7FDC87BC;
        mPlasma.mTable = lbl_7FDBF3C0;
        mPlasma.mTable = lbl_7FDBF3B0;
        mPlasma.mTable = lbl_7FDC8754;
        YWingLasers* lasers = &mLasers;
        LasersInit(lasers, &mCraft);
        mMissiles.mTable = lbl_7FDBE8D4;
        mMissiles.mTable = lbl_7FDC8858;
        mChargeSound = 0xFFFFFFFF;
        mCraft.mClass = kCraftYWing;
    }

    static void* operator new(unsigned long size)              // only declared, as in Craft
#ifdef __MWERKS__
        ;
#else
        { return _ZN7CockpitnwEm(size); }
#endif
};
CHECK_SIZEOF(NewYWing, sizeof(YWing));

Craft* YWingCreate() {
    NewYWing* craft = new NewYWing;
    craft->mCraft.Init();
    return &craft->mCraft;
}

void fn_7FC6674C(Craft* craft) {
    if (craft) craft->Delete(1);
}

void YWingStartSound(YWing* craft) {
    fn_7FD4F1C0(&craft->mEngine, 0x35, 0x34, InCockpit(), craft->GetData()->GetMinSpeed(), craft->GetData()->GetMaxSpeed());
}

void YWingReset(YWing* craft, u32 what) { CraftReset(craft, what); }

void YWingMakeCockpit(YWing* craft) {
    gObjectPriority = 15;
    YWingCockpit* cockpit = new YWingCockpit;
    cockpit->Init();
    craft->mCockpit = cockpit;
    craft->mCockpit->SetCraft(craft);
}

void YWingSetEngines(YWing* craft) {
    craft->mEngines = kYWingEngines;
    const CraftEngine* engine = craft->mEngines;
    s32 count = 0;
    while (engine->mBone != kNoBone) {
        engine++;
        count++;
    }
    craft->mNumEngines = count;
}

void fn_7FC668D0(YWing*) {}

f32 fn_7FC668D4(YWing* craft) { return craft->x484_; }

static inline void SetVec(Vec3* v, f32 x, f32 y, f32 z) {
    v->x = x;
    v->y = y;
    v->z = z;
}

void YWingView1(YWing* craft, ViewOffset* out) {
    SetVec(&out->mTarget, 0.0f, 0.0f, 0.0f);
    SetVec(&out->mPos, 0.0f, 2.6f, -8.3f);
    out->x1c_ = 340.0f;
    out->x30_ = craft->x30c_();
    out->mKind = 0x27;
}

void YWingView2(YWing* craft, ViewOffset* out) {
    SetVec(&out->mTarget, 0.0f, 1.6f, 30.0f);
    SetVec(&out->mPos, 0.0f, 4.2f, -5.0f);
    out->x1c_ = 216.0f;
    out->x30_ = craft->x30c_();
    out->mKind = 0x27;
}

void YWingView3(YWing* craft, ViewOffset* out) {
    SetVec(&out->mTarget, 0.0f, Scaled(1.0546875f), Scaled(67.5f));
    SetVec(&out->mPos, 0.0f, 4.0f, Scaled(-50.625f));
    out->x1c_ = 208.0f;
    out->x30_ = craft->x30c_();
    out->mKind = 0x27;
}

void YWingView4(YWing* craft, ViewOffset* out) {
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

// Whether the C stick may change the view: not through the sight of the bombs.
bool fn_7FC66AB0(YWing* craft) {
    if (IsFlying(craft)) {
        if (GetCraftCamera()->IsMode(0xD)) return false;
        return true;
    }
    return false;
}

bool fn_7FC66B18(YWing*) { return false; }

// The table of the weapons' part leads here: the compiler's steps from that part to the whole craft. The functions
// themselves are in Game/YWingWeapons.cpp.
static inline YWing* Whole(CraftHealth* weapons) {
    return reinterpret_cast<YWing*>(reinterpret_cast<u8*>(weapons) - 0xE0);
}

Placement* fn_7FC66B20(CraftHealth* weapons, Placement* out) { return YWingBombPlace(Whole(weapons), out); }
void fn_7FC66B28(CraftHealth* weapons, f32 time) { YWingHold(Whole(weapons), time); }
void fn_7FC66B30(CraftHealth* weapons, bool fired) { YWingHoldEnd(Whole(weapons), fired); }
void fn_7FC66B38(CraftHealth* weapons) { YWingHoldStart(Whole(weapons)); }
bool fn_7FC66B40(CraftHealth* weapons) { return YWingIsAiming(Whole(weapons)); }
bool fn_7FC66B48(CraftHealth* weapons) { return YWingHasBombs(Whole(weapons)); }
void fn_7FC66B50(CraftHealth* weapons) { YWingForgetTargets(Whole(weapons)); }
bool fn_7FC66B58(CraftHealth* weapons, u32* targets, u32* count) { return YWingTargets(Whole(weapons), targets, count); }
f32 fn_7FC66B60(CraftHealth* weapons) { return YWingIonCharge(Whole(weapons)); }
f32 fn_7FC66B68(CraftHealth* weapons) { return YWingLaserCharge(Whole(weapons)); }
void fn_7FC66B70(CraftHealth* weapons, u32 pass, void* r5, f32 f1, f32 f2) {
    YWingWeaponsDrawAt(Whole(weapons), pass, r5, f1, f2);
}
void fn_7FC66B78(CraftHealth* weapons, u32 pass) { YWingWeaponsDraw(Whole(weapons), pass); }
bool fn_7FC66B80(CraftHealth* weapons) { return YWingWeaponsEnable(Whole(weapons)); }
bool fn_7FC66B88(CraftHealth* weapons) { return YWingWeaponsDisable(Whole(weapons)); }
void fn_7FC66B90(CraftHealth* weapons, f32 dt) { YWingWeaponsUpdate(Whole(weapons), dt); }
void fn_7FC66B98(CraftHealth* weapons, u32 slot, u8 link) { YWingWeaponsReset(Whole(weapons), slot, link); }
void fn_7FC66BA0(CraftHealth* weapons) { YWingWeaponsLock(Whole(weapons)); }
void fn_7FC66BA8(CraftHealth* weapons) { YWingWeaponsUnlock(Whole(weapons)); }
s32 fn_7FC66BB0(CraftHealth* weapons) { return YWingMissileSlot(Whole(weapons)); }
void fn_7FC66BB8(CraftHealth* weapons, u32 slot) { YWingSetMissileSlot(Whole(weapons), slot); }
s32 fn_7FC66BC0(CraftHealth* weapons) { return YWingMissilesLeft(Whole(weapons)); }
void fn_7FC66BC8(CraftHealth* weapons, s32 count) { YWingSetMissilesLeft(Whole(weapons), count); }
void fn_7FC66BD0(CraftHealth* weapons, s32 count) { YWingSetMissiles(Whole(weapons), count); }
void fn_7FC66BD8(CraftHealth* weapons) { YWingWeaponsDrop(Whole(weapons)); }
void fn_7FC66BE0(CraftHealth* weapons, u32 slot, u8 link) { YWingWeaponsLoad(Whole(weapons), slot, link); }

void fn_7FC66BE8(CraftGlow* glow) { fn_7FC3DAAC(glow); }
