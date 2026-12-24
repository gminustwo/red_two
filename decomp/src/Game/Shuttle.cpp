#include "Game/Shuttle.hpp"

#include "Engine/Math.hpp"
#include "Engine/ModelPackage.hpp"
#include "Engine/Placement.hpp"
#include "Engine/Vec.hpp"
#include "Game/CraftBase.hpp"
#include "Game/CraftCamera.hpp"
#include "Game/CraftNumbers.hpp"
#include "Game/CraftParts.hpp"
#include "Game/CraftSend.hpp"
#include "Game/Game.hpp"
#include "Game/ObjectRegistry.hpp"
#include "System/Heap.hpp"
#include "System/Str.hpp"

// The tables of virtual functions, and the type information behind lbl_80093510 and lbl_80093518.
extern const u32 lbl_7FDC3C64[];    // the data's
extern const u32 lbl_80093510[2];   // PLAYERcraft
extern const u32 lbl_80093518[2];   // PLAYERcraftShuttle

static inline f32 ToDegrees(f32 radians) { return 57.29578f * radians; }
static inline f32 ToRadians(f32 degrees) { return 0.017453292f * degrees; }

static inline bool Near(f32 a, f32 b) { return fn_7FC8F99C(a, b, 1e-6f); }

ShuttleData::ShuttleData() {
#ifndef __MWERKS__          // that one does it by itself
    SetTable(this, 0, lbl_7FDC3C64);
#endif
    ShuttleLoadData(this);
}

// The compiler's form of a destructor: kind says whether to free the memory as well.
ShuttleData* fn_7FC582FC(ShuttleData* data, s16 kind) {
    if (data) {
        SetTable(data, 0, lbl_7FDC3C64);
        fn_7FC2F1AC(data, 0);
        if (kind > 0) MemDelete(data);
    }
    return data;
}

static inline f32 Half(f32 x) { return x / 2.0f; }
static inline f32 Quarter(f32 x) { return x / 4.0f; }

// Either side can fly it.
void ShuttleLoadData(ShuttleData* data) {
    if (gGame.mMission == 0x10 || gGame.mMission == 0x11)
        data->mSide = kSideEmpire;
    else
        data->mSide = kSideRebels;
    SetMinSpeed(data, SpeedOf(data, 45.0f));
    SetMaxSpeed(data, SpeedOf(data, 101.25f));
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
    StrCopyN(data->mName, "shuttle", sizeof(data->mName));
    data->mName[sizeof(data->mName) - 1] = 0;
    data->x0f4_ = 180.0f;
    data->x1d4_ = 50.0f;
    data->x1d8_ = -40.0f;
    data->x1dc_ = 15.0f;
    data->x1e0_ = -110.0f;
    data->x1e4_ = 50.0f;
    data->x1e8_ = 100.0f;
    data->x1ec_ = 100.0f;
    fn_7FC684C0(data, kCraftShuttle);
}

void fn_7FC584D4(Cockpit* cockpit) {
    if (cockpit) cockpit->Delete(1);
}

ShuttleCockpit* fn_7FC5850C(ShuttleCockpit* cockpit, s16 kind) {
    if (cockpit) {
        SetTable(cockpit, 0x80, lbl_7FDC3BA0);
        cockpit->Close();
        fn_7FC2E090(cockpit, 0);
        if (kind > 0) WObjectFree(cockpit);
    }
    return cockpit;
}

bool ShuttleCockpitInit(ShuttleCockpit* cockpit) {
    fn_7FC2E0F4(cockpit);
    return true;
}

extern const Vec3 lbl_7FDC3100;     // 0, 0.71, 3.2

void ShuttleCockpitReset(ShuttleCockpit* cockpit) {
    fn_7FC2E27C(cockpit);
    cockpit->mTurretPitch = cockpit->mTurretYaw = 0.0f;
    if (cockpit->mModel) {
        Placement origin;
        Vec3 eyes;
        PlacementReset(&origin);
        ModelBonePos(&eyes, cockpit->mModel, &origin, 0x14);
        VecScale(&cockpit->x104_, &eyes, 1.0f);
    } else {
        VecScale(&cockpit->x104_, &lbl_7FDC3100, 1.0f);
    }
    cockpit->mWings = 1.0f;
    cockpit->PoseModel();
}

