#include "Engine/Vec.hpp"
#include "Game/BlobParticles.hpp"
#include "Game/CraftCamera.hpp"
#include "Game/CraftParts.hpp"
#include "Game/EngineGlow.hpp"
#include "Game/ObjectRegistry.hpp"

// What every craft does with the glow and the flames of its engines; the engine's own classes draw them.

const f32 kPuffPause = 0.125f;          // seconds that have to pass between two puffs of smoke

// CraftFlames with its table spelled out: the units of the classes set the pointer themselves.
struct Flames;
struct FlamesTable {
    u8 x00_[8];
    const PlasmaParams* (*Params)(Flames*);     // +0x08
    const u32* (*Bones)(Flames*);               // +0x0C
};
struct Flames {
    u8 x00_[0x14];
    f32 mSpeed;             // +0x14: the craft's before this frame
    f32 mLow;               // +0x18: the range it is in
    f32 mHigh;
    u8 x20_[4];
    FlamesTable* mTable;    // +0x24
    u8 x28_;
    bool mReady;            // +0x29: slow enough for long enough to puff again
    f32 mWait;              // +0x2C

    const PlasmaParams* Params() { return mTable->Params(this); }
    const u32* Bones() { return mTable->Bones(this); }
};
CHECK_SIZEOF(Flames, sizeof(CraftFlames));
static inline Flames* Of(CraftFlames* flames) { return reinterpret_cast<Flames*>(flames); }

void fn_7FC3DA7C(CraftGlow* glow, u32 model, u32 kind, bool x250) {
    glow->x250_ = x250;
    fn_7FC76410(reinterpret_cast<EngineGlow*>(glow), kind, model);
}

void fn_7FC3DAAC(CraftGlow* glow) { fn_7FC7650C(reinterpret_cast<EngineGlow*>(glow)); }

void fn_7FC3DACC(CraftGlow* glow, const Placement* place, u32 r5) {
    if (glow->x250_ || !InCockpit()) fn_7FC7618C(reinterpret_cast<EngineGlow*>(glow), place, r5);
}

static inline f32 X10(const Craft* craft) { return craft->mClass == kCraftNsf ? 0.3f : 0.0f; }

static inline void Init(CraftFlames* flames, f32 speed, f32 low, f32 high, u32 model, f32 x10) {
    flames->x29_ = true;
    flames->x2c_ = kPuffPause;
    flames->x28_ = 0;
    fn_7FC773D0(reinterpret_cast<EngineFlames*>(flames), speed, low, high, model, x10);
}

void fn_7FC3DB28(CraftFlames* flames, Craft* craft) {
    Init(flames, craft->GetSpeed(), craft->GetData()->GetMinSpeed(), craft->GetData()->GetMaxSpeed(), craft->mModel, X10(craft));
}

void fn_7FC3DB8C(CraftFlames* flames, Craft* craft) {
    flames->x29_ = true;
    flames->x2c_ = kPuffPause;
    fn_7FC773D0(reinterpret_cast<EngineFlames*>(flames), craft->GetSpeed(), craft->GetData()->GetMinSpeed(), craft->GetData()->GetMaxSpeed(), craft->mModel, X10(craft));
}

static inline void Update(Flames* flames, Craft* craft, bool puffs) {
    if (puffs) {
        const PlasmaParams* params = flames->Params();
        const f32 faster = FMin(50.0f * ((craft->mPlace.x3c_ - flames->mSpeed) / (flames->mHigh - flames->mLow)), 1.0f);
        if (faster > 1.1f * params->x2c_) {
            if (flames->mWait <= 0.0f && flames->mReady) {
                CraftPuffs(craft, gObjectCamera, params->x00_, flames->Bones(), params->x34_, params->x32_,
                            params->x1c_, params->x20_ * (params->x10_ * params->x14_), params->x10_ * params->x20_, params->x20_);
                flames->mReady = false;
                flames->mWait = 0.75f;
            }
            flames->mWait -= gObjectDelta;
        } else if (!flames->mReady) {
            if (faster < kPuffPause * params->x2c_) {
                if (flames->mWait <= 0.0f) {
                    flames->mReady = true;
                    flames->mWait = kPuffPause;
                } else {
                    flames->mWait -= gObjectDelta;
                }
            } else {
                flames->mWait = 0.75f;
            }
        } else {
            flames->mWait = kPuffPause;
        }
    }
    fn_7FC773FC(reinterpret_cast<EngineFlames*>(flames), &craft->mPlace);
}

void fn_7FC3DBE8(CraftFlames* flames, Craft* craft, bool puffs) { Update(reinterpret_cast<Flames*>(flames), craft, puffs); }

void fn_7FC3DD88(CraftFlames* flames, const Placement* place, u32 r5) {
    if (flames->x28_ || !InCockpit()) fn_7FC77514(reinterpret_cast<EngineFlames*>(flames), place, r5);
}
