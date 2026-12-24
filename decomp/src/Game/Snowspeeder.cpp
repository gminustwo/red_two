#include "Game/Snowspeeder.hpp"

#include "Engine/Math.hpp"
#include "Engine/ModelPackage.hpp"
#include "Engine/Placement.hpp"
#include "Engine/Vec.hpp"
#include "Game/CameraView.hpp"
#include "Game/Craft.hpp"
#include "Game/CraftBase.hpp"
#include "Game/CraftCamera.hpp"
#include "Game/CraftHits.hpp"
#include "Game/CraftNumbers.hpp"
#include "Game/CraftParts.hpp"
#include "Game/Game.hpp"
#include "Game/ObjectRegistry.hpp"
#include "Game/Tie.hpp"
#include "System/Heap.hpp"
#include "System/Random.hpp"
#include "System/Str.hpp"

// The tables of virtual functions, and the type information behind lbl_80093730 and lbl_80093738.
extern const u32 lbl_7FDC5838[];    // the craft's, with the weapons' part inside
extern const u32 lbl_7FDC5CE0[];    // the data's
extern const u32 lbl_80093730[2];   // PLAYERcraft
extern const u32 lbl_80093738[2];   // PLAYERcraftSnowspeeder

const Vec3 kSnowspeederEyes = {0.0f, 0.95f, -0.6f};     // where the pilot looks from if the cockpit's model isn't there
const CraftEngine kSnowspeederEngines[] = {
    {0, 0x12, 0.7f, {0}, true},  {0, 0x13, 0.65f, {0}, true}, {0, 0x14, 0.6f, {0}, true},  {0, 0x15, 0.25f, {0}, true},
    {0, 0x0D, 0.55f, {0}, true}, {0, 0x0E, 0.3f, {0}, true},  {0, 0x0F, 0.3f, {0}, true},  {0, 0x10, 0.11f, {0}, true},
    {0, 0x11, 0.2f, {0}, true},  {0, 0x06, 0.2f, {0}, true},  {0, 0x07, 0.55f, {0}, true}, {0, 0x08, 0.2f, {0}, true},
    {0, 0x09, 0.2f, {0}, true},  {0, 0x0A, 0.3f, {0}, true},  {0, 0x0B, 0.3f, {0}, true},  {0, 0x0C, 0.11f, {0}, true},
    {0, kNoBone, 0.0f, {0}, true},
};

static inline f32 ToRadians(f32 degrees) { return 0.017453292f * degrees; }
static inline bool Near(f32 a, f32 b, f32 most) { return fn_7FC8F99C(a, b, most); }
static inline f32 Lerp(f32 a, f32 b, f32 t) { return a + t * (b - a); }
static inline f32 Clamp01(f32 x) {
    if (x < 0.0f) x = 0.0f;
    if (x > 1.0f) x = 1.0f;
    return x;
}

SnowspeederData::SnowspeederData() {
#ifndef __MWERKS__          // that one does it by itself
    SetTable(this, 0, lbl_7FDC5CE0);
#endif
    SnowspeederLoadData(this);
}

// The compiler's form of a destructor: kind says whether to free the memory as well.
SnowspeederData* fn_7FC5F28C(SnowspeederData* data, s16 kind) {
    if (data) {
        SetTable(data, 0, lbl_7FDC5CE0);
        fn_7FC2F1AC(data, 0);
        if (kind > 0) MemDelete(data);
    }
    return data;
}

static inline f32 Tenth(f32 x) { return x / 10.0f; }
static inline f32 Third(f32 x) { return x / 3.0f; }

