#include "Engine/Math.hpp"
#include "Engine/Placement.hpp"
#include "Engine/Vec.hpp"
#include "Game/Craft.hpp"
#include "Game/CraftBase.hpp"
#include "Game/CraftCamera.hpp"
#include "Game/CraftMove.hpp"
#include "Game/CraftParts.hpp"
#include "Game/CraftWeapons.hpp"
#include "Game/Game.hpp"
#include "Game/ObjectRegistry.hpp"
#include "Game/Progress.hpp"
#include "Game/Stats.hpp"
#include "Game/StickCurve.hpp"
#include "Game/TargetingScreen.hpp"

enum { kBrake = 8, kThrottle = 9 };     // in CraftInput's mMasks and x114_
enum { kTargetingButton = 5 };          // in x0ec_

static inline f32 Lerp(f32 a, f32 b, f32 t) { return a + t * (b - a); }

static inline f32 Clamp(f32 x, f32 low, f32 high) {
    if (x < low) x = low;
    if (x > high) x = high;
    return x;
}

bool fn_7FC33148() {
    if (gGame.mMission == kMissionRazor || gGame.mMission == kMissionIson || gGame.mMission == kMissionEndor ||
        (gGame.mMission == kMissionBespin && gGame.mMissionPart == 0) ||
        (gGame.mMission == kMissionDs2 && gGame.mMissionPart == 1) ||
        (gGame.mMission == kMissionMaw && gGame.mMissionPart == 0) || gGame.mMission == kMissionAsteroids)
        return true;
    return false;
}

// Towards the plane that counts as level.
bool CraftNearsLevel(Craft* craft) {
    if (!craft->mHome) {
        if (fn_7FC33148()) return false;
        if (VecDot(&craft->mPlace.mAxis.z, &craft->x5bc_.mAxis.y) < 0.0f) return true;
    } else if ((craft->mPlace.mAxis.z.y > 0.0f && craft->mPlace.mPos.y < craft->x5bc_.mPos.y) ||
               (craft->mPlace.mAxis.z.y < 0.0f && craft->mPlace.mPos.y > craft->x5bc_.mPos.y)) {
        return true;
    }
    return false;
}

f32 CraftAngleToUp(Craft* craft) {
    return 57.29578f * fn_7FC8DE10(FAbs(VecDot(&craft->mPlace.mAxis.z, &craft->x5bc_.mAxis.y)));
}

// The ways through the Death Stars.
static inline bool IsInside() {
    if ((gGame.mMission == kMissionDs1 && gGame.mMissionPart == 2) || (gGame.mMission == kMissionDs2 && gGame.mMissionPart > 0))
        return true;
    return false;
}

f32 CraftYawFactor(Craft* craft) {
    f32 factor = 1.0f;
    if (GetCraftCamera()->InCockpit()) factor *= craft->mData->x20c_;
    if (IsInside())
        factor *= craft->mData->x064_;
    else
        factor *= craft->mData->x074_;
    return factor;
}

f32 CraftPitchFactor(Craft* craft) {
    f32 factor = 1.0f;
    if (GetCraftCamera()->InCockpit()) factor *= craft->mData->x208_;
    if (IsInside())
        factor *= craft->mData->x068_;
    else
        factor *= craft->mData->x078_;
    return factor;
}

