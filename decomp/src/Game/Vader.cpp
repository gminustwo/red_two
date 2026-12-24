#include "Game/Vader.hpp"

#include "Engine/ModelPackage.hpp"
#include "Engine/Placement.hpp"
#include "Engine/Vec.hpp"
#include "Game/CraftBase.hpp"
#include "Game/CraftNumbers.hpp"
#include "Game/CraftParts.hpp"
#include "Game/Game.hpp"
#include "Game/ObjectRegistry.hpp"
#include "System/Heap.hpp"
#include "System/Str.hpp"

// The tables of virtual functions, and the type information behind the numbers for casts.
extern const u32 lbl_7FDC713C[];    // the data's
extern const u32 lbl_80093828[2];   // PLAYERcraft
extern const u32 lbl_80093830[2];   // PLAYERcraftVader

VaderData::VaderData() {
#ifndef __MWERKS__          // that one does it by itself
    SetTable(this, 0, lbl_7FDC713C);
#endif
    VaderLoadData(this);
}

// The compiler's form of a destructor: kind says whether to free the memory as well.
VaderData* fn_7FC63178(VaderData* data, s16 kind) {
    if (data) {
        SetTable(data, 0, lbl_7FDC713C);
        fn_7FC2F1AC(data, 0);
        if (kind > 0) MemDelete(data);
    }
    return data;
}

static inline f32 Minus(f32 x) { return -x; }
static inline f32 Third(f32 x) { return x / 3.0f; }
static inline f32 Quarter(f32 x) { return x / 4.0f; }

void VaderLoadData(VaderData* data) {
    if (gGame.mMission == kMission16 || gGame.mMission == kMission17)
        data->mSide = kSideEmpire;
    SetMinSpeed(data, SpeedOf(data, 67.5f));
    SetMaxSpeed(data, SpeedOf(data, 168.75f));
    SetBoostSpeed(data, SpeedOf(data, 118.125f));
    SetX018(data, data->GetMaxSpeed());
    SetX01c(data, Third(GetX018(data)));
    SetX024(data, Minus(data->GetMaxSpeed()));
    SetX028(data, Quarter(GetX024(data)));
    SetX020(data, -GetX024(data));
    data->x02c_ = 40.0f;
    data->x034_ = 30.0f;
    data->x038_ = -360.0f;
    data->x03c_ = 360.0f;
    data->x044_ = 30.0f;
    data->x048_ = -60.0f;
    data->x04c_ = 60.0f;
    data->x05c_ = 1.6f;
    data->x060_ = 1.8f;
    data->x0fc_ = 0;
    data->x0f4_ = 180.0f;
    StrCopyN(data->mName, "vader", sizeof(data->mName));
    data->mName[sizeof(data->mName) - 1] = 0;
    data->x1cc_ = 1;
    data->x1d4_ = 50.0f;
    data->x1d8_ = -40.0f;
    data->x1dc_ = 15.0f;
    data->x1e0_ = -110.0f;
    data->x1e4_ = 110.0f;
    data->x1e8_ = 100.0f;
    data->x1ec_ = 100.0f;
    data->x050_ = 1.5f;
    data->x054_ = 1.5f;
    fn_7FC684C0(data, kCraftVader);
}

void fn_7FC6335C(Cockpit* cockpit) {
    if (cockpit) cockpit->Delete(1);
}

VaderCockpit* fn_7FC63394(VaderCockpit* cockpit, s16 kind) {
    if (cockpit) {
        SetTable(cockpit, 0x80, lbl_7FDC707C);
        cockpit->Close();
        fn_7FC2E090(cockpit, 0);
        if (kind > 0) WObjectFree(cockpit);
    }
    return cockpit;
}

bool VaderCockpitInit(VaderCockpit* cockpit) {
    fn_7FC2E0F4(cockpit);
    return true;
}

extern const Vec3 lbl_7FDC6870;     // 1.46, 0.6, -0.91

