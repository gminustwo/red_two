#include "Game/Rudi.hpp"

#include "Engine/Math.hpp"
#include "Engine/ModelPackage.hpp"
#include "Engine/Placement.hpp"
#include "Engine/Vec.hpp"
#include "Game/Craft.hpp"
#include "Game/CraftBase.hpp"
#include "Game/CraftCamera.hpp"
#include "Game/CraftNumbers.hpp"
#include "Game/CraftParts.hpp"
#include "Game/CraftSend.hpp"
#include "Game/ObjectRegistry.hpp"
#include "System/Heap.hpp"
#include "System/Str.hpp"

// The tables of virtual functions, and the type information behind the dynamic_cast.
extern const u32 lbl_7FDC29AC[];    // the craft's, with the weapons' part inside
extern const u32 lbl_7FDC2EEC[];    // the data's
extern const u32 lbl_80093468[2];   // PLAYERcraft
extern const u32 lbl_80093470[2];   // PLAYERcraftRudi

const Vec3 kRudiEyes = {0.0f, 0.71f, 3.2f};     // where the pilot's are, for a cockpit without a model

CraftEngine kRudiEngines[] = {
    {0, 0x19, 0.55f, {0}, true}, {0, 0x1A, 0.55f, {0}, true}, {0, 0x1B, 0.55f, {0}, true},
    {0, 0x1C, 0.6f, {0}, true}, {0, 0x1D, 0.6f, {0}, true}, {0, 0x1E, 0.75f, {0}, true},
    {0, 0x1F, 0.75f, {0}, true}, {0, 0x20, 0.75f, {0}, true}, {0, 0x21, 0.75f, {0}, true},
    {0, 0x22, 0.55f, {0}, true}, {0, 0x23, 0.55f, {0}, true}, {0, kNoBone, 0.0f, {0}, true},
};

RudiData::RudiData() {
#ifndef __MWERKS__          // that one does it by itself
    SetTable(this, 0, lbl_7FDC2EEC);
#endif
    RudiLoadData(this);
}

// The compiler's form of a destructor: kind says whether to free the memory as well.
RudiData* fn_7FC55E30(RudiData* data, s16 kind) {
    if (data) {
        SetTable(data, 0, lbl_7FDC2EEC);
        fn_7FC2F1AC(data, 0);
        if (kind > 0) MemDelete(data);
    }
    return data;
}

static inline f32 Third(f32 x) { return x / 3.0f; }

void RudiLoadData(RudiData* data) {
    SetMinSpeed(data, SpeedOf(data, 67.5f));
    SetBoostSpeed(data, SpeedOf(data, 126.0f));
    SetMaxSpeed(data, SpeedOf(data, 236.25f));
    SetX018(data, Third(data->GetMaxSpeed()));
    SetX01c(data, Third(GetX018(data)));
    SetX024(data, Third(-data->GetMaxSpeed()));
    data->x028_ = GetX024(data) / 8.0f;
    data->x02c_ = 40.0f;
    data->x034_ = 30.0f;
    data->x038_ = -360.0f;
    data->x03c_ = 360.0f;
    data->x044_ = 30.0f;
    data->x048_ = -60.0f;
    data->x04c_ = 60.0f;
    data->x0fc_ = 1;
    StrCopyN(data->mName, "rudi", sizeof(data->mName));
    data->mName[sizeof(data->mName) - 1] = 0;
    data->x0f4_ = 180.0f;
    data->x1d4_ = 50.0f;
    data->x1d8_ = -40.0f;
    data->x1dc_ = 15.0f;
    data->x1e0_ = -80.0f;
    data->x1e4_ = 80.0f;
    data->x1e8_ = 100.0f;
    data->x1ec_ = 100.0f;
    fn_7FC684C0(data, kCraftRudi);
}

void fn_7FC55FC4(Cockpit* cockpit) {
    if (cockpit) cockpit->Delete(1);
}

RudiCockpit* fn_7FC55FFC(RudiCockpit* cockpit, s16 kind) {
    if (cockpit) {
        SetTable(cockpit, 0x80, lbl_7FDC2E2C);
        cockpit->Close();
        fn_7FC2E090(cockpit, 0);
        if (kind > 0) WObjectFree(cockpit);
    }
    return cockpit;
}

bool RudiCockpitInit(RudiCockpit* cockpit) {
    fn_7FC2E0F4(cockpit);
    return true;
}