static inline f32 WingsButton(const CraftInput* input) { return input->Button(input->mWingsMask); }
static inline f32 BrakeRate(const CraftData* data) { return data->x024_; }
static inline u32 MaskOf(const CraftInput* input, u32 button) { return input->mMasks[button]; }
static inline u32 AxisNumber(const CraftInput* input, u32 axis) { return input->x114_[axis]; }
static inline f32 AxisValue(const CraftInput* input, u32 axis) { return input->mAxes[axis]; }
static inline f32 AxisOf(const CraftInput* input, u32 axis) { return axis == CraftInput::kNoAxis ? 0.0f : AxisValue(input, axis); }
static inline f32 Brake(const CraftInput* input) {
    return input->Button(MaskOf(input, kBrake)) + AxisOf(input, AxisNumber(input, 1));
}
static inline f32 Throttle(const CraftInput* input) {
    return input->Button(MaskOf(input, kThrottle)) + AxisOf(input, AxisNumber(input, 0));
}
static inline f32 BrakeNow(const CraftInput* input) {
    return input->Button(MaskOf(input, kBrake)) + fn_7FC2EA70(input, AxisNumber(input, 1));
}
static inline f32 ThrottleNow(const CraftInput* input) {
    return input->Button(input->mMasks[kThrottle]) + fn_7FC2EA70(input, AxisNumber(input, 0));
}

static inline u32 OtherMask(const CraftInput* input) { return input->x108_; }

static inline void NoteButtons(Craft* craft, bool wings, bool other) {
    craft->x751_ = other;
    craft->x750_ = wings;
}

bool CraftCheckButtons(Craft* craft) {
    const bool wings = WingsButton(craft->GetInput()) > 0.0f;
    const bool other = craft->GetInput()->Held(OtherMask(craft->GetInput())) > 0.0f;
    if (!craft->x6fb_) {
        craft->x74f_ = false;
        NoteButtons(craft, wings, other);
        return false;
    }
    if (!wings || !other) {
        craft->x74f_ = false;
        NoteButtons(craft, wings, other);
        return false;
    }
    if (craft->x74f_) {
        NoteButtons(craft, wings, other);
        return true;
    }
    if (other && !craft->x751_) {
        NoteButtons(craft, wings, other);
        craft->x74f_ = true;
        return true;
    }
    return false;
}

void fn_7FC31D30(Craft* craft) {
    f32 speed = craft->x6cc_;
    f32 brake;
    if (Brake(craft->GetInput()) && !Throttle(craft->GetInput())) {
        brake = BrakeNow(craft->GetInput());
        f32 to = craft->x23c_() + (1.0f - brake) * (craft->x238_() - craft->x23c_());
        if (FAbs(to - speed) > FAbs(gObjectDelta * BrakeRate(craft->GetData()))) {
            if (to < speed)
                to = speed + gObjectDelta * craft->GetData()->x024_;
            else
                to = speed - gObjectDelta * craft->GetData()->x024_;
        }
        speed = to;
    }
    if (WingsButton(craft->GetInput()) && craft->x6fb_) speed = craft->x23c_();
    if (speed < craft->x23c_()) speed = craft->x23c_();
    const f32 throttle = ThrottleNow(craft->GetInput());
    const f32 most = craft->x238_() + throttle * (craft->x234_() - craft->x238_());
    if (Throttle(craft->GetInput()) && speed < most &&
        (!WingsButton(craft->GetInput()) || !craft->x6fb_))
        speed = most;
    if (Brake(craft->GetInput()) && !Throttle(craft->GetInput())) {
        brake = BrakeNow(craft->GetInput());
        gStats.x3c_ = -Clamp(brake, 0.0f, WingsButton(craft->GetInput()) ? 1.0f : 0.8f);
    } else if (!Brake(craft->GetInput()) && Throttle(craft->GetInput())) {
        if (!(gStats.x3c_ > 0.9f)) gStats.x3c_ = Clamp(ThrottleNow(craft->GetInput()), 0.0f, 0.8f);
    } else {
        gStats.x3c_ = 0.0f;
    }
    if (!Brake(craft->GetInput()) && !Throttle(craft->GetInput()) && craft->mPlace.x3c_ < craft->x238_()) {
        speed += gObjectDelta * craft->GetData()->x020_;
        if (speed > craft->x238_()) speed = craft->x238_();
    }
    if (speed > craft->x234_()) speed = craft->x234_();
    craft->x6cc_ = speed;
}

f32 CraftSpeed(Craft* craft) { return craft->mData->mBoostSpeed * craft->x484_; }
f32 CraftSlowest(Craft* craft) { return craft->mData->mMinSpeed * craft->x484_; }

