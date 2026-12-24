#include "Game/Nsf.hpp"

#include "Engine/ModelPackage.hpp"
#include "Engine/Placement.hpp"
#include "Engine/Vec.hpp"
#include "Game/CraftCamera.hpp"
#include "Game/CraftNumbers.hpp"
#include "Game/CraftParts.hpp"
#include "Game/ObjectRegistry.hpp"
#include "System/Heap.hpp"
#include "System/Str.hpp"

// The tables of virtual functions, and the type information behind the dynamic_cast.
extern const u32 lbl_7FDC200C[];    // the craft's, with the weapons' part inside
extern const u32 lbl_7FDC254C[];    // the data's
extern const u32 lbl_800933B4[2];   // PLAYERcraft
extern const u32 lbl_800933BC[2];   // PLAYERcraftNsf

const Vec3 kNsfEyes = {0.0f, 0.4046f, 1.4247999f};  // where the pilot's are

CraftEngine kNsfEngines[] = {
    {0, 0x08, 0.86f, {0}, true}, {0, 0x09, 0.61f, {0}, true}, {0, 0x0A, 0.5f, {0}, true},
    {0, 0x0B, 0.74f, {0}, true}, {0, 0x0C, 0.74f, {0}, true}, {0, 0x0D, 0.62f, {0}, true},
    {0, 0x0E, 0.5f, {0}, true}, {0, 0x0F, 0.5f, {0}, true}, {0, 0x10, 0.43f, {0}, true},
    {0, 0x11, 0.43f, {0}, true}, {0, 0x12, 0.62f, {0}, true}, {0, 0x13, 0.62f, {0}, true},
    {0, 0x14, 0.24f, {0}, true}, {0, 0x15, 0.24f, {0}, true}, {0, kNoBone, 0.0f, {0}, true},
};

NsfData::NsfData() {
#ifndef __MWERKS__          // that one does it by itself
    SetTable(this, 0, lbl_7FDC254C);
#endif
    NsfLoadData(this);
}

// The compiler's form of a destructor: kind says whether to free the memory as well.
NsfData* fn_7FC5486C(NsfData* data, s16 kind) {
    if (data) {
        SetTable(data, 0, lbl_7FDC254C);
        fn_7FC2F1AC(data, 0);
        if (kind > 0) MemDelete(data);
    }
    return data;
}

static inline f32 Third(f32 x) { return x / 3.0f; }

void NsfLoadData(NsfData* data) {
    SetMinSpeed(data, SpeedOf(data, 50.625f));
    SetBoostSpeed(data, SpeedOf(data, 126.0f));
    SetMaxSpeed(data, SpeedOf(data, 252.0f));
    SetX018(data, Third(data->GetMaxSpeed()));
    SetX01c(data, Third(GetX018(data)));
    SetX024(data, Third(-data->GetMaxSpeed()));
    SetX028(data, GetX024(data) / 8.0f);
    SetX020(data, -GetX024(data));
    data->x02c_ = 40.0f;
    data->x034_ = 36.0f;
    data->x038_ = -360.0f;
    data->x03c_ = 360.0f;
    data->x044_ = 40.0f;
    data->x048_ = -60.0f;
    data->x04c_ = 60.0f;
    data->x05c_ = 1.6f;
    data->x060_ = 3.0f;
    data->x0fc_ = 1;
    data->x0f4_ = 180.0f;
    StrCopyN(data->mName, "nsf", sizeof(data->mName));
    data->mName[sizeof(data->mName) - 1] = 0;
    data->x1cc_ = 1;
    data->x1d4_ = 32.90625f;
    data->x1d8_ = -40.0f;
    data->x1dc_ = 8.0f;
    data->x1e0_ = -90.0f;
    data->x1e4_ = 90.0f;
    data->x1e8_ = 100.0f;
    data->x1ec_ = 100.0f;
    data->x050_ = 1.5f;
    data->x054_ = 1.5f;
    fn_7FC684C0(data, kCraftNsf);
}

void fn_7FC54A30(Cockpit* cockpit) {
    if (cockpit) cockpit->Delete(1);
}