void ShuttleCockpitSetCraft(ShuttleCockpit* cockpit, Craft* craft) {
    cockpit->mCraft = static_cast<Shuttle*>(fn_8004DDF8(craft, 0x80, lbl_80093518, lbl_80093510, 0));
}

void ShuttleCockpitPose(ShuttleCockpit* cockpit) {
    fn_7FC99AC0(cockpit->mPose, 8, cockpit->mWings);
    fn_7FC99AC0(cockpit->mPose, 0x14, cockpit->mTurretPitch);
    fn_7FC99AC0(cockpit->mPose, 0x18, cockpit->mTurretYaw);
    fn_7FC99AE8(cockpit->mPose);
}

void ShuttleCockpitUpdate(ShuttleCockpit* cockpit) {
    if (InCockpit()) {
        bool changed = false;
        if (!Near(cockpit->mCraft->WingPosition(), cockpit->mWings)) {
            cockpit->mWings = cockpit->mCraft->WingPosition();
            changed = true;
        }
        cockpit->mTurretYaw = ToRadians(cockpit->mCraft->GetTurret(0)->mYaw);
        cockpit->mTurretPitch = ToRadians(cockpit->mCraft->GetTurret(0)->mPitch);
        if ((cockpit->mCraft->GetStatus() & 0x2000) || changed) cockpit->PoseModel();
    }
}

f32 ShuttleWingPosition(Shuttle* craft) { return craft->mWingPosition; }

extern const u32 lbl_7FDC3708[];    // the craft's table, with the weapons' part inside

Shuttle* fn_7FC58850(Shuttle* craft, s16 kind) {
    if (craft) {
        SetCraftTables(craft, lbl_7FDC3708);
        craft->Shutdown();
        if (&craft->mLasers) LasersDelete(&craft->mLasers, 0);
        CraftDtor(craft, 0);
        if (kind > 0) WObjectFree(craft);
    }
    return craft;
}

extern const u32 lbl_7FDC3DF4[], lbl_7FDC3E60[];        // the effects'
extern const u32 lbl_7FDC3AAC[], lbl_7FDD15D0[];        // the lights' base classes
extern const u32 lbl_7FDC3D84[];                        // the lights'
extern const u32 lbl_7FDC3F14[];                        // the missiles'

// A shuttle as its constructor sees it. The craft comes first as a member: as a base class with virtual functions it would
// make this compiler set the tables by itself, and only after the parts.
struct NewShuttle {
    Craft mCraft;
    CraftGlow mGlow;
    CraftFlames mPlasma;
    NewGlowLights mLights;
    f32 xa78_;
    f32 xa7c_;
    LoopSound mSound;
    bool mWingsOpen;
    f32 mWingTime;
    f32 mWingPosition;
    ShuttleLasers mLasers;
    NewMissiles mMissiles;

    // The base classes of the parts set their tables first.
    NewShuttle() {
        SetCraftTables(&mCraft, lbl_7FDC3708);
        mGlow.mTable = lbl_7FDBF40C;
        mGlow.mTable = lbl_7FDBF3FC;
        mGlow.x250_ = true;
        mGlow.mTable = lbl_7FDC3E60;
        mPlasma.mTable = lbl_7FDBF3C0;
        mPlasma.mTable = lbl_7FDBF3B0;
        mPlasma.mTable = lbl_7FDC3DF4;
        mLights.mTable = lbl_7FDC3AAC;
        mLights.mReady = false;
        mLights.mTable = lbl_7FDD15D0;
        mLights.mTable = lbl_7FDC3D84;
        mSound.Init();
        ShuttleLasers* lasers = &mLasers;
        LasersInit(lasers, &mCraft);
        mMissiles.mTable = lbl_7FDBE8D4;
        mMissiles.mTable = lbl_7FDC3F14;
        mCraft.mClass = kCraftShuttle;
    }

    static void* operator new(unsigned long size)              // only declared, as in Craft
#ifdef __MWERKS__
        ;
#else
        { return _ZN7CockpitnwEm(size); }
#endif
};
CHECK_SIZEOF(NewShuttle, sizeof(Shuttle));

