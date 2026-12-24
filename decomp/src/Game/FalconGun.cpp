#include "Game/FalconGun.hpp"

#include "Engine/Camera.hpp"
#include "Engine/Math.hpp"
#include "Engine/ModelPackage.hpp"
#include "Engine/Placement.hpp"
#include "Engine/Vec.hpp"
#include "Game/Craft.hpp"
#include "Game/CraftBase.hpp"
#include "Game/CraftCamera.hpp"
#include "Game/CraftNumbers.hpp"
#include "Game/CraftParts.hpp"
#include "Game/Game.hpp"
#include "Game/ObjectRegistry.hpp"
#include "System/Heap.hpp"
#include "System/Str.hpp"

// The tables of virtual functions, and the type information behind lbl_80093350 and lbl_80093358.
extern const u32 lbl_7FDC17A0[];    // the craft's, with the weapons' part inside
extern const u32 lbl_7FDC1C44[];    // the data's
extern const u32 lbl_7FDC1CFC[];    // the missiles'
extern const u32 lbl_80093350[2];   // PLAYERcraft
extern const u32 lbl_80093358[2];   // PLAYERcraftFalconGun


const CraftEngine lbl_7FDC16E4[] = {{0, kNoBone, 0.0f, {{0.0f, 0.0f, 0.0f}, {0.0f, 0.0f, 0.0f}}, true}};

static inline f32 ToRadians(f32 degrees) { return 0.017453292f * degrees; }

static inline bool Near(f32 a, f32 b) { return fn_7FC8F99C(a, b, 1e-6f); }

FalconGunData::FalconGunData() {
#ifndef __MWERKS__          // that one does it by itself
    SetTable(this, 0, lbl_7FDC1C44);
#endif
    FalconGunLoadData(this);
}

// The compiler's form of a destructor: kind says whether to free the memory as well.
FalconGunData* fn_7FC528F8(FalconGunData* data, s16 kind) {
    if (data) {
        SetTable(data, 0, lbl_7FDC1C44);
        fn_7FC2F1AC(data, 0);
        if (kind > 0) MemDelete(data);
    }
    return data;
}

static inline f32 Third(f32 x) { return x / 3.0f; }
static inline f32 Eighth(f32 x) { return x / 8.0f; }

void FalconGunLoadData(FalconGunData* data) {
    SetMinSpeed(data, SpeedOf(data, 67.5f));
    SetBoostSpeed(data, SpeedOf(data, 90.0f));
    SetMaxSpeed(data, SpeedOf(data, 140.625f));
    SetX018(data, data->GetMaxSpeed() / 3.0f);
    SetX01c(data, Third(GetX018(data)));
    SetX024(data, -data->GetMaxSpeed() / 3.0f);
    SetX028(data, Eighth(GetX024(data)));
    SetX020(data, -GetX024(data));
    data->x02c_ = 32.0f;
    data->x034_ = 30.4f;
    data->x038_ = -360.0f;
    data->x03c_ = 360.0f;
    data->x044_ = 32.0f;
    data->x048_ = -55.0f;
    data->x04c_ = 55.0f;
    data->x05c_ = 1.6f;
    data->x060_ = 1.8f;
    data->x0fc_ = 0;
    data->x0f4_ = 100000.0f;
    StrCopyN(data->mName, "falcongun", sizeof(data->mName));
    data->mName[sizeof(data->mName) - 1] = 0;
    data->x1cc_ = 1;
    data->x1d0_ = 1;
    data->x1d4_ = 32.90625f;
    data->x1d8_ = -40.0f;
    data->x1dc_ = 15.0f;
    data->x1e0_ = -110.0f;
    data->x1e4_ = 110.0f;
    data->x1e8_ = 100.0f;
    data->x1ec_ = 100.0f;
    fn_7FC684C0(data, kCraftFalconGun);
}

void fn_7FC52ABC(FalconGunCockpit* cockpit) {
    fn_7FD4E02C(&cockpit->mSound);
    Cockpit* base = cockpit;
    if (base) base->Delete(1);
}

FalconGunCockpit* fn_7FC52B0C(FalconGunCockpit* cockpit, s16 kind) {
    if (cockpit) {
        SetTable(cockpit, 0x80, lbl_7FDC1B80);
        cockpit->Close();
        fn_7FC2E090(cockpit, 0);
        if (kind > 0) WObjectFree(cockpit);
    }
    return cockpit;
}

bool FalconGunCockpitInit(FalconGunCockpit* cockpit) {
    fn_7FC2E0F4(cockpit);
    return true;
}