void SnowspeederLoadData(SnowspeederData* data) {
    SetMinSpeed(data, SpeedOf(data, 45.0f));
    SetBoostSpeed(data, SpeedOf(data, 110.25f));
    SetMaxSpeed(data, SpeedOf(data, 149.625f));
    SetX018(data, Tenth(data->GetMaxSpeed()));
    SetX01c(data, Third(GetX018(data)));
    SetX024(data, -data->GetMaxSpeed() / 10.0f);
    SetX028(data, Third(GetX024(data)));
    SetX020(data, -GetX024(data));
    data->x02c_ = 35.0f;
    data->x034_ = 40.0f;
    data->x038_ = -35.0f;
    data->x03c_ = 35.0f;
    data->x044_ = 40.0f;
    data->x048_ = -35.0f;
    data->x04c_ = 35.0f;
    data->x05c_ = 1.4f;
    data->x060_ = 1.8f;
    data->x0fc_ = 0;
    data->x0f8_ = 100.0f;
    StrCopyN(data->mName, "snowspeeder", sizeof(data->mName));
    data->mName[sizeof(data->mName) - 1] = 0;
    data->x1cc_ = 1;
    data->x0f4_ = 180.0f;
    data->x0d4_ = 3.0f;
    data->x1d4_ = 50.0f;
    data->x1d8_ = -40.0f;
    data->x1dc_ = 15.0f;
    data->x1e0_ = -90.0f;
    data->x1e4_ = 90.0f;
    data->x1e8_ = 100.0f;
    data->x1ec_ = 100.0f;
    data->x050_ = 2.2f;
    data->x054_ = 2.2f;
    data->mAboveGround = true;
    fn_7FC684C0(data, kCraftSnowspeeder);
}

void fn_7FC5F460(Cockpit* cockpit) {
    if (cockpit) cockpit->Delete(1);
}

SnowspeederCockpit* fn_7FC5F498(SnowspeederCockpit* cockpit, s16 kind) {
    if (cockpit) {
        SetTable(cockpit, 0x80, lbl_7FDC5C18);
        cockpit->Close();
        fn_7FC2E090(cockpit, 0);
        if (kind > 0) WObjectFree(cockpit);
    }
    return cockpit;
}

bool SnowspeederCockpitInit(SnowspeederCockpit* cockpit) {
    fn_7FC2E0F4(cockpit);
    return true;
}

void SnowspeederCockpitReset(SnowspeederCockpit* cockpit) {
    fn_7FC2E27C(cockpit);
    if (cockpit->mModel) {
        Placement origin;
        Vec3 eyes;
        PlacementReset(&origin);
        ModelBonePos(&eyes, cockpit->mModel, &origin, 2);
        VecScale(&cockpit->x104_, &eyes, 1.0f);
    } else {
        VecScale(&cockpit->x104_, &kSnowspeederEyes, 1.0f);
    }
}

void SnowspeederCockpitSetCraft(SnowspeederCockpit* cockpit, Craft* craft) {
    cockpit->mCraft = static_cast<Snowspeeder*>(fn_8004DDF8(craft, 0x80, lbl_80093738, lbl_80093730, 0));
}

Snowspeeder* fn_7FC5F61C(Snowspeeder* craft, s16 kind) {
    if (craft) {
        SetCraftTables(craft, lbl_7FDC5838);
        fn_7FD4E02C(&craft->mSound);
        craft->Shutdown();
        if (craft->mCable) ObjectDeleteById(craft->mCable->GetId());
        if (&craft->mLasers) LasersDelete(&craft->mLasers, 0);
        CraftDtor(craft, 0);
        if (kind > 0) WObjectFree(craft);
    }
    return craft;
}

extern const u32 lbl_7FDC5D68[];                        // the missiles'

// A snowspeeder as its constructor sees it. The craft comes first as a member: as a base class with virtual functions it would make
// this compiler set the tables by itself, and only after the parts.
struct NewSnowspeeder {
    Craft mCraft;
    SnowspeederLasers mLasers;
    NewBaseMissiles* mWeapon;       // +0x788: from here on they are SnowspeederMissiles
    u8 mSide;
    const u32* mTable;
    NewBaseMissiles mMissiles;
    Glide mBrakes[4];
    Flutter mFlutters[2];
    f32 xd88_[2];
    Glide mGun[2];
    f32 mGunTimes[3];
    LoopSound mSound;
    TowCable* mCable;
    f32 mBoost[2];

