#include "Game/AWing.hpp"

#include "Engine/Math.hpp"
#include "Engine/Vec.hpp"
#include "Game/Craft.hpp"
#include "Game/CraftCamera.hpp"
#include "Game/CraftNumbers.hpp"
#include "Game/CraftParts.hpp"
#include "Game/Game.hpp"
#include "Game/ObjectRegistry.hpp"
#include "System/Heap.hpp"
#include "System/Str.hpp"

// The tables of virtual functions, and the type information behind lbl_800930B0 and lbl_800930B8.
extern const u32 lbl_7FDBEFE0[];    // the craft's, with the weapons' part inside
extern const u32 lbl_7FDBF520[];    // the data's
extern const u32 lbl_800930B0[2];   // PLAYERcraft
extern const u32 lbl_800930B8[2];   // PLAYERcraftAWing

const f32 kBoostTime = 3.0f;
const f32 kBoostWait = 15.0f;

AWingData::AWingData() {
#ifndef __MWERKS__          // that one does it by itself
    SetTable(this, 0, lbl_7FDBF520);
#endif
    AWingLoadData(this);
}

// The compiler's form of a destructor: kind says whether to free the memory as well.
AWingData* fn_7FC49F18(AWingData* data, s16 kind) {
    if (data) {
        SetTable(data, 0, lbl_7FDBF520);
        fn_7FC2F1AC(data, 0);
        if (kind > 0) MemDelete(data);
    }
    return data;
}

static inline f32 Third(f32 x) { return x / 3.0f; }

void AWingLoadData(AWingData* data) {
    SetMinSpeed(data, SpeedOf(data, 67.5f));
    SetBoostSpeed(data, SpeedOf(data, 126.0f));
    SetMaxSpeed(data, SpeedOf(data, 236.25f));
    SetX018(data, Third(data->GetMaxSpeed()));
    SetX01c(data, Third(GetX018(data)));
    SetX024(data, Third(-data->GetMaxSpeed()));
    SetX028(data, GetX024(data) / 8.0f);
    SetX020(data, -GetX024(data));
    data->x02c_ = 40.0f;
    data->x034_ = 30.4f;
    data->x038_ = -360.0f;
    data->x03c_ = 360.0f;
    data->x044_ = 40.0f;
    data->x048_ = -65.0f;
    data->x04c_ = 65.0f;
    data->x05c_ = 1.6f;
    data->x060_ = 1.8f;
    data->x0fc_ = 0;
    StrCopyN(data->mName, "awing", sizeof(data->mName));
    data->mName[sizeof(data->mName) - 1] = 0;
    data->x1cc_ = 1;
    data->x0f4_ = 90.0f;
    data->x1d4_ = 50.0f;
    data->x1d8_ = -40.0f;
    data->x1dc_ = 15.0f;
    data->x1e0_ = -110.0f;
    data->x1e4_ = 110.0f;
    data->x1e8_ = 100.0f;
    data->x1ec_ = 100.0f;
    data->x050_ = 1.5f;
    data->x054_ = 1.5f;
    fn_7FC684C0(data, kCraftAWing);
}

void fn_7FC4A0E0(Cockpit* cockpit) {
    if (cockpit) cockpit->Delete(1);
}

AWingCockpit* fn_7FC4A118(AWingCockpit* cockpit, s16 kind) {
    if (cockpit) {
        SetTable(cockpit, 0x80, lbl_7FDBF460);
        cockpit->Close();
        fn_7FC2E090(cockpit, 0);
        if (kind > 0) WObjectFree(cockpit);
    }
    return cockpit;
}

bool AWingCockpitInit(AWingCockpit* cockpit) {
    fn_7FC2E0F4(cockpit);
    return true;
}

extern const Vec3 lbl_7FDBEF50;     // 0, 0.67, -0.4

void AWingCockpitReset(AWingCockpit* cockpit) {
    fn_7FC2E27C(cockpit);
    VecScale(&cockpit->x104_, &lbl_7FDBEF50, 1.0f);
    cockpit->mAnim = kNoAnim;
}

void AWingCockpitSetCraft(AWingCockpit* cockpit, Craft* craft) {
    cockpit->mCraft = static_cast<AWing*>(fn_8004DDF8(craft, 0x80, lbl_800930B8, lbl_800930B0, 0));
}

void AWingCockpitDraw(AWingCockpit* cockpit) {
    if (InCockpit() && cockpit->mAnim != kNoAnim) {
        fn_7FC99AC0(cockpit->mPose, cockpit->mAnim, cockpit->mTime);
        fn_7FC99AE8(cockpit->mPose);
    }
}