static inline f32 Speeding(const Craft* craft) {
    if (craft->x6fb_ && craft->x74f_) return 1.0f;
    return 0.0f;
}

static inline f32 HeldTime(CraftInput* input, u32 mask) { return input->mButtonTime[LowestBit(input, mask)]; }

static inline f32 X6dc(const Craft* craft) { return craft->x6dc_; }
static inline f32 X6e0(const Craft* craft) { return craft->x6e0_; }

void CraftSteer(Craft* craft) {
    f32 x, y;
    CraftCheckUpgrade(craft);
    CraftCheckButtons(craft);
    craft->x17c_();
    craft->Throttle();
    if (GetCraftCamera()->InCockpit()) {
        f32 look = FAbs(fn_7FC2EA70(craft->mInput, craft->mInput->x114_[2]));       // not used
        if (!(look > 0.1f)) look = FAbs(fn_7FC2EA70(craft->mInput, craft->mInput->x114_[3]));
    }
    x = fn_7FC2EA70(craft->mInput, craft->mInput->mAxis);
    y = fn_7FC2EA70(craft->mInput, craft->mInput->x10c_);
    fn_7FC68254(&x, &y);

    // How far the stick is moved, 0 to 1: slow near the middle.
    f32 yaw = FAbs(x);
    if (FAbs(yaw) <= 0.3f)
        yaw = 0.15f * fn_7FC68038(0, yaw, 0.0f, 0.3f, false);
    else if (FAbs(yaw) <= 0.8f)
        yaw = 0.15f + 0.25f * fn_7FC68038(0, yaw, 0.3f, 0.8f, false);
    else
        yaw = 0.4f + 0.6f * fn_7FC68038(0, yaw, 0.8f, 1.0f, false);
    if (x < 0.0f) yaw *= -1.0f;
    yaw *= craft->x6dc_;
    yaw *= craft->YawFactor();
    f32 pitch = FAbs(y);
    if (FAbs(pitch) <= 0.3f)
        pitch = 0.15f * fn_7FC68038(0, pitch, 0.0f, 0.3f, false);
    else if (FAbs(pitch) <= 0.8f)
        pitch = 0.15f + 0.25f * fn_7FC68038(0, pitch, 0.3f, 0.8f, false);
    else
        pitch = 0.4f + 0.6f * fn_7FC68038(0, pitch, 0.8f, 1.0f, false);
    if (y < 0.0f) pitch *= -1.0f;
    pitch *= craft->x6dc_;
    pitch *= craft->PitchFactor();

    f32 bankShare = 1.0f;
    f32 yawShare = 1.0f;
    f32 over = 0.0f;                    // not used in the end
    f32 hard = 0.0f;
    f32 pitchShare = 1.0f;
    f32 bank = yaw * craft->GetData()->x044_ * X6e0(craft);
    f32 turn, share;
    if (WingsButton(craft->GetInput())) {
        if (!Speeding(craft)) {
            share = 0.0f;
            bankShare = 0.0f;
            pitchShare = 0.0f;
        } else {
            share = 1.0f - 0.65f;
            bankShare = 1.0f - 0.65f;
            pitchShare = 1.0f - 0.65f;
        }
        if (craft->x6fb_ && FAbs(x) >= 0.97f) {
            f32 part = fn_7FC68038(0, FAbs(x), 0.97f, 1.0f, false);
            hard = part;
            part *= 0.85f;
            bankShare = Lerp(1.0f, bankShare + craft->mData->x050_, part);
            f32 more = share + craft->mData->x054_;
            more = Lerp(1.0f, more, part);
            yawShare = more;
        } else {
            bankShare = yawShare = fn_7FC68038(0, FAbs(x), 0.0f, 0.97f, false);
        }
        if (craft->x6fb_ && FAbs(y) >= 0.97f) {
            const f32 hardPitch = fn_7FC68038(0, FAbs(y), 0.97f, 1.0f, false);
            pitchShare = Lerp(1.0f, pitchShare + craft->mData->x058_, hardPitch);
        } else {
            pitchShare = fn_7FC68038(0, FAbs(y), 0.0f, 0.97f, false);
        }
    }

    bool steep = false;
    if (GetCraftCamera()->InCockpit() || fn_7FC33148())
        craft->x6fd_ = true;
    else
        craft->x6fd_ = false;
    if (!craft->x6fd_) {
        if (CraftNearsLevel(craft)) {
            craft->x6fd_ = false;
            const f32 limit = craft->GetData()->x030_;
            if (FAbs(craft->mPitch) >= limit) steep = true;
        } else {
            craft->x6fd_ = true;
        }
    }
    if (craft->x6fd_ && CraftSteepness(craft) > 0.45f) craft->x701_ = true;

    if (craft->mInput->Button(craft->mInput->x0e4_) && craft->mState != kCraftAtEdge && craft->x170_()) {
        turn = 0.0f;
        const f32 held = HeldTime(craft->mInput, craft->mInput->x0e4_);
        bank *= Lerp(1.0f, 3.0f, Clamp(held / 0.5f, 0.0f, 1.0f));
        if (VecDot(&gGame.x1d4_.mAxis.y, &craft->mPlace.mAxis.y) < 0.5f) gStats.x34_ = true;
    } else {
        turn = -yaw * craft->GetData()->x02c_ * X6dc(craft);
        const f32 banked = FAbs(craft->mBank);          // not used, like the next two
        const f32 turned = FAbs(turn);
        const f32 left = FAbs(yaw) - FAbs(craft->mBank);
        const f32 limit = craft->GetData()->x030_;
        if (FAbs(craft->mPitch) < limit && craft->mPlace.mAxis.y.y >= 0.0f) {
            if ((bank < 0.0f && craft->x44c_) || (bank > 0.0f && !craft->x44c_)) {
                if (!fn_7FC8F99C(craft->mPlace.mAxis.x.y, 0.0f, 0.001f)) {
                    const f32 share = Lerp(0.6f, 0.8f, FAbs(x));
                    turn *= Lerp(share, 1.0f, 1.0f < hard ? 1.0f : hard);
                    if (yawShare >= 1.0f) bank *= Lerp(1.0f, 1.3f, FAbs(x));
                }
            }
        }
    }
    if (steep) {
        bank *= 2.0f;
        turn = 0.0f;
    }
    craft->x700_ = steep;
    if (craft->x6fd_) {
        if (!craft->mInput->Button(craft->mInput->x0e4_) || !craft->x170_()) bank *= 1.0f - CraftSteepness(craft);
    }
    f32 pitchTurn = pitch * craft->GetData()->x034_ * X6dc(craft);
    if ((craft->mBank < 0.0f && yaw > 0.0f) || (craft->mBank > 0.0f && yaw < 0.0f)) over = 1.0f;
    const f32 most = craft->GetData()->x040_;
    if (FAbs(craft->mPitch) > most) over += FAbs(craft->mPitch);
    turn *= yawShare;
    bank *= bankShare;
    pitchTurn *= pitchShare;

    const f32 side = fn_7FC68038(0, x, 0.0f, 0.95f, false);
    if (!craft->mInput->Button(craft->mInput->x0e4_) || !craft->x170_()) {
        if (FAbs(craft->X61c()) < 0.4f && craft->X610() >= 0.0f && FAbs(y) < 0.5f && 0.0f != side) {
            const f32 to = side * craft->mData->x04c_;
            const f32 rest = FAbs(to - craft->mBank);
            if (FAbs(bank) > rest) bank = rest;
            bank = FAbs(bank);
            if (craft->mBank > to) bank = -bank;
        }
    }
    if (craft->x701_ && (!craft->mInput->Button(craft->mInput->x0e4_) || !craft->x170_())) bank = 0.0f;
    craft->mSteerTurn.x = pitchTurn;
    craft->mSteerTurn.y = turn;
    craft->mSteerTurn.z = bank;
}