    // The base class of the missiles sets its table first.
    NewSnowspeeder() {
        SetCraftTables(&mCraft, lbl_7FDC5838);
        SnowspeederLasers* lasers = &mLasers;
        LasersInit(lasers, &mCraft);
        mWeapon = &mMissiles;
        mMissiles.mTable = lbl_7FDBE8D4;
        mTable = lbl_7FDC5D68;
        mWeapon->mTable = lbl_7FDC5D68 + 0xC / 4;
        mWeapon->mOffset = reinterpret_cast<u8*>(&mMissiles) - reinterpret_cast<u8*>(mWeapon);
        mSound.Init();
        mCraft.mClass = kCraftSnowspeeder;
        gObjectPriority = 15;
        mCable = TowCableNew();
    }

    static void* operator new(unsigned long size)              // only declared, as in Craft
#ifdef __MWERKS__
        ;
#else
        { return _ZN7CockpitnwEm(size); }
#endif
};
CHECK_SIZEOF(NewSnowspeeder, sizeof(Snowspeeder));

Craft* SnowspeederCreate() {
    NewSnowspeeder* craft = new NewSnowspeeder;
    craft->mCraft.Init();
    return &craft->mCraft;
}

void fn_7FC5F7D0(Craft* craft) {
    if (craft) craft->Delete(1);
}

static inline void SetBrakeButton(CraftInput* input, u32 mask) { input->x0e4_ = mask; }

void SnowspeederResetInput(Snowspeeder* craft) {
    CraftResetInput(craft);
    SetBrakeButton(craft->GetInput(), 0);
}

void SnowspeederEngineSound(Snowspeeder* craft) {
    fn_7FD4F1C0(&craft->mEngine, 0x29, 0x28, InCockpit(), craft->GetData()->GetMinSpeed(), craft->GetData()->GetMaxSpeed());
}

static inline void Pick(f32* out, const FloatRange& range) {
    const f32 low = range.mMin;
    const f32 high = range.mMax;
    if (low == high)
        *out = low;
    else
        *out = RandomFloatRange(low, high);
}

static inline void FlutterStart(Flutter* flutter) {
    flutter->mSizes.mMin = 0.05f;
    flutter->mSizes.mMax = 0.08f;
    flutter->mSpeeds.mMin = 7.0f;
    flutter->mSpeeds.mMax = 8.0f;
    flutter->mValue = 0.0f;
    flutter->mTime = 0.0f;
    Pick(&flutter->mSize, flutter->mSizes);
    Pick(&flutter->mSpeed, flutter->mSpeeds);
    flutter->mHalves = 0;
}

static inline void FlutterUpdate(Flutter* flutter, f32 dt) {
    const bool before = flutter->mValue >= 0.0f;
    flutter->mTime += dt;
    flutter->mValue = flutter->mSize * fn_80053A18(flutter->mTime * flutter->mSpeed);
    if (before != (flutter->mValue >= 0.0f)) {
        flutter->mHalves++;
        Pick(&flutter->mSize, flutter->mSizes);
        if (flutter->mHalves % 3 == 0) Pick(&flutter->mSpeed, flutter->mSpeeds);
    }
}

void SnowspeederReset(Snowspeeder* craft, u32 what) {
    CraftReset(craft, what);
    if (what & 2) {
        GlideStart(&craft->mLeft, 0.0f, 0.0f, 0.5f, 7, 0);
        GlideStart(&craft->mRight, 0.0f, 0.0f, 0.5f, 7, 0);
        GlideStart(&craft->mLeftBrake, 0.0f, 0.0f, 0.5f, 7, 0);
        GlideStart(&craft->mRightBrake, 0.0f, 0.0f, 0.5f, 7, 0);
        if (craft->mCable) craft->mCable->Reset();
        craft->xd88_ = 0.0f;
        craft->xd8c_ = 0.0f;
        FlutterStart(&craft->mLeftFlutter);
        FlutterStart(&craft->mRightFlutter);
        GlideStart(&craft->mGunX, 0.0f, 0.0f, 0.5f, 7, 0);
        GlideStart(&craft->mGunY, 0.0f, 0.0f, 0.5f, 7, 0);
        craft->PoseModel();
        craft->mGunLast = craft->mGunY.GetValue();
        craft->mGunRest = 0.0f;
        craft->mGunTurn = 0.0f;
        fn_7FD4E02C(&craft->mSound);
        craft->mBoostTime = 15.0f;
        craft->mBoostPart = craft->mBoostTime / 3.0f;
    }
}

