#include "Game/Craft.hpp"
#include "Game/CraftHits.hpp"
#include "Game/CraftParts.hpp"
#include "Game/Game.hpp"
#include "Game/Rumble.hpp"
#include "Game/Stats.hpp"
#include "System/Runtime.hpp"

// What the player's craft makes the controller do.

enum { kMaxTimes = 20 };

const f32 kTimes[kNumRumbleEffects] = {         // milliseconds
    85.0f, 150.0f, 150.0f, 650.0f, 300.0f, 400.0f, 500.0f, 600.0f, 700.0f, 120.0f, 2000.0f, 150.0f, 160.0f, 250.0f
};
const f32 kStrengths[kNumRumbleEffects] = {     // the part of the time the motor runs at first; it fades away from there
    0.35f, 0.8f, 0.9f, 0.5f, 0.4f, 0.5f, 0.6f, 0.7f, 0.7f, 0.7f, 0.7f, 0.6f, 0.3f, 0.9f
};
const f32 kCounts[kNumRumbleEffects] = {
    3.0f, 4.0f, 2.0f, 8.0f, 8.0f, 7.0f, 6.0f, 5.0f, 6.0f, 2.0f, 10.0f, 2.0f, 5.0f, 3.0f
};

f32 gRumbleOn[kNumRumbleEffects][kMaxTimes];
f32 gRumbleOff[kNumRumbleEffects][kMaxTimes];
RumbleEffect gRumbleEffects[kNumRumbleEffects];
bool gCraftRumbleReady;
extern const u32 lbl_80093080;      // kNoRumble

void CraftRumbleHit(Craft* craft, const HitInfo* hit) {
    const s32 level = fn_7FC3B1B8(craft, hit->mAmount);
    switch (hit->mKind) {
    case 1:
    case 2:
    case 3:
        CraftRumble(craft, kRumbleHit);
        break;
    case 5:
        if (level < 2)
            CraftRumble(craft, kRumbleCrash1);
        else if (level <= 4)
            CraftRumble(craft, kRumbleCrash2);
        else
            CraftRumble(craft, kRumbleCrash3);
        break;
    default:
        CraftRumble(craft, kRumbleCrash2);
        break;
    }
}

void CraftRumble(Craft* craft, s32 effect) {
    if (craft->GetState() == 5 || craft->GetState() == kCraftDead) return;
    if (gGame.x1c8_) return;
    if (craft->mRumble > effect && gRumble.mPads[0].mActive) return;
    if (craft->mRumbleId != lbl_80093080) RumbleStopId(&gRumble, craft->mRumbleId);
    craft->mRumbleId = RumbleStart(&gRumble, craft->GetInput()->GetPad(), &gRumbleEffects[effect]);
    if (craft->mRumbleId != lbl_80093080) craft->mRumble = effect;
}

static inline Rumble* TheRumble() { return &gRumble; }

static inline void StopAll(Rumble* rumble) {
    for (u32 pad = 0; pad < Rumble::kNumPads; pad++) RumbleStop(rumble, pad);
    rumble->mPaused = true;
}

static inline void FillLists(f32* on, f32* off, f32 time, f32 count, f32 strength) {
    const f32 last = count - 1.0f;
    const f32 each = time / count;
    u32 i = 0;
    while (i < fn_8004F5DC(count)) {
        const f32 part = (1.0f - i++ / last) * strength;
        *on++ = each * part;
        *off++ = each * (1.0f - part);
    }
}

void CraftRumbleSetUp() {
    StopAll(TheRumble());
    for (u32 i = 0; i < kNumRumbleEffects; i++) {
        gRumbleEffects[i].mTime = kTimes[i] / 1000.0f;
        gRumbleEffects[i].mCount = kCounts[i];
        gRumbleEffects[i].mOn = gRumbleOn[i];
        gRumbleEffects[i].mOff = gRumbleOff[i];
        FillLists(gRumbleOn[i], gRumbleOff[i], kTimes[i] / 1000.0f, kCounts[i], kStrengths[i]);
    }
    gCraftRumbleReady = true;
}
