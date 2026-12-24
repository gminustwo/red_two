#include "Game/Slave.hpp"

#include "Engine/ModelPackage.hpp"
#include "Engine/Placement.hpp"
#include "Engine/Vec.hpp"
#include "Game/Craft.hpp"
#include "Game/CraftCamera.hpp"
#include "Game/CraftNumbers.hpp"
#include "Game/CraftParts.hpp"
#include "Game/CraftSend.hpp"
#include "Game/Game.hpp"
#include "Game/ObjectRegistry.hpp"
#include "System/Heap.hpp"
#include "System/Str.hpp"

// The tables of virtual functions, and the type information behind lbl_80093680 and lbl_80093688.
extern const u32 lbl_7FDC4C78[];    // the craft's, with the weapons' part inside
extern const u32 lbl_7FDC51B8[];    // the data's
extern const u32 lbl_80093680[2];   // PLAYERcraft
extern const u32 lbl_80093688[2];   // PLAYERcraftSlave

const Vec3 kSlaveEyes = {0.0f, 0.71f, 3.2f};        // where the pilot looks from if the cockpit's model isn't there
const CraftEngine kSlaveEngines[] = {
    {0, 0x06, 3.5f, {0}, true}, {0, 0x07, 4.8f, {0}, true}, {0, 0x09, 1.8f, {0}, true}, {0, 0x08, 4.0f, {0}, true},
    {0, 0x1C, 1.0f, {0}, true}, {0, 0x1D, 1.0f, {0}, true}, {0, 0x1F, 1.0f, {0}, true}, {0, 0x25, 1.0f, {0}, true},
    {0, 0x26, 1.0f, {0}, true}, {0, 0x27, 1.0f, {0}, true}, {0, 0x28, 1.0f, {0}, true}, {0, kNoBone, 0.0f, {0}, true},
};

static inline f32 ToRadians(f32 degrees) { return 0.017453292f * degrees; }
static inline bool Near(f32 a, f32 b, f32 most) { return fn_7FC8F99C(a, b, most); }

SlaveData::SlaveData() {
#ifndef __MWERKS__          // that one does it by itself
    SetTable(this, 0, lbl_7FDC51B8);
#endif
    SlaveLoadData(this);
}

// The compiler's form of a destructor: kind says whether to free the memory as well.
SlaveData* fn_7FC5C98C(SlaveData* data, s16 kind) {
    if (data) {
        SetTable(data, 0, lbl_7FDC51B8);
        fn_7FC2F1AC(data, 0);
        if (kind > 0) MemDelete(data);
    }
    return data;
}

static inline f32 Half(f32 x) { return x / 2.0f; }
static inline f32 Quarter(f32 x) { return x / 4.0f; }

void SlaveLoadData(SlaveData* data) {
    SetMinSpeed(data, SpeedOf(data, 45.0f));
    SetMaxSpeed(data, SpeedOf(data, 81.0f));
    SetBoostSpeed(data, SpeedOf(data, 60.75f));
    SetX018(data, Half(data->GetMaxSpeed()));
    SetX01c(data, Quarter(GetX018(data)));
    SetX024(data, Half(-data->GetMaxSpeed()));
    SetX028(data, GetX024(data) / 4.0f);
    SetX020(data, -GetX024(data) / 4.0f);
    data->x02c_ = 32.0f;
    data->x034_ = 20.0f;
    data->x038_ = -360.0f;
    data->x03c_ = 360.0f;
    data->x044_ = 18.0f;
    data->x048_ = -40.0f;
    data->x04c_ = 40.0f;
    data->x0fc_ = 0;
    StrCopyN(data->mName, "slave", sizeof(data->mName));
    data->mName[sizeof(data->mName) - 1] = 0;
    data->x0f4_ = 180.0f;
    data->x1d4_ = 50.0f;
    data->x1d8_ = -40.0f;
    data->x1dc_ = 15.0f;
    data->x1e0_ = -60.0f;
    data->x1e4_ = 60.0f;
    data->x1e8_ = 100.0f;
    data->x1ec_ = 100.0f;
    fn_7FC684C0(data, kCraftSlave);
}