void SnowspeederMakeCockpit(Snowspeeder* craft) {
    gObjectPriority = 15;
    SnowspeederCockpit* cockpit = new SnowspeederCockpit;
    cockpit->Init();
    craft->mCockpit = cockpit;
    craft->mCockpit->SetCraft(craft);
}

void SnowspeederSetEngines(Snowspeeder* craft) {
    craft->mEngines = kSnowspeederEngines;
    const CraftEngine* engine = craft->mEngines;
    s32 count = 0;
    while (engine->mBone != kNoBone) {
        engine++;
        count++;
    }
    craft->mNumEngines = count;
}

f32 SnowspeederCrashShare(Snowspeeder* craft, const RayHit* hit) {
    if (hit->mWhat == 3) return 0.3f;
    return CraftCrashShare(craft, hit);
}

bool SnowspeederIsTowing(Snowspeeder* craft) {
    if (craft->mCable && (craft->mCable->mState & 1)) return true;
    return false;
}

f32 SnowspeederCeiling(Snowspeeder* craft) {
    return craft->x530_ + craft->GetData()->X09c() + craft->xd8c_ * craft->GetData()->X0a4();
}

f32 SnowspeederCeilingPart(Snowspeeder* craft) {
    const f32 ceiling = craft->GetData()->X09c() + craft->xd8c_ * craft->GetData()->X0a4();
    return Clamp01((ceiling - craft->x538_) / craft->GetData()->X0a0());
}

// Whether the mission goes on inside a Death Star.
static inline bool InDeathStar() {
    if ((gGame.mMission == kMissionDs1 && gGame.mMissionPart == 2) || (gGame.mMission == kMissionDs2 && gGame.mMissionPart > 0))
        return true;
    return false;
}

f32 SnowspeederYawFactor(Snowspeeder* craft) {
    f32 factor = 1.0f;
    if (InCockpit()) factor *= craft->GetData()->X20c();
    if (InDeathStar())
        factor *= craft->GetData()->X064();
    else if (craft->IsTowing())
        factor *= craft->GetData()->X06c();
    else
        factor *= craft->GetData()->X074();
    return factor;
}

f32 SnowspeederPitchFactor(Snowspeeder* craft) {
    f32 factor = 1.0f;
    if (InCockpit()) factor *= craft->GetData()->X208();
    if (InDeathStar())
        factor *= craft->GetData()->X068();
    else if (craft->IsTowing())
        factor *= craft->GetData()->X070();
    else
        factor *= craft->GetData()->X078();
    return factor;
}

f32 SnowspeederBoostCharge(Snowspeeder* craft) { return Clamp01(craft->mBoostTime / 15.0f); }

static inline f32 LeastSpeed(const Craft* craft) { return craft->GetData()->GetMinSpeed() * craft->X484(); }
static inline f32 BoostSpeed(const Craft* craft) { return craft->GetData()->GetBoostSpeed() * craft->X484(); }
static inline f32 MostSpeed(const Craft* craft) { return craft->GetData()->GetMaxSpeed() * craft->X484(); }

// With the cable out the range of speeds is only the upper quarter of the usual ones, both below and above the boost speed.
f32 SnowspeederSlowest(Snowspeeder* craft) {
    if (craft->IsTowing()) return Lerp(LeastSpeed(craft), BoostSpeed(craft), 0.75f);
    return LeastSpeed(craft);
}

f32 SnowspeederFastest(Snowspeeder* craft) {
    if (craft->IsTowing()) return Lerp(BoostSpeed(craft), MostSpeed(craft), 0.75f);
    return MostSpeed(craft);
}

// A boost of 3 seconds, every 15.
void SnowspeederBoost(Snowspeeder* craft) {
    if (craft->mBoostTime >= 15.0f && !craft->IsTowing() && craft->x19c_()) {
        craft->mBoostTime = 0.0f;
        craft->mBoostPart = 0.0f;
        if (!InCockpit())
            fn_7FD512F8(0x32, &craft->mPlace, 0);
        else
            fn_7FD5123C(0x33, 0x40);
        CraftRumble(craft, 8);
    }
}