void VaderCockpitReset(VaderCockpit* cockpit) {
    fn_7FC2E27C(cockpit);
    if (cockpit->mModel) {
        Placement origin;
        Vec3 eyes;
        PlacementReset(&origin);
        ModelBonePos(&eyes, cockpit->mModel, &origin, 3);
        VecScale(&cockpit->x104_, &eyes, 1.0f);
    } else {
        VecScale(&cockpit->x104_, &lbl_7FDC6870, 1.0f);
    }
}

void VaderCockpitSetCraft(VaderCockpit* cockpit, Craft* craft) {
    cockpit->mCraft = static_cast<Vader*>(fn_8004DDF8(craft, 0x80, lbl_80093830, lbl_80093828, 0));
}

Vader* fn_7FC63518(Vader* craft, s16 kind) {
    if (craft) {
        SetCraftTables(craft, lbl_7FDC6BF8);
        craft->Shutdown();
        if (&craft->mLasers) {              // of Vader's craft, then of its kind
            SetTable(craft, 0x870, lbl_7FDC7020);
            if (&craft->mLasers) {
                SetTable(&craft->mLasers, 0xA4, lbl_7FDC66C0);
                LasersDelete(&craft->mLasers, 0);
            }
        }
        CraftDtor(craft, 0);
        if (kind > 0) WObjectFree(craft);
    }
    return craft;
}

// The craft as its constructor sees it. The craft comes first as a member: as a base class with virtual functions it would make
// this compiler set the tables by itself, and only after the parts.
struct NewVader {
    Craft mCraft;
    LoopSound mSound;
    NewTieTypeLasers mLasers;
    NewMissiles mMissiles;

    NewVader() {
        SetCraftTables(&mCraft, lbl_7FDC6BF8);
        mSound.Init();
        NewTieTypeLasers* lasers = &mLasers;
        LasersInit(reinterpret_cast<CraftLasers*>(lasers), &mCraft);
        lasers->mTable = lbl_7FDC66C0;
        lasers->mTable = lbl_7FDC7020;
        mMissiles.mTable = lbl_7FDBE8D4;
        mMissiles.mTable = lbl_7FDC71C0;
        mCraft.mClass = kCraftVader;
    }

    static void* operator new(unsigned long size)              // only declared, as in Craft
#ifdef __MWERKS__
        ;
#else
        { return _ZN7CockpitnwEm(size); }
#endif
};
CHECK_SIZEOF(NewVader, sizeof(Vader));

Craft* VaderCreate() {
    NewVader* craft = new NewVader;
    craft->mCraft.Init();
    return &craft->mCraft;
}

void fn_7FC636C4(Craft* craft) {
    if (craft) craft->Delete(1);
}

static inline bool SeenFromInside() { return lbl_80095DC8->InCockpit(); }

void VaderStartSound(Vader* craft) {
    fn_7FD4F1C0(&craft->mEngine, 0x4D, 0x4C, SeenFromInside(), craft->GetData()->GetMinSpeed(), craft->GetData()->GetMaxSpeed());
    TieSoundStart(&craft->mSound, craft, 0x86);
}

void VaderStopSound(Vader* craft) {
    CraftStopSound(craft);
    fn_7FD4E02C(&craft->mSound);
}

void VaderReset(Vader* craft, u32 what) { CraftReset(craft, what); }

static inline void SetLaserRepeat(CraftInput* input, u32 mask) { input->x0ec_[5] = mask; }

// The lasers don't go on while the button is held.
void VaderResetInput(Vader* craft) {
    CraftResetInput(craft);
    SetLaserRepeat(craft->GetInput(), 0);
}

void VaderMakeCockpit(Vader* craft) {
    gObjectPriority = 15;
    VaderCockpit* cockpit = new VaderCockpit;
    cockpit->Init();
    craft->mCockpit = cockpit;
    craft->mCockpit->SetCraft(craft);
}

extern const CraftEngine lbl_7FDC687C[];

void VaderSetEngines(Vader* craft) {
    craft->mEngines = lbl_7FDC687C;
    const CraftEngine* engine;
    s32 count = 0;
    for (engine = craft->mEngines; engine->mBone != kNoBone; count++) engine++;
    craft->mNumEngines = count;
}

f32 fn_7FC638D0(Vader* craft) { return craft->x484_; }