NsfCockpit* fn_7FC54A68(NsfCockpit* cockpit, s16 kind) {
    if (cockpit) {
        SetTable(cockpit, 0x80, lbl_7FDC248C);
        cockpit->Close();
        fn_7FC2E090(cockpit, 0);
        if (kind > 0) WObjectFree(cockpit);
    }
    return cockpit;
}

bool NsfCockpitInit(NsfCockpit* cockpit) {
    fn_7FC2E0F4(cockpit);
    return true;
}

void NsfCockpitReset(NsfCockpit* cockpit) {
    const u32 bone = 0;         // the other classes have one where the eyes are
    fn_7FC2E27C(cockpit);
    if (bone) {
        Placement origin;
        Vec3 eyes;
        PlacementReset(&origin);
        ModelBonePos(&eyes, cockpit->mModel, &origin, bone);
        VecScale(&cockpit->x104_, &eyes, 1.0f);
    } else {
        VecScale(&cockpit->x104_, &kNsfEyes, 1.0f);
    }
}

void NsfCockpitSetCraft(NsfCockpit* cockpit, Craft* craft) {
    cockpit->mCraft = static_cast<Nsf*>(fn_8004DDF8(craft, 0x80, lbl_800933BC, lbl_800933B4, 0));
}

Nsf* fn_7FC54B9C(Nsf* craft, s16 kind) {
    if (craft) {
        SetCraftTables(craft, lbl_7FDC200C);
        craft->Shutdown();
        if (&craft->mLasers) LasersDelete(&craft->mLasers, 0);
        CraftDtor(craft, 0);
        if (kind > 0) WObjectFree(craft);
    }
    return craft;
}

extern const u32 lbl_7FDC2648[], lbl_7FDC26B0[];        // the effects'
extern const u32 lbl_7FDC2720[];                        // the missiles'

// A starfighter as its constructor sees it. The craft comes first as a member: as a base class with virtual functions it would
// make this compiler set the tables by itself, and only after the parts.
struct NewNsf {
    Craft mCraft;
    CraftGlow mGlow;
    CraftPlasma mPlasma;
    NsfLasers mLasers;
    NewMissiles mMissiles;

    // The base classes of the parts set their tables first.
    NewNsf() {
        SetCraftTables(&mCraft, lbl_7FDC200C);
        mGlow.mTable = lbl_7FDBF40C;
        mGlow.mTable = lbl_7FDBF3FC;
        mGlow.x250_ = true;
        mGlow.mTable = lbl_7FDC26B0;
        mPlasma.mTable = lbl_7FDBF3C0;
        mPlasma.mTable = lbl_7FDBF3B0;
        mPlasma.mTable = lbl_7FDC2648;
        NsfLasers* lasers = &mLasers;
        LasersInit(lasers, &mCraft);
        mMissiles.mTable = lbl_7FDBE8D4;
        mMissiles.mTable = lbl_7FDC2720;
        mCraft.mClass = kCraftNsf;
    }

    static void* operator new(unsigned long size)              // only declared, as in Craft
#ifdef __MWERKS__
        ;
#else
        { return _ZN7CockpitnwEm(size); }
#endif
};
CHECK_SIZEOF(NewNsf, sizeof(Nsf));

Craft* NsfCreate() {
    NewNsf* craft = new NewNsf;
    craft->mCraft.Init();
    return &craft->mCraft;
}

void fn_7FC54D24(Craft* craft) {
    if (craft) craft->Delete(1);
}

void NsfEngineSound(Nsf* craft) {
    fn_7FD4F1C0(&craft->mEngine, 0x75, 0x74, InCockpit(), craft->GetData()->GetMinSpeed(), craft->GetData()->GetMaxSpeed());
}

void NsfReset(Nsf* craft, u32 what) { CraftReset(craft, what); }

void NsfMakeCockpit(Nsf* craft) {
    gObjectPriority = 15;
    NsfCockpit* cockpit = new NsfCockpit;
    cockpit->Init();
    craft->mCockpit = cockpit;
    craft->mCockpit->SetCraft(craft);
}

