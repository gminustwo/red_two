#include "Game/Tie.hpp"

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
extern const u32 lbl_7FDC67D0[];    // the data's
extern const u32 lbl_80093794[2];   // PLAYERcraft
extern const u32 lbl_8009379C[2];   // PLAYERcraftTie
extern const u32 lbl_800937A4[2];   // PLAYERcraftVader
extern const u32 lbl_800937AC[2];   // PLAYERcraftShuttle

TieData::TieData() {
#ifndef __MWERKS__          // that one does it by itself
    SetTable(this, 0, lbl_7FDC67D0);
#endif
    TieLoadData(this);
}

// The compiler's form of a destructor: kind says whether to free the memory as well.
TieData* fn_7FC61B54(TieData* data, s16 kind) {
    if (data) {
        SetTable(data, 0, lbl_7FDC67D0);
        fn_7FC2F1AC(data, 0);
        if (kind > 0) MemDelete(data);
    }
    return data;
}

static inline f32 Third(f32 x) { return x / 3.0f; }

// It flies for the Empire only where Vader does.
void TieLoadData(TieData* data) {
    if (gGame.mMission == kMission16 || gGame.mMission == kMission17)
        data->mSide = kSideEmpire;
    else
        data->mSide = kSideRebels;
    SetMinSpeed(data, SpeedOf(data, 67.5f));
    SetBoostSpeed(data, SpeedOf(data, 101.25f));
    SetMaxSpeed(data, SpeedOf(data, 135.0f));
    SetX018(data, Third(data->GetMaxSpeed()));
    SetX01c(data, Third(GetX018(data)));
    SetX024(data, Third(-data->GetMaxSpeed()));
    SetX028(data, GetX024(data) / 8.0f);
    SetX020(data, -GetX024(data));
    data->x02c_ = 40.0f;
    data->x034_ = 45.0f;
    data->x038_ = -360.0f;
    data->x03c_ = 360.0f;
    data->x044_ = 35.0f;
    data->x048_ = -65.0f;
    data->x04c_ = 65.0f;
    data->x05c_ = 1.6f;
    data->x060_ = 1.8f;
    data->x0fc_ = 0;
    data->x0f4_ = 84.0f;
    StrCopyN(data->mName, "tie", sizeof(data->mName));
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
    fn_7FC684C0(data, kCraftTie);
}

void fn_7FC61D50(Cockpit* cockpit) {
    if (cockpit) cockpit->Delete(1);
}

TieCockpit* fn_7FC61D88(TieCockpit* cockpit, s16 kind) {
    if (cockpit) {
        SetTable(cockpit, 0x80, lbl_7FDC6710);
        cockpit->Close();
        fn_7FC2E090(cockpit, 0);
        if (kind > 0) WObjectFree(cockpit);
    }
    return cockpit;
}

bool TieCockpitInit(TieCockpit* cockpit) {
    fn_7FC2E0F4(cockpit);
    return true;
}

extern const Vec3 lbl_7FDC5D90;     // 1.46, 0.6, -0.91

void TieCockpitReset(TieCockpit* cockpit) {
    fn_7FC2E27C(cockpit);
    if (cockpit->mModel) {
        Placement origin;
        Vec3 eyes;
        PlacementReset(&origin);
        ModelBonePos(&eyes, cockpit->mModel, &origin, 3);
        VecScale(&cockpit->x104_, &eyes, 1.0f);
    } else {
        VecScale(&cockpit->x104_, &lbl_7FDC5D90, 1.0f);
    }
}

void TieCockpitSetCraft(TieCockpit* cockpit, Craft* craft) {
    cockpit->mCraft = static_cast<Tie*>(fn_8004DDF8(craft, 0x80, lbl_8009379C, lbl_80093794, 0));
}

