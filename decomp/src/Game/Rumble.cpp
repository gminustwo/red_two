#include "Game/Rumble.hpp"

#include "Game/Craft.hpp"
#include "Game/Progress.hpp"
#include "System/Heap.hpp"
#include "System/Pad.hpp"
#include "System/Runtime.hpp"

DestructorEntry gRumbleDtor;
Rumble gRumble;
bool gRumbleReady;

enum { kOptionRumble = 0x20 };
enum { kMotorStop, kMotorRumble, kMotorStopHard };

// The compiler's form of the destructor.
Rumble* RumbleDtor(Rumble* rumble, s16 kind) {
    if (rumble) {
        RumbleClose(rumble);
        if (kind > 0) MemDelete(rumble);
    }
    return rumble;
}

bool RumbleInit(Rumble* rumble) {
    gRumbleReady = true;
    rumble->mOff = false;
    RumbleReset(rumble);
    return true;
}

static inline void StopAll(Rumble* rumble) {
    for (u32 pad = 0; pad < Rumble::kNumPads; pad++) RumbleStop(rumble, pad);
    rumble->mPaused = true;
}

void RumbleClose(Rumble* rumble) {
    rumble->mOff = true;
    StopAll(rumble);
    RumbleReset(rumble);
}

void RumbleReset(Rumble* rumble) {
    StopAll(rumble);
    rumble->mNextId = 0;
    for (u32 pad = 0; pad < Rumble::kNumPads; pad++) rumble->mPads[pad].Clear();
    rumble->mPaused = true;
}

static inline bool IsConnected(u32 pad) {
    const Pad* state = PadGet(pad);
    return state && state->mConnected;
}

static inline bool HasReading(u32 pad) {
    const Pad* state = PadGet(pad);
    return state && state->mChecked;
}

static inline void Restart(Rumble* rumble, u32 pad, bool on, bool active) {
    rumble->mPads[pad].Clear();
    rumble->mPads[pad].mActive = true;
    if (active) rumble->mPads[pad].mOn = on;
}

u32 RumbleStart(Rumble* rumble, u32 pad, const RumbleEffect* effect) {
    if (rumble->IsOff()) return kNoRumble;
    if (HasReading(pad)) {
        Restart(rumble, pad, rumble->mPads[pad].mOn, rumble->mPads[pad].mActive);
        rumble->mPads[pad].mFlags |= 1;
        rumble->mPads[pad].mEffect = effect;
        rumble->mPads[pad].mId = rumble->mNextId;
        rumble->mNextId++;
        if (rumble->mNextId == kNoRumble) rumble->mNextId = 0;
    } else {
        rumble->mPads[pad].Clear();
    }
    return rumble->mPads[pad].mId;
}

static inline void Stop(Rumble* rumble, u32 pad) {
    if (IsConnected(pad)) PADControlMotor(pad, kMotorStopHard);
    rumble->mPads[pad].mOn = false;
    rumble->mPads[pad].mActive = false;
    rumble->mPads[pad].mId = kNoRumble;
}

void RumbleStop(Rumble* rumble, u32 pad) { Stop(rumble, pad); }

void RumbleStopId(Rumble* rumble, u32 id) {
    if (id == kNoRumble) return;
    for (u32 pad = 0; pad < Rumble::kNumPads; pad++) {
        if (rumble->mPads[pad].mActive && rumble->mPads[pad].mId == id) {
            Stop(rumble, pad);
            return;
        }
    }
}

static inline void StopNow(Rumble* rumble) {
    for (u32 pad = 0; pad < Rumble::kNumPads; pad++) Stop(rumble, pad);
    rumble->mPaused = true;
}

void RumbleUpdate(Rumble* rumble, f32 dt) {
    if (rumble->mPaused) {
        if (rumble->mPaused && CraftInputGet() && CraftInputGet()->mIdleTime < 600.0f) rumble->mPaused = false;
    }
    if (gProgress.mOptions & kOptionRumble) {
        if (rumble->IsOff()) rumble->mOff = false;
    } else if (!rumble->IsOff()) {
        rumble->mOff = true;
        StopNow(rumble);
    }
    if (rumble->IsOff()) return;

    for (u32 i = 0; i < Rumble::kNumPads; i++) {
        if (IsConnected(i)) {
            if (!HasReading(i) && rumble->mPads[i].IsActive())
                rumble->mPads[i].Miss();
            else
                rumble->mPads[i].SetMissed(0);
            if (rumble->mPads[i].GetMissed() > 4)
                Stop(rumble, i);
            else if (rumble->mPads[i].GetMissed())
                continue;
        }
        if (rumble->mPads[i].IsActive()) {
            if (rumble->mPads[i].GetTime() < rumble->mPads[i].GetLength()) {
                const f32 at = rumble->mPads[i].GetTime() / rumble->mPads[i].GetLength() * rumble->mPads[i].GetCount();
                const s32 index = s32(at);
                const f32 rest = at - index;
                const s32 last = rumble->mPads[i].GetCount() - 1;
                if (index >= last) {
                    rumble->mPads[i].SetOnTime(rumble->mPads[i].GetOn(last));
                    rumble->mPads[i].SetOffTime(rumble->mPads[i].GetOff(last));
                } else {
                    rumble->mPads[i].SetOnTime(rumble->mPads[i].GetOnBetween(index, rest));
                    rumble->mPads[i].SetOffTime(rumble->mPads[i].GetOffBetween(index, rest));
                }
                rumble->mPads[i].Advance(dt);
            } else {
                rumble->mPads[i].SetActive(false);
                rumble->mPads[i].SetId(kNoRumble);
                rumble->mPads[i].SetOn(false);
                if (HasReading(i)) PADControlMotor(i, kMotorStop);
            }
        }
        if (HasReading(i) && rumble->mPads[i].IsActive()) {
            if (rumble->mPads[i].GetUntilSwitch() <= 0.0f) {
                if (rumble->mPads[i].mFlags & 1) {
                    rumble->mPads[i].ClearFlag(1);
                    if (rumble->mPads[i].IsOn()) goto on;
                }
                if (!rumble->mPads[i].IsOn()) {
                    PADControlMotor(i, kMotorRumble);
                on:
                    rumble->mPads[i].SetOn(true);
                    rumble->mPads[i].SetUntilSwitch(rumble->mPads[i].GetOnTime());
                } else {
                    PADControlMotor(i, kMotorStop);
                    rumble->mPads[i].SetOn(false);
                    rumble->mPads[i].SetUntilSwitch(rumble->mPads[i].GetOffTime());
                }
            }
            rumble->mPads[i].CountDown(dt);
        }
    }
}

// Made by the compiler: registers the destructor of gRumble.
void RumbleStaticInit() { fn_8004D65C(&gRumble, reinterpret_cast<void*>(RumbleDtor), &gRumbleDtor); }