void fn_7FC5CB38(Cockpit* cockpit) {
    if (cockpit) cockpit->Delete(1);
}

SlaveCockpit* fn_7FC5CB70(SlaveCockpit* cockpit, s16 kind) {
    if (cockpit) {
        SetTable(cockpit, 0x80, lbl_7FDC50F8);
        cockpit->Close();
        fn_7FC2E090(cockpit, 0);
        if (kind > 0) WObjectFree(cockpit);
    }
    return cockpit;
}

bool SlaveCockpitInit(SlaveCockpit* cockpit) {
    fn_7FC2E0F4(cockpit);
    return true;
}

void SlaveCockpitReset(SlaveCockpit* cockpit) {
    fn_7FC2E27C(cockpit);
    if (cockpit->mModel) {
        Placement origin;
        Vec3 eyes;
        PlacementReset(&origin);
        ModelBonePos(&eyes, cockpit->mModel, &origin, 13);
        VecScale(&cockpit->x104_, &eyes, 1.0f);
    } else {
        VecScale(&cockpit->x104_, &kSlaveEyes, 1.0f);
    }
    cockpit->mWings = 1.0f;
    cockpit->mLeft = 0.0f;
    cockpit->mRight = 0.0f;
    cockpit->PoseModel();
}

void SlaveCockpitSetCraft(SlaveCockpit* cockpit, Craft* craft) {
    cockpit->mCraft = static_cast<Slave*>(fn_8004DDF8(craft, 0x80, lbl_80093688, lbl_80093680, 0));
}

void SlaveCockpitPoseModel(SlaveCockpit* cockpit) {
    fn_7FC99AC0(cockpit->mPose, 0x1C, ToRadians(90.0f * cockpit->mWings));
    fn_7FC99AC0(cockpit->mPose, 0xC, -ToRadians(90.0f * cockpit->mWings));
    fn_7FC99AC0(cockpit->mPose, 0x14, -ToRadians(90.0f * cockpit->mWings));
    fn_7FC99AC0(cockpit->mPose, 0x18, 1.222f * cockpit->mLeft);
    fn_7FC99AC0(cockpit->mPose, 0x10, 1.222f * cockpit->mRight);
    fn_7FC99AE8(cockpit->mPose);
}

void SlaveCockpitUpdate(SlaveCockpit* cockpit) {
    if (InCockpit()) {
        bool changed = false;
        const f32 shown = cockpit->mWings;
        if (!Near(cockpit->mCraft->WingPosition(), shown, 1e-6f)) {
            cockpit->mWings = cockpit->mCraft->WingPosition();
            changed = true;
        }
        if (!Near(cockpit->mCraft->GetLeft(), cockpit->mLeft, 1e-6f)) {
            cockpit->mLeft = cockpit->mCraft->GetLeft();
            changed = true;
        }
        if (!Near(cockpit->mCraft->GetRight(), cockpit->mRight, 1e-6f)) {
            cockpit->mRight = cockpit->mCraft->GetRight();
            changed = true;
        }
        if (changed || (cockpit->mCraft->GetStatus() & 0x2000)) cockpit->PoseModel();
    }
}

f32 SlaveWingPosition(Slave* craft) { return craft->mWingPosition; }

Slave* fn_7FC5CF24(Slave* craft, s16 kind) {
    if (craft) {
        SetCraftTables(craft, lbl_7FDC4C78);
        craft->Shutdown();
        if (&craft->mLasers) LasersDelete(&craft->mLasers, 0);
        CraftDtor(craft, 0);
        if (kind > 0) WObjectFree(craft);
    }
    return craft;
}

extern const u32 lbl_7FDC5344[], lbl_7FDC5384[], lbl_7FDC53F0[], lbl_7FDC542C[];    // the effects'
extern const u32 lbl_7FDC54C0[];                        // the missiles'

