#include "Game/XWing.hpp"

// The glow and the flames of the engines, and the numbers they are made with.
extern const u32 lbl_8005C860[];            // the engines' bones
extern const GlowParams lbl_7FDC7B08, lbl_7FDC7B2C;
extern const PlasmaParams lbl_7FDC7B50;

const u32* XWingGlowBones(CraftGlow*) { return lbl_8005C860; }
const u32* XWingGlowInnerBones(CraftGlow*) { return lbl_8005C860; }
const u32* XWingPlasmaBones(CraftPlasma*) { return lbl_8005C860; }

bool XWingEffectsInit(XWing* craft) {
    fn_7FC3DA7C(&craft->mGlow, craft->mModel, 1, false);
    fn_7FC3DA7C(&craft->mGlowInner, craft->mModel, 0, false);
    fn_7FC3DB28(&craft->mPlasma, craft);
    craft->mPlasma.x30_ = craft->x6cc_;
    craft->mPlasma.x34_ = 0.0f;
    return true;
}

void XWingEffectsClose(XWing* craft) {
    fn_7FC3DAAC(&craft->mGlowInner);
    fn_7FC3DAAC(&craft->mGlow);
}

void XWingEffectsReset(XWing* craft) {
    fn_7FC3DB8C(&craft->mPlasma, craft);
    craft->mPlasma.x30_ = craft->x6cc_;
    craft->mPlasma.x34_ = 0.0f;
}

void XWingEffectsUpdate(XWing* craft) { fn_7FC3DBE8(&craft->mPlasma, craft, true); }

void XWingEffectsDraw(XWing* craft, u32 r4) {
    fn_7FC3DACC(&craft->mGlowInner, &craft->mPlace, r4);
    fn_7FC3DACC(&craft->mGlow, &craft->mPlace, r4);
    fn_7FC3DD88(&craft->mPlasma, &craft->mPlace, r4);
}

const PlasmaParams* XWingPlasmaParams(CraftPlasma*) { return &lbl_7FDC7B50; }
const GlowParams* XWingGlowInnerParams(CraftGlow*) { return &lbl_7FDC7B2C; }
const GlowParams* XWingGlowParams(CraftGlow*) { return &lbl_7FDC7B08; }