void RudiCockpitReset(RudiCockpit* cockpit) {
    fn_7FC2E27C(cockpit);
    if (cockpit->mModel) {
        Placement origin;
        Vec3 eyes;
        PlacementReset(&origin);
        ModelBonePos(&eyes, cockpit->mModel, &origin, 0xC);
        eyes.z += 0.01f;
        VecScale(&cockpit->x104_, &eyes, 1.0f);
    } else {
        VecScale(&cockpit->x104_, &kRudiEyes, 1.0f);
    }
    cockpit->mSwing = cockpit->mSteering = 0.0f;
    cockpit->mWings = 1.0f;
    cockpit->PoseModel();
    VecScale(&cockpit->mSwayLimit, &cockpit->mSwayLimit, 0.5f);
    const f32 speed = cockpit->mSwaySpeed;
    cockpit->mSwaySpeed = 0.5f * speed;
}

void RudiCockpitSetCraft(RudiCockpit* cockpit, Craft* craft) {
    cockpit->mCraft = static_cast<Rudi*>(fn_8004DDF8(craft, 0x80, lbl_80093470, lbl_80093468, 0));
}

void RudiCockpitPoseModel(RudiCockpit* cockpit) {
    fn_7FC99AC0(cockpit->mPose, 0x14, cockpit->mWings);
    fn_7FC99AC0(cockpit->mPose, 0xC, cockpit->mSteering);
    fn_7FC99AC0(cockpit->mPose, 0x10, cockpit->mSwing);
    fn_7FC99AE8(cockpit->mPose);
}

static inline bool Near(f32 a, f32 b, f32 most) { return fn_7FC8F99C(a, b, most); }

void RudiCockpitUpdate(RudiCockpit* cockpit) {
    if (InCockpit()) {
        bool changed = false;
        const f32 shown = cockpit->mWings;
        if (!Near(cockpit->mCraft->WingPosition(), shown, 1e-6f)) {
            cockpit->mWings = cockpit->mCraft->WingPosition();
            changed = true;
        }
        if (!Near(cockpit->mCraft->mSteering.GetValue(), cockpit->mSteering, 1e-6f)) {
            cockpit->mSteering = cockpit->mCraft->mSteering.GetValue();
            changed = true;
        }
        if (!Near(cockpit->mCraft->mSwing, cockpit->mSwing, 1e-6f)) {
            cockpit->mSwing = cockpit->mCraft->mSwing;
            changed = true;
        }
        if (changed) cockpit->PoseModel();
    }
}

f32 RudiWingPosition(Rudi* craft) { return craft->mWingPosition; }

Rudi* fn_7FC56374(Rudi* craft, s16 kind) {
    if (craft) {
        SetCraftTables(craft, lbl_7FDC29AC);
        craft->Shutdown();
        if (&craft->mLasers) LasersDelete(&craft->mLasers, 0);
        CraftDtor(craft, 0);
        if (kind > 0) WObjectFree(craft);
    }
    return craft;
}

extern const u32 lbl_7FDC2FE8[], lbl_7FDC3050[];        // the effects'
extern const u32 lbl_7FDC30E0[];                        // the missiles'

// A Rudi as its constructor sees it. The craft comes first as a member: as a base class with virtual functions it would
// make this compiler set the tables by itself, and only after the parts.
struct NewRudi {
    Craft mCraft;
    CraftGlow mGlow;
    CraftPlasma mPlasma;
    Glide mSteering;
    f32 mSwing;
    bool mWingsOpen;
    f32 mWingTime;
    Glide mThrottle;
    f32 mSwingAngle;
    f32 mWingPosition;
    RudiLasers mLasers;
    NewMissiles mMissiles;

    // The base classes of the parts set their tables first.
    NewRudi() {
        SetCraftTables(&mCraft, lbl_7FDC29AC);
        mGlow.mTable = lbl_7FDBF40C;
        mGlow.mTable = lbl_7FDBF3FC;
        mGlow.x250_ = true;
        mGlow.mTable = lbl_7FDC3050;
        mPlasma.mTable = lbl_7FDBF3C0;
        mPlasma.mTable = lbl_7FDBF3B0;
        mPlasma.mTable = lbl_7FDC2FE8;
        RudiLasers* lasers = &mLasers;
        LasersInit(lasers, &mCraft);
        mMissiles.mTable = lbl_7FDBE8D4;
        mMissiles.mTable = lbl_7FDC30E0;
        mCraft.mClass = kCraftRudi;
    }

