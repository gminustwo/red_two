#include "Game/Nsf.hpp"

// The glow and the flames of the engines, and the numbers they are made with.
extern const u32 lbl_800979D8[2];           // the engines' bones
extern const GlowParams lbl_7FDC2560;
extern const PlasmaParams lbl_7FDC2584;

const u32* NsfGlowBones(CraftGlow*) { return lbl_800979D8; }
const u32* NsfPlasmaBones(CraftPlasma*) { return lbl_800979D8; }

bool NsfEffectsInit(Nsf* craft) {
    fn_7FC3DA7C(&craft->mGlow, craft->mModel, 0xE, false);
    fn_7FC3DB28(&craft->mPlasma, craft);
    craft->mPlasma.x30_ = craft->x6cc_;
    craft->mPlasma.x34_ = 0.0f;
    return true;
}

void NsfEffectsClose(Nsf* craft) { fn_7FC3DAAC(&craft->mGlow); }

void NsfEffectsReset(Nsf* craft) {
    fn_7FC3DB8C(&craft->mPlasma, craft);
    craft->mPlasma.x30_ = craft->x6cc_;
    craft->mPlasma.x34_ = 0.0f;
}

void NsfEffectsUpdate(Nsf* craft) { fn_7FC3DBE8(&craft->mPlasma, craft, true); }

void NsfEffectsDraw(Nsf* craft, u32 r4) {
    fn_7FC3DACC(&craft->mGlow, &craft->mPlace, r4);
    fn_7FC3DD88(&craft->mPlasma, &craft->mPlace, r4);
}

const PlasmaParams* NsfPlasmaParams(CraftPlasma*) { return &lbl_7FDC2584; }
const GlowParams* NsfGlowParams(CraftGlow*) { return &lbl_7FDC2560; }
