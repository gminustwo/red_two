#include "Game/CloudCar.hpp"

// The glow and the flames of the engines, and the numbers they are made with.
extern const u32 lbl_80097740[2];           // the engines' bones
extern const GlowParams lbl_7FDC09F8;
extern const PlasmaParams lbl_7FDC0A1C;

const u32* CloudCarGlowBones(CraftGlow*) { return lbl_80097740; }
const u32* CloudCarPlasmaBones(CraftPlasma*) { return lbl_80097740; }

bool CloudCarEffectsInit(CloudCar* craft) {
    fn_7FC3DA7C(&craft->mGlow, craft->mModel, 4, false);
    fn_7FC3DB28(&craft->mPlasma, craft);
    craft->mPlasma.x30_ = craft->x6cc_;
    craft->mPlasma.x34_ = 0.0f;
    return true;
}

void CloudCarEffectsClose(CloudCar* craft) { fn_7FC3DAAC(&craft->mGlow); }

void CloudCarEffectsReset(CloudCar* craft) {
    fn_7FC3DB8C(&craft->mPlasma, craft);
    craft->mPlasma.x30_ = craft->x6cc_;
    craft->mPlasma.x34_ = 0.0f;
}

void CloudCarEffectsUpdate(CloudCar* craft) { fn_7FC3DBE8(&craft->mPlasma, craft, true); }

void CloudCarEffectsDraw(CloudCar* craft, u32 r4) {
    fn_7FC3DACC(&craft->mGlow, &craft->mPlace, r4);
    fn_7FC3DD88(&craft->mPlasma, &craft->mPlace, r4);
}

const PlasmaParams* CloudCarPlasmaParams(CraftPlasma*) { return &lbl_7FDC0A1C; }
const GlowParams* CloudCarGlowParams(CraftGlow*) { return &lbl_7FDC09F8; }