void SnowspeederPoseModel(Snowspeeder* craft) {
    fn_7FC99AC0(craft->mPose, 8, craft->mLeft.GetValue());
    fn_7FC99AC0(craft->mPose, 0, craft->mRight.GetValue());
    fn_7FC99AC0(craft->mPose, 0xC, craft->mLeftBrake.GetValue());
    fn_7FC99AC0(craft->mPose, 4, craft->mRightBrake.GetValue());
    fn_7FC99AC0(craft->mPose, 0x10, craft->mGunX.GetValue());
    fn_7FC99AC0(craft->mPose, 0x14, craft->mGunY.GetValue());
    fn_7FC99AE8(craft->mPose);
}

static inline f32 Curve(f32 x) { return fn_7FC68038(1, FAbs(x), 0.0f, 1.0f, true); }

static inline f32 Stick(const CraftInput* input) {
    f32 x = fn_7FC2EA70(input, input->mAxis);
    if (x < -1.0f) x = -1.0f;
    if (x > 1.0f) x = 1.0f;
    return x;
}

// The pull on the stick, from its axis or a button.
static inline f32 Pull(const CraftInput* input, u32 axis) {
    return input->Button(input->mMasks[8]) + fn_7FC2EA70(input, axis);
}

// Half a second for a way of 1.
static inline void Follow(Glide* glide, const f32& to, f32 most, s32 curve) {
    if (!Near(glide->GetTo(), to, most))
        GlideStart(glide, glide->GetValue(), to, 0.5f * FAbs(glide->GetValue() - to), curve, 0);
}