// The Slave I as its constructor sees it. The craft comes first as a member: as a base class with virtual functions it would make
// this compiler set the tables by itself, and only after the parts.
struct NewSlave {
    Craft mCraft;
    CraftGlow mGlow;
    CraftGlow mWideGlow;
    CraftFlames mFlames;
    CraftPlasma mWideFlames;
    Glide mParts[2];
    bool mWingsOpen;
    f32 mWingTime;
    f32 mWingPosition;
    Glide mTilt;
    SlaveLasers mLasers;
    NewBaseMissiles* mWeapon;       // +0xD0C: from here on they are SlaveMissiles
    u8 mSide;
    const u32* mTable;
    NewBaseMissiles mMissiles;

    // The base classes of the parts set their tables first.
    NewSlave() {
        SetCraftTables(&mCraft, lbl_7FDC4C78);
        mGlow.mTable = lbl_7FDBF40C;
        mGlow.mTable = lbl_7FDBF3FC;
        mGlow.x250_ = true;
        mGlow.mTable = lbl_7FDC542C;
        mWideGlow.mTable = lbl_7FDBF40C;
        mWideGlow.mTable = lbl_7FDBF3FC;
        mWideGlow.x250_ = true;
        mWideGlow.mTable = lbl_7FDC53F0;
        mFlames.mTable = lbl_7FDBF3C0;
        mFlames.mTable = lbl_7FDBF3B0;
        mFlames.mTable = lbl_7FDC5384;
        mWideFlames.mTable = lbl_7FDBF3C0;
        mWideFlames.mTable = lbl_7FDBF3B0;
        mWideFlames.mTable = lbl_7FDC5344;
        SlaveLasers* lasers = &mLasers;
        LasersInit(lasers, &mCraft);
        mWeapon = &mMissiles;
        mMissiles.mTable = lbl_7FDBE8D4;
        mTable = lbl_7FDC54C0;
        mWeapon->mTable = lbl_7FDC54C0 + 0x10 / 4;
        mWeapon->mOffset = reinterpret_cast<u8*>(&mMissiles) - reinterpret_cast<u8*>(mWeapon);
        mCraft.mClass = kCraftSlave;
    }

    static void* operator new(unsigned long size)              // only declared, as in Craft
#ifdef __MWERKS__
        ;
#else
        { return _ZN7CockpitnwEm(size); }
#endif
};
CHECK_SIZEOF(NewSlave, sizeof(Slave));

Craft* SlaveCreate() {
    NewSlave* craft = new NewSlave;
    craft->mCraft.Init();
    return &craft->mCraft;
}

void fn_7FC5D0F8(Craft* craft) {
    if (craft) craft->Delete(1);
}

void SlaveSetEngines(Slave* craft) {
    craft->mEngines = kSlaveEngines;
    const CraftEngine* engine = craft->mEngines;
    s32 count = 0;
    while (engine->mBone != kNoBone) {
        engine++;
        count++;
    }
    craft->mNumEngines = count;
}

void SlaveEngineSound(Slave* craft) {
    fn_7FD4F1C0(&craft->mEngine, 0x6B, 0x6A, InCockpit(), craft->GetData()->GetMinSpeed(), craft->GetData()->GetMaxSpeed());
}

void SlaveReset(Slave* craft, u32 what) {
    CraftReset(craft, what);
    if (what & 2) {
        craft->mWingsOpen = true;
        craft->mWingTime = 0.0f;
        craft->mWingPosition = 1.0f;
        GlideStart(&craft->mLeft, 0.0f, 0.0f, 0.5f, 7, 0);
        GlideStart(&craft->mRight, 0.0f, 0.0f, 0.5f, 7, 0);
        GlideStart(&craft->mTilt, craft->mWingPosition, craft->mWingPosition, 0.5f, 7, 0);
        craft->PoseModel();
    }
}

void SlaveMakeCockpit(Slave* craft) {
    gObjectPriority = 15;
    SlaveCockpit* cockpit = new SlaveCockpit;
    cockpit->Init();
    craft->mCockpit = cockpit;
    craft->mCockpit->SetCraft(craft);
}

void SlaveSetGlow(Slave* craft) {
    if (!craft->WingsMoving() || craft->mWingsOpen)
        fn_7FC31D30(craft);
    else
        craft->x6cc_ = 1.5f * craft->GetData()->GetMaxSpeed();
}

