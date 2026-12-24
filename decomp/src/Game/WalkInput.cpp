#include "Game/StickCurve.hpp"

#include "Game/WalkInput.hpp"

#include "Engine/Math.hpp"
#include "Engine/Placement.hpp"
#include "Game/Controls.hpp"
#include "Game/CraftCamera.hpp"
#include "System/Memory.hpp"

struct Gait {
    f32 mMost;                      // the stick's push up to which it is this one
    s32 mGait;
    f32 mFrom;                      // the animation's rate at both ends
    f32 mTo;
};

static const Gait kGaits[5] = {
    {0.0001f, 0, 0.0f, 1.0f}, {0.5f, 1, 1.0f, 2.0f}, {0.65f, 2, 0.8f, 1.2f}, {0.8f, 3, 0.8f, 1.2f}, {1.0f, 4, 0.8f, 1.4f},
};
static const Gait kOtherGaits[3] = {
    {0.0001f, 0, 0.0f, 1.0f}, {0.7f, 2, 0.7f, 1.0f}, {1.0f, 4, 0.8f, 1.2f},
};

static inline f32 Atan2(f32 y, f32 x) { return fn_80053680(y, x); }

static inline void VecSet(Vec3* out, f32 x, f32 y, f32 z) {
    out->x = x;
    out->y = y;
    out->z = z;
}

void WalkInputStick(WalkInput* input) {
    f32 x, y;
    if (ControlsStick(&x, &y)) {
        fn_7FC68254(&x, &y);

        // From a circle to a square
        f32 newX = FAbs(x);
        const f32 across = newX;
        f32 newY = FAbs(y);
        const f32 along = newY;
        if (newX > 0.01f && newY > 0.01f) {
            const f32 length = fn_7FC8E954(across * across + along * along);
            if (across >= along) {
                newX = length;
                newY = length * along / across;
            } else {
                newY = length;
                newX = length * across / along;
            }
        }
        if (x < 0.0f) newX = -newX;
        if (y < 0.0f) newY = -newY;

        input->mStick.x = newX;
        input->mStick.z = -newY;
        input->mStick.y = 0.0f;
        f32 length = fn_7FC90A9C(&input->mStick);
        if (length <= 0.0f) {
            input->mStick.x = input->mStick.z = 0.0f;
            input->mPush = 0.0f;
            input->mFullAngle = 0.0f;
            input->mAngle = 0.0f;
            input->mEighth = -1;
        } else {
            input->mStick.x /= length;
            input->mStick.z /= length;
            length *= 1.0f / 0.95f;
            if (length > 1.0f) length = 1.0f;
            input->mPush = length;
            input->mStick.x *= length;
            input->mStick.z *= length;
            input->mAngle = 57.29578f * Atan2(input->mStick.x, input->mStick.z);
            input->mFullAngle = input->mAngle < 0.0f ? 360.0f + input->mAngle : input->mAngle;
            input->mEighth = s8(input->mFullAngle / 45.0f);
        }
    }
}

void WalkInputClear(WalkInput* input) { MemSet(input, 0, sizeof(WalkInput)); }

void WalkInputUpdate(WalkInput* input) {
    WalkInputStick(input);
    input->mPressed = ControlsPressed(0x800);
    input->mHeld = ControlsHeld(0x800);
}

bool WalkInputWay(WalkInput* input, const void* unused, const Vec3* up) {
    if (0.0f == input->mPush) {
        input->mWay.x = 0.0f;
        input->mWay.y = 0.0f;
        input->mWay.z = 0.0f;
        return false;
    } else {
        Vec3 way;
        const Placement* camera = &CameraNowForChange()->mPlace;
        Mtx34 m;
        PlacementMatrix(camera, &m);
        if (FAbs(VecDot(up, &camera->mAxis.z)) >= 0.70710677f) {     // it looks up or down
            VecSet(&way, -input->mStick.x, input->mStick.z, 0.0f);
        } else {
            VecSet(&way, -input->mStick.x, 0.0f, input->mStick.z);
        }
        fn_7FC8FBEC(&way, &m, &way);
        fn_7FC8F7C4(&way, &way, up);
        fn_7FC90D50(&way);
        input->mWay = way;
        return false;
    }
}

void WalkInputGait(WalkInput* input, const void* unused, s32 unused2, s32 kind) {
    int n;
    const Gait* tables[WalkInput::kNumGaits];
    f32 pushes[WalkInput::kNumGaits];
    tables[1] = nullptr;
    pushes[0] = 0.0f;
    if (kind != 1) {
        pushes[0] = input->mPush;
        tables[0] = kGaits;
    } else {
        pushes[0] = input->mPush;
        tables[0] = kOtherGaits;
    }

    for (int i = 0; tables[i] && i < WalkInput::kNumGaits; i++) {
        const Gait* table = tables[i];
        if (pushes[i] > 1.0f) pushes[i] = 1.0f;
        for (n = 0;; n++) {
            if (pushes[i] <= table[n].mMost) {
                input->mLastGait[i] = input->mGait[i];
                input->mGait[i] = table[n].mGait;
                // Not back to a slower one for a small change
                if (kind == input->mKind && input->mLastGait[i] - input->mGait[i] == 1 && pushes[i] > 0.0f &&
                    input->mLastPush[i] - pushes[i] < 0.05f) {
                    n++;
                    input->mGait[i] = table[n].mGait;
                    pushes[i] = input->mLastPush[i];
                }
                const f32 low = n > 0 ? table[n - 1].mMost : 0.0f;
                const f32 high = table[n].mMost;
                const f32 part = (low - pushes[i]) / (low - high);
                input->mPart[i] = part;
                input->mRate[i] = table[n].mFrom + part * (table[n].mTo - table[n].mFrom);
                break;
            }
        }
        input->mLastPush[i] = pushes[i];
    }
    input->mKind = kind;
}