// The boost, the brake flaps and the gun of the cable.
void SnowspeederUpdate(Snowspeeder* self) {
    Snowspeeder* craft = self;      // the registers show such a copy
    if (craft->IsTowing()) {
        craft->x484_ = 0.25f;
        craft->x6fb_ = false;
        craft->x6dc_ = craft->GetData()->X05c();
    } else {
        craft->x484_ = 1.0f;
        craft->x6fb_ = true;
        craft->mBoostPart = craft->mBoostTime / 3.0f;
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
    }
    craft->mBoostTime += gObjectDelta;

    f32 leftBrake = 0.0f;
    f32 rightBrake = 0.0f;
    FlutterUpdate(&craft->mLeftFlutter, gObjectDelta);
    FlutterUpdate(&craft->mRightFlutter, gObjectDelta);
    f32 left = craft->mLeftFlutter.GetValue();
    f32 right = craft->mRightFlutter.GetValue();
    if (InCockpit() || craft->mState == 6 || craft->x1f4_()) {
        left = 0.0f;
        right = 0.0f;
        leftBrake = 0.0f;
        rightBrake = 0.0f;
    } else {
        f32 stick = Stick(craft->GetInput());
        if (stick < 0.0f)
            left -= Curve(stick);
        else
            right -= Curve(stick);
        if (Pull(craft->GetInput(), craft->GetInput()->x114_[1]) > 0.0f) {
            leftBrake = 0.5f * -fn_7FC68038(1, Pull(craft->GetInput(), craft->GetInput()->x114_[1]), 0.0f, 1.0f, true);
            rightBrake = 0.5f * -fn_7FC68038(1, Pull(craft->GetInput(), craft->GetInput()->x114_[1]), 0.0f, 1.0f, true);
            left -= 0.2 * fn_7FC68038(1, Pull(craft->GetInput(), craft->GetInput()->x114_[1]), 0.0f, 1.0f, true);
            right -= 0.2f * fn_7FC68038(1, Pull(craft->GetInput(), craft->GetInput()->x114_[1]), 0.0f, 1.0f, true);
        }
        if (craft->mInput->Button(craft->mInput->mWingsMask)) {
            leftBrake *= 2.0f;
            rightBrake *= 2.0f;
            f32 turn = Stick(craft->GetInput());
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
    if (leftBrake < -1.0f) leftBrake = -1.0f;
    if (leftBrake > 0.0f) leftBrake = 0.0f;
    if (rightBrake < -1.0f) rightBrake = -1.0f;
    if (rightBrake > 0.0f) rightBrake = 0.0f;

    bool moved = false;
    const f32 lastLeft = craft->mLeft.mValue;
    const f32 lastRight = craft->mRight.mValue;
    const f32 lastLeftBrake = craft->mLeftBrake.mValue;
    const f32 lastRightBrake = craft->mRightBrake.mValue;
    Follow(&craft->mLeft, left, 0.01f, 7);
    Follow(&craft->mRight, right, 0.01f, 7);
    Follow(&craft->mLeftBrake, leftBrake, 0.05f, 7);
    Follow(&craft->mRightBrake, rightBrake, 0.05f, 7);
    GlideUpdate(&craft->mLeft, gObjectDelta);
    GlideUpdate(&craft->mRight, gObjectDelta);
    GlideUpdate(&craft->mLeftBrake, gObjectDelta);
    GlideUpdate(&craft->mRightBrake, gObjectDelta);
    if (!Near(lastLeft, craft->mLeft.mValue, 1e-6f)) moved = true;
    if (!Near(lastRight, craft->mRight.mValue, 1e-6f)) moved = true;
    if (!Near(lastLeftBrake, craft->mLeftBrake.mValue, 1e-6f)) moved = true;
    if (!Near(lastRightBrake, craft->mRightBrake.mValue, 1e-6f)) moved = true;

    if (craft->xd88_ > 0.0f) {
        const f32 part = FAbs(craft->xd88_ - craft->GetData()->X0a8()) / craft->GetData()->X0a8();
        craft->xd8c_ = Clamp01(part);
    } else {
        craft->xd8c_ = 0.0f;
        craft->xd88_ = 0.0f;
    }
    craft->xd88_ -= gObjectDelta;

    if (TowCable* cable = craft->mCable) {
        Vec3 angles;
        cable->GetAngles(&angles);
        angles.x = ToRadians(angles.x);
        angles.y = ToRadians(angles.y);
        const f32 lastX = craft->mGunX.mValue;
        const f32 lastY = craft->mGunY.mValue;
        Follow(&craft->mGunX, angles.x, 0.05f, 0);
        Follow(&craft->mGunY, angles.y, 0.05f, 0);
        GlideUpdate(&craft->mGunX, gObjectDelta);
        GlideUpdate(&craft->mGunY, gObjectDelta);
        if (!Near(lastX, craft->mGunX.mValue, 1e-6f)) moved = true;
        if (!Near(lastY, craft->mGunY.mValue, 1e-6f)) moved = true;

        if (craft->mGunLast == craft->mGunY.mValue) {
            craft->mGunRest += gObjectDelta;
            craft->mGunTurn = 0.0f;
        } else {
            craft->mGunRest = 0.0f;
            craft->mGunTurn += gObjectDelta;
            craft->mGunLast = craft->mGunY.mValue;
        }
        if (craft->mGunRest >= 1.0f / 6.0f) {
            fn_7FD4E02C(&craft->mSound);
        } else if (craft->mGunTurn >= 1.0f / 15.0f) {
            if (!(craft->mSound.mFlags & 2)) {
                Placement gun;
                ModelBonePlace(&gun, craft->mModel, &craft->mPlace, 4);
                fn_7FD4DFC8(&craft->mSound, 0x2E, 0x7F, false, true);
            }
        } else if (craft->mSound.mFlags & 2) {
            Placement gun;
            ModelBonePlace(&gun, craft->mModel, &craft->mPlace, 4);
            fn_7FD4E088(&craft->mSound, &gun, 0x7F);
        }
    }
    if (moved) craft->PoseModel();
}

// Wider the faster it flies, and with a boost.
f32 SnowspeederViewWidth(Snowspeeder* craft) {
    if (craft->x484_ > 1.0f) return 1.0f + 1.1f * craft->x484_;
    f32 part = (craft->GetSpeed() - craft->GetData()->GetMinSpeed()) /
               (craft->GetData()->GetMaxSpeed() - craft->GetData()->GetMinSpeed());
    part *= part;
    part *= 0.8f;
    return 1.0f + part;
}

static inline void SetVec(Vec3* v, f32 x, f32 y, f32 z) {
    v->x = x;
    v->y = y;
    v->z = z;
}

void SnowspeederView1(Snowspeeder* craft, ViewOffset* view) {
    SetVec(&view->mTarget, 0.0f, 0.0f, 0.0f);
    SetVec(&view->mPos, 0.0f, 1.5f, Scaled(-2.109375f));
    view->x1c_ = 273.0f;
    view->x2c_ = 0.065f;
    view->x30_ = craft->x30c_();
    view->mKind = 0x2F;
}

void SnowspeederView2(Snowspeeder* craft, ViewOffset* view) {
    SetVec(&view->mTarget, 0.0f, 1.0f, 10.0f);
    SetVec(&view->mPos, 0.0f, Scaled(3.1640625f), -5.5f);
    view->x1c_ = 180.0f;
    view->x2c_ = 0.065f;
    view->x30_ = craft->x30c_();
    view->mKind = 0x2F;
}

void SnowspeederView3(Snowspeeder* craft, ViewOffset* view) {
    SetVec(&view->mTarget, 0.0f, Scaled(1.0546875f), Scaled(0.15f * 1.40625f));
    SetVec(&view->mPos, 0.0f, Scaled(3.1640625f), -25.0f);
    view->x1c_ = 117.0f;
    view->x2c_ = 0.065f;
    view->x30_ = craft->x30c_();
    view->mKind = 0x2F;
}

bool SnowspeederMayChangeView(Snowspeeder* craft) {
    if (craft->GetState() != 0) return false;
    if (craft->IsTowing()) return false;
    return true;
}
bool SnowspeederMayTurnView(Snowspeeder* craft) {
    if (craft->GetState() != 0) return false;
    if (craft->IsTowing()) return false;
    return true;
}

// The table of the weapons' part leads here: the compiler's steps from that part to the whole craft. The functions
// themselves are in Game/SnowspeederWeapons.cpp.
static inline Snowspeeder* Whole(CraftHealth* weapons) {
    return reinterpret_cast<Snowspeeder*>(reinterpret_cast<u8*>(weapons) - 0xE0);
}

void fn_7FC60F54(CraftHealth* weapons) { SnowspeederForgetTargets(Whole(weapons)); }
bool fn_7FC60F5C(CraftHealth* weapons, u32* targets, u32* count) { return SnowspeederTargets(Whole(weapons), targets, count); }
f32 fn_7FC60F64(CraftHealth* weapons) { return SnowspeederLaserCharge(Whole(weapons)); }
void fn_7FC60F6C(CraftHealth* weapons, u32 r4) { SnowspeederDrawMarks(Whole(weapons), r4); }
bool fn_7FC60F74(CraftHealth* weapons) { return SnowspeederWeaponsEnable(Whole(weapons)); }
bool fn_7FC60F7C(CraftHealth* weapons) { return SnowspeederWeaponsDisable(Whole(weapons)); }
void fn_7FC60F84(CraftHealth* weapons, f32 dt) { SnowspeederWeaponsUpdate(Whole(weapons), dt); }
void fn_7FC60F8C(CraftHealth* weapons, u32 slot, u8 link) { SnowspeederWeaponsReset(Whole(weapons), slot, link); }
void fn_7FC60F94(CraftHealth* weapons) { SnowspeederWeaponsLock(Whole(weapons)); }
void fn_7FC60F9C(CraftHealth* weapons) { SnowspeederWeaponsUnlock(Whole(weapons)); }
s32 fn_7FC60FA4(CraftHealth* weapons) { return SnowspeederGetSlot(Whole(weapons)); }
void fn_7FC60FAC(CraftHealth* weapons, u32 slot) { SnowspeederSetSlot(Whole(weapons), slot); }
void fn_7FC60FB4(CraftHealth* weapons) { SnowspeederWeaponsClose(Whole(weapons)); }
void fn_7FC60FBC(CraftHealth* weapons, u32 slot, u8 link) { SnowspeederWeaponsInit(Whole(weapons), slot, link); }
