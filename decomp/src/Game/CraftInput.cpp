#include "Engine/Math.hpp"
#include "Engine/Vec.hpp"
#include "Game/Controls.hpp"
#include "Game/Craft.hpp"
#include "System/Heap.hpp"
#include "System/Runtime.hpp"

// The controller as the craft see it: what each button and axis is for, and how long it has been used.

DestructorEntry gCraftControlsDtor;
CraftInput gCraftControls;

CraftInput* CraftInputDtor(CraftInput* input, s16 kind);
void CraftInputClear(CraftInput* input);
void CraftInputSetUp(CraftInput* input);

CraftInput* CraftInputGet() { return &gCraftControls; }

// The compiler's form of an empty destructor.
CraftInput* CraftInputDtor(CraftInput* input, s16 kind) {
    if (input && kind > 0) MemDelete(input);
    return input;
}

void CraftInputReset(CraftInput* input) {
    CraftInputClear(input);
    CraftInputSetUp(input);
    input->mPad = 0;
}

void CraftInputClear(CraftInput* input) {
    input->mButtons = 0;
    input->x1c4_ = 0;
    input->mPressed = 0;
    input->x1c8_ = 0;
    input->mHeldBefore = 0;
    for (u32 i = 0; i < CraftInput::kNumButtons; i++) input->mButtonTime[i] = 0.0f;
    for (u32 i = 0; i < CraftInput::kNumAxes; i++) {
        input->mAxes[i] = 0.0f;
        input->mLastAxes[i] = 0.0f;
        input->mSmoothAxes[i] = 0.0f;
        input->mAxisTime[i] = 0.0f;
        input->mMoveTime[i] = 0.0f;
        input->mSideTime[i] = 0.0f;
    }
    input->mMoveMin = 0.05f;
    input->mMoveMax = 0.4f;
    input->mIdleTime = 10000.0f;
}

// Both lists go on in the fields that have names of their own.
static inline u32& MaskOf(CraftInput* input, CraftButton button) { return (&input->mMasks[0])[button]; }
static inline u32& AxisOf(CraftInput* input, CraftAxis axis) { return (&input->x10c_)[axis]; }

void CraftInputSetUp(CraftInput* input) {
    input->mRepeat = 0;
    input->mHeldBefore = 0;
    for (u32 i = 0; i < kNumCraftButtons; i++) MaskOf(input, CraftButton(i)) = 0;
    for (u32 i = 0; i < kNumCraftAxes; i++) AxisOf(input, CraftAxis(i)) = CraftInput::kNoAxis;

    input->mAxis = kAxisStickX;
    input->x10c_ = kAxisStickY;
    input->mInverted[kAxisStickX] = false;
    input->mInverted[kAxisStickY] = true;
    input->x114_[1] = kAxisLeft;
    input->x114_[0] = kAxisRight;
    input->mWingsMask = kPadL;
    input->x108_ = kPadR;
    input->x0e4_ = kPadZ;
    input->mMasks[10] = kPadA;
    input->mMasks[11] = kPadB;
    input->mMasks[5] = kPadX;
    input->mRepeat |= input->mMasks[5];
    input->x114_[2] = kAxisCStickY;
    input->x114_[3] = kAxisCStickX;
    input->mInverted[kAxisCStickY] = true;
    input->x114_[4] = kAxisCStickY;
    input->x114_[5] = kAxisCStickX;
    input->x0ec_[0] = kPadR;
    input->mRepeat |= input->x0ec_[0];
    input->x104_ = kPadA | kPadB | kPadR;
    input->x0ec_[5] = kPadY;
    input->mRepeat |= input->x0ec_[5];
}

// What is held now counts for nothing until it is let go.
void CraftInputHold(CraftInput* input) {
    input->mPressed = 0;
    ControlsHeldOf(&input->mHeld, 0xFFFFFFFF);
    input->mHeldBefore = input->mHeld;
}

static inline f32 Side(f32 x) { return x < 0.0f ? -1.0f : 1.0f; }