static inline void SetVec(Vec3* v, f32 x, f32 y, f32 z) {
    v->x = x;
    v->y = y;
    v->z = z;
}

void VaderView1(Vader* craft, ViewOffset* out) {
    SetVec(&out->mTarget, 0.0f, 0.0f, 0.0f);
    SetVec(&out->mPos, 0.0f, 2.6f, -6.3f);
    out->x1c_ = 340.0f;
    out->x30_ = craft->x30c_();
    out->mKind = 0x27;
}

void VaderView2(Vader* craft, ViewOffset* out) {
    SetVec(&out->mTarget, 0.0f, 4.0f, 30.0f);
    SetVec(&out->mPos, 0.0f, 5.16f, -20.0f);
    out->x1c_ = 312.0f;
    out->x30_ = craft->x30c_();
    out->mKind = 0x27;
}

void VaderView3(Vader* craft, ViewOffset* out) {
    SetVec(&out->mTarget, 0.0f, Scaled(1.0546875f), Scaled(67.5f));
    SetVec(&out->mPos, 0.0f, 4.0f, Scaled(-50.625f));
    out->x1c_ = 208.0f;
    out->x30_ = craft->x30c_();
    out->mKind = 0x27;
}

void VaderUpdate(Vader* craft) {
    CraftUpdate(craft);
    TieSoundUpdate(&craft->mSound, craft, &craft->mPlace);
}

extern const TieGunBones lbl_7FDC7150;     // 0x14, 0x15; 4, 5

const s32* VaderGuns(TieTypeLasers*, u8 inside) { return lbl_7FDC7150.mGuns[inside]; }

// The table of the weapons' part leads here: the compiler's steps from that part to the whole craft. The functions
// themselves are in Game/VaderWeapons.cpp.
static inline Vader* Whole(CraftHealth* weapons) {
    return reinterpret_cast<Vader*>(reinterpret_cast<u8*>(weapons) - 0xE0);
}

void fn_7FC63A88(CraftHealth* weapons) { VaderForgetTargets(Whole(weapons)); }
bool fn_7FC63A90(CraftHealth* weapons, u32* targets, u32* count) { return VaderTargets(Whole(weapons), targets, count); }
f32 fn_7FC63A98(CraftHealth* weapons) { return VaderLaserCharge(Whole(weapons)); }
void fn_7FC63AA0(CraftHealth* weapons, u32 r4) { VaderDrawMarks(Whole(weapons), r4); }
bool fn_7FC63AA8(CraftHealth* weapons) { return VaderWeaponsEnable(Whole(weapons)); }
bool fn_7FC63AB0(CraftHealth* weapons) { return VaderWeaponsDisable(Whole(weapons)); }
void fn_7FC63AB8(CraftHealth* weapons, f32 dt) { VaderWeaponsUpdate(Whole(weapons), dt); }
void fn_7FC63AC0(CraftHealth* weapons, u32 slot, u8 link) { VaderWeaponsReset(Whole(weapons), slot, link); }
void fn_7FC63AC8(CraftHealth* weapons) { VaderWeaponsLock(Whole(weapons)); }
void fn_7FC63AD0(CraftHealth* weapons) { VaderWeaponsUnlock(Whole(weapons)); }
s32 fn_7FC63AD8(CraftHealth* weapons) { return VaderGetSlot(Whole(weapons)); }
void fn_7FC63AE0(CraftHealth* weapons, u32 slot) { VaderSetSlot(Whole(weapons), slot); }
s32 fn_7FC63AE8(CraftHealth* weapons) { return VaderGetAmmo(Whole(weapons)); }
void fn_7FC63AF0(CraftHealth* weapons, s32 count) { VaderSetAmmo(Whole(weapons), count); }
void fn_7FC63AF8(CraftHealth* weapons, s32 count) { VaderFillAmmo(Whole(weapons), count); }
void fn_7FC63B00(CraftHealth* weapons) { VaderWeaponsClose(Whole(weapons)); }
void fn_7FC63B08(CraftHealth* weapons, u32 slot, u8 link) { VaderWeaponsInit(Whole(weapons), slot, link); }