static inline void SetVec(Vec3* v, f32 x, f32 y, f32 z) {
    v->x = x;
    v->y = y;
    v->z = z;
}

void FalconGunCockpitReset(FalconGunCockpit* cockpit) {
    fn_7FC2E27C(cockpit);
    VecZero(&cockpit->mAim);
    Vec3 ahead = {0.0f, 0.0f, 1.0f};
    TurnStartAtSpeed(&cockpit->mAimTurn, &ahead, &ahead, 150.0f);
    VecZero(&cockpit->mSeat);
    SetVec(&ahead, 0.0f, 0.0f, 1.0f);
    TurnStartAtSpeed(&cockpit->mSeatTurn, &ahead, &ahead, 150.0f);
    cockpit->mAimYaw = 128.91551f;
    cockpit->mAimUp = -69.70604f;
    cockpit->mAimDown = 50.5f;
    cockpit->mSeatYaw = 18.73572f;
    cockpit->mAimSpeed = 2.0f;
    cockpit->mSeatSpeed = 3.0f;
    cockpit->mMaxX = 0.35f;
    cockpit->mMaxY = 0.55f;
    cockpit->mCurves[0] = 0;
    cockpit->mCurves[1] = 0;
    cockpit->mCurves[2] = 0;
    cockpit->mCurves[3] = 0;
    Vec3 eyes;
    VecZero(&eyes);
    VecScale(&cockpit->x104_, &eyes, 1.0f);
    cockpit->PoseModel();
}

void FalconGunCockpitSetCraft(FalconGunCockpit* cockpit, Craft* craft) {
    cockpit->mCraft = static_cast<FalconGun*>(fn_8004DDF8(craft, 0x80, lbl_80093358, lbl_80093350, 0));
}

void fn_7FC52D38(Cockpit* cockpit) { CockpitUpdate(cockpit); }

FalconGun* fn_7FC52D58(FalconGun* craft, s16 kind) {
    if (craft) {
        SetCraftTables(craft, lbl_7FDC17A0);
        craft->Shutdown();
        if (&craft->mLasers) LasersDelete(&craft->mLasers, 0);
        CraftDtor(craft, 0);
        if (kind > 0) WObjectFree(craft);
    }
    return craft;
}

// The gunner's craft as its constructor sees it. The craft comes first as a member: as a base class with virtual
// functions it would make this compiler set the tables by itself, and only after the parts.
struct NewFalconGun {
    Craft mCraft;
    FalconGunLasers mLasers;
    NewBaseMissiles* mWeapon;       // from here on they are FalconGunMissiles
    u8 mSide;
    const u32* mTable;
    NewBaseMissiles mMissiles;

    NewFalconGun() {
        SetCraftTables(&mCraft, lbl_7FDC17A0);
        FalconGunLasers* lasers = &mLasers;
        LasersInit(lasers, &mCraft);
        mWeapon = &mMissiles;
        mMissiles.mTable = lbl_7FDBE8D4;
        mTable = lbl_7FDC1CFC;
        mWeapon->mTable = lbl_7FDC1CFC + 0x10 / 4;
        mWeapon->mOffset = reinterpret_cast<u8*>(&mMissiles) - reinterpret_cast<u8*>(mWeapon);
        mCraft.mClass = kCraftFalconGun;
    }

    static void* operator new(unsigned long size)              // only declared, as in Craft
#ifdef __MWERKS__
        ;
#else
        { return _ZN7CockpitnwEm(size); }
#endif
};
CHECK_SIZEOF(NewFalconGun, sizeof(FalconGun));

Craft* FalconGunCreate() {
    NewFalconGun* craft = new NewFalconGun;
    craft->mCraft.Init();
    return &craft->mCraft;
}

void fn_7FC52EB0(Craft* craft) {
    if (craft) craft->Delete(1);
}

void FalconGunEngineSound(FalconGun* craft) {
    fn_7FD4F1C0(&craft->mEngine, 0x44, 0x44, InCockpit(), craft->GetData()->GetMinSpeed(), craft->GetData()->GetMaxSpeed());
}

void FalconGunReset(FalconGun* craft, u32 what) { CraftReset(craft, what); }

static inline FalconGunCockpit* MadeCockpit() { return new FalconGunCockpit; }

void FalconGunMakeCockpit(FalconGun* craft) {
    gObjectPriority = 15;
    FalconGunCockpit* cockpit = MadeCockpit();
    cockpit->Init();
    craft->mCockpit = cockpit;
    craft->mCockpit->SetCraft(craft);
}