Tie* fn_7FC61F0C(Tie* craft, s16 kind) {
    if (craft) {
        SetCraftTables(craft, lbl_7FDC629C);
        craft->Shutdown();
        if (&craft->mLasers) {              // of the TIE, then of its kind
            SetTable(craft, 0x870, lbl_7FDC66B4);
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

// A TIE as its constructor sees it. The craft comes first as a member: as a base class with virtual functions it would make
// this compiler set the tables by itself, and only after the parts.
struct NewTie {
    Craft mCraft;
    LoopSound mSound;
    NewTieTypeLasers mLasers;
    NewMissiles mMissiles;

    NewTie() {
        SetCraftTables(&mCraft, lbl_7FDC629C);
        mSound.Init();
        NewTieTypeLasers* lasers = &mLasers;
        LasersInit(reinterpret_cast<CraftLasers*>(lasers), &mCraft);
        lasers->mTable = lbl_7FDC66C0;
        lasers->mTable = lbl_7FDC66B4;
        mMissiles.mTable = lbl_7FDBE8D4;
        mMissiles.mTable = lbl_7FDC6850;
        mCraft.mClass = kCraftTie;
    }

    static void* operator new(unsigned long size)              // only declared, as in Craft
#ifdef __MWERKS__
        ;
#else
        { return _ZN7CockpitnwEm(size); }
#endif
};
CHECK_SIZEOF(NewTie, sizeof(Tie));

Craft* TieCreate() {
    NewTie* craft = new NewTie;
    craft->mCraft.Init();
    return &craft->mCraft;
}

void fn_7FC620B8(Craft* craft) {
    if (craft) craft->Delete(1);
}

static inline bool SeenFromInside() { return lbl_80095DC8->InCockpit(); }

void TieStartSound(Tie* craft) {
    fn_7FD4F1C0(&craft->mEngine, 0x49, 0x48, SeenFromInside(), craft->GetData()->GetMinSpeed(), craft->GetData()->GetMaxSpeed());
    TieSoundStart(&craft->mSound, craft, 0x87);
}

void TieStopSound(Tie* craft) {
    CraftStopSound(craft);
    fn_7FD4E02C(&craft->mSound);
}

void TieReset(Tie* craft, u32 what) { CraftReset(craft, what); }

static inline void SetLaserRepeat(CraftInput* input, u32 mask) { input->x0ec_[5] = mask; }

// The lasers don't go on while the button is held.
void TieResetInput(Tie* craft) {
    CraftResetInput(craft);
    SetLaserRepeat(craft->GetInput(), 0);
}

void TieMakeCockpit(Tie* craft) {
    gObjectPriority = 15;
    TieCockpit* cockpit = new TieCockpit;
    cockpit->Init();
    craft->mCockpit = cockpit;
    craft->mCockpit->SetCraft(craft);
}

extern const CraftEngine lbl_7FDC5D9C[];

void TieSetEngines(Tie* craft) {
    craft->mEngines = lbl_7FDC5D9C;
    const CraftEngine* engine;
    s32 count = 0;
    for (engine = craft->mEngines; engine->mBone != kNoBone; count++) engine++;
    craft->mNumEngines = count;
}

f32 fn_7FC622C4(Tie* craft) { return craft->x484_; }

static inline void SetVec(Vec3* v, f32 x, f32 y, f32 z) {
    v->x = x;
    v->y = y;
    v->z = z;
}

void TieView1(Tie* craft, ViewOffset* out) {
    SetVec(&out->mTarget, 0.0f, 0.0f, 0.0f);
    SetVec(&out->mPos, 0.0f, 2.6f, -2.3f);
    out->x1c_ = 270.0f;
    out->x30_ = craft->x30c_();
    out->mKind = 0x27;
}

void TieView2(Tie* craft, ViewOffset* out) {
    SetVec(&out->mTarget, 0.0f, 4.0f, 30.0f);
    SetVec(&out->mPos, 0.0f, 5.2f, -20.0f);
    out->x1c_ = 216.0f;
    out->x30_ = craft->x30c_();
    out->mKind = 0x27;
}

void TieView3(Tie* craft, ViewOffset* out) {
    SetVec(&out->mTarget, 0.0f, Scaled(1.0546875f), Scaled(67.5f));
    SetVec(&out->mPos, 0.0f, 4.0f, Scaled(-50.625f));
    out->x1c_ = 208.0f;
    out->x30_ = craft->x30c_();
    out->mKind = 0x27;
}

void TieUpdate(Tie* craft) {
    CraftUpdate(craft);
    TieSoundUpdate(&craft->mSound, craft, &craft->mPlace);
}

void TieSoundStart(LoopSound* sound, Craft* craft, u32 number) {
    if (gGame.mMission == kMission16 || gGame.mMission == kMission17) {
        if (Craft* tie = static_cast<Craft*>(fn_8004DDF8(craft, 0x80, lbl_8009379C, lbl_80093794, 0)))
            fn_7FD4DFC8(sound, number, u8(127.0f * tie->GetEngineVolume()), true, true);
        else if (Craft* vader = static_cast<Craft*>(fn_8004DDF8(craft, 0x80, lbl_800937A4, lbl_80093794, 0)))
            fn_7FD4DFC8(sound, number, u8(127.0f * vader->GetEngineVolume()), true, true);
        else if (Craft* shuttle = static_cast<Craft*>(fn_8004DDF8(craft, 0x80, lbl_800937AC, lbl_80093794, 0)))
            fn_7FD4DFC8(sound, number, u8(127.0f * shuttle->GetEngineVolume()), true, true);
    }
}

void TieSoundUpdate(LoopSound* sound, Craft* craft, const Placement* place) {
    if (Craft* tie = static_cast<Craft*>(fn_8004DDF8(craft, 0x80, lbl_8009379C, lbl_80093794, 0)))
        fn_7FD4E088(sound, place, u8(127.0f * tie->GetEngineVolume()));
    else if (Craft* vader = static_cast<Craft*>(fn_8004DDF8(craft, 0x80, lbl_800937A4, lbl_80093794, 0)))
        fn_7FD4E088(sound, place, u8(127.0f * vader->GetEngineVolume()));
    else if (Craft* shuttle = static_cast<Craft*>(fn_8004DDF8(craft, 0x80, lbl_800937AC, lbl_80093794, 0)))
        fn_7FD4E088(sound, place, u8(127.0f * shuttle->GetEngineVolume()));
}

extern const TieGunBones lbl_7FDC67E0;     // 1, 2; 4, 5

const s32* TieGuns(TieTypeLasers*, u8 inside) { return lbl_7FDC67E0.mGuns[inside]; }

// The table of the weapons' part leads here: the compiler's steps from that part to the whole craft. The functions
// themselves are in Game/TieWeapons.cpp.
static inline Tie* Whole(CraftHealth* weapons) {
    return reinterpret_cast<Tie*>(reinterpret_cast<u8*>(weapons) - 0xE0);
}

void fn_7FC626D8(CraftHealth* weapons) { TieForgetTargets(Whole(weapons)); }
bool fn_7FC626E0(CraftHealth* weapons, u32* targets, u32* count) { return TieTargets(Whole(weapons), targets, count); }
f32 fn_7FC626E8(CraftHealth* weapons) { return TieLaserCharge(Whole(weapons)); }
void fn_7FC626F0(CraftHealth* weapons, u32 r4) { TieDrawMarks(Whole(weapons), r4); }
bool fn_7FC626F8(CraftHealth* weapons) { return TieWeaponsEnable(Whole(weapons)); }
bool fn_7FC62700(CraftHealth* weapons) { return TieWeaponsDisable(Whole(weapons)); }
void fn_7FC62708(CraftHealth* weapons, f32 dt) { TieWeaponsUpdate(Whole(weapons), dt); }
void fn_7FC62710(CraftHealth* weapons, u32 slot, u8 link) { TieWeaponsReset(Whole(weapons), slot, link); }
void fn_7FC62718(CraftHealth* weapons) { TieWeaponsLock(Whole(weapons)); }
void fn_7FC62720(CraftHealth* weapons) { TieWeaponsUnlock(Whole(weapons)); }
s32 fn_7FC62728(CraftHealth* weapons) { return TieGetSlot(Whole(weapons)); }
void fn_7FC62730(CraftHealth* weapons, u32 slot) { TieSetSlot(Whole(weapons), slot); }
void fn_7FC62738(CraftHealth* weapons) { TieWeaponsClose(Whole(weapons)); }
void fn_7FC62740(CraftHealth* weapons, u32 slot, u8 link) { TieWeaponsInit(Whole(weapons), slot, link); }