    static void* operator new(unsigned long size)              // only declared, as in Craft
#ifdef __MWERKS__
        ;
#else
        { return _ZN7CockpitnwEm(size); }
#endif
};
CHECK_SIZEOF(NewRudi, sizeof(Rudi));

Craft* RudiCreate() {
    NewRudi* craft = new NewRudi;
    craft->mCraft.Init();
    return &craft->mCraft;
}

void fn_7FC564FC(Craft* craft) {
    if (craft) craft->Delete(1);
}

void RudiSetEngines(Rudi* craft) {
    craft->mEngines = kRudiEngines;
    const CraftEngine* engine = craft->mEngines;
    s32 count = 0;
    while (engine->mBone != kNoBone) {
        engine++;
        count++;
    }
    craft->mNumEngines = count;
}

void RudiEngineSound(Rudi* craft) {
    fn_7FD4F1C0(&craft->mEngine, 0x7B, 0x7A, InCockpit(), craft->GetData()->GetMinSpeed(), craft->GetData()->GetMaxSpeed());
}

void RudiReset(Rudi* craft, u32 what) {
    CraftReset(craft, what);
    if (what & 2) {
        craft->mWingsOpen = true;
        craft->mWingTime = 0.0f;
        craft->mWingPosition = 1.0f;
        craft->mSwing = 0.0f;
        GlideStart(&craft->mSteering, 0.0f, 0.0f, 0.5f, 7, 0);
        GlideStart(&craft->mThrottle, 0.0f, 0.0f, 0.5f, 7, 0);
        craft->mSwingAngle = 0.0f;
        craft->PoseModel();
    }
}

void RudiMakeCockpit(Rudi* craft) {
    gObjectPriority = 15;
    RudiCockpit* cockpit = new RudiCockpit;
    cockpit->Init();
    craft->mCockpit = cockpit;
    craft->mCockpit->SetCraft(craft);
}

void RudiSetGlow(Rudi* craft) {
    if (!craft->WingsMoving() || craft->mWingsOpen)
        fn_7FC31D30(craft);
    else
        craft->x6cc_ = 1.5f * craft->GetData()->GetMaxSpeed();
}

bool RudiWingsMoving(Rudi* craft) { return !craft->WingsOpen() && !craft->WingsClosed(); }

bool RudiWingsClosed(Rudi* craft) { return !craft->mWingsOpen && 0.0f == craft->mWingTime; }

bool RudiWingsOpen(Rudi* craft) { return craft->mWingsOpen && 0.0f == craft->mWingTime; }

// The wings open before the craft can fire.
void RudiCheckWings(Rudi* craft) {
    if (craft->x19c_() || (craft->GetInput()->Button(craft->GetInput()->mWingsMask) && !craft->WingsMoving() && craft->WingsClosed()))
        RudiMoveWings(craft);
    if (!craft->WingsMoving() && craft->WingsClosed() && craft->GetInput()->Pressed(craft->GetInput()->x104_))
        RudiMoveWings(craft);
}

void RudiPoseModel(Rudi* craft) {
    fn_7FC99AC0(craft->mPose, 0xC, craft->mWingPosition);
    fn_7FC99AC0(craft->mPose, 8, 1.0f - craft->mWingPosition);
    fn_7FC99AC0(craft->mPose, 4, craft->mSteering.GetValue());
    fn_7FC99AE8(craft->mPose);
}

void RudiMoveWings(Rudi* craft) {
    craft->mWingsOpen = !craft->mWingsOpen;
    if (!craft->WingsMoving()) {
        if (!lbl_80095DC8->InCockpit())
            fn_7FD512F8(craft->mWingsOpen ? 0x80 : 0x82, &craft->mPlace, 0);
        else
            fn_7FD5123C(craft->mWingsOpen ? 0x81 : 0x83, 0x40);
        if (!craft->mWingsOpen) {
            if (!lbl_80095DC8->InCockpit())
                fn_7FD512F8(0x84, &craft->mPlace, 0);
            else
                fn_7FD5123C(0x85, 0x40);
            CraftRumble(craft, 8);
        }
        craft->mWingTime = 2.0f;
    } else {
        craft->mWingTime = 2.0f - craft->mWingTime;
    }
}

static inline f32 WingTimePart(const Rudi* craft) { return craft->mWingTime / 2.0f; }

