#include "Engine/Math.hpp"
#include "Engine/ModelPackage.hpp"
#include "Engine/Placement.hpp"
#include "Engine/Renderer.hpp"
#include "Engine/Vec.hpp"
#include "Game/CameraView.hpp"
#include "Game/Craft.hpp"
#include "Game/CraftCamera.hpp"
#include "Game/CraftHits.hpp"
#include "Game/CraftParts.hpp"
#include "Game/Game.hpp"
#include "Game/NewObject.hpp"
#include "Game/ObjectRegistry.hpp"
#include "Game/Packages.hpp"
#include "Game/Stats.hpp"
#include "System/Heap.hpp"
#include "System/Random.hpp"

extern const u32 lbl_7FDBE2D0[];        // the cockpit's


const f32 kDegrees = 57.29578f;
const f32 kLookSpeed = 150.0f;          // degrees a second

Vec3 lbl_7FDBE280 = {0.0f, 0.0f, 0.0f};         // not used
f32 gSwaySpeed;

// The constructor; the pointer to the table is at 0x80, and the first table is WObject's.
Cockpit* _ZN7CockpitC2Ev(Cockpit* cockpit) {
    u32* object = reinterpret_cast<u32*>(cockpit);
    object[0x20] = reinterpret_cast<u32>(lbl_7FDBC4B0);
    WObjectInit(reinterpret_cast<WObject*>(cockpit));
    object[0x20] = reinterpret_cast<u32>(lbl_7FDBE2D0);
    return cockpit;
}

// The compiler's form of a destructor: kind says whether to free the memory as well.
Cockpit* fn_7FC2E090(Cockpit* cockpit, s16 kind) {
    if (cockpit) {
        SetTable(cockpit, 0x80, lbl_7FDBE2D0);
        WObjectDelete(reinterpret_cast<WObject*>(cockpit), 0);
        if (kind > 0) WObjectFree(cockpit);
    }
    return cockpit;
}

static inline const Vec3& SwayLimit() {
    static Vec3 limit = {0.4f * fn_7FC14B78(0.02f), 0.3f * fn_7FC14B78(0.02f), 0.4f * fn_7FC14B78(0.02f)};
    return limit;
}
bool fn_7FC2E0F4(Cockpit* cockpit) {
    WObjectAddKind(reinterpret_cast<WObject*>(cockpit), 2);
    cockpit->mFlags = 0;
    cockpit->mData = gCraftData.Get(cockpit->mClass);
    cockpit->mInput = CraftInputGet();
    PlacementReset(&cockpit->mPlace);
    VecZero(&cockpit->x104_);
    cockpit->mSwaySpeed = gSwaySpeed;
    cockpit->mSwayLimit = SwayLimit();
    cockpit->mPoseAnim = nullptr;
    cockpit->mPose = nullptr;
    cockpit->LoadModel();
    cockpit->Reset();
    return true;
}

void fn_7FC2E220(Cockpit* cockpit) {
    cockpit->Reset();
    if (cockpit->mPose) fn_7FC99A08(cockpit->mPose, 1);
    if (cockpit->mModel) ModelDelete(cockpit->mModel);
}

void fn_7FC2E27C(Cockpit* cockpit) {
    VecZero(&cockpit->mHeadAngles);
    VecZero(&cockpit->mSway);
    cockpit->StopShake();
    Vec3 ahead = {0.0f, 0.0f, 1.0f};
    TurnStartAtSpeed(&cockpit->mHeadTurn, &ahead, &ahead, kLookSpeed);
}

void fn_7FC2E314(Cockpit* cockpit) { cockpit->mShaking = false; }

static inline CraftData* Data(const Cockpit* cockpit) { return cockpit->mData; }
static inline s32 NumAnims(const CraftData* data) { return data->x1cc_; }
static inline const char* Name(const CraftData* data) { return data->mName; }
void fn_7FC2E320(Cockpit* cockpit) {
    cockpit->mModel = 0;
    cockpit->mPose = nullptr;
    cockpit->mPoseAnim = nullptr;
    if (!Name(Data(cockpit))) return;
    CraftLoadCockpit(&gCraftManager);
    cockpit->mModel = ModelNew("plCockpit", NumAnims(Data(cockpit)));
    if (NumAnims(Data(cockpit)) <= 0) return;
    ModelAnim* anim = static_cast<ModelAnim*>(fn_7FD5A93C("plCockpit_an", nullptr));
    if (!anim) return;
    cockpit->mPose = reinterpret_cast<u32*>(new BonePose(cockpit, cockpit->mModel));
    cockpit->mPoseAnim = anim;
    fn_7FC99A74(cockpit->mPose, cockpit->mPoseAnim);
    fn_7FC99AE8(cockpit->mPose);
}

void CockpitHeadPosition(const Cockpit* cockpit, Vec3* out) { VecAdd(out, &cockpit->x104_, &cockpit->mSway); }

void CockpitSwayHead(Cockpit* cockpit);