bool CraftIsUnderWay(Craft* craft) {
    if (craft->x164_() > 2.0f) return true;
    return false;
}

void fn_7FC331D0(Craft*) {}

static inline u8 PilotUpgrade(u8 upgrade) { return UpgradeLevel(&gProgress, gProgress.mPilot, upgrade); }
static inline bool HasUpgrade(u8 upgrade) { return PilotUpgrade(upgrade) != 0; }

static inline void AddRepeat(CraftInput* input, u32 mask) {
    const u32 repeat = input->mRepeat | mask;
    input->mRepeat = repeat;
}
static inline void RemoveRepeat(CraftInput* input, u32 mask) {
    const u32 repeat = input->mRepeat & ~mask;
    input->mRepeat = repeat;
}

// A button in mRepeat counts when it goes down only, not while it is held.
void CraftCheckUpgrade(Craft* craft) {
    if (HasUpgrade(6)) {
        if (!craft->x70a_) {
            AddRepeat(craft->GetInput(), craft->GetInput()->GetLaserMask());
            craft->x70a_ = true;
        }
    } else if (craft->mHealth.x68_()) {
        if (craft->mHealth.x6c_()) {
            AddRepeat(craft->GetInput(), craft->GetInput()->GetLaserMask());
            craft->x70a_ = true;
        } else {
            RemoveRepeat(craft->GetInput(), craft->GetInput()->GetLaserMask());
            craft->x70a_ = false;
        }
    }
}

