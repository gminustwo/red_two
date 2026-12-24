#include "Game/Skyhopper.hpp"

// The glow and the flames of the engines, and the numbers they are made with.
extern const u32 lbl_80097C78[1];           // the engines' bones
extern const GlowParams lbl_7FDC47F8;
extern const PlasmaParams lbl_7FDC481C;

const u32* SkyhopperGlowBones(CraftGlow*) { return lbl_80097C78; }
const u32* SkyhopperPlasmaBones(CraftPlasma*) { return lbl_80097C78; }

bool SkyhopperEffectsInit(Skyhopper* craft) {
    fn_7FC3DA7C(&craft->mGlow, craft->mModel, 0x11, false);
    fn_7FC3DB28(&craft->mPlasma, craft);
    craft->mPlasma.x30_ = craft->x6cc_;
    craft->mPlasma.x34_ = 0.0f;
    return true;
}

void SkyhopperEffectsClose(Skyhopper* craft) { fn_7FC3DAAC(&craft->mGlow); }

void SkyhopperEffectsReset(Skyhopper* craft) {
    fn_7FC3DB8C(&craft->mPlasma, craft);
    craft->mPlasma.x30_ = craft->x6cc_;
    craft->mPlasma.x34_ = 0.0f;
}

void SkyhopperEffectsUpdate(Skyhopper* craft) { fn_7FC3DBE8(&craft->mPlasma, craft, true); }

void SkyhopperEffectsDraw(Skyhopper* craft, u32 r4) {
    fn_7FC3DACC(&craft->mGlow, &craft->mPlace, r4);
    fn_7FC3DD88(&craft->mPlasma, &craft->mPlace, r4);
}

const PlasmaParams* SkyhopperPlasmaParams(CraftPlasma*) { return &lbl_7FDC481C; }
const GlowParams* SkyhopperGlowParams(CraftGlow*) { return &lbl_7FDC47F8; }