void FalconGunSetEngines(FalconGun* craft) {
    craft->mEngines = lbl_7FDC16E4;
    const CraftEngine* engine;
    s32 count = 0;
    for (engine = craft->mEngines; engine->mBone != 0xFFFFFFFF; count++) engine++;
    craft->mNumEngines = count;
}

f32 fn_7FC53054(FalconGun* craft) { return craft->x484_; }

// From one bone of the cockpit to another.
void FalconGunViewCockpit(FalconGun* craft, ViewOffset* view) {
    CraftViewCockpit(craft, view);
    VecZero(&view->mTarget);
    VecZero(&view->mPos);
    view->mBone = 2;
    view->mTargetBone = 12;
    view->mKind |= 0xC0;
}

void FalconGunView1(FalconGun* craft, ViewOffset* view) {
    SetVec(&view->mTarget, 0.0f, 0.0f, 0.0f);
    SetVec(&view->mPos, 0.0f, 2.6f, -8.3f);
    view->x1c_ = 270.0f;
    view->x30_ = craft->x30c_();
    view->mKind = 0x27;
}

void FalconGunView2(FalconGun* craft, ViewOffset* view) {
    SetVec(&view->mTarget, 0.0f, Scaled(-1.0546875f), Scaled(46.40625f));
    SetVec(&view->mPos, 0.0f, 4.2f, -11.0f);
    view->x1c_ = 216.0f;
    view->x30_ = craft->x30c_();
    view->mKind = 0x27;
}

void FalconGunView3(FalconGun* craft, ViewOffset* view) {
    SetVec(&view->mTarget, 0.0f, Scaled(1.0546875f), Scaled(67.5f));
    SetVec(&view->mPos, 0.0f, 4.0f, Scaled(-50.625f));
    view->x1c_ = 208.0f;
    view->x30_ = craft->x30c_();
    view->mKind = 0x27;
}

// There is only the view from the cockpit.
void FalconGunStartView(FalconGun* craft, s32, bool, f32 time) {
    CameraStartView(lbl_80095DC8, static_cast<CameraView::Mode>(craft->mData->x1d0_), time);
}

static inline void SetButton(CraftInput* input, u32 button, u32 mask) { input->mMasks[button] = mask; }
static inline void SetAxis(CraftInput* input, u32 axis, u32 stick) { input->x114_[axis] = stick; }

// Two buttons do nothing here, and the last two axes are others.
void FalconGunResetInput(FalconGun* craft) {
    CraftInputReset(craft->mInput);
    SetButton(craft->GetInput(), 10, 0);
    SetButton(craft->GetInput(), 11, 0);
    SetAxis(craft->GetInput(), 6, 6);
    SetAxis(craft->GetInput(), 7, 7);
}

void FalconGunNoChaser(FalconGun* craft) { craft->mChaser = nullptr; }
void fn_7FC532C0(FalconGun*) {}

void FalconGunCockpitPose(FalconGunCockpit* cockpit) {
    fn_7FC99AC0(cockpit->mPose, 0xC, ToRadians(cockpit->mAim.x));
    fn_7FC99AC0(cockpit->mPose, 8, ToRadians(cockpit->mAim.y));
    fn_7FC99AC0(cockpit->mPose, 4, ToRadians(cockpit->mSeat.y));
    fn_7FC99AE8(cockpit->mPose);
    fn_7FD4E278(&cockpit->mSound, 0x46, &gObjectCamera->mPlace, 57.29578f * cockpit->mSeat.y, 0.0f, 0.002f, 0.002f);
}

static inline f32 GetX(const CraftInput* input) { return fn_7FC2EA70(input, input->mAxis); }
static inline f32 GetY(const CraftInput* input) { return fn_7FC2EA70(input, input->x10c_); }
static inline f32 GetX2(const CraftInput* input) { return fn_7FC2EA70(input, input->x114_[3]); }
static inline f32 GetY2(const CraftInput* input) { return fn_7FC2EA70(input, input->x114_[2]); }
static inline void Limit(f32* x, f32 low, f32 high) {
    if (*x < low) *x = low;
    if (*x > high) *x = high;
}

// The stick only reaches 1 in x or y alone: makes more of it the further it points to a corner.
static inline void Square(f32 x, f32 y, f32* outX, f32* outY) {
    f32 wide = FAbs(x);
    f32 high = FAbs(y);
    Limit(&wide, 0.0f, 1.0f);
    Limit(&high, 0.0f, 1.0f);
    const f32 length = fn_7FC8E954(wide * wide + high * high);
    if (!Near(length, 0.0f)) {
        const f32 corner = 1.0f - FAbs(wide / length - high / length);
        f32 part = (length - 0.2f) / 0.5f;
        Limit(&part, 0.0f, 1.0f);
        const f32 more = 1.0f + corner * (0.8f * part);
        wide *= more;
        high *= more;
        Limit(&wide, 0.0f, 1.0f);
        Limit(&high, 0.0f, 1.0f);
        if (x < 0.0f) wide *= -1.0f;
        if (y < 0.0f) high *= -1.0f;
        *outX = wide;
        *outY = high;
    }
}