Craft* ShuttleCreate() {
    NewShuttle* craft = new NewShuttle;
    craft->mCraft.Init();
    return &craft->mCraft;
}

void fn_7FC58A34(Craft* craft) {
    if (craft) craft->Delete(1);
}

extern const CraftEngine lbl_7FDC310C[];

void ShuttleSetEngines(Shuttle* craft) {
    craft->mEngines = lbl_7FDC310C;
    const CraftEngine* engine;
    s32 count = 0;
    for (engine = craft->mEngines; engine->mBone != 0xFFFFFFFF; count++) engine++;
    craft->mNumEngines = count;
}

static inline bool SeenFromInside() { return lbl_80095DC8->InCockpit(); }

void ShuttleStartSound(Shuttle* craft) {
    fn_7FD4F1C0(&craft->mEngine, 0x61, 0x60, SeenFromInside(), craft->GetData()->GetMinSpeed(),
                craft->GetData()->GetMaxSpeed());
    TieSoundStart(&craft->mSound, craft, 0x88);
}

void ShuttleStopSound(Shuttle* craft) {
    CraftStopSound(craft);
    fn_7FD4E02C(&craft->mSound);
}

void ShuttleReset(Shuttle* craft, u32 what) {
    CraftReset(craft, what);
    if (what & 2) {
        craft->mWingsOpen = true;
        craft->mWingTime = 0.0f;
        craft->mWingPosition = 1.0f;
        craft->mTurrets[0].mBone = 0x2E;
        craft->mTurrets[0].mLimit = 0.62f;
        craft->mTurrets[0].mPitchBone = 0x34;
        craft->mTurrets[0].mYawBone = 0x30;
        craft->PoseModel();
    }
}

void ShuttleMakeCockpit(Shuttle* craft) {
    gObjectPriority = 15;
    ShuttleCockpit* cockpit = new ShuttleCockpit;
    cockpit->Init();
    craft->mCockpit = cockpit;
    craft->mCockpit->SetCraft(craft);
}

void ShuttleSetX6cc(Shuttle* craft) {
    if (!craft->WingsMoving() || craft->mWingsOpen)
        fn_7FC31D30(craft);
    else
        craft->x6cc_ = 1.8f * craft->GetData()->GetMaxSpeed();
}

bool ShuttleWingsMoving(Shuttle* craft) { return !craft->WingsOpen() && !craft->WingsClosed(); }
bool ShuttleWingsClosed(Shuttle* craft) { return !craft->mWingsOpen && craft->mWingTime == 0.0f; }
bool ShuttleWingsOpen(Shuttle* craft) { return craft->mWingsOpen && craft->mWingTime == 0.0f; }

void ShuttleControlWings(Shuttle* craft) {
    if (craft->GetInput()->Button(craft->GetInput()->mWingsMask) && !craft->WingsMoving() && craft->WingsOpen())
        ShuttleMoveWings(craft);
    if ((craft->x19c_() && !craft->WingsMoving() && !craft->WingsOpen()) ||
        (craft->GetInput()->Button(craft->GetInput()->mWingsMask) && !craft->WingsMoving() && craft->WingsOpen()))
        ShuttleMoveWings(craft);
}

void ShuttlePoseModel(Shuttle* craft) {
    fn_7FC99AC0(craft->mPose, 0x1C, craft->mWingPosition);
    for (u32 i = 0; i < craft->NumTurrets(); i++) {
        fn_7FC99AC0(craft->mPose, craft->mTurrets[i].mPitchBone, ToRadians(craft->mTurrets[i].mPitch));
        fn_7FC99AC0(craft->mPose, craft->mTurrets[i].mYawBone, ToRadians(craft->mTurrets[i].mYaw));
    }
    fn_7FC99AE8(craft->mPose);
}

u32 ShuttleNumTurrets(Shuttle*) { return 1; }

