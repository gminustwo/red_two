#include "Game/YWing.hpp"

// The glow and the flames of the engines, and the numbers they are made with.
extern const u32 lbl_80098188[2];           // the engines' bones
extern const GlowParams lbl_7FDC8668;
extern const PlasmaParams lbl_7FDC868C;

const u32* YWingGlowBones(CraftGlow*) { return lbl_80098188; }
const u32* YWingPlasmaBones(CraftPlasma*) { return lbl_80098188; }

bool YWingEffectsInit(YWing* craft) {
    fn_7FC3DA7C(&craft->mGlow, craft->mModel, 5, false);
    fn_7FC3DB28(&craft->mPlasma, craft);
    craft->mPlasma.x30_ = craft->x6cc_;
    craft->mPlasma.x34_ = 0.0f;
    return true;
}

void YWingEffectsClose(YWing* craft) { fn_7FC3DAAC(&craft->mGlow); }

void YWingEffectsReset(YWing* craft) {
    fn_7FC3DB8C(&craft->mPlasma, craft);
    craft->mPlasma.x30_ = craft->x6cc_;
    craft->mPlasma.x34_ = 0.0f;
}

void YWingEffectsUpdate(YWing* craft) { fn_7FC3DBE8(&craft->mPlasma, craft, true); }

void YWingEffectsDraw(YWing* craft, u32 r4) {
    fn_7FC3DACC(&craft->mGlow, &craft->mPlace, r4);
    fn_7FC3DD88(&craft->mPlasma, &craft->mPlace, r4);
}

const PlasmaParams* YWingPlasmaParams(CraftPlasma*) { return &lbl_7FDC868C; }
const GlowParams* YWingGlowParams(CraftGlow*) { return &lbl_7FDC8668; }