bool SlaveWingsMoving(Slave* craft) { return !craft->WingsOpen() && !craft->WingsClosed(); }

bool SlaveWingsClosed(Slave* craft) { return !craft->mWingsOpen && 0.0f == craft->mWingTime; }

bool SlaveWingsOpen(Slave* craft) { return craft->mWingsOpen && 0.0f == craft->mWingTime; }

void fn_7FC5D44C(Slave*) {}

void SlavePoseModel(Slave* craft) {
    fn_7FC99AC0(craft->mPose, 0x1C, ToRadians(90.0f * craft->mWingPosition));
    fn_7FC99AC0(craft->mPose, 0x20, -ToRadians(90.0f * craft->GetTilt()));
    fn_7FC99AC0(craft->mPose, 0x28, -ToRadians(90.0f * craft->GetTilt()));
    fn_7FC99AC0(craft->mPose, 0x2C, 1.222f * craft->GetLeft());
    fn_7FC99AC0(craft->mPose, 0x24, 1.222f * craft->GetRight());
    fn_7FC99AE8(craft->mPose);
}

// Opens or closes them.
void SlaveMoveWings(Slave* craft) {
    craft->mWingsOpen = !craft->mWingsOpen;
    if (!craft->WingsMoving()) {
        if (!lbl_80095DC8->InCockpit())
            fn_7FD512F8(0x70, &craft->mPlace, 0);
        else
            fn_7FD5123C(0x71, 0x40);
        if (!craft->mWingsOpen) {
            if (!lbl_80095DC8->InCockpit())
                fn_7FD512F8(0x72, &craft->mPlace, 0);
            else
                fn_7FD5123C(0x73, 0x40);
            CraftRumble(craft, 8);
        }
        craft->mWingTime = 1.0f;
    } else {
        craft->mWingTime = 1.0f - craft->mWingTime;
    }
}

static inline f32 Lerp(f32 a, f32 b, f32 t) { return a + t * (b - a); }

// Half a second for a way of 1.
static inline void Follow(Glide* glide, f32 to) {
    if (!Near(glide->GetTo(), to, 0.01f))
        GlideStart(glide, glide->GetValue(), to, 0.5f * FAbs(glide->GetValue() - to), 7, 0);
}

static inline f32 Curve(f32 x) { return fn_7FC68038(1, FAbs(x), 0.0f, 1.0f, true); }

// The pull on the stick, from its axis or a button.
static inline f32 Pull(const CraftInput* input, u32 axis) {
    return input->Button(input->mMasks[8]) + fn_7FC2EA70(input, axis);
}