void CockpitUpdate(Cockpit* cockpit) {
    if (!InCockpit()) return;
    cockpit->TurnHead();
    cockpit->x74_();
    CockpitSwayHead(cockpit);
    cockpit->mPlace = gCraftManager.mCraft->GetPlace();
    ModelPoseFor(cockpit, cockpit->mModel);
}

void CockpitDraw(Cockpit* cockpit, s32) {
    Mtx34 m;
    Placement place = cockpit->GetPlace();
    if (InCockpit() && cockpit->mModel) {
        place.mScale = 1.0f;
        PlacementMatrix(&place, &m);
        const u32 old = fn_7FD2CF18(0);
        if (gGame.x1ce_ || gGame.x1c8_) {
            cockpit->x0dc_ = ModelDraw(cockpit->mModel, 0, &m, 0, 0.0f);
        } else {
            cockpit->x0dc_ = ModelDrawAt(cockpit->mModel, 0, &m, gCraftManager.GetCraft()->X3a0(), 0);
        }
        fn_7FD2CF18(old);
    }
}

s32 fn_7FC2E618(Cockpit*) { return 0; }

static inline void SetVec(Vec3* v, f32 x, f32 y, f32 z) {
    v->x = x;
    v->y = y;
    v->z = z;
}

static inline f32 Signed(f32 way, f32 cosine) {
    const f32 sign = way < 0.0f ? -1.0f : 1.0f;
    return sign * (kDegrees * fn_7FC8DE10(cosine));
}

// The degrees about x and y that turn (0, 0, 1) to a direction.
void CockpitAnglesOf(const Vec3* dir, f32* pitch, f32* yaw) {
    Mtx34 m;
    Vec3 flat;
    SetVec(&flat, dir->x, 0.0f, dir->z);
    fn_7FC90D50(&flat);
    *yaw = Signed(dir->x, VecDot(&lbl_7FDCA04C, &flat));
    fn_7FC90014(&m, -*yaw);
    fn_7FC8FBEC(&flat, &m, dir);
    fn_7FC90D50(&flat);
    *pitch = Signed(dir->y, VecDot(&lbl_7FDCA04C, &flat));
}

void CockpitTurnHead(Cockpit* cockpit) {
    if (cockpit->mFlags & 1) {
        VecZero(&cockpit->mHeadAngles);
        Vec3 ahead = {0.0f, 0.0f, 1.0f};
        TurnStartAtSpeed(&cockpit->mHeadTurn, &ahead, &ahead, kLookSpeed);
        return;
    }
    const f32 x = fn_7FC2EA70(cockpit->mInput, cockpit->mInput->x114_[3]);
    const f32 y = -fn_7FC2EA70(cockpit->mInput, cockpit->mInput->x114_[2]);
    const f32 maxPitch = y < 0.0f ? cockpit->mData->x1dc_ : FAbs(cockpit->mData->x1d8_);
    const f32 maxYaw = x > 0.0f ? cockpit->mData->x1e4_ : FAbs(cockpit->mData->x1e0_);
    const f32 pitch = y * maxPitch;
    const f32 yaw = -x * maxYaw;
    const f32 pitchLeft = -pitch - cockpit->GetHeadAngles()->x;
    const f32 yawLeft = yaw - cockpit->GetHeadAngles()->y;
    const f32 pitchSq = pitchLeft * pitchLeft;
    const f32 yawSq = yawLeft * yawLeft;
    const f32 way = fn_7FC8E954(pitchSq + yawSq);
    if (way < 1.0f) return;
    f32 speed = 5.0f * way;
    if (speed < 2.0f) speed = 2.0f;
    TurnSetSpeed(&cockpit->mHeadTurn, speed);
    Mtx34 m;
    fn_7FC8FF80(&m, pitch);
    fn_7FC908C0(&m, yaw);
    Vec3 dir;
    fn_7FC8FBEC(&dir, &m, &lbl_7FDCA04C);
    TurnSetTo(&cockpit->mHeadTurn, &dir);
    TurnUpdate(&cockpit->mHeadTurn, gObjectDelta);
    CockpitAnglesOf(cockpit->mHeadTurn.GetValue(), &cockpit->GetHeadAngles()->x, &cockpit->GetHeadAngles()->y);
    if (FAbs(cockpit->mHeadAngles.x) + FAbs(cockpit->mHeadAngles.y) > 15.0f) gStats.x38_ += 1.0f;
}

// The compiler's own copy of the inline one, for the calls it does not expand.
f32 fn_7FC2EA70(const CraftInput* input, u32 axis) { return input->Axis(axis); }

void fn_7FC2EA90(Cockpit*) {}

static inline bool CanLookAround() {
    if (lbl_80095DC8->IsActive() && lbl_80095DC8->GetView()->mFlags & CameraView::kFlag200 && lbl_80095DC8->mBlendTime == 0.0f)
        return true;
    return false;
}