// Opens or closes the wings.
static inline void MoveWings(Shuttle* craft) {
    craft->mWingsOpen = !craft->mWingsOpen;
    if (!craft->WingsMoving()) {
        if (!lbl_80095DC8->InCockpit())
            fn_7FD512F8(craft->mWingsOpen ? 0x68 : 0x66, &craft->mPlace, 0);
        else
            fn_7FD512F8(craft->mWingsOpen ? 0x69 : 0x67, &craft->mPlace, 0);
        if (craft->mWingsOpen) CraftRumble(craft, 8);
        craft->mWingTime = 1.0f;
    } else {
        craft->mWingTime = 1.0f - craft->mWingTime;
    }
}

void ShuttleMoveWings(Shuttle* craft) { MoveWings(craft); }

static inline void Limit(f32* x, f32 low, f32 high) {
    if (*x < low) *x = low;
    if (*x > high) *x = high;
}

static inline f32 Lerp(f32 a, f32 b, f32 t) { return a + t * (b - a); }

// The wings, then the turret.
void ShuttleUpdate(Shuttle* craft) {
    Placement base, muzzle;
    Vec3 angles;
    bool moved = false;
    const f32 before = craft->GetWingPosition();
    if (craft->WingsMoving()) {
        const f32 position = craft->mWingsOpen ? 1.0f - craft->mWingTime : craft->mWingTime;
        craft->x484_ = 1.0f + 0.8f * position;
        craft->x6dc_ = Lerp(0.8f * craft->GetData()->X05c(), craft->GetData()->X05c(), position);
        craft->mWingTime -= gObjectDelta;
        if (craft->mWingTime <= 0.0f) craft->mWingTime = 0.0f;
        craft->x6fb_ = false;
        craft->mWingPosition = position;
    } else if (craft->WingsOpen()) {
        craft->x484_ = 1.8f;
        craft->x6dc_ = 0.8f * craft->GetData()->X05c();
        craft->x6fb_ = false;
        craft->mWingPosition = 1.0f;
    } else {
        craft->x484_ = 1.0f;
        craft->x6dc_ = craft->GetData()->X05c();
        craft->x6fb_ = true;
        craft->mWingPosition = 0.0f;
    }

    ModelBonePlace(&base, craft->mModel, &craft->mPlace, craft->mTurrets[0].mBone);
    craft->TurretMuzzle(0, &muzzle);
    craft->TurretAim(craft->TurretTarget(&muzzle, 0), &muzzle, &base, &angles);
    angles.x *= -1.0f;
    Limit(&angles.x, -ToDegrees(craft->mTurrets[0].mLimit), ToDegrees(craft->mTurrets[0].mLimit));
    Limit(&angles.y, -ToDegrees(craft->mTurrets[0].mLimit), ToDegrees(craft->mTurrets[0].mLimit));
    if (ShuttleTurnTurret(craft, &angles, craft->mTurrets)) moved = true;
    if (!Near(craft->GetWingPosition(), before) || moved || (craft->GetStatus() & 0x2000)) {
        craft->mStatus |= 0x2000;
        craft->PoseModel();
    }
}

