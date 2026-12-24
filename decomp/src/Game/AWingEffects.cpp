#include "Game/AWing.hpp"

// The glow and the flames of the engines, and the numbers they are made with.
extern const u32 lbl_80097570[2];           // the engines' bones
extern const GlowParams lbl_7FDBF530;
extern const PlasmaParams lbl_7FDBF554;

const u32* AWingGlowBones(CraftGlow*) { return lbl_80097570; }
const u32* AWingPlasmaBones(CraftPlasma*) { return lbl_80097570; }

bool AWingEffectsInit(AWing* craft) {
    fn_7FC3DA7C(&craft->mGlow, craft->mModel, 2, false);
    fn_7FC3DB28(&craft->mPlasma, craft);
    craft->mPlasma.x30_ = craft->x6cc_;
    craft->mPlasma.x34_ = 0.0f;
    return true;
}

void AWingEffectsClose(AWing* craft) { fn_7FC3DAAC(&craft->mGlow); }

void AWingEffectsReset(AWing* craft) {
    fn_7FC3DB8C(&craft->mPlasma, craft);
    craft->mPlasma.x30_ = craft->x6cc_;
    craft->mPlasma.x34_ = 0.0f;
}

void AWingEffectsUpdate(AWing* craft) { fn_7FC3DBE8(&craft->mPlasma, craft, true); }

void AWingEffectsDraw(AWing* craft, u32 r4) {
    fn_7FC3DACC(&craft->mGlow, &craft->mPlace, r4);
    fn_7FC3DD88(&craft->mPlasma, &craft->mPlace, r4);
}

const PlasmaParams* AWingPlasmaParams(CraftPlasma*) { return &lbl_7FDBF554; }
const GlowParams* AWingGlowParams(CraftGlow*) { return &lbl_7FDBF530; }