static inline bool IsInverted(const CraftInput* input, u32 axis) {
    return axis == CraftInput::kNoAxis ? false : input->mInverted[axis];
}

static inline f32 Axis(const CraftInput* input, u32 axis) {
    if (axis == CraftInput::kNoAxis) return 0.0f;
    return input->mAxes[axis];
}

static inline f32 LastAxis(const CraftInput* input, u32 axis) {
    if (axis == CraftInput::kNoAxis) return 0.0f;
    return input->mLastAxes[axis];
}

static inline bool IsMovingSlowly(const CraftInput* input, u32 axis) {
    if (axis == CraftInput::kNoAxis) return false;
    const f32 change = FAbs(FAbs(LastAxis(input, axis)) - FAbs(Axis(input, axis)));
    if (change > input->mMoveMin && change < input->mMoveMax) return true;
    return false;
}

void CraftInputUpdate(CraftInput* input, f32 dt) {
    u32 held;
    bool used = false;
    for (u32 i = 0; i < CraftInput::kNumAxes; i++) {
        const f32 last = input->mAxes[i];
        input->mLastAxes[i] = last;
        ControlsAxisValue(&input->mAxes[i], i);
        input->mAxes[i] = fn_7FC68038(0, input->mAxes[i], 0.01f, 0.995f, false);
        const f32 size = FAbs(input->mAxes[i]);
        if (size > 0.0f) used = true;
        if (fn_7FC8F99C(input->mAxes[i], 0.0f, 0.05f) || Side(input->mLastAxes[i]) != Side(input->mAxes[i]))
            input->mSideTime[i] = 0.0f;
        else
            input->mSideTime[i] += dt;
    }
    for (u32 i = 0; i < CraftInput::kNumAxes; i++) {
        if (IsInverted(input, i)) input->mAxes[i] *= -1.0f;
        input->mSmoothAxes[i] += input->mAxes[i];
        input->mSmoothAxes[i] *= 0.5f;
        if (IsMovingSlowly(input, i)) {
            input->mMoveTime[i] += dt;
        } else {
            input->mMoveTime[i] -= dt;
            if (input->mMoveTime[i] < 0.0f) input->mMoveTime[i] = 0.0f;
        }
    }

    ControlsHeldOf(&held, 0xFFFFFFFF);
    if (held) used = true;
    input->mHeldBefore &= held;
    input->mButtons = held & ~(input->mHeld & (input->mRepeat | input->mHeldBefore));
    input->x1c4_ = input->mPressed = held & ~input->mHeld;
    input->mHeld = held;
    input->x1c8_ = held;

    for (u32 i = 0; i < CraftInput::kNumAxes; i++) {
        if (input->mAxes[i])
            input->mAxisTime[i] += dt;
        else
            input->mAxisTime[i] = 0.0f;
    }
    for (u32 i = 0; i < CraftInput::kNumButtons; i++) {
        if (held & (1 << i))
            input->mButtonTime[i] += dt;
        else
            input->mButtonTime[i] = 0.0f;
    }
    if (!used)
        input->mIdleTime += dt;
    else
        input->mIdleTime = 0.0f;
}

// The index of the lowest set bit. If the lower 16 are all clear, that of the highest set one; for 0 it never ends.
u32 LowestBit(void*, u32 mask) {
    u32 bit;
    if (static_cast<u16>(mask)) {
        for (bit = 0; !(mask & 1); bit++) mask >>= 1;
    } else {
        for (bit = 31; !(mask & 0x80000000); bit--) mask <<= 1;
    }
    return bit;
}

// Made by the compiler: the global object's constructor.
static inline CraftInput* Construct(CraftInput* input) {
    CraftInputClear(input);
    CraftInputSetUp(input);
    input->mPad = 0;
    return input;
}
void CraftControlsStaticInit() { fn_8004D65C(Construct(&gCraftControls), reinterpret_cast<void*>(CraftInputDtor), &gCraftControlsDtor); }