AWing* fn_7FC4A2D0(AWing* craft, s16 kind) {
    if (craft) {
        SetCraftTables(craft, lbl_7FDBEFE0);
        craft->Shutdown();
        if (&craft->mLasers) LasersDelete(&craft->mLasers, 0);
        CraftDtor(craft, 0);
        if (kind > 0) WObjectFree(craft);
    }
    return craft;
}

extern const u32 lbl_7FDBF61C[], lbl_7FDBF684[];        // the effects'
extern const u32 lbl_7FDBF708[];                        // the missiles'

// An A-wing as its constructor sees it. The craft comes first as a member: as a base class with virtual functions it would make
// this compiler set the tables by itself, and only after the parts.
struct NewAWing {
    Craft mCraft;
    CraftGlow mGlow;
    CraftPlasma mPlasma;
    f32 mBoost;
    f32 mBoostPart;
    AWingLasers mLasers;
    NewBaseMissiles* mWeapon;       // +0xA24: from here on they are AWingMissiles
    u8 mSide;
    const u32* mTable;
    NewBaseMissiles mMissiles;
    Glide mFlaps;
    Glide mPull;
    f32 mWantedFlaps;

    // The base classes of the parts set their tables first.
    NewAWing() {
        SetCraftTables(&mCraft, lbl_7FDBEFE0);
        mGlow.mTable = lbl_7FDBF40C;
        mGlow.mTable = lbl_7FDBF3FC;
        mGlow.x250_ = true;
        mGlow.mTable = lbl_7FDBF684;
        mPlasma.mTable = lbl_7FDBF3C0;
        mPlasma.mTable = lbl_7FDBF3B0;
        mPlasma.mTable = lbl_7FDBF61C;
        AWingLasers* lasers = &mLasers;
        LasersInit(lasers, &mCraft);
        mWeapon = &mMissiles;
        mMissiles.mTable = lbl_7FDBE8D4;
        mTable = lbl_7FDBF708;
        mWeapon->mTable = lbl_7FDBF708 + 0x10 / 4;
        mWeapon->mOffset = reinterpret_cast<u8*>(&mMissiles) - reinterpret_cast<u8*>(mWeapon);
        mCraft.mClass = kCraftAWing;
    }

    static void* operator new(unsigned long size)              // only declared, as in Craft
#ifdef __MWERKS__
        ;
#else
        { return _ZN7CockpitnwEm(size); }
#endif
};
CHECK_SIZEOF(NewAWing, sizeof(AWing));

Craft* AWingCreate() {
    NewAWing* craft = new NewAWing;
    craft->mCraft.Init();
    return &craft->mCraft;
}

void fn_7FC4A478(Craft* craft) {
    if (craft) craft->Delete(1);
}

void AWingEngineSound(AWing* craft) {
    fn_7FD4F1C0(&craft->mEngine, 0x1D, 0x1C, InCockpit(), craft->GetData()->GetMinSpeed(), craft->GetData()->GetMaxSpeed());
}

void AWingReset(AWing* craft, u32 what) {
    CraftReset(craft, what);
    if (what & 2) {
        craft->mBoost = kBoostWait;
        craft->mBoostPart = craft->mBoost / kBoostTime;
        GlideStart(&craft->mFlaps, 0.0f, 0.0f, 0.5f, 7, 0);
        GlideStart(&craft->mPull, 0.0f, 0.0f, 0.5f, 7, 0);
        craft->mWantedFlaps = 0.0f;
        craft->PoseModel();
    }
}

void AWingMakeCockpit(AWing* craft) {
    gObjectPriority = 15;
    AWingCockpit* cockpit = new AWingCockpit;
    cockpit->Init();
    craft->mCockpit = cockpit;
    craft->mCockpit->SetCraft(craft);
}

// How much of the wait for the next boost is over.
f32 AWingBoostReady(AWing* craft) {
    f32 part = craft->mBoost / kBoostWait;
    if (part < 0.0f) part = 0.0f;
    if (part > 1.0f) part = 1.0f;
    return part;
}

void AWingPoseModel(AWing* craft) {
    const f32 flaps = craft->mFlaps.mValue;
    fn_7FC99AC0(craft->mPose, 8, flaps);
    fn_7FC99AE8(craft->mPose);
}

void AWingBoost(AWing* craft) {
    if (craft->GetBoost() >= kBoostWait && craft->x19c_()) {
        craft->mBoost = 0.0f;
        craft->mBoostPart = 0.0f;
        fn_7FD512F8(InCockpit() ? 0x23 : 0x22, &craft->mPlace, 0);
        CraftRumble(craft, 8);
    }
}

// Missions in space: Game/CraftManager.cpp has the same.
static inline bool IsInSpace() {
    if (gGame.mMission == kMissionRazor || gGame.mMission == kMissionIson || gGame.mMission == kMissionEndor ||
        (gGame.mMission == kMissionBespin && gGame.mMissionPart == 0) ||
        (gGame.mMission == kMissionDs2 && gGame.mMissionPart == 1) ||
        (gGame.mMission == kMissionMaw && gGame.mMissionPart == 0) || gGame.mMission == kMissionAsteroids)
        return true;
    return false;
}