void NsfSetEngines(Nsf* craft) {
    craft->mEngines = kNsfEngines;
    const CraftEngine* engine = craft->mEngines;
    s32 count = 0;
    while (engine->mBone != kNoBone) {
        engine++;
        count++;
    }
    craft->mNumEngines = count;
}

f32 fn_7FC54EA8(Nsf* craft) {
    return 1.0f + (craft->GetSpeed() - craft->GetData()->GetMinSpeed()) / (craft->GetData()->GetMaxSpeed() - craft->GetData()->GetMinSpeed());
}

static inline void SetVec(Vec3* v, f32 x, f32 y, f32 z) {
    v->x = x;
    v->y = y;
    v->z = z;
}

void NsfView1(Nsf* craft, ViewOffset* out) {
    SetVec(&out->mTarget, 0.0f, 0.0f, 0.0f);
    SetVec(&out->mPos, 0.0f, 2.6f, -7.3f);
    out->x1c_ = 350.0f;
    out->x30_ = craft->x30c_();
    out->mKind = 0x27;
}

void NsfView2(Nsf* craft, ViewOffset* out) {
    SetVec(&out->mTarget, 0.0f, 1.6f, 30.0f);
    SetVec(&out->mPos, 0.0f, 4.2f, -12.0f);
    out->x1c_ = 280.0f;
    out->x30_ = craft->x30c_();
    out->mKind = 0x27;
}

void NsfView3(Nsf* craft, ViewOffset* out) {
    SetVec(&out->mTarget, 0.0f, Scaled(1.0546875f), Scaled(67.5f));
    SetVec(&out->mPos, 0.0f, 4.0f, Scaled(-50.625f));
    out->x1c_ = 208.0f;
    out->x30_ = craft->x30c_();
    out->mKind = 0x27;
}

// The table of the weapons' part leads here: the compiler's steps from that part to the whole craft. The functions
// themselves are in Game/NsfWeapons.cpp.
static inline Nsf* Whole(CraftHealth* weapons) {
    return reinterpret_cast<Nsf*>(reinterpret_cast<u8*>(weapons) - 0xE0);
}

void fn_7FC55030(CraftHealth* weapons) { NsfForgetTargets(Whole(weapons)); }
bool fn_7FC55038(CraftHealth* weapons, u32* targets, u32* count) { return NsfTargets(Whole(weapons), targets, count); }
f32 fn_7FC55040(CraftHealth* weapons) { return NsfLaserCharge(Whole(weapons)); }
void fn_7FC55048(CraftHealth* weapons, u32 r4) { NsfDrawMarks(Whole(weapons), r4); }
bool fn_7FC55050(CraftHealth* weapons) { return NsfWeaponsEnable(Whole(weapons)); }
bool fn_7FC55058(CraftHealth* weapons) { return NsfWeaponsDisable(Whole(weapons)); }
void fn_7FC55060(CraftHealth* weapons, f32 dt) { NsfWeaponsUpdate(Whole(weapons), dt); }
void fn_7FC55068(CraftHealth* weapons, u32 slot, u8 link) { NsfWeaponsReset(Whole(weapons), slot, link); }
void fn_7FC55070(CraftHealth* weapons) { NsfWeaponsLock(Whole(weapons)); }
void fn_7FC55078(CraftHealth* weapons) { NsfWeaponsUnlock(Whole(weapons)); }
s32 fn_7FC55080(CraftHealth* weapons) { return NsfGetSlot(Whole(weapons)); }
void fn_7FC55088(CraftHealth* weapons, u32 slot) { NsfSetSlot(Whole(weapons), slot); }
s32 fn_7FC55090(CraftHealth* weapons) { return NsfGetAmmo(Whole(weapons)); }
void fn_7FC55098(CraftHealth* weapons, s32 count) { NsfSetAmmo(Whole(weapons), count); }
void fn_7FC550A0(CraftHealth* weapons, s32 count) { NsfFillAmmo(Whole(weapons), count); }
void fn_7FC550A8(CraftHealth* weapons) { NsfWeaponsClose(Whole(weapons)); }
void fn_7FC550B0(CraftHealth* weapons, u32 slot, u8 link) { NsfWeaponsInit(Whole(weapons), slot, link); }