// The wings, and with them open the two parts that show how the craft turns.
void SlaveUpdate(Slave* self) {
    Slave* craft = self;            // the registers show such a copy
    bool moved = false;
    const f32 before = craft->GetWingPosition();
    if (craft->WingsMoving()) {
        const f32 position = craft->mWingsOpen ? 1.0f - craft->mWingTime : craft->mWingTime;
        craft->x484_ = 1.0f + 0.5f * (1.0f - position);
        craft->x6dc_ = Lerp(0.8f * craft->GetData()->X05c(), craft->GetData()->X05c(), position);
        craft->mWingTime -= gObjectDelta;
        if (craft->mWingTime <= 0.0f) craft->mWingTime = 0.0f;
        craft->WeaponsDisable();
        craft->x6fb_ = false;
        craft->mWingPosition = position;
        GlideStart(&craft->mTilt, craft->mWingPosition, craft->mWingPosition, 0.0f, 0, 0);
        GlideUpdate(&craft->mTilt, gObjectDelta);
    } else if (craft->WingsOpen()) {
        craft->x484_ = 1.0f;
        craft->x6dc_ = craft->GetData()->X05c();
        craft->WeaponsEnable();
        craft->x6fb_ = true;
        craft->mWingPosition = 1.0f;

        f32 left = 0.0f;
        f32 right = 0.0f;
        if (craft->x1f4_() || craft->mState == 6 || (craft->mInput->Button(craft->mInput->x0e4_) && craft->x170_())) {
            left = 0.0f;
            right = 0.0f;
        } else {
            f32 stick = fn_7FC2EA70(craft->mInput, craft->mInput->mAxis);
            if (stick < -1.0f) stick = -1.0f;
            if (stick > 1.0f) stick = 1.0f;
            if (stick < 0.0f)
                left -= Curve(stick);
            else
                right -= Curve(stick);
            if (Pull(craft->mInput, craft->mInput->x114_[1]) > 0.0f) {
                left -= 0.2 * fn_7FC68038(1, Pull(craft->mInput, craft->mInput->x114_[1]), 0.0f, 1.0f, true);
                right -= 0.2f * fn_7FC68038(1, Pull(craft->mInput, craft->mInput->x114_[1]), 0.0f, 1.0f, true);
            }
            if (craft->mInput->Button(craft->mInput->mWingsMask)) {
                f32 turn = fn_7FC2EA70(craft->mInput, craft->mInput->mAxis);
                if (turn < -1.0f) turn = -1.0f;
                if (turn > 1.0f) turn = 1.0f;
                if (turn < 0.0f) {
                    left = -1.0f;
                    right = Lerp(-1.0f, -0.6f, Curve(turn));
                } else {
                    left = Lerp(-1.0f, -0.6f, Curve(turn));
                    right = -1.0f;
                }
            }
        }
        if (left < -1.0f) left = -1.0f;
        if (left > 0.0f) left = 0.0f;
        if (right < -1.0f) right = -1.0f;
        if (right > 0.0f) right = 0.0f;

        const f32 lastLeft = craft->mLeft.mValue;
        const f32 lastRight = craft->mRight.mValue;
        Follow(&craft->mLeft, left);
        Follow(&craft->mRight, right);

        const f32 lastTilt = craft->mTilt.mValue;
        const Vec3* nose = &craft->mPlace.mAxis.z;
        Vec3 level;
        VecSubScaled(&level, nose, nose, VecDot(&gGame.x1d4_.mAxis.y, nose));
        Follow(&craft->mTilt, FAbs(VecDot(&level, nose)));
        GlideUpdate(&craft->mLeft, gObjectDelta);
        GlideUpdate(&craft->mRight, gObjectDelta);
        GlideUpdate(&craft->mTilt, gObjectDelta);
        if (!Near(lastLeft, craft->mLeft.mValue, 1e-6f)) moved = true;
        if (!Near(lastRight, craft->mRight.mValue, 1e-6f)) moved = true;
        if (!Near(lastTilt, craft->mTilt.mValue, 1e-6f)) moved = true;
    } else {
        craft->x484_ = 1.5f;
        craft->x6dc_ = 0.8f * craft->GetData()->X05c();
        craft->WeaponsDisable();
        craft->x6fb_ = false;
        craft->mWingPosition = 0.0f;
        GlideStart(&craft->mTilt, craft->mWingPosition, craft->mWingPosition, 0.0f, 0, 0);
        GlideUpdate(&craft->mTilt, gObjectDelta);
    }
    if (!Near(craft->GetWingPosition(), before, 1e-6f) || moved || (craft->GetStatus() & 0x2000)) {
        craft->mStatus |= 0x2000;
        craft->PoseModel();
    }
}

void SlaveCloseWings(Slave* craft) {
    craft->mHealth.x34_();
    if (craft->WingsOpen() || (craft->WingsMoving() && craft->mWingsOpen)) SlaveMoveWings(craft);
}

void SlaveSend(Slave* craft, u32 what, const Placement* to) {
    SendCraft(craft, what, to);
    craft->mWingsOpen = false;
    craft->mWingPosition = 0.0f;
    craft->PoseModel();
    SlaveMoveWings(craft);
}

static inline void SetVec(Vec3* v, f32 x, f32 y, f32 z) {
    v->x = x;
    v->y = y;
    v->z = z;
}

// That the number is a sum shows in its last digit and in the stack frame, as in BWingView1; the two parts are a guess.
static inline f32 Raised(f32 y, f32 by) { return y + by; }

