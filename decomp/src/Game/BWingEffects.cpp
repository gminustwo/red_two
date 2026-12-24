#include "Game/BWing.hpp"

// The glow and the flames of the engines, and the numbers they are made with.
extern const u32 lbl_8005C7D0[3];           // the engines' bones
extern const GlowParams lbl_7FDC0018;
extern const PlasmaParams lbl_7FDC003C;

const u32* BWingGlowBones(CraftGlow*) { return lbl_8005C7D0; }
const u32* BWingPlasmaBones(CraftPlasma*) { return lbl_8005C7D0; }

bool BWingEffectsInit(BWing* craft) {
    fn_7FC3DA7C(&craft->mGlow, craft->mModel, 3, false);
    fn_7FC3DB28(&craft->mPlasma, craft);
    craft->mPlasma.x30_ = craft->x6cc_;
    craft->mPlasma.x34_ = 0.0f;
    return true;
}

void BWingEffectsClose(BWing* craft) { fn_7FC3DAAC(&craft->mGlow); }

void BWingEffectsReset(BWing* craft) {
    fn_7FC3DB8C(&craft->mPlasma, craft);
    craft->mPlasma.x30_ = craft->x6cc_;
    craft->mPlasma.x34_ = 0.0f;
}

void BWingEffectsUpdate(BWing* craft) { fn_7FC3DBE8(&craft->mPlasma, craft, true); }

void BWingEffectsDraw(BWing* craft, u32 r4) {
    fn_7FC3DACC(&craft->mGlow, &craft->mPlace, r4);
    fn_7FC3DD88(&craft->mPlasma, &craft->mPlace, r4);
}

const PlasmaParams* BWingPlasmaParams(CraftPlasma*) { return &lbl_7FDC003C; }
const GlowParams* BWingGlowParams(CraftGlow*) { return &lbl_7FDC0018; }
