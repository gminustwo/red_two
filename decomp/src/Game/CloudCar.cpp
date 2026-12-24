#include "Game/CloudCar.hpp"

#include "Engine/ModelPackage.hpp"
#include "Engine/Placement.hpp"
#include "Engine/Vec.hpp"
#include "Game/CraftCamera.hpp"
#include "Game/CraftNumbers.hpp"
#include "Game/CraftParts.hpp"
#include "Game/ObjectRegistry.hpp"
#include "System/Heap.hpp"
#include "System/Str.hpp"

// The tables of virtual functions, and the type information behind lbl_80093208 and lbl_80093210.
extern const u32 lbl_7FDC04AC[];    // the craft's, with the weapons' part inside
extern const u32 lbl_7FDC09E8[];    // the data's
extern const u32 lbl_80093208[2];   // PLAYERcraft
extern const u32 lbl_80093210[2];   // PLAYERcraftCloudCar

CraftEngine kCloudCarEngines[] = {
    {0, 0x01, 0.3f, {0}, true}, {0, 0x02, 0.54f, {0}, true}, {0, 0x03, 0.7f, {0}, true},
    {0, 0x04, 0.58f, {0}, true}, {0, 0x05, 0.35f, {0}, true}, {0, 0x06, 0.3f, {0}, true},
    {0, 0x07, 0.54f, {0}, true}, {0, 0x08, 0.7f, {0}, true}, {0, 0x09, 0.58f, {0}, true},
    {0, 0x0A, 0.35f, {0}, true}, {0, 0x0B, 0.4f, {0}, true}, {0, kNoBone, 0.0f, {0}, true},
};

CloudCarData::CloudCarData() {
#ifndef __MWERKS__          // that one does it by itself
    SetTable(this, 0, lbl_7FDC09E8);
#endif
    CloudCarLoadData(this);
}

// The compiler's form of a destructor: kind says whether to free the memory as well.
CloudCarData* fn_7FC4EAE8(CloudCarData* data, s16 kind) {
    if (data) {
        SetTable(data, 0, lbl_7FDC09E8);
        fn_7FC2F1AC(data, 0);
        if (kind > 0) MemDelete(data);
    }
    return data;
}

static inline f32 Third(f32 x) { return x / 3.0f; }

void CloudCarLoadData(CloudCarData* data) {
    SetMinSpeed(data, SpeedOf(data, 67.5f));
    SetBoostSpeed(data, SpeedOf(data, 126.0f));
    SetMaxSpeed(data, SpeedOf(data, 236.25f));
    SetX018(data, data->GetMaxSpeed() / 3.0f);
    SetX01c(data, Third(GetX018(data)));
    SetX024(data, Third(-data->GetMaxSpeed()));
    SetX028(data, GetX024(data) / 8.0f);
    SetX020(data, -GetX024(data));
    data->x02c_ = 44.0f;
    data->x034_ = 30.4f;
    data->x038_ = -360.0f;
    data->x03c_ = 360.0f;
    data->x044_ = 41.0f;
    data->x048_ = -65.0f;
    data->x04c_ = 65.0f;
    data->x05c_ = 1.6f;
    data->x060_ = 1.8f;
    data->x0fc_ = 0;
    StrCopyN(data->mName, "cloudcar", sizeof(data->mName));
    data->mName[sizeof(data->mName) - 1] = 0;
    data->x1cc_ = 1;
    data->x1d4_ = 32.90625f;
    data->x1d8_ = -40.0f;
    data->x1dc_ = 15.0f;
    data->x1e0_ = -110.0f;
    data->x1e4_ = 110.0f;
    data->x1e8_ = 100.0f;
    data->x1ec_ = 100.0f;
    data->x050_ = 1.5f;
    data->x054_ = 1.5f;
    fn_7FC684C0(data, kCraftCloudCar);
}

void fn_7FC4ECB0(Cockpit* cockpit) {
    if (cockpit) cockpit->Delete(1);
}

CloudCarCockpit* fn_7FC4ECE8(CloudCarCockpit* cockpit, s16 kind) {
    if (cockpit) {
        SetTable(cockpit, 0x80, lbl_7FDC0924);
        cockpit->Close();
        fn_7FC2E090(cockpit, 0);
        if (kind > 0) WObjectFree(cockpit);
    }
    return cockpit;
}