// The turret points backwards.
void ShuttleTurretMuzzle(Shuttle* craft, u32 turret, Placement* out) {
    *out = craft->mPlace;
    VecNeg(reinterpret_cast<Vec3*>(out->mAxes[2]), reinterpret_cast<Vec3*>(out->mAxes[2]));
    VecNeg(reinterpret_cast<Vec3*>(out->mAxes[0]), reinterpret_cast<Vec3*>(out->mAxes[0]));
    ModelBonePos(&out->mPos, craft->mModel, &craft->mPlace, craft->mTurrets[turret].mBone);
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

// Turns the turret towards where it should point; whether it had to.
bool ShuttleTurnTurret(Shuttle*, const Vec3* angles, CraftTurret* turret) {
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

void ShuttleCloseWings(Shuttle* craft) {
    craft->mHealth.x34_();
    if (craft->WingsOpen() || (craft->WingsMoving() && craft->mWingsOpen)) MoveWings(craft);
}

void ShuttleSend(Shuttle* craft, u32 what, const Placement* to) {
    SendCraft(craft, what, to);
    craft->mWingsOpen = false;
    craft->mWingPosition = 0.0f;
    craft->PoseModel();
    MoveWings(craft);
}

static inline void SetVec(Vec3* v, f32 x, f32 y, f32 z) {
    v->x = x;
    v->y = y;
    v->z = z;
}

// That the number is a sum shows in its last digit and in the stack frame, as in BWingView1; the two parts are a guess.
static inline f32 Raised(f32 y, f32 by) { return y + by; }

void ShuttleView1(Shuttle* craft, ViewOffset* view) {
    SetVec(&view->mTarget, 0.0f, 0.0f, 0.0f);
    SetVec(&view->mPos, 0.0f, Raised(Scaled(2.53125f), Scaled(0.2109375f)), -30.0f);
    view->x1c_ = 312.0f;
    view->x30_ = craft->x30c_();
    view->mKind = 0x27;
}

void ShuttleView2(Shuttle* craft, ViewOffset* view) {
    SetVec(&view->mTarget, 0.0f, 3.0f, 31.0f);
    SetVec(&view->mPos, 0.0f, 5.0f, -65.0f);
    view->x1c_ = 312.0f;
    view->x30_ = craft->x30c_();
    view->mKind = 0x27;
}

void ShuttleView3(Shuttle* craft, ViewOffset* view) {
    SetVec(&view->mTarget, 0.0f, Scaled(1.0546875f), Scaled(56.25f));
    SetVec(&view->mPos, 0.0f, Scaled(4.921875f), Scaled(-100.0f));
    view->x1c_ = 273.0f;
    view->x30_ = craft->x30c_();
    view->mKind = 0x27;
}

void ShuttleCraftUpdate(Shuttle* craft) {
    CraftUpdate(craft);
    TieSoundUpdate(&craft->mSound, craft, &craft->mPlace);
}

bool fn_7FC59C58(Shuttle*) { return false; }

bool ShuttleWingsOpening(Shuttle* craft) { return craft->WingsMoving() && craft->mWingsOpen; }

bool ShuttleWingsClosing(Shuttle* craft) { return craft->WingsMoving() && !craft->mWingsOpen; }

bool fn_7FC59D20(Shuttle*) { return false; }

// The table of the weapons' part leads here: the compiler's steps from that part to the whole craft. The functions
// themselves are in Game/ShuttleWeapons.cpp.
static inline Shuttle* Whole(CraftHealth* weapons) {
    return reinterpret_cast<Shuttle*>(reinterpret_cast<u8*>(weapons) - 0xE0);
}

void fn_7FC59D28(CraftHealth* weapons) { ShuttleForgetTargets(Whole(weapons)); }
bool fn_7FC59D30(CraftHealth* weapons, u32* targets, u32* count) { return ShuttleTargets(Whole(weapons), targets, count); }
f32 fn_7FC59D38(CraftHealth* weapons) { return ShuttleLaserCharge(Whole(weapons)); }
void fn_7FC59D40(CraftHealth* weapons, u32 r4) { ShuttleDrawMarks(Whole(weapons), r4); }
bool fn_7FC59D48(CraftHealth* weapons) { return ShuttleWeaponsEnable(Whole(weapons)); }
bool fn_7FC59D50(CraftHealth* weapons) { return ShuttleWeaponsDisable(Whole(weapons)); }
void fn_7FC59D58(CraftHealth* weapons, f32 dt) { ShuttleWeaponsUpdate(Whole(weapons), dt); }
void fn_7FC59D60(CraftHealth* weapons, u32 slot, u8 link) { ShuttleWeaponsReset(Whole(weapons), slot, link); }
void fn_7FC59D68(CraftHealth* weapons) { ShuttleWeaponsLock(Whole(weapons)); }
void fn_7FC59D70(CraftHealth* weapons) { ShuttleWeaponsUnlock(Whole(weapons)); }
s32 fn_7FC59D78(CraftHealth* weapons) { return ShuttleGetSlot(Whole(weapons)); }
void fn_7FC59D80(CraftHealth* weapons, u32 slot) { ShuttleSetSlot(Whole(weapons), slot); }
void fn_7FC59D88(CraftHealth* weapons) { ShuttleWeaponsClose(Whole(weapons)); }
void fn_7FC59D90(CraftHealth* weapons, u32 slot, u8 link) { ShuttleWeaponsInit(Whole(weapons), slot, link); }

void fn_7FC59D98(CraftGlow* glow) { fn_7FC3DAAC(glow); }