static inline f32 Smooth(f32 x) { return x * ((3.0f - 2.0f * x) * x); }
static inline f32 Lerp(f32 a, f32 b, f32 t) { return a + t * (b - a); }

// Does the craft still point where it did?
static inline bool SameNose(const AWing* craft, f32 tolerance) {
    if (FAbs(craft->mPlace.mAxes[2][0] - craft->x3ec_.x) <= tolerance &&
        FAbs(craft->mPlace.mAxes[2][1] - craft->x3ec_.y) <= tolerance &&
        FAbs(craft->mPlace.mAxes[2][2] - craft->x3ec_.z) <= tolerance)
        return true;
    return false;
}

// The boost, and the flaps that show how the craft turns.
void AWingUpdate(AWing* craft) {
    craft->mBoostPart = craft->mBoost / kBoostTime;
    if (craft->mBoostPart > 1.0f) {
        if (craft->mBoostPart < 1.5f)
            craft->x484_ = 1.0f + 0.5f * (1.0f - (craft->mBoostPart - 1.0f) / 0.5f);
        else
            craft->x484_ = 1.0f;
        craft->x6dc_ = craft->GetData()->X05c();
    } else {
        craft->x484_ = craft->mBoostPart < 0.5f ? 1.0f + Lerp(0.0f, 0.5f, craft->mBoostPart / 0.5f) : 1.5f;
        craft->x6dc_ = 0.8f * craft->GetData()->X05c();
    }
    craft->mBoost += gObjectDelta;

    f32 turn;
    if (craft->x1f4_() || (craft->mInput->Button(craft->mInput->x0e4_) && craft->x170_()) ||
        craft->mState == 6 || (IsInSpace() && gGame.mMission != kMissionBespin)) {
        turn = 0.0f;
    } else {
        if (FAbs(fn_7FC2EA70(craft->mInput, craft->mInput->mAxis)) > FAbs(fn_7FC2EA70(craft->mInput, craft->mInput->x10c_)))
            turn = fn_7FC2EA70(craft->mInput, craft->mInput->mAxis);
        else
            turn = fn_7FC2EA70(craft->mInput, craft->mInput->x10c_);
        if (turn < -1.0f) turn = -1.0f;
        if (turn > 1.0f) turn = 1.0f;
        if (turn < 0.0f)
            turn = -Smooth(-turn);
        else
            turn = Smooth(turn);
    }

    f32 pull;
    bool down = false;
    if (!SameNose(craft, 0.001f)) {
        Vec3 change;
        VecSub(&change, reinterpret_cast<const Vec3*>(craft->mPlace.mAxes[2]), &craft->x3ec_);
        fn_7FC90D50(&change);
        const f32 side = 1.0f - FAbs(VecDot(&change, reinterpret_cast<const Vec3*>(craft->mPlace.mAxes[1])));
        const f32 part = fn_7FC68038(0, FAbs(side), 0.0f, 0.3f, false);
        if (side < 0.0f)
            pull = -part;
        else
            pull = part;
        if (VecDot(&change, reinterpret_cast<const Vec3*>(craft->mPlace.mAxes[0])) < 0.0f) down = true;
    } else {
        pull = 0.0f;
    }
    turn = down ? FAbs(turn) : -FAbs(turn);

    if (!fn_7FC8F99C(craft->mPull.mTo, pull, 0.01f) && FAbs(craft->mPull.GetTo()) > FAbs(pull))
        GlideStart(&craft->mPull, craft->mPull.mValue, pull, 2.0f * FAbs(craft->mPull.mValue - pull), 7, 0);
    else
        GlideStart(&craft->mPull, craft->mPull.mValue, pull, 0.2f * FAbs(craft->mPull.mValue - pull), 7, 0);
    GlideUpdate(&craft->mPull, gObjectDelta);

    bool moved = false;
    turn = turn * craft->mPull.mValue;
    const f32 old = craft->mFlaps.mValue;
    if (!fn_7FC8F99C(craft->mFlaps.GetTo(), turn, 0.05f))
        GlideStart(&craft->mFlaps, craft->mFlaps.mValue, turn, 0.5f * FAbs(craft->mFlaps.mValue - turn), 7, 0);
    craft->mWantedFlaps = turn;
    GlideUpdate(&craft->mFlaps, gObjectDelta);
    if (!fn_7FC8F99C(craft->mFlaps.mValue, old, 1e-6f)) moved = true;
    if (moved) craft->PoseModel();
}