// 0 to 1 and back
static inline f32 Wave(f32 angle) {
    const f32 sine = fn_80053A18(angle);
    return 0.5f + 0.5f * sine;
}

static inline f32 Lerp(f32 a, f32 b, f32 t) { return a + t * (b - a); }

static inline f32 EaseFactor(f32 t) { return (3.0f - 2.0f * t) * t; }
static inline f32 EaseInOut(f32 t) { return t * EaseFactor(t); }

// Half a second for a way of 1.
static inline void Follow(Glide* glide, f32 to, s32 curve) {
    if (!Near(glide->GetTo(), to, 0.05f))
        GlideStart(glide, glide->GetValue(), to, 0.5f * FAbs(glide->GetValue() - to), curve, 0);
    GlideUpdate(glide, gObjectDelta);
}

void RudiUpdateWings(Rudi* craft) {
    const f32 before = craft->GetWingPosition();
    if (craft->WingsMoving()) {
        f32 position;
        if (craft->mWingsOpen)
            position = 1.0f - WingTimePart(craft);
        else
            position = WingTimePart(craft);
        craft->x484_ = 1.0f + 0.5f * (1.0f - position);
        craft->x6dc_ = Lerp(0.8f * craft->GetData()->X05c(), craft->GetData()->X05c(), position);
        craft->mWingTime -= gObjectDelta;
        if (craft->mWingTime <= 0.0f) craft->mWingTime = 0.0f;
        craft->WeaponsDisable();
        craft->x6fb_ = false;
        craft->mWingPosition = position;
    } else if (craft->WingsOpen()) {
        craft->x484_ = 1.0f;
        craft->x6dc_ = craft->GetData()->X05c();
        craft->WeaponsEnable();
        craft->x6fb_ = true;
        craft->mWingPosition = 1.0f;
    } else {
        craft->x484_ = 1.5f;
        craft->x6dc_ = 0.8f * craft->GetData()->X05c();
        craft->WeaponsDisable();
        craft->x6fb_ = false;
        craft->mWingPosition = 0.0f;
    }

    bool changed = false;
    if (!Near(craft->GetWingPosition(), before, 1e-6f)) changed = true;

    f32 steering;
    if (craft->x1f4_() || craft->GetState() == 6) {
        steering = 0.0f;
        craft->mSwing = 0.0f;
    } else {
        f32 stick = fn_7FC2EA70(craft->GetInput(), craft->GetInput()->mAxis);
        if (stick < -1.0f) stick = -1.0f;
        if (stick > 1.0f) stick = 1.0f;
        if (stick < 0.0f)
            steering = -EaseInOut(-stick);
        else
            steering = EaseInOut(stick);

        const f32 least = craft->x23c_();
        const f32 range = craft->x234_() - least;
        f32 speed = (craft->mPlace.x3c_ - craft->x23c_()) / range;
        if (speed < 0.0f)
            speed = 0.0f;
        else if (speed > 1.0f)
            speed = 1.0f;
        const f32 throttle = speed + craft->X484();
        Follow(&craft->mThrottle, throttle, 0);
        craft->mSwingAngle += 2.0f * gObjectDelta * (1.0f + craft->mThrottle.GetValue());
        craft->mSwing = Wave(craft->mSwingAngle);
    }

    steering *= -1.0f;
    const f32 last = craft->mSteering.GetValue();
    Follow(&craft->mSteering, steering, 7);
    if (!Near(craft->mSteering.GetValue(), last, 1e-6f)) changed = true;
    if (changed) craft->PoseModel();
}

void RudiCloseWings(Rudi* craft) {
    craft->mHealth.x34_();
    if (craft->WingsOpen() || (craft->WingsMoving() && craft->mWingsOpen)) RudiMoveWings(craft);
}

void RudiSend(Rudi* craft, u32 what, const Placement* to) {
    SendCraft(craft, what, to);
    craft->mWingsOpen = false;
    craft->mWingPosition = 0.0f;
    craft->PoseModel();
    RudiMoveWings(craft);
}

f32 fn_7FC57184(Rudi* craft) {
    if (craft->X484() > 1.0f) return 1.0f + 1.1f * craft->X484();
    return 1.0f + (craft->GetSpeed() - craft->GetData()->GetMinSpeed()) / (craft->GetData()->GetMaxSpeed() - craft->GetData()->GetMinSpeed());
}

