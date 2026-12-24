#include "Game/Falcon.hpp"

// The glow and the flames of the engines, and the numbers they are made with.
extern const u32 lbl_8005C7E0[];            // the engines' bones
extern const GlowParams lbl_7FDC1460;
extern const PlasmaParams lbl_7FDC1484;

const u32* FalconGlowBones(CraftGlow*) { return lbl_8005C7E0; }
const u32* FalconPlasmaBones(CraftPlasma*) { return lbl_8005C7E0; }

bool FalconEffectsInit(Falcon* craft) {
    fn_7FC3DA7C(&craft->mGlow, craft->mModel, 15, false);
    fn_7FC3DB28(&craft->mPlasma, craft);
    craft->mPlasma.x30_ = craft->x6cc_;
    craft->mPlasma.x34_ = 0.0f;
    return true;
}

void FalconEffectsClose(Falcon* craft) { fn_7FC3DAAC(&craft->mGlow); }

void FalconEffectsReset(Falcon* craft) {
    fn_7FC3DB8C(&craft->mPlasma, craft);
    craft->mPlasma.x30_ = craft->x6cc_;
    craft->mPlasma.x34_ = 0.0f;
}

void FalconEffectsUpdate(Falcon* craft) { fn_7FC3DBE8(&craft->mPlasma, craft, true); }

void FalconEffectsDraw(Falcon* craft, u32 r4) {
    fn_7FC3DACC(&craft->mGlow, &craft->mPlace, r4);
    fn_7FC3DD88(&craft->mPlasma, &craft->mPlace, r4);
}

const PlasmaParams* FalconPlasmaParams(CraftPlasma*) { return &lbl_7FDC1484; }
const GlowParams* FalconGlowParams(CraftGlow*) { return &lbl_7FDC1460; }