f32 fn_7FC4ADC0(AWing* craft) {
    if (craft->X484() > 1.0f) return 1.0f + 1.1f * craft->X484();
    return 1.0f + (craft->GetSpeed() - craft->GetData()->GetMinSpeed()) / (craft->GetData()->GetMaxSpeed() - craft->GetData()->GetMinSpeed());
}

// Something of the camera's, less at low speed while a button is held.
f32 fn_7FC4AE04(AWing* craft) {
    if (!craft->mInput->Button(craft->mInput->mWingsMask)) return craft->GetData()->X1d4();
    f32 part = (craft->GetSpeed() - craft->GetData()->GetMinSpeed()) / (craft->GetData()->GetBoostSpeed() - craft->GetData()->GetMinSpeed());
    if (part < 0.5f) part = 0.5f;
    if (part > 1.0f) part = 1.0f;
    return part * craft->GetData()->X1d4();
}

static inline void SetVec(Vec3* v, f32 x, f32 y, f32 z) {
    v->x = x;
    v->y = y;
    v->z = z;
}

void fn_7FC4AE94(AWing* craft, ViewOffset* out) {
    SetVec(&out->mTarget, 0.0f, 0.0f, 0.0f);
    SetVec(&out->mPos, 0.0f, 1.55f, -12.25f);
    out->x1c_ = 400.0f;
    out->x30_ = craft->x30c_();
    out->mKind = 0x27;
}

void fn_7FC4AF04(AWing* craft, ViewOffset* out) {
    SetVec(&out->mTarget, 0.0f, 1.7f, 30.0f);
    SetVec(&out->mPos, 0.0f, 4.5f, -10.0f);
    out->x1c_ = 234.0f;
    out->x30_ = craft->x30c_();
    out->mKind = 0x27;
}

void fn_7FC4AF7C(AWing* craft, ViewOffset* out) {
    SetVec(&out->mTarget, 0.0f, Scaled(1.0546875f), Scaled(67.5f));
    SetVec(&out->mPos, 0.0f, Scaled(6.328125f), Scaled(-50.625f));
    out->x1c_ = 270.4f;
    out->x30_ = craft->x30c_();
    out->mKind = 0x27;
}

// The table of the weapons' part leads here: the compiler's steps from that part to the whole craft. The functions
// themselves are in Game/AWingWeapons.cpp.
static inline AWing* Whole(CraftHealth* weapons) {
    return reinterpret_cast<AWing*>(reinterpret_cast<u8*>(weapons) - 0xE0);
}

void fn_7FC4AFF4(CraftHealth* weapons) { AWingForgetTargets(Whole(weapons)); }
bool fn_7FC4AFFC(CraftHealth* weapons, u32* targets, u32* count) { return AWingTargets(Whole(weapons), targets, count); }
f32 fn_7FC4B004(CraftHealth* weapons) { return fn_7FC4BCC8(Whole(weapons)); }
void fn_7FC4B00C(CraftHealth* weapons, u32 r4) { AWingDrawMarks(Whole(weapons), r4); }
bool fn_7FC4B014(CraftHealth* weapons) { return AWingWeaponsEnable(Whole(weapons)); }
bool fn_7FC4B01C(CraftHealth* weapons) { return AWingWeaponsDisable(Whole(weapons)); }
void fn_7FC4B024(CraftHealth* weapons, f32 dt) { AWingWeaponsUpdate(Whole(weapons), dt); }
void fn_7FC4B02C(CraftHealth* weapons, u32 slot, u8 link) { AWingWeaponsReset(Whole(weapons), slot, link); }
void fn_7FC4B034(CraftHealth* weapons) { AWingWeaponsLock(Whole(weapons)); }
void fn_7FC4B03C(CraftHealth* weapons) { AWingWeaponsUnlock(Whole(weapons)); }
s32 fn_7FC4B044(CraftHealth* weapons) { return AWingGetSlot(Whole(weapons)); }
void fn_7FC4B04C(CraftHealth* weapons, u32 slot) { AWingSetSlot(Whole(weapons), slot); }
s32 fn_7FC4B054(CraftHealth* weapons) { return AWingGetAmmo(Whole(weapons)); }
void fn_7FC4B05C(CraftHealth* weapons, s32 count) { AWingSetAmmo(Whole(weapons), count); }
void fn_7FC4B064(CraftHealth* weapons, s32 count) { AWingFillAmmo(Whole(weapons), count); }
void fn_7FC4B06C(CraftHealth* weapons) { AWingWeaponsClose(Whole(weapons)); }
void fn_7FC4B074(CraftHealth* weapons, u32 slot, u8 link) { AWingWeaponsInit(Whole(weapons), slot, link); }

void fn_7FC4B07C(CraftGlow* glow) { fn_7FC3DAAC(glow); }