f32 fn_7FC571C8(Rudi* craft) {
    if (!craft->mInput->Button(craft->mInput->mWingsMask)) return craft->GetData()->X1d4();
    f32 speed = (craft->GetSpeed() - craft->GetData()->GetMinSpeed()) / (craft->GetData()->GetBoostSpeed() - craft->GetData()->GetMinSpeed());
    if (speed < 0.5f) speed = 0.5f;
    if (speed > 1.0f) speed = 1.0f;
    return speed * craft->GetData()->X1d4();
}

static inline void SetVec(Vec3* v, f32 x, f32 y, f32 z) {
    v->x = x;
    v->y = y;
    v->z = z;
}

void RudiView1(Rudi* craft, ViewOffset* view) {
    SetVec(&view->mTarget, 0.0f, 0.0f, 0.0f);
    SetVec(&view->mPos, 0.0f, 1.55f, -5.25f);
    view->x1c_ = 400.0f;
    view->x30_ = craft->x30c_();
    view->mKind = 0x27;
}

void RudiView2(Rudi* craft, ViewOffset* view) {
    SetVec(&view->mTarget, 0.0f, 1.7f, 30.0f);
    SetVec(&view->mPos, 0.0f, 2.5f, -6.0f);
    view->x1c_ = 234.0f;
    view->x30_ = craft->x30c_();
    view->mKind = 0x27;
}

void RudiView3(Rudi* craft, ViewOffset* view) {
    SetVec(&view->mTarget, 0.0f, Scaled(1.0546875f), Scaled(67.5f));
    SetVec(&view->mPos, 0.0f, Scaled(6.328125f), Scaled(-50.625f));
    view->x1c_ = 270.4f;
    view->x30_ = craft->x30c_();
    view->mKind = 0x27;
}

bool fn_7FC573B8(Rudi*) { return false; }

bool RudiWingsOpening(Rudi* craft) { return craft->WingsMoving() && craft->mWingsOpen; }

bool RudiWingsClosing(Rudi* craft) { return craft->WingsMoving() && !craft->mWingsOpen; }

// The table of the weapons' part leads here: the compiler's steps from that part to the whole craft. The functions
// themselves are in Game/RudiWeapons.cpp.
static inline Rudi* Whole(CraftHealth* weapons) {
    return reinterpret_cast<Rudi*>(reinterpret_cast<u8*>(weapons) - 0xE0);
}

void fn_7FC57480(CraftHealth* weapons) { RudiForgetTargets(Whole(weapons)); }
bool fn_7FC57488(CraftHealth* weapons, u32* targets, u32* count) { return RudiTargets(Whole(weapons), targets, count); }
f32 fn_7FC57490(CraftHealth* weapons) { return RudiLaserCharge(Whole(weapons)); }
void fn_7FC57498(CraftHealth* weapons, s32 r4) { RudiWeaponsDraw(Whole(weapons), r4); }
bool fn_7FC574A0(CraftHealth* weapons) { return RudiWeaponsEnable(Whole(weapons)); }
bool fn_7FC574A8(CraftHealth* weapons) { return RudiWeaponsDisable(Whole(weapons)); }
void fn_7FC574B0(CraftHealth* weapons, f32 dt) { RudiWeaponsUpdate(Whole(weapons), dt); }
void fn_7FC574B8(CraftHealth* weapons, u32 slot, bool level) { RudiWeaponsReset(Whole(weapons), slot, level); }
void fn_7FC574C0(CraftHealth* weapons) { RudiWeaponsLock(Whole(weapons)); }
void fn_7FC574C8(CraftHealth* weapons) { RudiWeaponsUnlock(Whole(weapons)); }
u32 fn_7FC574D0(CraftHealth* weapons) { return RudiMissileSlot(Whole(weapons)); }
void fn_7FC574D8(CraftHealth* weapons, u32 slot) { RudiSetMissileSlot(Whole(weapons), slot); }
s32 fn_7FC574E0(CraftHealth* weapons) { return RudiMissilesLeft(Whole(weapons)); }
void fn_7FC574E8(CraftHealth* weapons, s32 count) { RudiSetMissilesLeft(Whole(weapons), count); }
void fn_7FC574F0(CraftHealth* weapons, s32 count) { RudiSetMissiles(Whole(weapons), count); }
void fn_7FC574F8(CraftHealth* weapons) { RudiWeaponsDrop(Whole(weapons)); }
void fn_7FC57500(CraftHealth* weapons, u32 slot, bool level) { RudiWeaponsLoad(Whole(weapons), slot, level); }