bool CloudCarCockpitInit(CloudCarCockpit* cockpit) {
    fn_7FC2E0F4(cockpit);
    return true;
}

extern const Vec3 lbl_7FDC0230;     // 1.46, 0.6, -0.91: where the pilot's eyes are

void CloudCarCockpitReset(CloudCarCockpit* cockpit) {
    const u32 bone = 0;         // the other classes have one where the eyes are
    fn_7FC2E27C(cockpit);
    if (bone) {
        Placement origin;
        Vec3 eyes;
        PlacementReset(&origin);
        ModelBonePos(&eyes, cockpit->mModel, &origin, bone);
        VecScale(&cockpit->x104_, &eyes, 1.0f);
    } else {
        VecScale(&cockpit->x104_, &lbl_7FDC0230, 1.0f);
    }
}

void CloudCarCockpitSetCraft(CloudCarCockpit* cockpit, Craft* craft) {
    cockpit->mCraft = static_cast<CloudCar*>(fn_8004DDF8(craft, 0x80, lbl_80093210, lbl_80093208, 0));
}

CloudCar* fn_7FC4EE1C(CloudCar* craft, s16 kind) {
    if (craft) {
        SetCraftTables(craft, lbl_7FDC04AC);
        craft->Shutdown();
        if (&craft->mLasers) LasersDelete(&craft->mLasers, 0);
        CraftDtor(craft, 0);
        if (kind > 0) WObjectFree(craft);
    }
    return craft;
}

extern const u32 lbl_7FDC0AE4[], lbl_7FDC0B50[];        // the effects'
extern const u32 lbl_7FDC0BD4[];                        // the missiles'

// What the missiles' constructors see of them: a table for each class in turn.
struct NewCloudCarMissiles {
    u8 x000_[0x524];
    const u32* mTable;              // +0x524
    s32 mOffset;                    // +0x528
};

// A cloud car as its constructor sees it. The craft comes first as a member: as a base class with virtual functions it would
// make this compiler set the tables by itself.
struct NewCloudCar {
    Craft mCraft;
    CraftGlow mGlow;
    CraftPlasma mPlasma;
    CloudCarLasers mLasers;
    NewCloudCarMissiles* mWeapon;   // +0xA14: from here on they are CloudCarMissiles
    u8 mSide;
    const u32* mTable;
    NewCloudCarMissiles mMissiles;

    // The base classes of the parts set their tables first.
    NewCloudCar() {
        SetCraftTables(&mCraft, lbl_7FDC04AC);
        mGlow.mTable = lbl_7FDBF40C;
        mGlow.mTable = lbl_7FDBF3FC;
        mGlow.x250_ = true;
        mGlow.mTable = lbl_7FDC0B50;
        mPlasma.mTable = lbl_7FDBF3C0;
        mPlasma.mTable = lbl_7FDBF3B0;
        mPlasma.mTable = lbl_7FDC0AE4;
        CloudCarLasers* lasers = &mLasers;
        LasersInit(lasers, &mCraft);
        mWeapon = &mMissiles;
        mMissiles.mTable = lbl_7FDBE8D4;
        mTable = lbl_7FDC0BD4;
        mWeapon->mTable = lbl_7FDC0BD4 + 0xC / 4;
        mWeapon->mOffset = reinterpret_cast<u8*>(&mMissiles) - reinterpret_cast<u8*>(mWeapon);
        mCraft.mClass = kCraftCloudCar;
    }

    static void* operator new(unsigned long size)              // only declared, as in Craft
#ifdef __MWERKS__
        ;
#else
        { return _ZN7CockpitnwEm(size); }
#endif
};
CHECK_SIZEOF(NewCloudCar, sizeof(CloudCar));

Craft* CloudCarCreate() {
    NewCloudCar* craft = new NewCloudCar;
    craft->mCraft.Init();
    return &craft->mCraft;
}

void fn_7FC4EFC4(Craft* craft) {
    if (craft) craft->Delete(1);
}

void CloudCarEngineSound(CloudCar* craft) {
    fn_7FD4F1C0(&craft->mEngine, 0x25, 0x24, InCockpit(), craft->GetData()->GetMinSpeed(), craft->GetData()->GetMaxSpeed());
}

void CloudCarReset(CloudCar* craft, u32 what) { CraftReset(craft, what); }