static inline void Return(const Cockpit* cockpit, f32* sway) {
    const f32 now = *sway;
    if (now > 0.0f) {
        *sway = now - gObjectDelta * (cockpit->mSwaySpeed / 4.0f);
        if (*sway < 0.0f) *sway = 0.0f;
    } else {
        *sway = now + gObjectDelta * (cockpit->mSwaySpeed / 4.0f);
        if (*sway > 0.0f) *sway = 0.0f;
    }
}

// The head moves against the craft's turns, and slowly back.
void CockpitSwayHead(Cockpit* cockpit) {
    Vec3 shake;
    if (cockpit->UpdateShake(&shake)) cockpit->mSway = shake;
    const f32 back = -cockpit->mSwaySpeed;
    const f32 x = fn_7FC2EA70(cockpit->mInput, cockpit->mInput->mAxis);
    const f32 y = fn_7FC2EA70(cockpit->mInput, cockpit->mInput->x10c_);
    if (!cockpit->mInput->Button(cockpit->mInput->x0e4_) &&
        (!CanLookAround() ||
         (!cockpit->mInput->Axis(cockpit->mInput->x114_[3]) && !cockpit->mInput->Axis(cockpit->mInput->x114_[2]))) &&
        FAbs(x) > 0.1f) {
        if (FAbs(cockpit->mSway.x) < cockpit->mSwayLimit.x) {
            cockpit->mSway.x += gObjectDelta * (x * back);
            if (FAbs(cockpit->mSway.x) > cockpit->mSwayLimit.x)
                cockpit->mSway.x = cockpit->mSway.x > 0.0f ? cockpit->mSwayLimit.x : -cockpit->mSwayLimit.x;
        }
        f32* swayY = &cockpit->mSway.y;
        *swayY += gObjectDelta * (-1.0f * (y * cockpit->mSwaySpeed));
        if (FAbs(*swayY) > cockpit->mSwayLimit.y)
            *swayY = *swayY > 0.0 ? cockpit->mSwayLimit.y : -cockpit->mSwayLimit.y;
    }
    f32* swayZ = &cockpit->mSway.z;
    *swayZ += gObjectDelta * (y * cockpit->mSwaySpeed);
    if (y && FAbs(*swayZ) > cockpit->mSwayLimit.y)      // not z: the game's own slip
        *swayZ = *swayZ > 0.0 ? cockpit->mSwayLimit.z : -cockpit->mSwayLimit.z;
    Return(cockpit, &cockpit->mSway.x);
    f32* swayY = &cockpit->mSway.y;
    Return(cockpit, swayY);
    Return(cockpit, swayZ);

}

void fn_7FC2EEA8(Cockpit*) {}

bool CockpitUpdateShake(Cockpit* cockpit, Vec3* out) {
    VecZero(out);
    if (!cockpit->mShaking) return false;
    const Vec3* limit = &cockpit->mSwayLimit;
    const f32 size = cockpit->mShakeSize * (1.0f - cockpit->mShakeElapsed / cockpit->mShakeTime);
    f32 wave = fn_80053A18(cockpit->mShakePhase * cockpit->mShakeRates.x);
    out->x = size * (wave * limit->x);
    wave = fn_80053A18(cockpit->mShakePhase * cockpit->mShakeRates.y);
    out->y = size * (wave * limit->y);
    wave = fn_80053A18(cockpit->mShakePhase * cockpit->mShakeRates.z);
    out->z = size * (wave * limit->z);
    cockpit->mShakeElapsed += gObjectDelta;
    cockpit->mShakePhase += gObjectDelta;
    if (cockpit->mShakeElapsed > cockpit->mShakeTime) cockpit->StopShake();
    return true;
}

static inline f32 Larger(f32 a, f32 b) {
    if (a > b) return a;
    return b;
}
static inline f32 RandomBetween(f32 low, f32 high) { return low + RandomFloatUpTo(high - low); }
void CockpitShakeFromHit(Cockpit* cockpit, f32 damage) {
    Vec3 rates;
    SetVec(&rates, RandomBetween(30.0f, 50.0f), RandomBetween(35.0f, 60.0f), RandomFloatUpTo(20.0f));
    cockpit->Shake(0.5f, &rates, Larger(damage / fn_7FC3B1A0(gCraftManager.GetCraft(), 6), 0.3f));
}

void CockpitShake(Cockpit* cockpit, f32 seconds, const Vec3* rates, f32 size) {
    if (cockpit->mShaking) {
        cockpit->mShakeElapsed = 0.0f;
        cockpit->mShakeTime = seconds;
        return;
    }
    cockpit->mShakePhase = RandomFloatUpTo(100.0f);
    cockpit->mShakeRates = *rates;
    cockpit->mShakeSize = size;
    cockpit->mShakeElapsed = 0.0f;
    cockpit->mShakeTime = seconds;
    cockpit->mShaking = true;
}

void fn_7FC2F144(Cockpit*) {}

// Made by the compiler for the global value.
void CockpitStaticInit() { gSwaySpeed = fn_7FC14B78(0.02f); }