static inline bool Same(const Vec3* a, const Vec3* b) {
    if (FAbs(a->x - b->x) <= 1e-6f && FAbs(a->y - b->y) <= 1e-6f && FAbs(a->z - b->z) <= 1e-6f) return true;
    return false;
}

// Both sticks aim together; the second also turns the seat.
void FalconGunCockpitAim(Cockpit* base) {
    FalconGunCockpit* cockpit = static_cast<FalconGunCockpit*>(base);
    f32 x, x2, y2, y;
    x = GetX(cockpit->mInput);
    y = -GetY(cockpit->mInput);
    Square(x, y, &x, &y);
    x2 = GetX2(cockpit->mInput);
    y2 = -GetY2(cockpit->mInput);
    Square(x2, y2, &x2, &y2);
    const f32 turnX = fn_7FC68038(cockpit->mCurves[0], x, 0.0f, cockpit->mMaxX, true);
    const f32 turnY = fn_7FC68038(cockpit->mCurves[1], y, 0.0f, cockpit->mMaxY, true);
    const f32 lookX = fn_7FC68038(cockpit->mCurves[2], x2, 0.0f, 1.0f, true);
    const f32 lookY = fn_7FC68038(cockpit->mCurves[3], y2, 0.0f, 1.0f, true);
    const f32 restY = 1.0f - cockpit->mMaxY;
    f32 side = turnX + (1.0f - cockpit->mMaxX) * lookX;
    f32 up = turnY + restY * lookY;
    side /= 2.0f;
    up /= 2.0f;

    bool changed;
    f32 pitch, yaw;
    Mtx34 m;
    Vec3 dir;
    {
        up *= up < 0.0f ? FAbs(cockpit->mAimDown) : FAbs(cockpit->mAimUp);
        pitch = up;
        yaw = -side * cockpit->mAimYaw;
        changed = false;
        const f32 pitchLeft = -pitch - cockpit->mAim.x;
        const f32 yawLeft = yaw - cockpit->mAim.y;
        const f32 way = fn_7FC8E954(pitchLeft * pitchLeft + yawLeft * yawLeft);
        if (way >= 0.2f) {
            f32 speed = way * cockpit->mAimSpeed;
            if (speed < 2.0f) speed = 2.0f;
            TurnSetSpeed(&cockpit->mAimTurn, speed);
            fn_7FC8FF80(&m, pitch);
            fn_7FC908C0(&m, yaw);
            fn_7FC8FBEC(&dir, &m, &lbl_7FDCA04C);
            TurnSetTo(&cockpit->mAimTurn, &dir);
            TurnUpdate(&cockpit->mAimTurn, gObjectDelta);
            const Vec3 last = cockpit->mAim;
            CockpitAnglesOf(cockpit->mAimTurn.GetValue(), &cockpit->mAim.x, &cockpit->mAim.y);
            if (!Same(&cockpit->mAim, &last)) changed = true;
        }
    }
    {
        pitch = 0.0f;
        yaw = -lookX * cockpit->mSeatYaw;
        const f32 pitchLeft = -pitch - cockpit->mSeat.x;
        const f32 yawLeft = yaw - cockpit->mSeat.y;
        const f32 way = fn_7FC8E954(pitchLeft * pitchLeft + yawLeft * yawLeft);
        if (way >= 0.2f) {
            f32 speed = way * cockpit->mSeatSpeed;
            if (speed < 2.0f) speed = 2.0f;
            TurnSetSpeed(&cockpit->mSeatTurn, speed);
            fn_7FC8FF80(&m, pitch);
            fn_7FC908C0(&m, yaw);
            fn_7FC8FBEC(&dir, &m, &lbl_7FDCA04C);
            TurnSetTo(&cockpit->mSeatTurn, &dir);
            TurnUpdate(&cockpit->mSeatTurn, gObjectDelta);
            const Vec3 last = cockpit->mSeat;
            CockpitAnglesOf(cockpit->mSeatTurn.GetValue(), &cockpit->mSeat.x, &cockpit->mSeat.y);
            if (!Same(&cockpit->mSeat, &last)) changed = true;
        }
    }
    if (changed) cockpit->PoseModel();
    if (cockpit->mSoundWait > 0.0f && (cockpit->mSoundWait -= gObjectDelta) < 0.0f) fn_7FD5123C(0x47, 0x40);
}