bool fn_7FC332BC(CraftHealth*) { return false; }
bool fn_7FC332C4(CraftHealth*) { return false; }

void CraftAimStart(Craft* craft) {
    if (craft->x708_) return;
    craft->x708_ = true;
    fn_7FCD812C(false);
    if (!GetCraftCamera()->InCockpit()) {
        CameraToggleCockpit(lbl_80095DC8, true);
        craft->x709_ = false;
    } else {
        craft->x709_ = true;
    }
    if (craft->mCockpit) craft->mCockpit->mFlags |= 1;
}

// keepView: only if force says so is the view from before the start taken again.
void CraftAimEnd(Craft* craft, bool keepView, bool force) {
    if (!craft->x708_) {
        if (keepView && fn_7FCD850C()) fn_7FCD8304(false, false);
        return;
    }
    craft->x708_ = false;
    if (!craft->x709_ && (!keepView || force)) {
        if (GetCraftCamera()->InCockpit()) CameraToggleCockpit(lbl_80095DC8, true);
    }
    bool on = GetCraftCamera()->InCockpit();
    if (keepView) on = false;
    fn_7FCD8304(on, false);
    if (craft->GetCockpit()) craft->GetCockpit()->mFlags &= ~1;
}

void CraftAimControl(Craft* craft) {
    if (!craft->x334_()) {
        if (craft->x708_) craft->x184_(true, false);
        return;
    }
    if (craft->mState != kCraftFlying) {
        if (craft->x708_)
            craft->x184_(true, false);
        else if (fn_7FCD84A4(true) && !fn_7FCD850C())
            fn_7FCD8304(false, false);
        return;
    }
    if (craft->x70a_) {
        if (craft->mInput->Button(craft->mInput->x0ec_[kTargetingButton])) {
            if (!craft->x708_)
                craft->AimStart();
            else
                craft->x184_(false, false);
        }
    } else if (!fn_7FCD850C()) {
        if (craft->mInput->Button(craft->mInput->x0ec_[kTargetingButton])) {
            if (!craft->x708_) craft->AimStart();
        } else if (craft->x708_) {
            craft->x184_(false, false);
        }
    }
    if (craft->x708_) {
        if (!GetCraftCamera()->InCockpit()) craft->x184_(true, false);
    } else if (fn_7FCD84A4(true) && !fn_7FCD850C()) {
        fn_7FCD8304(GetCraftCamera()->InCockpit(), false);
    }
}