void CloudCarMakeCockpit(CloudCar* craft) {
    gObjectPriority = 15;
    CloudCarCockpit* cockpit = new CloudCarCockpit;
    cockpit->Init();
    craft->mCockpit = cockpit;
    craft->mCockpit->SetCraft(craft);
}

void CloudCarSetEngines(CloudCar* craft) {
    craft->mEngines = kCloudCarEngines;
    const CraftEngine* engine = craft->mEngines;
    s32 count = 0;
    while (engine->mBone != kNoBone) {
        engine++;
        count++;
    }
    craft->mNumEngines = count;
}

f32 fn_7FC4F148(CloudCar* craft) {
    return 1.0f + (craft->GetSpeed() - craft->GetData()->GetMinSpeed()) / (craft->GetData()->GetMaxSpeed() - craft->GetData()->GetMinSpeed());
}

static inline void SetVec(Vec3* v, f32 x, f32 y, f32 z) {
    v->x = x;
    v->y = y;
    v->z = z;
}

void CloudCarView1(CloudCar* craft, ViewOffset* out) {
    SetVec(&out->mTarget, 0.0f, 0.0f, 0.0f);
    SetVec(&out->mPos, 0.0f, 1.6f, -2.3f);
    out->x1c_ = 270.0f;
    out->x30_ = craft->x30c_();
    out->mKind = 0x27;
}

void CloudCarView2(CloudCar* craft, ViewOffset* out) {
    SetVec(&out->mTarget, 0.0f, 1.6f, 30.0f);
    SetVec(&out->mPos, 0.0f, 4.2f, -10.0f);
    out->x1c_ = 216.0f;
    out->x30_ = craft->x30c_();
    out->mKind = 0x27;
}

void CloudCarView3(CloudCar* craft, ViewOffset* out) {
    SetVec(&out->mTarget, 0.0f, Scaled(1.0546875f), Scaled(67.5f));
    SetVec(&out->mPos, 0.0f, 4.0f, Scaled(-50.625f));
    out->x1c_ = 208.0f;
    out->x30_ = craft->x30c_();
    out->mKind = 0x27;
}

// The table of the weapons' part leads here: the compiler's steps from that part to the whole craft. The functions
// themselves are in Game/CloudCarWeapons.cpp.
static inline CloudCar* Whole(CraftHealth* weapons) {
    return reinterpret_cast<CloudCar*>(reinterpret_cast<u8*>(weapons) - 0xE0);
}

void fn_7FC4F2D0(CraftHealth* weapons) { CloudCarForgetTargets(Whole(weapons)); }
bool fn_7FC4F2D8(CraftHealth* weapons, u32* targets, u32* count) { return CloudCarTargets(Whole(weapons), targets, count); }
f32 fn_7FC4F2E0(CraftHealth* weapons) { return CloudCarLaserCharge(Whole(weapons)); }
void fn_7FC4F2E8(CraftHealth* weapons, u32 pass) { CloudCarWeaponsDraw(Whole(weapons), pass); }
bool fn_7FC4F2F0(CraftHealth* weapons) { return CloudCarWeaponsEnable(Whole(weapons)); }
bool fn_7FC4F2F8(CraftHealth* weapons) { return CloudCarWeaponsDisable(Whole(weapons)); }
void fn_7FC4F300(CraftHealth* weapons, f32 dt) { CloudCarWeaponsUpdate(Whole(weapons), dt); }
void fn_7FC4F308(CraftHealth* weapons, u32 slot, u8 link) { CloudCarWeaponsReset(Whole(weapons), slot, link); }
void fn_7FC4F310(CraftHealth* weapons) { CloudCarWeaponsLock(Whole(weapons)); }
void fn_7FC4F318(CraftHealth* weapons) { CloudCarWeaponsUnlock(Whole(weapons)); }
s32 fn_7FC4F320(CraftHealth* weapons) { return CloudCarMissileSlot(Whole(weapons)); }
void fn_7FC4F328(CraftHealth* weapons, u32 slot) { CloudCarSetMissileSlot(Whole(weapons), slot); }
void fn_7FC4F330(CraftHealth* weapons) { CloudCarWeaponsDrop(Whole(weapons)); }
void fn_7FC4F338(CraftHealth* weapons, u32 slot, u8 link) { CloudCarWeaponsLoad(Whole(weapons), slot, link); }

void fn_7FC4F340(CraftGlow* glow) { fn_7FC3DAAC(glow); }