// As CraftFollowCamera, for a craft that doesn't move by itself.
void FalconGunFollowCamera(FalconGun* craft) {
    if (gGame.x1ce_) return;
    Vec3 away, moved, pos;
    VecZero(&craft->x3a0_);
    VecSub(&away, &craft->mPlace.mPos, &gObjectCamera->mPoints[0]);
    VecZero(&moved);
    VecAdd(&craft->x3a0_, &craft->x3a0_, &moved);
    if (FAbs(VecLengthSq(&away) - VecLengthSq(&craft->x3a0_)) > 1.0f) craft->x3a0_ = away;
    VecAdd(&pos, &gObjectCamera->mPoints[0], &craft->x3a0_);
    craft->SetPosition(&pos);
}

void FalconGunNoSteer(FalconGun*) {}

void FalconGunNoFly(FalconGun* craft) {
    VecZero(&craft->mPlace.x30_);
    craft->mPlace.x3c_ = 0.0f;
}

void FalconGunCameraControl(FalconGun* craft) {
    Vec3 head, seat, target;
    bool hasTarget = false, hasSeat = false;
    VecZero(&head);
    if (craft->mCockpit) {
        VecZero(&seat);
        hasSeat = true;
    }
    CameraAdjust(lbl_80095DC8, craft->x30c_(), craft->x308_(), &head, hasSeat ? &seat : nullptr,
                 hasTarget ? &target : nullptr);
}

void FalconGunNoThrottle(FalconGun*) {}

static Placement gFalconGunAim;

const Placement* FalconGunAimPlace(FalconGun* craft) {
    ModelBonePlace(&gFalconGunAim, craft->mModel, &craft->mPlace, 0xD);
    return &gFalconGunAim;
}

void FalconGunNoMove(FalconGun*) {}

u32 FalconGunViewTarget(FalconGun* craft) {
    if (craft->mCockpit) return craft->mCockpit->mId;
    return craft->mId;
}
u32 FalconGunViewSeat(FalconGun* craft) {
    if (craft->mCockpit) return craft->mCockpit->mId;
    return craft->mId;
}

// The table of the weapons' part leads here: the compiler's steps from that part to the whole craft. The functions
// themselves are in Game/FalconGunWeapons.cpp.
static inline FalconGun* Whole(CraftHealth* weapons) {
    return reinterpret_cast<FalconGun*>(reinterpret_cast<u8*>(weapons) - 0xE0);
}

void fn_7FC53DDC(CraftHealth* weapons) { FalconGunForgetTargets(Whole(weapons)); }
bool fn_7FC53DE4(CraftHealth* weapons, u32* targets, u32* count) { return FalconGunTargets(Whole(weapons), targets, count); }
f32 fn_7FC53DEC(CraftHealth* weapons) { return fn_7FC546E0(Whole(weapons)); }
void fn_7FC53DF4(CraftHealth* weapons, u32 r4) { FalconGunDrawMarks(Whole(weapons), r4); }
bool fn_7FC53DFC(CraftHealth* weapons) { return FalconGunWeaponsEnable(Whole(weapons)); }
bool fn_7FC53E04(CraftHealth* weapons) { return FalconGunWeaponsDisable(Whole(weapons)); }
void fn_7FC53E0C(CraftHealth* weapons, f32 dt) { FalconGunWeaponsUpdate(Whole(weapons), dt); }
void fn_7FC53E14(CraftHealth* weapons, u32 slot, u8 link) { FalconGunWeaponsReset(Whole(weapons), slot, link); }
void fn_7FC53E1C(CraftHealth* weapons) { FalconGunWeaponsLock(Whole(weapons)); }
void fn_7FC53E24(CraftHealth* weapons) { FalconGunWeaponsUnlock(Whole(weapons)); }
s32 fn_7FC53E2C(CraftHealth* weapons) { return FalconGunGetSlot(Whole(weapons)); }
void fn_7FC53E34(CraftHealth* weapons, u32 slot) { FalconGunSetSlot(Whole(weapons), slot); }
void fn_7FC53E3C(CraftHealth* weapons) { FalconGunWeaponsClose(Whole(weapons)); }
void fn_7FC53E44(CraftHealth* weapons, u32 slot, u8 link) { FalconGunWeaponsInit(Whole(weapons), slot, link); }