void SlaveView1(Slave* craft, ViewOffset* view) {
    SetVec(&view->mTarget, 0.0f, 0.0f, 0.0f);
    SetVec(&view->mPos, 0.0f, Raised(Scaled(2.53125f), Scaled(0.2109375f)), -25.0f);
    view->x1c_ = 312.0f;
    view->x30_ = craft->x30c_();
    view->mKind = 0x27;
}

void SlaveView2(Slave* craft, ViewOffset* view) {
    SetVec(&view->mTarget, 0.0f, 4.0f, 31.0f);
    SetVec(&view->mPos, 0.0f, 10.0f, -40.0f);
    view->x1c_ = 312.0f;
    view->x30_ = craft->x30c_();
    view->mKind = 0x27;
}

void SlaveView3(Slave* craft, ViewOffset* view) {
    SetVec(&view->mTarget, 0.0f, Scaled(1.0546875f), Scaled(56.25f));
    SetVec(&view->mPos, 0.0f, Scaled(4.921875f), Scaled(-100.0f));
    view->x1c_ = 273.0f;
    view->x30_ = craft->x30c_();
    view->mKind = 0x27;
}

bool fn_7FC5E148(Slave*) { return false; }
bool fn_7FC5E150(Slave*) { return false; }

bool SlaveWingsOpening(Slave* craft) { return craft->WingsMoving() && craft->mWingsOpen; }

bool SlaveWingsClosing(Slave* craft) { return craft->WingsMoving() && !craft->mWingsOpen; }

// The table of the weapons' part leads here: the compiler's steps from that part to the whole craft. The functions
// themselves are in Game/SlaveWeapons.cpp.
static inline Slave* Whole(CraftHealth* weapons) {
    return reinterpret_cast<Slave*>(reinterpret_cast<u8*>(weapons) - 0xE0);
}

void fn_7FC5E218(CraftHealth* weapons) { SlaveForgetTargets(Whole(weapons)); }
bool fn_7FC5E220(CraftHealth* weapons, u32* targets, u32* count) { return SlaveTargets(Whole(weapons), targets, count); }
f32 fn_7FC5E228(CraftHealth* weapons) { return SlaveLaserCharge(Whole(weapons)); }
void fn_7FC5E230(CraftHealth* weapons, u32 r4) { SlaveDrawMarks(Whole(weapons), r4); }
bool fn_7FC5E238(CraftHealth* weapons) { return SlaveWeaponsEnable(Whole(weapons)); }
bool fn_7FC5E240(CraftHealth* weapons) { return SlaveWeaponsDisable(Whole(weapons)); }
void fn_7FC5E248(CraftHealth* weapons, f32 dt) { SlaveWeaponsUpdate(Whole(weapons), dt); }
void fn_7FC5E250(CraftHealth* weapons, u32 slot, u8 link) { SlaveWeaponsReset(Whole(weapons), slot, link); }
void fn_7FC5E258(CraftHealth* weapons) { SlaveWeaponsLock(Whole(weapons)); }
void fn_7FC5E260(CraftHealth* weapons) { SlaveWeaponsUnlock(Whole(weapons)); }
s32 fn_7FC5E268(CraftHealth* weapons) { return SlaveGetSlot(Whole(weapons)); }
void fn_7FC5E270(CraftHealth* weapons, u32 slot) { SlaveSetSlot(Whole(weapons), slot); }
s32 fn_7FC5E278(CraftHealth* weapons) { return SlaveGetAmmo(Whole(weapons)); }
void fn_7FC5E280(CraftHealth* weapons, s32 count) { SlaveSetAmmo(Whole(weapons), count); }
void fn_7FC5E288(CraftHealth* weapons, s32 count) { SlaveFillAmmo(Whole(weapons), count); }
void fn_7FC5E290(CraftHealth* weapons) { SlaveWeaponsClose(Whole(weapons)); }
void fn_7FC5E298(CraftHealth* weapons, u32 slot, u8 link) { SlaveWeaponsInit(Whole(weapons), slot, link); }
